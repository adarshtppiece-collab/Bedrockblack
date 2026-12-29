#include <bits/stdc++.h>
using namespace std;

extern "C" {
  using C = void*;
  C cairo_image_surface_create_for_data(unsigned char*, int, int, int, int);
  C cairo_create(C);
  void cairo_destroy(C);
  void cairo_surface_destroy(C);
  void cairo_scale(C, double, double);
  void cairo_set_source_rgba(C, double, double, double, double);
  void cairo_arc(C, double, double, double, double, double);
  void cairo_fill(C);
  void cairo_move_to(C, double, double);
  void cairo_line_to(C, double, double);
  void cairo_stroke(C);
  void cairo_set_line_width(C, double);
  void cairo_set_font_size(C, double);
  void cairo_select_font_face(C, const char*, int, int);
  void cairo_show_text(C, const char*);
  void cairo_rectangle(C, double, double, double, double);
  void cairo_paint(C);
  void cairo_text_extents(C, const char*, double*);
}

using F = float;
const F pi = 3.14159265359f;
inline F sat(F t) { return min(1.f, max(0.f, t)); }
inline F s(F a, F b, F t) { F q = sat((t - a) / (b - a)); return q * q * (3.f - 2.f * q); }
inline F sq(F x) { return x * x; }

struct V {
  F x = 0, y = 0, z = 0;
  inline V operator+(V b) const { return {x + b.x, y + b.y, z + b.z}; }
  inline V operator-(V b) const { return {x - b.x, y - b.y, z - b.z}; }
  inline V operator*(F a) const { return {x * a, y * a, z * a}; }
  inline F dot(V b) const { return x * b.x + y * b.y + z * b.z; }
  inline V cross(V b) const { return {y * b.z - z * b.y, z * b.x - x * b.z, x * b.y - y * b.x}; }
  inline V unit() const { return *this * (1.f / sqrtf(dot(*this) + 1e-12f)); }
};

inline F len(V v) { return sqrtf(v.dot(v)); }
inline V rgb(int c) { return {F((c >> 16) & 255), F((c >> 8) & 255), F(c & 255)}; }
inline V mix(V a, V b, F t) { return a + (b - a) * sat(t); }
inline F mix(F a, F b, F t) { return a + (b - a) * sat(t); }

inline F hsh(int i, int j) {
  unsigned x = (unsigned)i * 256781u + (unsigned)j * 1873011u;
  x = (x ^ (x >> 16)) * 0x7feb352du;
  x = (x ^ (x >> 15)) * 0x846ca68bu;
  return (x >> 8) * 5.96046448e-8f;
}
inline F noise(F x, F y) {
  int i = (int)floorf(x), j = (int)floorf(y);
  F fx = s(0, 1, x - i), fy = s(0, 1, y - j);
  return (1.f - fy) * ((1.f - fx) * hsh(i, j) + fx * hsh(i + 1, j)) +
         fy * ((1.f - fx) * hsh(i, j + 1) + fx * hsh(i + 1, j + 1));
}
inline F fbm(F x, F y) {
  return 0.52f * noise(x, y) + 0.28f * noise(x * 2.09f + 3.1f, y * 2.03f - 1.7f)
       + 0.14f * noise(x * 4.13f - 2.3f, y * 4.07f + 5.2f) + 0.06f * noise(x * 8.21f + 1.4f, y * 8.17f - 4.1f);
}

struct PbrPack {
  int sz = 1;
  vector<unsigned char> data;
  bool load(const string& fn) {
    ifstream in(fn, ios::binary);
    if (!in) return false;
    int w = 0, h = 0;
    in.read((char*)&w, 4); in.read((char*)&h, 4);
    if (w <= 0 || w != h) return false;
    sz = w; data.resize((size_t)sz * sz * 6);
    in.read((char*)data.data(), data.size());
    return (bool)in;
  }
  inline void sample(F u, F v, V& alb, F& nx, F& ny, F& rough) const {
    int x = ((int)floorf(u)) % sz; if (x < 0) x += sz;
    int y = ((int)floorf(v)) % sz; if (y < 0) y += sz;
    const unsigned char* p = &data[((size_t)y * sz + x) * 6];
    alb = {F(p[0]), F(p[1]), F(p[2])};
    nx = (F(p[3]) * (1.f / 127.5f)) - 1.f;
    ny = (F(p[4]) * (1.f / 127.5f)) - 1.f;
    rough = clamp(F(p[5]) * (1.f / 255.f), 0.12f, 0.96f);
  }
};
PbrPack pbrMats[5]; // 0=concrete, 1=soil, 2=steel, 3=rock, 4=marsh

inline V acesMap(V c) {
  auto ch = [](F x) {
    x = max(0.f, x * (0.95f / 255.f));
    F y = (x * (2.51f * x + 0.03f)) / (x * (2.43f * x + 0.59f) + 0.14f);
    return clamp(y * 255.f, 0.f, 255.f);
  };
  return {ch(c.x), ch(c.y), ch(c.z)};
}

int W, H;
F t, tl = 0.f, focal;
const F P1_LAST_T = 17486.0f / 30.0f;
const F P1_NEXT_T = 17487.0f / 30.0f;
bool p1DupCheck = false;
V waterTint = {0, 0, 0};
F waterTintAmt = 0.f;
F waterMinZ = -9999.f, waterMaxZ = 9999.f;
V eye, R, U, D;
vector<unsigned> buf;
vector<F> Z;

unsigned col(V a) {
  return 0xff000000u | (int(clamp(a.x, 0.f, 255.f)) << 16) | (int(clamp(a.y, 0.f, 255.f)) << 8) | int(clamp(a.z, 0.f, 255.f));
}
V proj(V p) {
  V a = p - eye; F d = a.dot(D);
  return {W * 0.5f + focal * a.dot(R) / d, H * 0.5f - focal * a.dot(U) / d, d};
}

V haze = rgb(0xc2ced2);
V skyZenith = rgb(0x3a648a);
V sunDir = V{-0.62f, 0.56f, 0.55f}.unit();
bool underwaterBg = false;
F exposureGain = 1.0f;

struct ShadowDisc { F x, z, rad, str; };
vector<ShadowDisc> groundShadows;
inline F evalGroundAO(F x, F z) {
  F ao = 1.0f;
  for (const auto& sd : groundShadows) {
    F dx = x - sd.x, dz = z - sd.z, d2 = dx * dx + dz * dz;
    if (d2 < sd.rad * sd.rad) ao *= (1.f - sd.str * (1.f - sqrtf(d2) / sd.rad));
  }
  return max(0.32f, ao);
}

void cam(V e, V at, F zoom = 0.88f) {
  eye = e; D = (at - e).unit(); R = D.cross({0, 1, 0}).unit(); U = R.cross(D); focal = W * zoom;
  for (int y = 0; y < H; y++) {
    F h = D.y + U.y * (H * 0.5f - y) / focal;
    for (int x = 0; x < W; x++) {
      if (underwaterBg) {
        F depthF = sat(F(y) / H);
        F caust = fbm(x * 6.f / W + t * 0.22f, y * 4.f / H - t * 0.08f);
        buf[y * W + x] = col(mix(rgb(0x456e62) + V{26, 28, 16} * (caust - 0.5f), rgb(0x132629), powf(depthF, 0.85f)));
      } else {
        F cl1 = fbm(x * 3.8f / W + t * 0.010f, y * 7.2f / W - 0.5f);
        F cl2 = noise(x * 11.f / W + t * 0.022f, y * 22.f / W);
        F elev = sat(h * 2.4f);
        V sky = mix(haze, skyZenith, powf(elev, 0.82f));
        F cloudAmt = s(0.45f, 0.78f, cl1 * 0.72f + cl2 * 0.28f) * s(0.04f, 0.36f, elev);
        sky = mix(sky, mix(rgb(0xdce2e6), rgb(0xf4f2ea), cl2 * 0.6f), cloudAmt * 0.52f);
        buf[y * W + x] = col(sky);
      }
    }
  }
}

void tri(V a, V b, V c, V color, int mat = -1, F wetLineY = -999.f, bool useAO = false) {
  V ng = (b - a).cross(c - a).unit();
  if (ng.dot(eye - a) < 0) ng = ng * (-1.f);
  V A = proj(a), B = proj(b), E = proj(c);
  if (min({A.z, B.z, E.z}) < 0.15f) return;
  int l = max(0, int(ceilf(min({A.x, B.x, E.x})))), r = min(W - 1, int(floorf(max({A.x, B.x, E.x}))));
  int h = max(0, int(ceilf(min({A.y, B.y, E.y})))), k = min(H - 1, int(floorf(max({A.y, B.y, E.y}))));
  if (l > r || h > k) return;
  V X = B - A, Y = E - A;
  F det = X.x * Y.y - X.y * Y.x;
  if (fabsf(det) < 1e-5f) return;
  F inv = 1.f / det;

  V Tvec = (fabsf(ng.y) < 0.92f) ? V{0, 1, 0}.cross(ng).unit() : V{1, 0, 0};
  V Bvec = ng.cross(Tvec).unit();
  F fogRate = underwaterBg ? 0.011f : 0.00060f;
  V fogC = underwaterBg ? rgb(0x1b3638) : haze;

  for (int y = h; y <= k; y++) {
    for (int x = l; x <= r; x++) {
      F u = ((x - A.x) * Y.y - (y - A.y) * Y.x) * inv;
      F v = ((y - A.y) * X.x - (x - A.x) * X.y) * inv;
      if (min({u, v, 1.f - u - v}) < -1e-5f) continue;
      int i = y * W + x;
      F z = 1.f / ((1.f - u - v) / A.z + u / B.z + v / E.z);
      if (z >= Z[i]) continue;
      Z[i] = z;

      V p = a + (b - a) * (u * z / B.z) + (c - a) * (v * z / E.z);
      V alb = color; V n = ng; F rough = 0.78f;

      if (mat >= 0 && mat < 5 && !pbrMats[mat].data.empty()) {
        F sc = (mat == 4) ? 5.2f : ((mat == 1) ? 14.f : ((mat == 0) ? 26.f : ((mat == 3) ? 18.f : 32.f)));
        F tu = (p.x + 0.65f * p.z) * sc, tv = (p.z - p.y * 1.15f) * sc;
        if (mat == 4) {
          V a1, a2; F nx1, ny1, r1, nx2, ny2, r2;
          pbrMats[4].sample(tu, tv, a1, nx1, ny1, r1);
          pbrMats[4].sample(tu * 0.23f + 190.f, tv * 0.23f - 140.f, a2, nx2, ny2, r2);
          alb = mix(color, mix(a1, a2, 0.46f), 0.78f);
          n = (ng + Tvec * ((nx1 + nx2) * 0.22f) + Bvec * ((ny1 + ny2) * 0.22f)).unit();
          rough = mix(r1, r2, 0.46f);
        } else {
          V mapAlb; F nx, ny;
          pbrMats[mat].sample(tu, tv, mapAlb, nx, ny, rough);
          alb = color * (0.62f + 0.68f * (mapAlb.x * 0.00392f));
          if (mat == 1 || mat == 3) alb = mix(alb, mapAlb * 0.88f, 0.28f);
          n = (ng + Tvec * (nx * 0.36f) + Bvec * (ny * 0.36f)).unit();
        }
      }

      if (wetLineY > -500.f) {
        F wet = 1.f - s(wetLineY - 0.1f, wetLineY + 2.2f, p.y);
        alb = alb * (1.f - 0.36f * wet);
        rough = mix(rough, 0.15f, wet);
      }

      F ao = useAO ? evalGroundAO(p.x, p.z) : 1.0f;
      V vdir = (eye - p).unit();
      F ndl = max(0.f, n.dot(sunDir));
      F skyFill = (0.20f + 0.18f * sat(n.y * 0.5f + 0.5f)) * ao;
      V Hvec = (sunDir + vdir).unit();
      F spec = powf(max(0.f, n.dot(Hvec)), mix(56.f, 8.f, rough)) * (1.f - rough) * 0.34f * (0.20f + 0.80f * ndl) * ao;
      V lit = alb * (skyFill + 0.74f * ndl * ao) + V{255, 242, 218} * (spec * 0.55f);
      if (underwaterBg) lit = {lit.x * 0.72f, lit.y * 0.96f, lit.z * 0.94f};
      F fogF = sat(1.f - expf(-z * fogRate));
      buf[i] = col(mix(lit, fogC, fogF));
    }
  }
}

void quad(V a, V b, V c, V d, V m, int i = -1, F wetY = -999.f, bool useAO = false) {
  tri(a, b, c, m, i, wetY, useAO); tri(a, c, d, m, i, wetY, useAO);
}

// General 3D oriented box (supports pitch around X, yaw around Y, roll around Z — for realistic rigid concrete block fracture!)
void boxRot(V p, V size, V m, int mat = 0, F rx = 0, F ry = 0, F rz = 0, F wetY = -999.f) {
  auto rot = [&](V v) {
    F cx = cosf(rx), sx = sinf(rx), cy = cosf(ry), sy = sinf(ry), cz = cosf(rz), sz = sinf(rz);
    V a = {v.x, v.y * cx - v.z * sx, v.y * sx + v.z * cx};
    V b = {a.x * cy + a.z * sy, a.y, -a.x * sy + a.z * cy};
    return V{b.x * cz - b.y * sz, b.x * sz + b.y * cz, b.z};
  };
  V ax = rot({size.x * 0.5f, 0, 0}), ay = rot({0, size.y * 0.5f, 0}), az = rot({0, 0, size.z * 0.5f});
  V axes[3] = {ax, ay, az};
  for (int j = 0; j < 3; j++) {
    V a = axes[j], b = axes[(j + 1) % 3], c = axes[(j + 2) % 3];
    V q = p + (a.dot(eye - p) > 0 ? a : a * (-1.f));
    quad(q - b - c, q + b - c, q + b + c, q - b + c, m, mat, wetY);
  }
}

void box(V p, V size, V m, int i = 0, F angle = 0, F wetY = -999.f) {
  boxRot(p, size, m, i, angle, 0.f, 0.f, wetY);
}

struct Face { V v[3], m; };
map<string, vector<Face>> meshes;
const vector<Face>& getMesh(const string& name) {
  auto &a = meshes[name];
  if (a.empty()) {
    ifstream f(name + ".bin", ios::binary);
    Face b;
    while (f.read((char*)&b, sizeof b)) a.push_back(b);
    if (a.empty()) exit(4);
  }
  return a;
}

void obj(string name, V p, F size, F turn = 0, F thin = 1, F roll = 0, F pitch = 0) {
  const auto &a = getMesh(name);
  F C = cosf(turn), S = sinf(turn), Cr = cosf(roll), Sr = sinf(roll), Cp = cosf(pitch), Sp = sinf(pitch);
  for (const auto &b : a) {
    V q[3];
    for (int i = 0; i < 3; i++) {
      V v = b.v[i] * size; v.z *= thin;
      F y1 = v.y * Cr - v.z * Sr, z1 = v.y * Sr + v.z * Cr;
      F x2 = v.x * Cp - y1 * Sp, y2 = v.x * Sp + y1 * Cp;
      q[i] = p + V{x2 * C - z1 * S, y2, z1 * C + x2 * S};
    }
    V baseC = (name == "bald") ? rgb(0x3b4d2a) * (0.58f + 0.0032f * b.m.y)
            : ((name == "drift") ? rgb(0x5b3f2a) * (0.52f + 0.0042f * b.m.x) : b.m);
    int mat = (name == "drift") ? 1 : ((name == "grain") ? 0 : -1);
    tri(q[0], q[1], q[2], baseC, mat, (name == "drift" || name == "bulk") ? 0.0f : -999.f);
  }
}

void drawSteamer(V p, F size, F turn, F wheelAngle, F roll = 0, F pitch = 0) {
  obj("paddle_hull", p, size, turn, 1.f, roll, pitch);
  const auto &wh = getMesh("paddle_wheel");
  const F cx = -0.0744f, cy = 0.1030f;
  F C = cosf(turn), S = sinf(turn), Cw = cosf(wheelAngle), Sw = sinf(wheelAngle);
  F Cr = cosf(roll), Sr = sinf(roll), Cp = cosf(pitch), Sp = sinf(pitch);
  for (const auto &b : wh) {
    V q[3];
    for (int i = 0; i < 3; i++) {
      F dx = b.v[i].x - cx, dy = b.v[i].y - cy;
      V v = {(cx + dx * Cw - dy * Sw) * size, (cy + dx * Sw + dy * Cw) * size, b.v[i].z * size};
      F y1 = v.y * Cr - v.z * Sr, z1 = v.y * Sr + v.z * Cr;
      F x2 = v.x * Cp - y1 * Sp, y2 = v.x * Sp + y1 * Cp;
      q[i] = p + V{x2 * C - z1 * S, y2, z1 * C + x2 * S};
    }
    tri(q[0], q[1], q[2], b.m * 1.18f, -1, 0.0f);
  }
}

struct VesselWake { F x, z, dirX, dirZ, len, beam, speed; bool sidePaddle; };
vector<VesselWake> wakes;

// Swirling upstream eddy vortex (1973 south inflow wing-wall scour!)
F eddyX = 0, eddyZ = 0, eddyRad = 0, eddyStr = 0;

const int FW = 210;
F flowX[FW + 1][FW + 1], flowZ[FW + 1][FW + 1], flowSpd[FW + 1][FW + 1], chanDepth[FW + 1][FW + 1];
bool useFlowField = false;

bool land = false;
F waterY = 0, speed = 2.6f;
F waterMinX = -9999.f, waterMaxX = 9999.f;
F waterHeadDrop = 0.0f;
F waterGulfZ = 9999.f;
F plumeSpread = 0.0f;

void water(bool jets = false, F gateLift = 2.0f, F flowSide = 0.0f, F flowFwd = 1.0f) {
  for (int y = 0; y < H; y++) {
    V ray = D + U * ((H * 0.5f - y) / focal);
    if (ray.y >= -0.0004f) continue;
    for (int x = 0; x < W; x++) {
      int i = y * W + x;
      V dir = (ray + R * ((x - W * 0.5f) / focal)).unit();
      if (dir.y >= -0.0004f) continue;
      F cosD = max(0.05f, dir.dot(D));
      F z = (waterY - eye.y) / dir.y;
      F dCam = z * cosD;
      if (dCam <= 0.15f || dCam > 2400.f || dCam > Z[i]) continue;
      V p = eye + dir * z;
      if (waterHeadDrop > 0.01f && p.z < 0.0f) {
        F zUp = (waterY + waterHeadDrop - eye.y) / dir.y;
        F dUp = zUp * cosD;
        if (dUp > 0.15f && dUp < Z[i]) { z = zUp; dCam = dUp; p = eye + dir * z; }
      }
      if (!land && (p.x < waterMinX || p.x > waterMaxX || p.z < waterMinZ || p.z > waterMaxZ)) continue;
      if (!land && fabsf(p.z) > 460.f) {
        buf[i] = col(mix(rgb(0x465232), haze, s(460.f, 700.f, fabsf(p.z)) * 0.96f));
        continue;
      }

      // Local river current & depth from continuous flow field
      F fx = flowSide, fz = flowFwd, locSpd = speed, cDep = 1.0f;
      if (land && useFlowField) {
        int gx = clamp(int((p.x + 210.f) * 0.5f), 0, FW);
        int gz = clamp(int((p.z + 210.f) * 0.5f), 0, FW);
        F sMag = flowSpd[gx][gz];
        cDep = chanDepth[gx][gz];
        if (sMag > 0.01f) { fx = flowX[gx][gz]; fz = flowZ[gx][gz]; locSpd = sMag; }
      }
      if (jets && p.z > 0.f && p.z < 75.f) locSpd = speed * (1.0f + 1.35f * s(75.f, 2.f, p.z));

      // Multi-scale cross-wave surface normals (river swells + cross-wind chop + capillary sparkles!)
      F al = (p.x * fx + p.z * fz), crp = (p.x * (-fz) + p.z * fx);
      F w1 = al * 0.09f - t * locSpd * 0.38f;
      F c1 = crp * 0.16f + 0.55f * noise(p.x * 0.045f, p.z * 0.045f - t * 0.14f);
      F n0 = fbm(c1, w1);
      // Wind-driven cross-ripples at ~35 deg to current so overhead views catch crisp sky-blue & sun reflections!
      F chopU = p.x * 0.34f + p.z * 0.22f - t * 1.15f;
      F chopV = -p.x * 0.22f + p.z * 0.34f - t * locSpd * 0.45f;
      F nChop = noise(chopU, chopV);
      F nFine = noise(crp * 0.85f + n0 * 1.6f, al * 0.55f - t * locSpd * 0.95f);

      F dNdC = (fbm(c1 + 0.15f, w1) - n0) + 0.48f * (noise(chopU + 0.22f, chopV) - nChop) + 0.28f * (noise(crp * 0.85f + 0.25f, al * 0.55f - t * locSpd * 0.95f) - nFine);
      F dNdA = (fbm(c1, w1 + 0.15f) - n0) + 0.42f * (noise(chopU, chopV + 0.22f) - nChop);

      F turb = jets ? s(-1.f, 3.5f, p.z) * s(68.f, 5.f, p.z) * s(waterMaxX, waterMaxX - 6.f, fabsf(p.x)) : 0.f;
      F slope = (land ? 0.55f : 0.68f) + 0.95f * turb;
      V N = V{-(dNdC * (-fz) + dNdA * fx) * slope, 1.0f, -(dNdC * fx + dNdA * fz) * slope}.unit();

      F ndv = max(0.02f, N.dot(dir * (-1.f)));
      // Stronger physically realistic Fresnel reflection so river reads unmistakably as glossy moving water (not mud!)
      F fres = 0.15f + 0.80f * powf(1.f - ndv, 3.1f);
      V reflDir = (N * (2.f * ndv) + dir).unit();
      F rCl = fbm(reflDir.x * 3.0f + t * 0.02f, reflDir.z * 3.0f);
      V skyRefl = mix(haze * 1.02f, mix(skyZenith * 1.15f, rgb(0xe8eff4), rCl * 0.58f), sat(reflDir.y * 2.2f));
      F sunGlint = powf(max(0.f, reflDir.dot(sunDir)), 96.f) * 1.45f + powf(max(0.f, reflDir.dot(sunDir)), 18.f) * 0.24f;

      // Depth-dependent Mississippi water: darker olive-brown-slate thalweg vs warmer sunlit silty shallows!
      V deepMiss = mix(rgb(0x28261d), rgb(0x4b4230), n0 * 0.7f + nFine * 0.3f);
      V shalMiss = mix(rgb(0x52422d), rgb(0x7c6546), n0 * 0.7f + nChop * 0.3f);
      V baseW = mix(shalMiss, deepMiss, sat(cDep));

      if (land && p.z > waterGulfZ - 35.f) {
        F gulfMix = s(waterGulfZ - 24.f, waterGulfZ + 58.f, p.z);
        // Dispersing river sediment plume + shallow submerged shoal color gradient (golden-silt -> olive-turquoise -> deep Gulf!)
        F plume = expf(-sq((p.x + 34.f * s(0.5f, 1.0f, plumeSpread)) * 0.014f) - sq(max(0.f, p.z - waterGulfZ) * 0.012f)) * plumeSpread;
        F plumeTurb = sat(plume * (0.70f + 0.58f * fbm(p.x * 0.045f, p.z * 0.045f - t * 0.07f)));
        V shoalCol = mix(rgb(0x7c6848), rgb(0x3a6a68), s(0.65f, 0.15f, plumeTurb));
        V deepGulf = mix(rgb(0x113b4b), rgb(0x1e5062), n0 * 0.7f);
        baseW = mix(baseW, mix(deepGulf, shoalCol, plumeTurb * 0.86f), gulfMix);
      }
      if (!land) {
        F bankProx = s(waterMaxX - 18.f, waterMaxX, fabsf(p.x));
        skyRefl = mix(skyRefl, rgb(0x3a4829), bankProx * 0.48f);
      }

      if (waterTintAmt > 0.001f) baseW = mix(baseW, waterTint, waterTintAmt);
      V m = mix(baseW, skyRefl, fres * 0.85f) + V{252, 246, 232} * sunGlint;

      // Localized hydraulic-jump whitewater foam downstream of open 11 gate bays
      if (jets && turb > 0.01f) {
        F bayMod = 0.32f + 0.68f * fabsf(sinf(p.x * 0.201f));
        F headBoost = sat(0.45f + gateLift * 0.14f + waterHeadDrop * 0.12f);
        F boil = fbm(p.x * 0.52f, p.z * 0.38f - t * (3.8f + gateLift * 0.5f));
        F foamAmt = sat(s(0.42f, 0.76f, boil + turb * 0.38f) * turb * bayMod * headBoost);
        m = mix(m, rgb(0xeeebe2), foamAmt * 0.90f);
      }

      // Swirling 1973 upstream eddy vortex & impact boil around south inflow wing wall!
      if (eddyStr > 0.01f) {
        F dx = p.x - eddyX, dz = p.z - eddyZ;
        F distE = sqrtf(dx * dx + dz * dz);
        if (distE < eddyRad) {
          F ang = atan2f(dz, dx) + t * 2.8f + (eddyRad - distE) * 0.22f;
          F brk = fbm(p.x * 0.28f + cosf(ang), p.z * 0.28f + sinf(ang));
          F swirl = (0.45f + 0.55f * sinf(ang * 3.f + brk * 5.2f)) * brk;
          F eMask = s(eddyRad, 3.f, distE) * eddyStr;
          m = mix(m, rgb(0xe6e2d6), sat(s(0.32f, 0.72f, swirl) * eMask * 0.78f));
        }
      }

      // Feathered elliptical hull AO + organic Kelvin V-wake + paddle/stern wash
      for (const auto& wk : wakes) {
        F relX = p.x - wk.x, relZ = p.z - wk.z;
        F along = relX * wk.dirX + relZ * wk.dirZ;
        F side  = relX * (-wk.dirZ) + relZ * wk.dirX;
        F distBack = (wk.len * 0.5f) - along;
        if (distBack < -3.f || distBack > wk.len * 4.2f) continue;
        {
          F ex = along / (wk.len * 0.52f), ez = side / (wk.beam * 0.72f), ed = ex * ex + ez * ez;
          if (ed < 1.0f) m = m * mix(0.56f, 1.0f, s(0.28f, 1.0f, ed));
        }
        if (distBack > 0.f && fabsf(side) < distBack * 0.52f + wk.beam) {
          F wakeHalf = wk.beam * 0.42f + distBack * 0.30f + 1.6f * (n0 - 0.5f);
          F edge = fabsf(fabsf(side) - wakeHalf);
          F fade = s(wk.len * 3.2f, 2.f, distBack) * s(0.f, 4.f, distBack);
          F vFoam = expf(-sq(edge * 0.42f)) * fade * (0.35f + 0.65f * nFine) * (0.55f + 0.45f * sinf(edge * 1.4f - t * 4.f));
          m = mix(m, rgb(0xe0ddd4), sat(vFoam * 0.70f));
          if (along < -wk.len * 0.42f && fabsf(side) < wk.beam * 0.52f) {
            F sternDist = -wk.len * 0.42f - along;
            F sWash = s(wk.len * 3.0f, 0.f, sternDist) * (1.f - s(0.f, wk.beam * 0.52f, fabsf(side))) * (0.4f + 0.6f * nFine);
            m = mix(m, rgb(0xeeebe2), sat(sWash * 0.76f));
          }
          if (wk.sidePaddle) {
            F longEnv = s(-wk.len * 0.30f, -wk.len * 0.14f, along) * s(wk.len * 0.16f, wk.len * 0.04f, along);
            F pSide = fabsf(fabsf(side) - wk.beam * 0.56f);
            if (longEnv > 0.01f && pSide < 2.8f) {
              F sp = expf(-sq(pSide * 0.85f)) * longEnv * (0.40f + 0.60f * fbm(p.x * 0.8f, p.z * 0.8f - t * 4.2f));
              m = mix(m, rgb(0xf0ece2), sat(sp * 0.88f));
            }
          }
        }
      }

      buf[i] = col(mix(m, haze, s(150.f, 1250.f, dCam) * 0.86f));
      Z[i] = dCam;
    }
  }
}

C cr;
void line(V a, V b, F w = 4.f) {
  a = proj(a); b = proj(b);
  if (a.z < 0.2f || b.z < 0.2f) return;
  cairo_move_to(cr, a.x, a.y); cairo_line_to(cr, b.x, b.y);
  cairo_set_line_width(cr, w * W / 1920.f);
  cairo_set_source_rgba(cr, 0.96, 0.78, 0.38, 0.95);
  cairo_stroke(cr);
}

void title(string txt, F x, F y, F size = 48.f) {
  cairo_select_font_face(cr, "DejaVu Sans", 0, 1);
  cairo_set_font_size(cr, size * W / 1920.f);
  double a[6]; cairo_text_extents(cr, txt.c_str(), a);
  F px = clamp(x * W - (F)a[2] * 0.5f, 0.045f * W, 0.955f * W - (F)a[2]);
  F py = clamp(y * H, 0.08f * H, 0.93f * H);
  cairo_move_to(cr, px + W * 0.0014f, py + W * 0.0016f);
  cairo_set_source_rgba(cr, 0.02, 0.03, 0.04, 0.86);
  cairo_show_text(cr, txt.c_str());
  cairo_move_to(cr, px, py);
  cairo_set_source_rgba(cr, 0.98, 0.96, 0.91, 0.98);
  cairo_show_text(cr, txt.c_str());
}

void tag(string txt, V p, F size = 42.f) {
  V a = proj(p);
  if (a.z < 0.5f) return;
  title(txt, a.x / W, a.y / H, size);
}


void dimBracket(V a, V b, string txt, F sideOff = 12.f, F size = 38.f) {
  V pa = proj(a), pb = proj(b);
  if (pa.z < 0.3f || pb.z < 0.3f) return;
  F dx = pb.x - pa.x, dy = pb.y - pa.y, l = sqrtf(dx*dx + dy*dy) + 1e-4f;
  F nx = -dy / l, ny = dx / l, tick = 8.f * W / 1920.f;
  cairo_set_source_rgba(cr, 0.96, 0.80, 0.42, 0.94);
  cairo_set_line_width(cr, 3.0f * W / 1920.f);
  cairo_move_to(cr, pa.x, pa.y); cairo_line_to(cr, pb.x, pb.y); cairo_stroke(cr);
  cairo_move_to(cr, pa.x - nx * tick, pa.y - ny * tick); cairo_line_to(cr, pa.x + nx * tick, pa.y + ny * tick); cairo_stroke(cr);
  cairo_move_to(cr, pb.x - nx * tick, pb.y - ny * tick); cairo_line_to(cr, pb.x + nx * tick, pb.y + ny * tick); cairo_stroke(cr);
  F mx = (pa.x + pb.x) * 0.5f + nx * sideOff * W / 1920.f;
  F my = (pa.y + pb.y) * 0.5f + ny * sideOff * W / 1920.f;
  title(txt, mx / W, my / H, size);
}
void softPoly(initializer_list<V> pts, F r, F g, F b, F a) {
  bool first = true;
  for (auto p : pts) {
    V sp = proj(p); if (sp.z < 0.25f) return;
    if (first) { cairo_move_to(cr, sp.x, sp.y); first = false; }
    else cairo_line_to(cr, sp.x, sp.y);
  }
  cairo_set_source_rgba(cr, r, g, b, a);
  cairo_fill(cr);
}
void softCircle(V p, F radPx, F r, F g, F b, F a) {
  V sp = proj(p); if (sp.z < 0.3f) return;
  cairo_set_source_rgba(cr, r, g, b, a);
  cairo_arc(cr, sp.x, sp.y, radPx * W / 1920.f, 0, 2 * pi);
  cairo_fill(cr);
}


// True per-pixel volumetric fluid saltwater wedge overlay (NO solid blue triangle!)
// Integrates continuous 2D/3D salinity density field with turbulent Kelvin-Helmholtz mixing along halocline interface.
void renderVolumetricSaltFluid(F wedgeTipX, F sillX, F sillH, F overtop, F lowFresh, F highFresh) {
  for (int y = 0; y < H; y++) {
    V ray = D + U * ((H * 0.5f - y) / focal);
    for (int x = 0; x < W; x++) {
      V dir = (ray + R * ((x - W * 0.5f) / focal)).unit();
      // Intersect front longitudinal viewing plane z = 9.4 (inside the water column)
      if (fabsf(dir.z) < 1e-4f) continue;
      F distP = (9.4f - eye.z) / dir.z;
      if (distP < 0.2f) continue;
      F dCam = distP * max(0.05f, dir.dot(D));
      int i = y * W + x;
      if (dCam >= Z[i]) continue; // Respect foreground solid geometry (bed, sill, intake!)

      V p = eye + dir * distP;
      if (p.y > 0.05f || p.y < -17.5f || fabsf(p.x) > 54.f) continue;

      // Exact bed + dredged sill elevation at p.x
      F bedY = -13.2f - (p.x + 50.f) * 0.03f + sillH * expf(-sq((p.x - sillX) / 6.8f));
      if (p.y <= bedY) continue;

      // Compute physical halocline surface height hHalo(x) sloping down toward upstream tip
      F dxTip = p.x - wedgeTipX;
      F khWave = 0.72f * (fbm(p.x * 0.16f + tl * 0.55f, p.y * 0.22f - tl * 0.15f) - 0.5f)
               + 0.35f * sinf(p.x * 0.42f + tl * 1.6f);
      F baseThick = 0.f;
      if (dxTip > -6.f) {
        F normX = sat((dxTip + 6.f) / max(10.f, 54.f - wedgeTipX));
        baseThick = (4.2f + 4.8f * powf(normX, 0.72f)) * (0.85f + 0.30f * lowFresh - 0.22f * highFresh);
      }
      // If submerged sill blocks the bottom layer, pond dense saltwater on downstream side (p.x > sillX)
      // and spill over crest ONLY when `overtop > 0.02`!
      if (sillH > 1.2f) {
        F spillMask = s(sillX - 18.f * overtop - 3.f, sillX + 4.f, p.x);
        F pondBoost = 2.4f * s(sillX - 2.f, sillX + 12.f, p.x) * (1.f - 0.3f * overtop);
        baseThick = (baseThick + pondBoost) * mix(spillMask, 1.f, overtop * 0.85f);
      }

      F haloY = bedY + baseThick + khWave;
      // Soft diffuse vertical mixing zone (~2.6 m thick halocline transition)
      F mixThick = 1.9f + 0.9f * fbm(p.x * 0.12f - tl * 0.3f, p.y * 0.18f);
      F salDensity = sat((haloY - p.y) / mixThick) * s(-6.f, 4.f, dxTip + khWave * 3.f);

      // Subtle freshwater turbidity wisps in upper layer + swirling dense saline fluid in lower layer
      F sw = fbm(p.x * 0.18f + tl * (salDensity > 0.35f ? 0.45f : -0.85f), p.y * 0.28f);
      unsigned orig = buf[i];
      V curC = {F((orig >> 16) & 255), F((orig >> 8) & 255), F(orig & 255)};

      // Upper outgoing freshwater subtle warm silt tint vs dense deep saline indigo-teal fluid
      V freshTint = rgb(0x7c694a) * (0.85f + 0.30f * sw);
      V saltCol   = mix(rgb(0x124d66), rgb(0x0b2d42), sat(salDensity * 0.85f + (0.5f - sw * 0.3f)));
      V mixedC    = mix(curC, freshTint, (1.f - salDensity) * 0.16f * (0.5f + 0.5f * sw));
      // Translucent volumetric blend (never opaque flat polygon!)
      F alphaSalt = sat(salDensity * (0.64f + 0.16f * sw));
      mixedC = mix(mixedC, saltCol, alphaSalt);
      // Soft turbulent sheen right along the active mixing interface (salDensity ~ 0.35..0.65)
      F iface = expf(-sq((salDensity - 0.48f) * 5.2f)) * s(0.08f, 0.35f, salDensity);
      mixedC = mix(mixedC, rgb(0x5292a4), iface * (0.28f + 0.22f * sw));
      buf[i] = col(mixedC);
    }
  }
}

// Volumetric underwater sediment turbidity cloud (originates from scour cavity or dredger cutterhead!)
void drawTurbidityCloud(V center, F radX, F radY, F alphaMax, F driftSpd) {
  V sc = proj(center);
  if (sc.z < 0.5f) return;
  for (int k = 0; k < 28; k++) {
    F ph = fmodf(hsh(k, 811) + tl * driftSpd, 1.f);
    F ox = mix(-radX * 0.35f, radX * 1.15f, ph) + (hsh(k, 813) - 0.5f) * radX * 0.3f;
    F oy = (hsh(k, 815) - 0.5f) * radY * (0.6f + 0.8f * ph) + 0.4f * sinf(ph * 6.f + k);
    F oz = (hsh(k, 817) - 0.5f) * 4.5f;
    F rPx = (14.f + 26.f * ph * (0.6f + 0.7f * hsh(k, 819))) * (45.f / max(12.f, sc.z));
    F a = alphaMax * sinf(ph * pi) * (0.55f + 0.45f * hsh(k, 821));
    softCircle(center + V{ox, oy, oz}, rPx, 0.48f, 0.40f, 0.28f, a);
  }
}

#include "director.inc"

int main(int argc, char** v) {
  W = atoi(v[1]); H = W * 9 / 16;
  buf.resize(W * H); Z.resize(W * H);
  const char* pNames[5] = {"pbr_concrete.bin", "pbr_soil.bin", "pbr_steel.bin", "pbr_rock.bin", "pbr_marsh.bin"};
  for (int m = 0; m < 5; m++) {
    if (!pbrMats[m].load(pNames[m])) { cerr << "Missing " << pNames[m] << "\n"; return 2; }
  }
  p1DupCheck = (getenv("P1_DUP_CHECK") != nullptr && string(getenv("P1_DUP_CHECK")) == "1");
  for (int frame = atoi(v[3]); frame < atoi(v[4]); frame++) {
    fill(Z.begin(), Z.end(), 1e8f);
    groundShadows.clear(); wakes.clear();
    tl = frame / F(atoi(v[2])); t = tl;
    waterTintAmt = 0.f; waterMinZ = -9999.f; waterMaxZ = 9999.f;
    waterY = 0; speed = 2.6f; land = false; underwaterBg = false; useFlowField = false;
    waterMinX = -9999.f; waterMaxX = 9999.f; waterHeadDrop = 0.0f;
    waterGulfZ = 9999.f; plumeSpread = 0.0f; exposureGain = 1.0f;
    eddyStr = 0.f; eddyRad = 0.f;
    haze = rgb(0xc2ced2); skyZenith = rgb(0x3a648a);
    sunDir = V{-0.62f, 0.56f, 0.55f}.unit();
    C surf = cairo_image_surface_create_for_data((unsigned char*)buf.data(), 0, W, H, W * 4);
    cr = cairo_create(surf);
    direct();
    cairo_destroy(cr); cairo_surface_destroy(surf);
    for (int py = 0; py < H; py++) {
      F fy = F(py) / H - 0.5f;
      for (int px = 0; px < W; px++) {
        F fx = F(px) / W - 0.5f;
        F vig = 1.02f - 0.22f * (fx * fx + fy * fy);
        unsigned c = buf[py * W + px];
        V rgbv = {F((c >> 16) & 255) * vig * exposureGain, F((c >> 8) & 255) * vig * exposureGain, F(c & 255) * vig * exposureGain};
        buf[py * W + px] = col(acesMap(rgbv));
      }
    }
    fwrite(buf.data(), 4, buf.size(), stdout);
  }
  return 0;
}
