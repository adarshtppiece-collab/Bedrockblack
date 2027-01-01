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
  void cairo_close_path(C);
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
    x = max(0.f, x * (0.98f / 255.f));
    F y = (x * (2.51f * x + 0.03f)) / (x * (2.43f * x + 0.59f) + 0.14f);
    return clamp(y * 255.f, 0.f, 255.f);
  };
  return {ch(c.x), ch(c.y), ch(c.z)};
}

int W, H;
F t, focal;
V eye, R, U, D;
vector<unsigned> buf;
vector<F> Z;

unsigned col(V a) {
  return 0xff000000u | (int(clamp(a.x, 0.f, 255.f)) << 16) | (int(clamp(a.y, 0.f, 255.f)) << 8) | int(clamp(a.z, 0.f, 255.f));
}
inline V proj(V p) {
  V a = p - eye; F d = a.dot(D);
  F invd = 1.f / d;
  return {W * 0.5f + focal * a.dot(R) * invd, H * 0.5f - focal * a.dot(U) * invd, d};
}

V haze = rgb(0xc8d2d6);
V skyZenith = rgb(0x285486);
V sunDir = V{-0.62f, 0.48f, 0.62f}.unit();
V sunTint = rgb(0xfff0d4);
bool darkBg = false;
V darkBgCol = rgb(0x161c22);
F exposureGain = 1.04f;
F fogDensity = 0.00085f;

struct ShadowDisc { F x, z, rad, str; };
vector<ShadowDisc> groundShadows;
inline F evalGroundAO(F x, F z) {
  F ao = 1.0f;
  // Directional soft ground shadow cast slightly opposite sunDir + contact AO
  F ox = -sunDir.x * 1.6f, oz = -sunDir.z * 1.6f;
  for (const auto& sd : groundShadows) {
    F dx = x - sd.x, dz = z - sd.z, d2 = dx * dx + dz * dz;
    F r2 = sd.rad * sd.rad;
    if (d2 < r2) ao *= (1.f - sd.str * 0.72f * (1.f - sqrtf(d2) / sd.rad));
    F sx = x - (sd.x + ox * sd.rad * 0.35f), sz = z - (sd.z + oz * sd.rad * 0.35f);
    F sd2 = sx * sx + sz * sz;
    if (sd2 < r2 * 1.25f) ao *= (1.f - sd.str * 0.48f * (1.f - sqrtf(sd2) / (sd.rad * 1.12f)));
  }
  return max(0.24f, ao);
}

void cam(V e, V at, F zoom = 0.88f) {
  eye = e; D = (at - e).unit(); R = D.cross({0, 1, 0}).unit(); U = R.cross(D); focal = W * zoom;
  for (int y = 0; y < H; y++) {
    F h = D.y + U.y * (H * 0.5f - y) / focal;
    for (int x = 0; x < W; x++) {
      if (darkBg) {
        F gr = 0.85f + 0.30f * fbm(x * 4.f / W, y * 4.f / H);
        buf[y * W + x] = col(darkBgCol * gr);
      } else {
        V dir = (D + R * ((x - W * 0.5f) / focal) + U * ((H * 0.5f - y) / focal)).unit();
        F cl1 = noise(x * 3.5f / W + t * 0.012f, y * 6.8f / W - 0.5f);
        F cl2 = noise(x * 10.5f / W + t * 0.024f, y * 21.f / W);
        F elev = sat(h * 2.4f);
        V sky = mix(haze, skyZenith, powf(elev, 0.78f));
        F sg = powf(max(0.f, dir.dot(sunDir)), 10.f);
        sky = sky + sunTint * (sg * 0.24f);
        F cloudAmt = s(0.47f, 0.82f, cl1 * 0.72f + cl2 * 0.28f) * s(0.05f, 0.38f, elev);
        sky = mix(sky, mix(rgb(0xdce2e6), rgb(0xf8f3e8), cl2 * 0.65f), cloudAmt * 0.48f);
        buf[y * W + x] = col(sky);
      }
    }
  }
}

F (*surfaceHeight)(F, F) = nullptr;
V (*surfaceColor)(F, F) = nullptr;

void triRaw(V a, V b, V c, V color, int mat, F wetLineY, bool useAO) {
  V A = proj(a), B = proj(b), E = proj(c);
  if (min({A.z, B.z, E.z}) < 0.10f) return;
  F minX = min({A.x, B.x, E.x}), maxX = max({A.x, B.x, E.x});
  F minY = min({A.y, B.y, E.y}), maxY = max({A.y, B.y, E.y});
  if (maxX < 0.f || minX >= W || maxY < 0.f || minY >= H) return;
  int l = max(0, int(ceilf(minX))), r = min(W - 1, int(floorf(maxX)));
  int h = max(0, int(ceilf(minY))), k = min(H - 1, int(floorf(maxY)));
  if (l > r || h > k) return;
  V X = B - A, Y = E - A;
  F det = X.x * Y.y - X.y * Y.x;
  if (fabsf(det) < 1e-4f) return;
  F inv = 1.f / det;

  V ng = (b - a).cross(c - a).unit();
  if (ng.dot(eye - a) < 0) ng = ng * (-1.f);
  V Tvec = (fabsf(ng.y) < 0.92f) ? V{0, 1, 0}.cross(ng).unit() : V{1, 0, 0};
  V Bvec = ng.cross(Tvec).unit();
  V na = ng, nb = ng, nc = ng;
  if (surfaceHeight) {
    auto normal = [&](V p) {
      F e = .8f;
      return V{surfaceHeight(p.x - e, p.z) - surfaceHeight(p.x + e, p.z), 2 * e, surfaceHeight(p.x, p.z - e) - surfaceHeight(p.x, p.z + e)}.unit();
    };
    na = normal(a); nb = normal(b); nc = normal(c);
  }

  F fogRate = darkBg ? 0.008f : fogDensity;
  V fogC = darkBg ? darkBgCol : haze;
  F invAz = 1.f / A.z, invBz = 1.f / B.z, invEz = 1.f / E.z;

  for (int y = h; y <= k; y++) {
    for (int x = l; x <= r; x++) {
      F u = ((x - A.x) * Y.y - (y - A.y) * Y.x) * inv;
      F v = ((y - A.y) * X.x - (x - A.x) * X.y) * inv;
      F w0 = 1.f - u - v;
      if (min({u, v, w0}) < -1e-5f) continue;
      int i = y * W + x;
      F z = 1.f / (w0 * invAz + u * invBz + v * invEz);
      if (z >= Z[i]) continue;
      Z[i] = z;

      V p = a + (b - a) * (u * z * invBz) + (c - a) * (v * z * invEz);
      V alb = surfaceColor ? surfaceColor(p.x, p.z) : color;
      V n = surfaceHeight ? (na * w0 + nb * u + nc * v).unit() : ng;
      F rough = 0.78f;

      if (mat >= 0 && mat < 5 && !pbrMats[mat].data.empty()) {
        F sc = (mat == 4) ? 5.2f : ((mat == 1) ? 14.f : ((mat == 0) ? 26.f : ((mat == 3) ? 18.f : 32.f)));
        F tu = (p.x + 0.65f * p.z) * sc, tv = (p.z - p.y * 1.15f) * sc;
        V mapAlb; F nx, ny;
        pbrMats[mat].sample(tu, tv, mapAlb, nx, ny, rough);
        alb = alb * (0.66f + 0.62f * (mapAlb.x * 0.00392f));
        if (mat == 1 || mat == 3) alb = mix(alb, mapAlb * 0.88f, 0.12f);
        n = (n + Tvec * (nx * 0.24f) + Bvec * (ny * 0.24f)).unit();
      }

      if (wetLineY > -500.f) {
        F wet = 1.f - s(wetLineY - 0.1f, wetLineY + 2.2f, p.y);
        alb = alb * (1.f - 0.36f * wet);
        rough = mix(rough, 0.14f, wet);
      }

      F ao = useAO ? evalGroundAO(p.x, p.z) : 1.0f;
      V vdir = (eye - p).unit();
      F ndl = max(0.f, n.dot(sunDir));
      F skyFill = (0.18f + 0.20f * sat(n.y * 0.5f + 0.5f)) * ao;
      V Hvec = (sunDir + vdir).unit();
      F spec = powf(max(0.f, n.dot(Hvec)), mix(64.f, 8.f, rough)) * (1.f - rough) * 0.38f * (0.20f + 0.80f * ndl) * ao;
      V keyLight = V{1.05f, 0.99f, 0.90f} * (0.84f * ndl * ao);
      V ambLight = V{0.82f, 0.91f, 1.08f} * skyFill;
      V lit = {alb.x * (ambLight.x + keyLight.x), alb.y * (ambLight.y + keyLight.y), alb.z * (ambLight.z + keyLight.z)};
      lit = lit + sunTint * (spec * 0.55f);
      F fogF = sat(1.f - expf(-z * fogRate));
      buf[i] = col(mix(lit, fogC, fogF));
    }
  }
}

void tri(V a, V b, V c, V color, int mat = -1, F wetLineY = -999.f, bool useAO = false) {
  const F zNear = 0.25f;
  V pts[3] = {a, b, c};
  F dz[3] = {(a - eye).dot(D), (b - eye).dot(D), (c - eye).dot(D)};
  int inCnt = (dz[0] >= zNear) + (dz[1] >= zNear) + (dz[2] >= zNear);
  if (inCnt == 0) return;
  if (inCnt == 3) { triRaw(a, b, c, color, mat, wetLineY, useAO); return; }
  V out[4]; int nOut = 0;
  for (int i = 0; i < 3; i++) {
    int j = (i + 1) % 3;
    bool ci = dz[i] >= zNear, cj = dz[j] >= zNear;
    if (ci) out[nOut++] = pts[i];
    if (ci != cj) {
      F frac = (zNear - dz[i]) / (dz[j] - dz[i]);
      out[nOut++] = pts[i] + (pts[j] - pts[i]) * frac;
    }
  }
  if (nOut >= 3) triRaw(out[0], out[1], out[2], color, mat, wetLineY, useAO);
  if (nOut == 4) triRaw(out[0], out[2], out[3], color, mat, wetLineY, useAO);
}

void quad(V a, V b, V c, V d, V m, int i = -1, F wetY = -999.f, bool useAO = false) {
  tri(a, b, c, m, i, wetY, useAO); tri(a, c, d, m, i, wetY, useAO);
}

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

// === FULL UV-TEXTURED & SMOOTH-NORMAL 3D MESH PIPELINE (.tmesh) ===
struct TTex {
  int w = 0, h = 0;
  vector<unsigned char> px;
  inline V sampleBilinear(F u, F v) const {
    if (w <= 0 || h <= 0) return {200.f, 200.f, 200.f};
    u = u - floorf(u);
    v = v - floorf(v);
    F fx = u * (w - 1), fy = v * (h - 1);
    int x0 = (int)fx, y0 = (int)fy;
    int x1 = min(w - 1, x0 + 1), y1 = min(h - 1, y0 + 1);
    F tx = fx - x0, ty = fy - y0;
    const unsigned char* p00 = &px[((size_t)y0 * w + x0) * 3];
    const unsigned char* p10 = &px[((size_t)y0 * w + x1) * 3];
    const unsigned char* p01 = &px[((size_t)y1 * w + x0) * 3];
    const unsigned char* p11 = &px[((size_t)y1 * w + x1) * 3];
    F w00 = (1.f - tx) * (1.f - ty), w10 = tx * (1.f - ty), w01 = (1.f - tx) * ty, w11 = tx * ty;
    return {
      p00[0] * w00 + p10[0] * w10 + p01[0] * w01 + p11[0] * w11,
      p00[1] * w00 + p10[1] * w10 + p01[1] * w01 + p11[1] * w11,
      p00[2] * w00 + p10[2] * w10 + p01[2] * w01 + p11[2] * w11
    };
  }
};

#pragma pack(push, 1)
struct TFace {
  F v[3][3];
  F n[3][3];
  F uv[3][2];
  int16_t tex_id;
  uint8_t r, g, b, rough, metal, pad;
};
#pragma pack(pop)
static_assert(sizeof(TFace) == 104, "TFace must be 104 bytes");

struct TMesh {
  vector<TTex> textures;
  vector<TFace> faces;
  bool loaded = false;
  bool valid = false;
};
map<string, TMesh> tmeshes;

const TMesh* tryGetTMesh(const string& name) {
  auto &tm = tmeshes[name];
  if (!tm.loaded) {
    tm.loaded = true;
    ifstream f(name + ".tmesh", ios::binary);
    if (!f) return nullptr;
    char magic[4]; uint32_t n_tris = 0, n_tex = 0;
    f.read(magic, 4);
    f.read((char*)&n_tris, 4);
    f.read((char*)&n_tex, 4);
    if (!f || memcmp(magic, "TM3D", 4) != 0) return nullptr;
    tm.textures.resize(n_tex);
    for (uint32_t i = 0; i < n_tex; i++) {
      uint32_t tw = 0, th = 0;
      f.read((char*)&tw, 4); f.read((char*)&th, 4);
      tm.textures[i].w = (int)tw; tm.textures[i].h = (int)th;
      tm.textures[i].px.resize((size_t)tw * th * 3);
      f.read((char*)tm.textures[i].px.data(), tm.textures[i].px.size());
    }
    tm.faces.resize(n_tris);
    f.read((char*)tm.faces.data(), (size_t)n_tris * sizeof(TFace));
    tm.valid = (bool)f && !tm.faces.empty();
  }
  return tm.valid ? &tm : nullptr;
}

void triTexturedRaw(V a, V b, V c, V na, V nb, V nc, F ua, F va, F ub, F vb, F uc, F vc,
                    const TTex* tex, V baseCol, F rough, F metal) {
  V A = proj(a), B = proj(b), E = proj(c);
  if (min({A.z, B.z, E.z}) < 0.10f) return;
  F minX = min({A.x, B.x, E.x}), maxX = max({A.x, B.x, E.x});
  F minY = min({A.y, B.y, E.y}), maxY = max({A.y, B.y, E.y});
  if (maxX < 0.f || minX >= W || maxY < 0.f || minY >= H) return;
  int l = max(0, int(ceilf(minX))), r = min(W - 1, int(floorf(maxX)));
  int h = max(0, int(ceilf(minY))), k = min(H - 1, int(floorf(maxY)));
  if (l > r || h > k) return;
  V X = B - A, Y = E - A;
  F det = X.x * Y.y - X.y * Y.x;
  if (fabsf(det) < 1e-4f) return;
  F inv = 1.f / det;

  F invAz = 1.f / A.z, invBz = 1.f / B.z, invEz = 1.f / E.z;
  F ua_z = ua * invAz, va_z = va * invAz;
  F ub_z = ub * invBz, vb_z = vb * invBz;
  F uc_z = uc * invEz, vc_z = vc * invEz;
  F fogRate = darkBg ? 0.008f : fogDensity;
  V fogC = darkBg ? darkBgCol : haze;
  F specPow = mix(72.f, 10.f, rough);
  F specStr = mix(0.28f, 0.72f, metal) * (1.f - rough * 0.78f);

  for (int y = h; y <= k; y++) {
    for (int x = l; x <= r; x++) {
      F u = ((x - A.x) * Y.y - (y - A.y) * Y.x) * inv;
      F v = ((y - A.y) * X.x - (x - A.x) * X.y) * inv;
      F w0 = 1.f - u - v;
      if (min({u, v, w0}) < -1e-5f) continue;
      int i = y * W + x;
      F invZ = w0 * invAz + u * invBz + v * invEz;
      F z = 1.f / invZ;
      if (z >= Z[i]) continue;
      Z[i] = z;

      V p = a + (b - a) * (u * z * invBz) + (c - a) * (v * z * invEz);
      V n = (na * (w0 * invAz) + nb * (u * invBz) + nc * (v * invEz)).unit();
      V vdir = (eye - p).unit();
      if (n.dot(vdir) < 0) n = n * (-1.f);

      V alb = baseCol;
      if (tex) {
        F tu = (w0 * ua_z + u * ub_z + v * uc_z) * z;
        F tv = (w0 * va_z + u * vb_z + v * vc_z) * z;
        V tc = tex->sampleBilinear(tu, tv);
        alb = {tc.x * (baseCol.x * (1.f / 255.f)), tc.y * (baseCol.y * (1.f / 255.f)), tc.z * (baseCol.z * (1.f / 255.f))};
      }

      F ndl = max(0.f, n.dot(sunDir));
      F skyFill = 0.22f + 0.22f * sat(n.y * 0.5f + 0.5f);
      F gndBounce = 0.10f * sat(-n.y * 0.5f + 0.5f);
      V Hvec = (sunDir + vdir).unit();
      F spec = powf(max(0.f, n.dot(Hvec)), specPow) * specStr * (0.25f + 0.75f * ndl);
      V keyLight = V{1.08f, 1.01f, 0.91f} * (0.88f * ndl);
      V ambLight = V{0.82f, 0.92f, 1.08f} * skyFill + V{0.92f, 0.74f, 0.56f} * gndBounce;
      V lit = {alb.x * (ambLight.x + keyLight.x), alb.y * (ambLight.y + keyLight.y), alb.z * (ambLight.z + keyLight.z)};
      V specTint = mix(sunTint, alb, metal * 0.75f);
      lit = lit + specTint * (spec * 0.75f);
      F fogF = sat(1.f - expf(-z * fogRate));
      buf[i] = col(mix(lit, fogC, fogF));
    }
  }
}

void triTextured(V a, V b, V c, V na, V nb, V nc, F ua, F va, F ub, F vb, F uc, F vc,
                 const TTex* tex, V baseCol, F rough, F metal) {
  const F zNear = 0.25f;
  V pts[3] = {a, b, c}, nms[3] = {na, nb, nc};
  F us[3] = {ua, ub, uc}, vs[3] = {va, vb, vc};
  F dz[3] = {(a - eye).dot(D), (b - eye).dot(D), (c - eye).dot(D)};
  int inCnt = (dz[0] >= zNear) + (dz[1] >= zNear) + (dz[2] >= zNear);
  if (inCnt == 0) return;
  if (inCnt == 3) { triTexturedRaw(a, b, c, na, nb, nc, ua, va, ub, vb, uc, vc, tex, baseCol, rough, metal); return; }
  V op[4], on[4]; F ou[4], ov[4]; int nOut = 0;
  for (int i = 0; i < 3; i++) {
    int j = (i + 1) % 3;
    bool ci = dz[i] >= zNear, cj = dz[j] >= zNear;
    if (ci) { op[nOut] = pts[i]; on[nOut] = nms[i]; ou[nOut] = us[i]; ov[nOut] = vs[i]; nOut++; }
    if (ci != cj) {
      F f = (zNear - dz[i]) / (dz[j] - dz[i]);
      op[nOut] = pts[i] + (pts[j] - pts[i]) * f;
      on[nOut] = (nms[i] + (nms[j] - nms[i]) * f).unit();
      ou[nOut] = us[i] + (us[j] - us[i]) * f;
      ov[nOut] = vs[i] + (vs[j] - vs[i]) * f;
      nOut++;
    }
  }
  if (nOut >= 3) triTexturedRaw(op[0], op[1], op[2], on[0], on[1], on[2], ou[0], ov[0], ou[1], ov[1], ou[2], ov[2], tex, baseCol, rough, metal);
  if (nOut == 4) triTexturedRaw(op[0], op[2], op[3], on[0], on[2], on[3], ou[0], ov[0], ou[2], ov[2], ou[3], ov[3], tex, baseCol, rough, metal);
}

struct Face { V v[3], m; };
map<string, vector<Face>> meshes;
const vector<Face>& getMesh(const string& name) {
  auto &a = meshes[name];
  if (a.empty()) {
    ifstream f(name + ".bin", ios::binary);
    Face b;
    while (f.read((char*)&b, sizeof b)) a.push_back(b);
    if (a.empty()) { cerr << "Missing mesh " << name << ".bin\n"; exit(4); }
  }
  return a;
}

void obj(string name, V p, F size, F turn = 0, F thin = 1, F roll = 0, F pitch = 0) {
  V center = p + V{0, size * 0.45f, 0};
  V rel = center - eye;
  F dist = rel.dot(D);
  if (dist < -size || dist > 1800.f) return;
  if (dist > size * 1.2f) {
    F radPx = focal * size * 1.15f / dist;
    F sx = W * 0.5f + focal * rel.dot(R) / dist;
    F sy = H * 0.5f - focal * rel.dot(U) / dist;
    if (sx + radPx < 0 || sx - radPx > W || sy + radPx < 0 || sy - radPx > H) return;
  }
  F C = cosf(turn), S = sinf(turn), Cr = cosf(roll), Sr = sinf(roll), Cp = cosf(pitch), Sp = sinf(pitch);

  // Use full UV-textured & smooth-normal .tmesh whenever available!
  if (const TMesh* tm = tryGetTMesh(name)) {
    for (const auto& f : tm->faces) {
      V q[3], nn[3];
      for (int i = 0; i < 3; i++) {
        V v = {f.v[i][0] * size, f.v[i][1] * size, f.v[i][2] * size * thin};
        F y1 = v.y * Cr - v.z * Sr, z1 = v.y * Sr + v.z * Cr;
        F x2 = v.x * Cp - y1 * Sp, y2 = v.x * Sp + y1 * Cp;
        q[i] = p + V{x2 * C - z1 * S, y2, z1 * C + x2 * S};

        V nv = {f.n[i][0], f.n[i][1], f.n[i][2]};
        F ny1 = nv.y * Cr - nv.z * Sr, nz1 = nv.y * Sr + nv.z * Cr;
        F nx2 = nv.x * Cp - ny1 * Sp, ny2 = nv.x * Sp + ny1 * Cp;
        nn[i] = V{nx2 * C - nz1 * S, ny2, nz1 * C + nx2 * S}.unit();
      }
      const TTex* tex = (f.tex_id >= 0 && f.tex_id < (int)tm->textures.size()) ? &tm->textures[f.tex_id] : nullptr;
      V baseC = {F(f.r), F(f.g), F(f.b)};
      triTextured(q[0], q[1], q[2], nn[0], nn[1], nn[2],
                  f.uv[0][0], f.uv[0][1], f.uv[1][0], f.uv[1][1], f.uv[2][0], f.uv[2][1],
                  tex, baseC, F(f.rough) * (1.f / 255.f), F(f.metal) * (1.f / 255.f));
    }
    return;
  }

  const auto &a = getMesh(name);
  int mat = (name == "railcar_body" || name == "railcar_wheel" || name == "windmill") ? 2 : -1;
  F wetY = (name == "bulk" || name == "boat") ? 0.0f : -999.f;
  for (const auto &b : a) {
    V q[3];
    for (int i = 0; i < 3; i++) {
      V v = b.v[i] * size; v.z *= thin;
      F y1 = v.y * Cr - v.z * Sr, z1 = v.y * Sr + v.z * Cr;
      F x2 = v.x * Cp - y1 * Sp, y2 = v.x * Sp + y1 * Cp;
      q[i] = p + V{x2 * C - z1 * S, y2, z1 * C + x2 * S};
    }
    V baseC = b.m;
    if (name == "eucalyptus" || name == "acacia") baseC = {min(255.f, b.m.x * 1.06f), min(255.f, b.m.y * 1.10f), min(255.f, b.m.z * 1.02f)};
    else if (name == "boat" || name == "boat_open") baseC = {min(255.f, b.m.x * 1.24f), min(255.f, b.m.y * 1.20f), min(255.f, b.m.z * 1.12f)};
    else if (name == "railcar_body" || name == "railcar_wheel") baseC = {min(255.f, b.m.x * 1.25f), min(255.f, b.m.y * 1.22f), min(255.f, b.m.z * 1.18f)};
    tri(q[0], q[1], q[2], baseC, mat, wetY);
  }
}

struct VesselWake { F x, z, dirX, dirZ, len, beam, speed; bool sidePaddle; };
vector<VesselWake> wakes;

bool land = false;
F waterY = 0, speed = 2.6f;
F waterMinX = -9999.f, waterMaxX = 9999.f, waterMaxRad = 1e9f;
V waterTint = rgb(0x4b6e78);

void water(F flowSide = 0.0f, F flowFwd = 1.0f) {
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
      if (!land && (p.x < waterMinX || p.x > waterMaxX || (p.x * p.x + p.z * p.z > waterMaxRad * waterMaxRad))) continue;

      F fx = flowSide, fz = flowFwd, locSpd = speed;
      F al = (p.x * fx + p.z * fz), crp = (p.x * (-fz) + p.z * fx);
      F w1 = al * 0.09f - t * locSpd * 0.38f;
      F c1 = crp * 0.16f + 0.55f * noise(p.x * 0.045f, p.z * 0.045f - t * 0.14f);
      F n0 = fbm(c1, w1);
      F chopU = p.x * 0.34f + p.z * 0.22f - t * 1.15f;
      F chopV = -p.x * 0.22f + p.z * 0.34f - t * locSpd * 0.45f;
      F nChop = noise(chopU, chopV);
      F nFine = noise(crp * 0.85f + n0 * 1.6f, al * 0.55f - t * locSpd * 0.95f);

      F dNdC = (fbm(c1 + 0.15f, w1) - n0) + 0.48f * (noise(chopU + 0.22f, chopV) - nChop) + 0.28f * (noise(crp * 0.85f + 0.25f, al * 0.55f - t * locSpd * 0.95f) - nFine);
      F dNdA = (fbm(c1, w1 + 0.15f) - n0) + 0.42f * (noise(chopU, chopV + 0.22f) - nChop);

      F slope = land ? 0.58f : 0.68f;
      V N = V{-(dNdC * (-fz) + dNdA * fx) * slope, 1.0f, -(dNdC * fx + dNdA * fz) * slope}.unit();

      F ndv = max(0.02f, N.dot(dir * (-1.f)));
      F fres = 0.16f + 0.78f * powf(1.f - ndv, 3.0f);
      V reflDir = (N * (2.f * ndv) + dir).unit();
      F rCl = fbm(reflDir.x * 3.0f + t * 0.02f, reflDir.z * 3.0f);
      V skyRefl = mix(haze * 1.02f, mix(skyZenith * 1.15f, rgb(0xe8eff4), rCl * 0.58f), sat(reflDir.y * 2.2f));
      F sunGlint = powf(max(0.f, reflDir.dot(sunDir)), 96.f) * 1.45f + powf(max(0.f, reflDir.dot(sunDir)), 18.f) * 0.24f;

      V deepW = mix(waterTint * 0.68f, waterTint * 1.08f, n0 * 0.7f + nFine * 0.3f);
      V shalW = mix(waterTint * 0.95f, rgb(0x8c7758), 0.35f * (1.f - nChop));
      V baseW = mix(shalW, deepW, 0.75f);
      V m = mix(baseW, skyRefl, fres * 0.82f) + sunTint * sunGlint;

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
          F wakeHalf = wk.beam * 0.42f + distBack * 0.30f + 1.4f * (n0 - 0.5f);
          F edge = fabsf(fabsf(side) - wakeHalf);
          F fade = s(wk.len * 3.2f, 2.f, distBack) * s(0.f, 4.f, distBack);
          F vFoam = expf(-sq(edge * 0.45f)) * fade * (0.35f + 0.65f * nFine);
          m = mix(m, rgb(0xe8e5dc), sat(vFoam * 0.72f));
        }
      }

      buf[i] = col(mix(m, haze, sat(1.f - expf(-dCam * fogDensity))));
      Z[i] = dCam;
    }
  }
}

C cr;
void title(string txt, F x, F y, F size = 46.f, bool pill = true) {
  cairo_select_font_face(cr, "DejaVu Sans", 0, 1);
  F fs = max(13.f, size * W / 1920.f);
  cairo_set_font_size(cr, fs);
  double a[6]; cairo_text_extents(cr, txt.c_str(), a);
  F tw = (F)a[2], th = (F)a[3];
  F px = clamp(x * W - tw * 0.5f, 0.04f * W, 0.96f * W - tw);
  F py = clamp(y * H, 0.075f * H, 0.91f * H);
  if (pill) {
    F padX = fs * 0.50f, padY = fs * 0.34f;
    cairo_set_source_rgba(cr, 0.04, 0.06, 0.09, 0.72);
    cairo_rectangle(cr, px - padX, py - th - padY, tw + padX * 2.f, th + padY * 1.9f);
    cairo_fill(cr);
    cairo_set_source_rgba(cr, 0.94, 0.76, 0.40, 0.95);
    cairo_rectangle(cr, px - padX, py - th - padY, max(2.f, fs * 0.10f), th + padY * 1.9f);
    cairo_fill(cr);
  }
  cairo_move_to(cr, px + W * 0.0012f, py + W * 0.0014f);
  cairo_set_source_rgba(cr, 0.01, 0.02, 0.03, 0.92);
  cairo_show_text(cr, txt.c_str());
  cairo_move_to(cr, px, py);
  cairo_set_source_rgba(cr, 0.98, 0.96, 0.92, 0.99);
  cairo_show_text(cr, txt.c_str());
}

#include "director.inc"

int main(int argc, char** v) {
  W = atoi(v[1]); H = W * 9 / 16;
  buf.resize(W * H); Z.resize(W * H);
  const char* pNames[5] = {"pbr_concrete.bin", "pbr_soil.bin", "pbr_steel.bin", "pbr_rock.bin", "pbr_marsh.bin"};
  for (int m = 0; m < 5; m++) {
    if (!pbrMats[m].load(pNames[m])) { cerr << "Missing " << pNames[m] << "\n"; return 2; }
  }
  for (int frame = atoi(v[3]); frame < atoi(v[4]); frame++) {
    fill(Z.begin(), Z.end(), 1e8f);
    groundShadows.clear(); wakes.clear();
    t = frame / F(atoi(v[2]));
    waterY = 0; speed = 2.6f; land = false; darkBg = false;
    waterMinX = -9999.f; waterMaxX = 9999.f; waterMaxRad = 1e9f;
    exposureGain = 1.04f;
    fogDensity = 0.00085f;
    haze = rgb(0xc2d0d8); skyZenith = rgb(0x285486);
    sunDir = V{-0.62f, 0.48f, 0.62f}.unit();
    sunTint = rgb(0xfff0d4);
    waterTint = rgb(0x4b6e78);
    C surf = cairo_image_surface_create_for_data((unsigned char*)buf.data(), 0, W, H, W * 4);
    cr = cairo_create(surf);
    direct();
    cairo_destroy(cr); cairo_surface_destroy(surf);
    for (int py = 0; py < H; py++) {
      F fy = F(py) / H - 0.5f;
      for (int px = 0; px < W; px++) {
        F fx = F(px) / W - 0.5f;
        F vig = 1.03f - 0.24f * (fx * fx + fy * fy);
        unsigned c = buf[py * W + px];
        V rgbv = {F((c >> 16) & 255) * vig * exposureGain, F((c >> 8) & 255) * vig * exposureGain, F(c & 255) * vig * exposureGain};
        buf[py * W + px] = col(acesMap(rgbv));
      }
    }
    fwrite(buf.data(), 4, buf.size(), stdout);
  }
  return 0;
}
