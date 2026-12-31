#include <bits/stdc++.h>
using namespace std;

extern "C" {
  using C = void*;
  C cairo_image_surface_create_for_data(unsigned char*, int, int, int, int);
  C cairo_create(C);
  void cairo_destroy(C);
  void cairo_surface_destroy(C);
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
  void cairo_text_extents(C, const char*, double*);
}

using F = float;
const F pi = 3.14159265359f;
inline F sat(F t) { return min(1.f, max(0.f, t)); }
inline F s(F a, F b, F t) { F q = sat((t - a) / (b - a + 1e-12f)); return q * q * (3.f - 2.f * q); }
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
  return 0.54f * noise(x, y) + 0.30f * noise(x * 2.09f + 3.1f, y * 2.03f - 1.7f)
       + 0.16f * noise(x * 4.13f - 2.3f, y * 4.07f + 5.2f);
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
    int x = ((int)floorf(u)) & (sz - 1);
    int y = ((int)floorf(v)) & (sz - 1);
    const unsigned char* p = &data[((size_t)y * sz + x) * 6];
    alb = {F(p[0]), F(p[1]), F(p[2])};
    nx = (F(p[3]) * (1.f / 127.5f)) - 1.f;
    ny = (F(p[4]) * (1.f / 127.5f)) - 1.f;
    rough = clamp(F(p[5]) * (1.f / 255.f), 0.10f, 0.96f);
  }
};
PbrPack pbrMats[5]; // 0=mud, 1=bark, 2=moss, 3=rock, 4=steel

inline V acesMap(V c) {
  auto ch = [](F x) {
    x = max(0.f, x * (0.98f / 255.f));
    F y = (x * (2.51f * x + 0.03f)) / (x * (2.43f * x + 0.59f) + 0.14f);
    return clamp(y * 255.f, 0.f, 255.f);
  };
  return {ch(c.x), ch(c.y), ch(c.z)};
}

int W, H;
F t, tl = 0.f, focal;
V eye, R, U, D;
vector<unsigned> buf;
vector<F> Z;

inline unsigned col(V a) {
  return 0xff000000u | (int(clamp(a.x, 0.f, 255.f)) << 16) | (int(clamp(a.y, 0.f, 255.f)) << 8) | int(clamp(a.z, 0.f, 255.f));
}
inline V uncol(unsigned c) {
  return {F((c >> 16) & 255), F((c >> 8) & 255), F(c & 255)};
}
inline V proj(V p) {
  V a = p - eye; F d = a.dot(D);
  return {W * 0.5f + focal * a.dot(R) / d, H * 0.5f - focal * a.dot(U) / d, d};
}

V haze = rgb(0x132826);
V bgTop = rgb(0x284d46);
V bgBot = rgb(0x091618);
V sunDir = V{-0.45f, 0.82f, 0.35f}.unit();
V sunCol = rgb(0xffe9c8);
bool underwaterBg = true;
bool labMode = false;
bool darkDiagBg = false;
bool irMode = false;
F fogDensity = 0.18f;
F causticStr = 0.38f;
F exposureGain = 1.06f;
F elecFlash = 0.0f;

// Optional 3D clipping plane for seamless swallowing inside the eel's open mouth (zero shrinking/clipping through cheek!)
bool clipActive = false;
V clipOrigin = {0,0,0}, clipNormal = {1,0,0}; // keeps points with (p - clipOrigin).dot(clipNormal) >= 0

void cam(V e, V at, F zoom = 0.92f) {
  e.x += sinf(t * 0.65f) * 0.006f;
  e.y += cosf(t * 0.52f) * 0.005f;
  eye = e; D = (at - e).unit();
  V upRef = (fabsf(D.y) > 0.96f) ? V{0, 0, -1} : V{0, 1, 0};
  R = D.cross(upRef).unit(); U = R.cross(D); focal = W * zoom;

  // Fast 2x2 block background evaluation (smooth atmospheric gradients + caustics at 4x speed!)
  for (int y = 0; y < H; y += 2) {
    F fy = F(y) / H;
    F h = D.y + U.y * (H * 0.5f - y) / focal;
    int y1 = min(y + 1, H - 1);
    for (int x = 0; x < W; x += 2) {
      V c;
      if (darkDiagBg) {
        F dx = (F(x) / W - 0.5f), dy = (fy - 0.5f);
        c = mix(rgb(0x0b1f33), rgb(0x02060c), sat(sqrtf(dx * dx + dy * dy) * 1.45f));
      } else if (labMode) {
        c = mix(rgb(0x222a33), rgb(0x12171d), powf(fy, 0.9f));
        c = c * (0.94f + 0.06f * s(0.0f, 0.08f, fabsf(sinf(F(x) * 4.f / W))));
      } else if (underwaterBg) {
        F caust = fbm(x * 5.5f / W + t * 0.24f, y * 4.0f / H - t * 0.10f);
        F rays = powf(sat(noise(x * 9.f / W - y * 1.8f / H + t * 0.07f, t * 0.05f)), 2.2f) * (1.f - fy);
        c = mix(bgTop + V{24, 30, 18} * ((caust - 0.5f) * causticStr), bgBot, powf(fy, 0.85f));
        c = c + V{42, 54, 42} * (rays * causticStr * 0.55f);
      } else {
        F elev = sat(h * 2.2f + 0.12f);
        F cl = fbm(x * 3.4f / W + t * 0.015f, y * 6.5f / H);
        c = mix(haze, bgTop, powf(elev, 0.82f));
        c = mix(c, rgb(0xd8a87e), s(0.45f, 0.82f, cl) * (1.f - elev) * 0.35f);
      }
      if (elecFlash > 0.001f) c = c + V{90, 175, 255} * (elecFlash * 0.32f);
      unsigned px = col(c);
      int x1 = min(x + 1, W - 1);
      buf[y * W + x] = px; buf[y * W + x1] = px;
      buf[y1 * W + x] = px; buf[y1 * W + x1] = px;
    }
  }
}

struct UvTexture {
  int w=0,h=0; vector<unsigned char> bytes;
  bool load(const string& file) {
    ifstream f(file,ios::binary); f.read((char*)&w,4); f.read((char*)&h,4);
    if(w<1||h<1||w>4096||h>4096)return false;
    bytes.resize(size_t(w)*h*4); f.read((char*)bytes.data(),bytes.size()); return bool(f);
  }
  V sample(F u,F v,F& alpha) const {
    F px=(u-floorf(u))*(w-1), py=(v-floorf(v))*(h-1);
    int x=int(px),y=int(py), x1=min(x+1,w-1),y1=min(y+1,h-1);
    F fx=px-x,fy=py-y;
    auto val=[&](int xx,int yy,int k){return F(bytes[(size_t(yy)*w+xx)*4+k]);};
    auto c=[&](int k){return (1-fy)*((1-fx)*val(x,y,k)+fx*val(x1,y,k))+fy*((1-fx)*val(x,y1,k)+fx*val(x1,y1,k));};
    alpha=c(3)/255.f; return {c(0),c(1),c(2)};
  }
};
struct UvFace { V v[3], n[3]; F uv[3][2], tex; };
struct UvMesh { vector<UvFace> f; vector<UvTexture> tex; };
map<string,UvMesh> uvMeshes;
const UvMesh& getUvMesh(const string& name) {
  auto& m=uvMeshes[name];
  if(m.f.empty()){
    ifstream in(name+".bin",ios::binary); unsigned count=0,nt=0;
    in.read((char*)&count,4);in.read((char*)&nt,4);
    if(!count||count>200000||!nt||nt>16) {cerr<<"Invalid textured mesh "<<name<<"\n";exit(5);}
    m.f.resize(count);m.tex.resize(nt);in.read((char*)m.f.data(),count*sizeof(UvFace));
    if(!in){cerr<<"Incomplete textured mesh "<<name<<"\n";exit(5);}
    for(unsigned i=0;i<nt;i++)if(!m.tex[i].load(name+"_"+to_string(i)+".tx")){cerr<<"Missing texture "<<name<<"\n";exit(5);}
  }return m;
}
static_assert(sizeof(UvFace)==100,"Texture mesh layout");
bool isWood(const string& n){return n=="root_system"||n=="root_ph"||n=="trunk_ph"||n=="croc_full"||n=="croc_head";}
struct UvSurface { const UvTexture* tex; V n[3]; F uv[3][2]; };
void tri(V a, V b, V c, V color, int mat = -1, F gloss = 0.25f, F alpha = 1.0f, F xray = 0.0f, V emitCol = {0,0,0}, const UvSurface* surf = nullptr) {
  if (clipActive) {
    // Discard triangle cleanly if its centroid has passed deep past the throat plane
    V ctr = (a + b + c) * (1.f / 3.f);
    if ((ctr - clipOrigin).dot(clipNormal) < 0.0f) return;
  }
  V ng = (b - a).cross(c - a).unit();
  if (ng.dot(eye - a) < 0) ng = ng * (-1.f);
  V A = proj(a), B = proj(b), E = proj(c);
  if (min({A.z, B.z, E.z}) < 0.04f) return;
  int l = max(0, int(ceilf(min({A.x, B.x, E.x})))), r = min(W - 1, int(floorf(max({A.x, B.x, E.x}))));
  int h = max(0, int(ceilf(min({A.y, B.y, E.y})))), k = min(H - 1, int(floorf(max({A.y, B.y, E.y}))));
  if (l > r || h > k) return;
  V X = B - A, Y = E - A;
  F det = X.x * Y.y - X.y * Y.x;
  if (fabsf(det) < 1e-5f) return;
  F inv = 1.f / det;

  V Tvec = (fabsf(ng.y) < 0.92f) ? V{0, 1, 0}.cross(ng).unit() : V{1, 0, 0};
  V Bvec = ng.cross(Tvec).unit();
  F invAz = 1.f / A.z, invBz = 1.f / B.z, invEz = 1.f / E.z;

  for (int y = h; y <= k; y++) {
    for (int x = l; x <= r; x++) {
      F u = ((x - A.x) * Y.y - (y - A.y) * Y.x) * inv;
      F v = ((y - A.y) * X.x - (x - A.x) * X.y) * inv;
      if (min({u, v, 1.f - u - v}) < -1e-5f) continue;
      int i = y * W + x;
      F z = 1.f / ((1.f - u - v) * invAz + u * invBz + v * invEz);
      if (z >= Z[i]) continue;

      V p = a + (b - a) * (u * z * invBz) + (c - a) * (v * z * invEz);
      if (clipActive && (p - clipOrigin).dot(clipNormal) < 0.0f) continue;
      V vdir = (eye - p).unit();

      if (xray > 0.01f) {
        F ndv = sat(ng.dot(vdir));
        F fres = powf(1.f - ndv, 2.2f);
        V shellC = mix(rgb(0x0b3258), rgb(0x58ceff), fres) + emitCol;
        F xa = sat((0.12f + 0.78f * fres) * xray);
        buf[i] = col(mix(uncol(buf[i]), shellC, xa));
        continue;
      }

      V alb = color; V n = ng; F rough = clamp(1.f - gloss, 0.12f, 0.94f);
      if(surf) {
        F bu=u*z*invBz,bv=v*z*invEz,ba=1.f-bu-bv, aTex;
        F tu=ba*surf->uv[0][0]+bu*surf->uv[1][0]+bv*surf->uv[2][0];
        F tv=ba*surf->uv[0][1]+bu*surf->uv[1][1]+bv*surf->uv[2][1];
        V tc=surf->tex->sample(tu,tv,aTex);
        if(aTex<.12f)continue;
        alb={tc.x*color.x,tc.y*color.y,tc.z*color.z};
        n=(surf->n[0]*ba+surf->n[1]*bu+surf->n[2]*bv).unit();
        if(n.dot(vdir)<0)n=n*(-1.f);
      }
      if (alpha >= 0.99f) Z[i] = z;
      if (mat >= 0 && mat < 5 && !pbrMats[mat].data.empty()) {
        F sc = (mat == 0) ? 140.f : ((mat == 1) ? 210.f : ((mat == 2) ? 160.f : ((mat == 3) ? 180.f : 220.f)));
        F tu = (p.x + 0.6f * p.z) * sc, tv = (p.z - p.y * 1.1f) * sc;
        V mapAlb; F nx, ny, mr;
        pbrMats[mat].sample(tu, tv, mapAlb, nx, ny, mr);
        alb = mix(color, mapAlb, 0.58f);
        n = (ng + Tvec * (nx * 0.36f) + Bvec * (ny * 0.36f)).unit();
        rough = mix(mr, rough, 0.25f);
      }

      F ndl = max(0.f, n.dot(sunDir));
      F skyFill = 0.24f + 0.24f * sat(n.y * 0.5f + 0.5f);
      V Hvec = (sunDir + vdir).unit();
      F spec = powf(max(0.f, n.dot(Hvec)), mix(96.f, 10.f, rough)) * (1.f - rough) * 0.55f * (0.25f + 0.75f * ndl);
      F rim = powf(1.f - sat(n.dot(vdir)), 3.0f) * (underwaterBg ? 0.26f : 0.16f);

      V lit = alb * (skyFill + 0.78f * ndl) + sunCol * spec + mix(bgTop, rgb(0x88d8e8), 0.4f) * rim + emitCol;

      if (underwaterBg && causticStr > 0.01f && n.y > 0.05f) {
        F ca = noise(p.x * 3.8f + t * 0.85f, p.z * 3.8f - t * 0.65f);
        F cVal = powf(sat(ca), 2.2f) * n.y * causticStr * 1.1f;
        lit = lit + V{90, 125, 105} * cVal;
      }

      if (elecFlash > 0.001f) {
        lit = lit + V{95, 185, 255} * (elecFlash * (0.25f + 0.60f * rim));
      }

      F fogF = sat(1.f - expf(-z * fogDensity));
      V outC = mix(lit, haze, fogF);
      if (alpha < 0.99f) buf[i] = col(mix(uncol(buf[i]), outC, alpha));
      else buf[i] = col(outC);
    }
  }
}

void quad(V a, V b, V c, V d, V m, int mat = -1, F gloss = 0.25f, F alpha = 1.0f) {
  tri(a, b, c, m, mat, gloss, alpha); tri(a, c, d, m, mat, gloss, alpha);
}

void boxRot(V p, V size, V m, int mat = -1, F rx = 0, F ry = 0, F rz = 0, F gloss = 0.25f, F alpha = 1.0f) {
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
    quad(q - b - c, q + b - c, q + b + c, q - b + c, m, mat, gloss, alpha);
  }
}

struct Face { V v[3], m; };
map<string, vector<Face>> meshes;
const vector<Face>& getMesh(const string& name) {
  auto &a = meshes[name];
  if (a.empty()) {
    ifstream f(name + ".bin", ios::binary);
    Face b;
    while (f.read((char*)&b, sizeof b)) a.push_back(b);
    if (a.empty()) { cerr << "Missing mesh: " << name << ".bin\n"; exit(4); }
  }
  return a;
}

void drawProp(const string& name, V p, F size, F yaw = 0, F pitch = 0, F roll = 0, int mat = 1, V tint = {1,1,1}, F sx = 1, F sy = 1, F sz = 1) {
  F cy = cosf(yaw), syw = sinf(yaw), cp = cosf(pitch), sp = sinf(pitch), cr = cosf(roll), sr = sinf(roll);
  if(isWood(name)){
    const auto& m=getUvMesh(name);
    auto rot=[&](V v){F y1=v.y*cr-v.z*sr,z1=v.y*sr+v.z*cr; F x2=v.x*cp-y1*sp,y2=v.x*sp+y1*cp;return V{x2*cy-z1*syw,y2,z1*cy+x2*syw};};
    for(const auto& b:m.f){
      V q[3];UvSurface u;u.tex=&m.tex.at(int(b.tex));
      for(int i=0;i<3;i++){V v=b.v[i],n=b.n[i];q[i]=p+rot({v.x*size*sx,v.y*size*sy,v.z*size*sz});u.n[i]=rot({n.x/sx,n.y/sy,n.z/sz}).unit();copy(b.uv[i],b.uv[i]+2,u.uv[i]);}
      // Source scan albedo replaces the generic world-projected bark material only on timber.
      tri(q[0],q[1],q[2],tint,-1,.25f,1.f,0.f,{0,0,0},&u);
    }return;
  }
  const auto& a=getMesh(name);
  for (const auto &b : a) {
    V q[3];
    for (int i = 0; i < 3; i++) {
      V v = {b.v[i].x * size * sx, b.v[i].y * size * sy, b.v[i].z * size * sz};
      F y1 = v.y * cr - v.z * sr, z1 = v.y * sr + v.z * cr;
      F x2 = v.x * cp - y1 * sp, y2 = v.x * sp + y1 * cp;
      q[i] = p + V{x2 * cy - z1 * syw, y2, z1 * cy + x2 * syw};
    }
    V c = {b.m.x * tint.x, b.m.y * tint.y, b.m.z * tint.z};
    tri(q[0], q[1], q[2], c, mat, 0.22f);
  }
}

// Swaying submerged aquatic grass (living background motion in every underwater shot!)
void drawWeed(V p, F size, F yaw = 0, F phase = 0, V tint = {0.85f, 0.92f, 0.85f}) {
  const auto &a = getMesh("weed");
  F cy = cosf(yaw), syw = sinf(yaw);
  F swayX = sinf(t * 1.45f + phase) * 0.10f;
  F swayZ = cosf(t * 1.15f + phase * 1.3f) * 0.08f;
  for (const auto &b : a) {
    V q[3];
    for (int i = 0; i < 3; i++) {
      V v = b.v[i] * size;
      F h2 = max(0.f, v.y) * max(0.f, v.y);
      v.x += swayX * h2 * 1.6f;
      v.z += swayZ * h2 * 1.6f;
      q[i] = p + V{v.x * cy - v.z * syw, v.y, v.z * cy + v.x * syw};
    }
    tri(q[0], q[1], q[2], {b.m.x * tint.x, b.m.y * tint.y, b.m.z * tint.z}, -1, 0.18f);
  }
}

// Natural forward-facing (+X = nose, -X = tail) deformable fish with traveling body wave, C-bend, and 3D bilateral tetanus X-ray!
void drawFish(const string& name, V p, F size, F yaw, F pitch, F roll,
              F cBend = 0.0f, F wagAmp = 0.35f, F wagPhase = 0.0f,
              V tint = {1,1,1}, F xray = 0.0f, F muscleGlow = 0.0f, F alpha = 1.0f) {
  F cy = cosf(yaw), sy = sinf(yaw), cp = cosf(pitch), sp = sinf(pitch), cr = cosf(roll), sr = sinf(roll);
  auto xform = [&](V v) -> V {
    F sNorm = sat(0.5f - v.x); // 0 at nose (+0.5), 1 at tail (-0.5)
    // True traveling fish propulsion wave (head steady, tail whips smoothly!)
    F swimWave = wagAmp * (0.12f + 0.88f * sNorm * sNorm) * sinf(sNorm * 5.6f - wagPhase) * 0.14f;
    F bendZ = cBend * (sq(sNorm - 0.45f) - 0.20f) * 1.35f + swimWave;
    F bendX = v.x + fabsf(cBend) * sq(sNorm - 0.45f) * 0.24f;
    V u = {bendX * size, v.y * size, (v.z + bendZ) * size};
    F y1 = u.y * cr - u.z * sr, z1 = u.y * sr + u.z * cr;
    F x2 = u.x * cp - y1 * sp, y2 = u.x * sp + y1 * cp;
    return p + V{x2 * cy - z1 * sy, y2, z1 * cy + x2 * sy};
  };

  if (xray > 0.15f && muscleGlow > 0.05f) {
    for (F side : {-1.f, 1.f}) {
      for (int k = 0; k < 12; k++) {
        F x0 = 0.24f - k * 0.048f, x1 = 0.24f - (k + 1) * 0.048f;
        F zOff = side * 0.032f;
        F hM = 0.068f * sinf(sat((0.30f - x0) / 0.65f) * pi);
        V p0 = xform({x0, -hM, zOff}), p1 = xform({x0, hM, zOff});
        V p2 = xform({x1,  hM, zOff}), p3 = xform({x1, -hM, zOff});
        F pulse = 0.72f + 0.28f * sinf(t * 14.f + k * 0.6f);
        V mc = mix(rgb(0xff5212), rgb(0xffb824), pulse) * muscleGlow;
        tri(p0, p1, p2, mc, -1, 0.2f, 0.88f, 0.0f, mc * 0.85f);
        tri(p0, p2, p3, mc, -1, 0.2f, 0.88f, 0.0f, mc * 0.85f);
      }
    }
  }

  if(name=="fish_gold"){
    const auto& m=getUvMesh(name);
    for(const auto& b:m.f){
      V q[3];UvSurface u;u.tex=&m.tex.at(int(b.tex));
      for(int i=0;i<3;i++){q[i]=xform(b.v[i]);u.n[i]=(xform(b.v[i]+b.n[i]*.001f)-q[i]).unit();copy(b.uv[i],b.uv[i]+2,u.uv[i]);}
      tri(q[0],q[1],q[2],tint,-1,.58f,alpha,xray,{0,0,0},&u);
    }return;
  }
  const auto& a=getMesh(name);
  for (const auto &b : a) {
    V q0 = xform(b.v[0]), q1 = xform(b.v[1]), q2 = xform(b.v[2]);
    V c = {b.m.x * tint.x, b.m.y * tint.y, b.m.z * tint.z};
    tri(q0, q1, q2, c, -1, 0.72f, alpha, xray);
  }
}

// Approved Rigged Split-Jaw Voltai V6 Eel loader & 41-joint 3D spine skinner (PRESERVED!)
struct EelVert { F x, y, z, r, g, b, jaw, finH, finS, mat; };
struct EelMesh {
  vector<EelVert> verts;
  vector<array<int,3>> tris;
  bool load(const string& fn) {
    ifstream in(fn, ios::binary);
    if (!in) return false;
    int nv = 0, nt = 0;
    in.read((char*)&nv, 4); in.read((char*)&nt, 4);
    verts.resize(nv); tris.resize(nt);
    in.read((char*)verts.data(), (size_t)nv * sizeof(EelVert));
    in.read((char*)tris.data(), (size_t)nt * 12);
    return (bool)in;
  }
};
EelMesh eelHero, eelCrowd;

struct EelPose {
  V headPos = {0, 0, 0};
  F yaw = 0.0f, pitch = 0.0f, scale = 1.0f;
  F jawOpen = 0.0f, finPhase = 0.0f, finAmp = 0.72f;
  F sCurve = 0.32f, vWave = 0.14f, sPhase = 0.0f, cCoil = 0.0f, pitchTail = 0.0f;
  F xray = 0.0f, buccalGlow = 0.0f;
  bool useHero = true;
};

struct EelAnchors { V snout, mouth, throat, fwdDir, gillL, gillR, midBody, tail; };

EelAnchors drawEel(const EelPose& ep) {
  const EelMesh& em = ep.useHero ? eelHero : eelCrowd;
  const int NJ = 41;
  const F TL = 1.60f;
  V C[NJ], T[NJ], Up[NJ], Sd[NJ];
  F ds = (TL * ep.scale) / (NJ - 1);

  C[0] = ep.headPos;
  for (int j = 0; j < NJ; j++) {
    F u = F(j) / (NJ - 1);
    F dyaw = ep.sCurve * (0.20f + 0.80f * u) * sinf(u * 4.8f - ep.sPhase)
           + ep.cCoil * (u - 0.12f) * 1.65f;
    F dpitch = ep.pitch * (1.f - 0.60f * u)
             + ep.vWave * sinf(u * 4.2f - ep.sPhase * 0.7f + 0.6f) * (0.25f + 0.75f * u)
             + ep.pitchTail * u * u;
    F yw = ep.yaw + dyaw;
    V dir = {cosf(dpitch) * cosf(yw), sinf(dpitch), cosf(dpitch) * sinf(yw)};
    T[j] = dir.unit();
    V side = T[j].cross({0, 1, 0});
    if (len(side) < 1e-4f) side = {0, 0, 1};
    Sd[j] = side.unit();
    Up[j] = Sd[j].cross(T[j]).unit();
    if (j > 0) C[j] = C[j - 1] + (T[j - 1] + T[j]) * (0.5f * ds);
  }

  static vector<V> skinned;
  skinned.resize(em.verts.size());
  const F waveK = 2.f * pi / 0.15f;
  const F hingeX = 0.078f, hingeY = -0.004f;

  for (size_t i = 0; i < em.verts.size(); i++) {
    const EelVert& v = em.verts[i];
    F lx = v.x, ly = v.y, lz = v.z;
    if (v.jaw > 0.001f && ep.jawOpen > 0.001f) {
      F a = v.jaw * ep.jawOpen;
      F ca = cosf(a), sa = sinf(a);
      F rx = lx - hingeX, ry = ly - hingeY;
      lx = hingeX + rx * ca - ry * sa;
      ly = hingeY + rx * sa + ry * ca;
      if (v.mat == 0.f) ly -= 0.008f * ep.jawOpen * expf(-sq((lx - 0.095f) / 0.045f));
    }
    if (v.finH > 1e-5f) {
      lz += v.finH * 0.72f * ep.finAmp * sinf(waveK * v.finS - ep.finPhase);
    }
    F fu = clamp(lx / TL, 0.f, 1.f) * (NJ - 1);
    int j = min((int)fu, NJ - 2);
    F frac = fu - j;
    V pos = mix(C[j], C[j + 1], frac);
    V upv = mix(Up[j], Up[j + 1], frac).unit();
    V sdv = mix(Sd[j], Sd[j + 1], frac).unit();
    skinned[i] = pos + upv * (ly * ep.scale) + sdv * (lz * ep.scale);
  }

  if (ep.xray > 0.10f && ep.buccalGlow > 0.05f) {
    for (const auto& triIdx : em.tris) {
      if (em.verts[triIdx[0]].mat != 2.f) continue;
      V p0 = skinned[triIdx[0]], p1 = skinned[triIdx[1]], p2 = skinned[triIdx[2]];
      F pulse = 0.72f + 0.28f * sinf(t * 4.5f + em.verts[triIdx[0]].x * 35.f);
      V crim = mix(rgb(0xd81e18), rgb(0xff5e36), pulse) * ep.buccalGlow;
      tri(p0, p1, p2, crim, -1, 0.35f, 0.94f, 0.0f, crim * 0.75f);
    }
  }

  for (const auto& triIdx : em.tris) {
    const EelVert& v0 = em.verts[triIdx[0]];
    if (ep.xray > 0.10f && ep.buccalGlow > 0.05f && v0.mat == 2.f) continue;
    const EelVert& v1 = em.verts[triIdx[1]];
    const EelVert& v2 = em.verts[triIdx[2]];
    V p0 = skinned[triIdx[0]], p1 = skinned[triIdx[1]], p2 = skinned[triIdx[2]];
    V colV = {(v0.r + v1.r + v2.r) / 3.f, (v0.g + v1.g + v2.g) / 3.f, (v0.b + v1.b + v2.b) / 3.f};
    F gl = (v0.mat == 3.f) ? 0.95f : ((v0.mat == 0.f) ? 0.74f : 0.45f);
    F al = (v0.mat == 1.f || v0.mat == 5.f) ? 0.88f : 1.0f;
    tri(p0, p1, p2, colV, -1, gl, al, ep.xray);
  }

  V gillBase = mix(C[3], C[4], 0.38f) - Up[3] * (0.016f * ep.scale);
  EelAnchors anc;
  anc.snout = C[0];
  anc.mouth = mix(C[0], C[1], 0.75f) - Up[0] * (0.012f * ep.scale);
  anc.throat = mix(C[2], C[3], 0.30f) - Up[2] * (0.010f * ep.scale);
  anc.fwdDir = T[0] * (-1.f); // points forward OUT of the snout!
  anc.gillL = gillBase - Sd[3] * (0.056f * ep.scale);
  anc.gillR = gillBase + Sd[3] * (0.056f * ep.scale);
  anc.midBody = C[20];
  anc.tail = C[38];
  return anc;
}

struct SplashRing { F x, z, r, str; };
vector<SplashRing> splashes;

void drawWaterSurface(F waterY = 0.0f, bool fromBelow = false, F alpha = 0.76f) {
  for (int y = 0; y < H; y++) {
    V ray = D + U * ((H * 0.5f - y) / focal);
    for (int x = 0; x < W; x++) {
      V dir = (ray + R * ((x - W * 0.5f) / focal)).unit();
      if (!fromBelow && dir.y >= -0.0005f) continue;
      if (fromBelow && dir.y <= 0.0005f) continue;
      F dist = (waterY - eye.y) / dir.y;
      if (dist <= 0.05f || dist > 60.f) continue;
      F dCam = dist * max(0.05f, dir.dot(D));
      int i = y * W + x;
      if (dCam >= Z[i]) continue;
      V p = eye + dir * dist;

      F w1 = fbm(p.x * 1.4f + t * 0.35f, p.z * 1.4f - t * 0.25f);
      F w2 = noise(p.x * 5.2f - t * 0.9f, p.z * 5.2f + t * 0.7f);
      F dnx = (noise(p.x * 1.4f + 0.10f + t * 0.35f, p.z * 1.4f - t * 0.25f) - w1) * 1.6f;
      F dnz = (noise(p.x * 1.4f + t * 0.35f, p.z * 1.4f + 0.10f - t * 0.25f) - w1) * 1.6f;

      F ringFoam = 0.0f;
      for (const auto& sp : splashes) {
        F dx = p.x - sp.x, dz = p.z - sp.z;
        F rr = sqrtf(dx * dx + dz * dz);
        F band = expf(-sq((rr - sp.r) * 10.5f)) * sp.str;
        if (band > 0.01f) {
          F wave = sinf((rr - sp.r) * 32.f) * band;
          dnx += (dx / (rr + 1e-4f)) * wave * 0.55f;
          dnz += (dz / (rr + 1e-4f)) * wave * 0.55f;
          ringFoam = max(ringFoam, band * 0.22f * (0.4f + 0.6f * w2));
        }
      }

      V N = V{-dnx, fromBelow ? -1.f : 1.f, -dnz}.unit();
      F ndv = max(0.02f, fabsf(N.dot(dir)));
      F fres = 0.14f + 0.80f * powf(1.f - ndv, 3.0f);
      V refl = (dir - N * (2.f * dir.dot(N))).unit();
      F glint = powf(max(0.f, refl.dot(sunDir)), 85.f) * 1.25f;

      V surfC;
      if (fromBelow) {
        F snell = s(0.32f, 0.72f, ndv);
        V skyWin = mix(bgTop * 1.55f, sunCol * 0.85f, snell * (0.45f + 0.55f * w2));
        surfC = mix(rgb(0x163230), skyWin, 0.35f + 0.65f * snell) + V{210, 235, 230} * ringFoam;
      } else {
        V deepW = mix(rgb(0x162922), rgb(0x2a4033), w1 * 0.7f + w2 * 0.3f);
        V skyR = mix(haze * 1.08f, bgTop * 1.22f, sat(refl.y * 2.f));
        surfC = mix(deepW, skyR, fres * 0.80f) + sunCol * glint + rgb(0xd0dcd6) * ringFoam;
      }
      if (elecFlash > 0.01f) surfC = surfC + V{85, 200, 255} * (elecFlash * (0.30f + 0.35f * w2));
      F fogF = sat(1.f - expf(-dCam * fogDensity * 0.55f));
      surfC = mix(surfC, haze, fogF);
      F aUse = clamp(alpha + fres * 0.22f + ringFoam * 0.2f, 0.f, 0.95f);
      buf[i] = col(mix(uncol(buf[i]), surfC, aUse));
      if (aUse > 0.92f) Z[i] = dCam;
    }
  }
}

C cr;

void docLabel(const string& txt, F x, F y, F size = 32.f, F alpha = 0.95f) {
  if (alpha < 0.02f) return;
  F sc = W / 1920.f;
  cairo_select_font_face(cr, "DejaVu Sans", 0, 1);
  cairo_set_font_size(cr, max(size, 28.f) * sc);
  double ext[6]; cairo_text_extents(cr, txt.c_str(), ext);
  F px = clamp(x * W - (F)ext[2] * 0.5f, 0.04f * W, 0.96f * W - (F)ext[2]);
  F py = clamp(y * H, 0.07f * H, 0.93f * H);
  F padX = 14.f * sc, padY = 10.f * sc;
  cairo_set_source_rgba(cr, 0.02, 0.04, 0.06, 0.62 * alpha);
  cairo_rectangle(cr, px - padX, py - (F)ext[3] - padY * 0.8f, (F)ext[2] + padX * 2.f, (F)ext[3] + padY * 1.7f);
  cairo_fill(cr);
  cairo_move_to(cr, px + 2.f * sc, py + 2.f * sc);
  cairo_set_source_rgba(cr, 0.01, 0.02, 0.03, 0.90 * alpha);
  cairo_show_text(cr, txt.c_str());
  cairo_move_to(cr, px, py);
  cairo_set_source_rgba(cr, 0.98, 0.98, 0.96, alpha);
  cairo_show_text(cr, txt.c_str());
}

void docTitleCard(const string& mainTxt, const string& subTxt, F alpha) {
  if (alpha < 0.02f) return;
  F x0 = 0.055f * W, y0 = 0.84f * H;
  cairo_set_source_rgba(cr, 0.92, 0.72, 0.34, 0.92 * alpha);
  cairo_rectangle(cr, x0 - 14.f * W / 1920.f, y0 - 34.f * W / 1920.f, 4.5f * W / 1920.f, 68.f * W / 1920.f);
  cairo_fill(cr);

  cairo_select_font_face(cr, "DejaVu Sans", 0, 1);
  cairo_set_font_size(cr, 34.f * W / 1920.f);
  cairo_move_to(cr, x0 + 2.f, y0 + 2.f);
  cairo_set_source_rgba(cr, 0.01, 0.02, 0.03, 0.85 * alpha);
  cairo_show_text(cr, mainTxt.c_str());
  cairo_move_to(cr, x0, y0);
  cairo_set_source_rgba(cr, 0.97, 0.96, 0.92, alpha);
  cairo_show_text(cr, mainTxt.c_str());

  cairo_select_font_face(cr, "DejaVu Sans", 0, 0);
  cairo_set_font_size(cr, 22.f * W / 1920.f);
  cairo_move_to(cr, x0 + 1.5f, y0 + 30.f * W / 1920.f + 1.5f);
  cairo_set_source_rgba(cr, 0.01, 0.02, 0.03, 0.82 * alpha);
  cairo_show_text(cr, subTxt.c_str());
  cairo_move_to(cr, x0, y0 + 30.f * W / 1920.f);
  cairo_set_source_rgba(cr, 0.78, 0.88, 0.86, 0.92 * alpha);
  cairo_show_text(cr, subTxt.c_str());
}

void drawCallout(V worldPos, const string& txt, F offX, F offY, F alpha = 0.95f) {
  if (alpha < 0.02f) return;
  V sp = proj(worldPos);
  if (sp.z < 0.1f) return;
  F sc = W / 1920.f;
  F tx = sp.x + offX * sc, ty = sp.y + offY * sc;
  cairo_set_source_rgba(cr, 0.95, 0.78, 0.36, 0.85 * alpha);
  cairo_set_line_width(cr, 2.0f * sc);
  cairo_arc(cr, sp.x, sp.y, 4.0f * sc, 0, 2 * pi); cairo_fill(cr);
  cairo_move_to(cr, sp.x, sp.y); cairo_line_to(cr, tx, ty); cairo_stroke(cr);
  docLabel(txt, tx / W, (ty - 10.f * sc) / H, 25.f, alpha);
}

void drawSiltMotes(int count, F speedScale = 1.0f, F alpha = 0.22f) {
  F sc = W / 1920.f;
  for (int i = 0; i < count; i++) {
    F rx = fmodf(hsh(i, 11) + t * 0.018f * speedScale * (0.4f + hsh(i, 17)), 1.0f);
    F ry = fmodf(hsh(i, 23) + sinf(t * 0.7f + i) * 0.012f + 1.f, 1.0f);
    F rad = (1.1f + 2.2f * hsh(i, 31)) * sc;
    cairo_set_source_rgba(cr, 0.72, 0.82, 0.74, alpha * (0.4f + 0.6f * hsh(i, 41)));
    cairo_arc(cr, rx * W, ry * H, rad, 0, 2 * pi);
    cairo_fill(cr);
  }
}

void drawBubble(V p, F radM, F alpha = 0.78f) {
  V sp = proj(p);
  if (sp.z < 0.08f) return;
  F rPx = clamp(radM * focal / sp.z, 1.5f, 14.0f * W / 1920.f);
  cairo_set_source_rgba(cr, 0.72, 0.90, 0.96, 0.16 * alpha);
  cairo_arc(cr, sp.x, sp.y, rPx, 0, 2 * pi); cairo_fill(cr);
  cairo_set_source_rgba(cr, 0.86, 0.96, 1.0, 0.42 * alpha);
  cairo_set_line_width(cr, max(0.8f, rPx * 0.10f));
  cairo_arc(cr, sp.x, sp.y, rPx, 0, 2 * pi); cairo_stroke(cr);
  cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.88 * alpha);
  cairo_arc(cr, sp.x - rPx * 0.30f, sp.y - rPx * 0.30f, max(0.7f, rPx * 0.24f), 0, 2 * pi); cairo_fill(cr);
}

void drawDipoleField(V poleA, V poleB, F pulse, F rC, F gC, F bC, F deflectWood = 0.0f, F attractFish = 0.0f, V targetPos = {0,0,0}) {
  if (pulse < 0.02f) return;
  V axis = (poleB - poleA);
  F L = len(axis) + 1e-4f;
  V fwd = axis * (1.f / L);
  V side = fwd.cross({0, 1, 0});
  if (len(side) < 1e-4f) side = {0, 0, 1};
  side = side.unit();
  V upv = side.cross(fwd).unit();
  F sc = W / 1920.f;

  for (int shell = 0; shell < 3; shell++) {
    F rad = (0.26f + shell * 0.20f) * L;
    F baseA = pulse * (0.34f - shell * 0.08f);
    if (baseA <= 0.01f) continue;
    for (int ring = 0; ring < 5; ring++) {
      F ang = ring * 2.f * pi / 5.f + 0.35f;
      V radDir = side * cosf(ang) + upv * sinf(ang);
      V prev = {0,0,0}; bool ok = false;
      for (int k = 1; k <= 19; k++) {
        F u = F(k) / 20.f;
        F env = sinf(u * pi);
        V pt = mix(poleA, poleB, u) + radDir * (rad * powf(env, 0.85f));
        if (deflectWood > 0.01f) {
          V d = pt - targetPos; F dl = len(d) + 0.05f;
          if (dl < 0.55f) pt = pt + d.unit() * (deflectWood * (0.55f - dl) * 0.65f);
        }
        if (attractFish > 0.01f) {
          V d = targetPos - pt; F dl = len(d) + 0.05f;
          if (dl < 0.60f) pt = pt + d * (attractFish * (0.60f - dl) * 0.72f);
        }
        V sp = proj(pt);
        if (ok && sp.z > 0.1f) {
          F segA = baseA * env;
          cairo_set_source_rgba(cr, rC, gC, bC, segA * 0.45f);
          cairo_set_line_width(cr, (9.0f - shell * 1.5f) * sc);
          cairo_move_to(cr, prev.x, prev.y); cairo_line_to(cr, sp.x, sp.y); cairo_stroke(cr);
          cairo_set_source_rgba(cr, min(1.f, rC + 0.2f), min(1.f, gC + 0.2f), min(1.f, bC + 0.15f), segA * 0.75f);
          cairo_set_line_width(cr, (2.2f - shell * 0.3f) * sc);
          cairo_move_to(cr, prev.x, prev.y); cairo_line_to(cr, sp.x, sp.y); cairo_stroke(cr);
        }
        prev = sp; ok = (sp.z > 0.1f);
      }
    }
  }
}

void drawSoftWave(V center, F radiusM, F alpha, F rC = 0.48f, F gC = 0.86f, F bC = 1.0f) {
  if (alpha < 0.02f) return;
  F sc = W / 1920.f;
  for (int b = 0; b < 2; b++) {
    F r = radiusM - b * 0.08f;
    if (r <= 0.02f) continue;
    F a = alpha * (b == 0 ? 0.55f : 0.25f);
    V prev = {0,0,0}; bool hasPrev = false;
    for (int k = 0; k <= 36; k++) {
      F ang = k * 2.f * pi / 36.f;
      V pt = center + V{cosf(ang) * r, 0.f, sinf(ang) * r};
      V sp = proj(pt);
      if (hasPrev && sp.z > 0.1f) {
        cairo_set_source_rgba(cr, rC, gC, bC, a * 0.32f);
        cairo_set_line_width(cr, 14.f * sc);
        cairo_move_to(cr, prev.x, prev.y); cairo_line_to(cr, sp.x, sp.y); cairo_stroke(cr);
        cairo_set_source_rgba(cr, rC, gC, bC, a * 0.65f);
        cairo_set_line_width(cr, 3.2f * sc);
        cairo_move_to(cr, prev.x, prev.y); cairo_line_to(cr, sp.x, sp.y); cairo_stroke(cr);
      }
      prev = sp; hasPrev = (sp.z > 0.1f);
    }
  }
}


void drawCrayfish(V p, F size, F yaw, F pitch, F roll,
                  F tailFlex = 0.0f, F legTwitch = 0.0f, F fatigueDroop = 0.0f,
                  V tint = {1,1,1}, F xray = 0.0f, F alpha = 1.0f) {
  const auto& m = getUvMesh("crayfish");
  F cy = cosf(yaw), sy = sinf(yaw), cp = cosf(pitch), sp = sinf(pitch), cr = cosf(roll), sr = sinf(roll);
  auto xform = [&](V v) -> V {
    V u = v;
    if (u.x < -0.02f && tailFlex > 0.001f) {
      F sT = sat((-0.02f - u.x) / 0.48f);
      F ang = tailFlex * 1.45f * sT;
      F rx = u.x + 0.02f, ry = u.y;
      u.x = -0.02f + rx * cosf(ang) + ry * sinf(ang);
      u.y = -rx * sinf(ang) + ry * cosf(ang) - 0.08f * tailFlex * sT * sT;
    }
    if (fabsf(u.z) > 0.06f || u.y < -0.02f) {
      F lat = sat((fabsf(u.z) - 0.05f) / 0.25f);
      F tw = legTwitch * sinf(t * 42.f + u.x * 18.f) * 0.045f * lat;
      u.y += tw - fatigueDroop * 0.14f * lat;
      u.z += (u.z > 0 ? 1.f : -1.f) * (-0.04f * fatigueDroop * lat + tw * 0.5f);
    }
    u = u * size;
    F y1 = u.y * cr - u.z * sr, z1 = u.y * sr + u.z * cr;
    F x2 = u.x * cp - y1 * sp, y2 = u.x * sp + y1 * cp;
    return p + V{x2 * cy - z1 * sy, y2, z1 * cy + x2 * sy};
  };
  for (const auto& b : m.f) {
    V q[3]; UvSurface u; u.tex = &m.tex.at(int(b.tex));
    for (int i = 0; i < 3; i++) {
      q[i] = xform(b.v[i]);
      u.n[i] = (xform(b.v[i] + b.n[i] * 0.002f) - q[i]).unit();
      copy(b.uv[i], b.uv[i] + 2, u.uv[i]);
    }
    tri(q[0], q[1], q[2], tint, -1, 0.42f, alpha, xray, {0,0,0}, &u);
  }
}

void drawCrocHeadLab(V p, F size, F yaw, F pitch, F roll, F ledPower = 0.0f) {
  drawProp("croc_head", p, size, yaw, pitch, roll, -1, {0.82f, 0.90f, 0.78f});
  F cy = cosf(yaw), sy = sinf(yaw), cp = cosf(pitch), sp = sinf(pitch), crl = cosf(roll), srl = sinf(roll);
  auto xform = [&](V v) -> V {
    V u = v * size;
    F y1 = u.y * crl - u.z * srl, z1 = u.y * srl + u.z * crl;
    F x2 = u.x * cp - y1 * sp, y2 = u.x * sp + y1 * cp;
    return p + V{x2 * cy - z1 * sy, y2, z1 * cy + x2 * sy};
  };
  for (int sgn : {-1, 1}) {
    V s0 = xform({-0.28f, 0.04f, sgn * 0.16f});
    V s1 = xform({ 0.40f, 0.01f, sgn * 0.10f});
    V s2 = xform({ 0.40f,-0.04f, sgn * 0.10f});
    V s3 = xform({-0.28f,-0.02f, sgn * 0.16f});
    quad(s0, s1, s2, s3, rgb(0xbcc6d0), 4, 0.85f);
  }
  F sc = W / 1920.f;
  for (int side : {-1, 1}) {
    for (int k = 0; k < 7; k++) {
      F fx = mix(-0.22f, 0.36f, k / 6.0f);
      F fy = mix(0.055f, 0.025f, k / 6.0f);
      F fz = side * mix(0.168f, 0.108f, k / 6.0f);
      V sp2 = proj(xform({fx, fy, fz}));
      if (sp2.z < 0.1f) continue;
      cairo_set_source_rgba(cr, 0.35, 0.12, 0.10, 0.85);
      cairo_arc(cr, sp2.x, sp2.y, 4.2f * sc, 0, 2 * pi); cairo_fill(cr);
      if (ledPower > 0.02f) {
        F flicker = 0.85f + 0.15f * sinf(t * 48.f + k * 1.7f);
        F pwr = sat(ledPower * flicker);
        cairo_set_source_rgba(cr, 1.0, 0.32, 0.12, 0.36 * pwr);
        cairo_arc(cr, sp2.x, sp2.y, (16.f + 10.f * pwr) * sc, 0, 2 * pi); cairo_fill(cr);
        cairo_set_source_rgba(cr, 1.0, 0.68, 0.25, 0.78 * pwr);
        cairo_arc(cr, sp2.x, sp2.y, 7.5f * sc, 0, 2 * pi); cairo_fill(cr);
        cairo_set_source_rgba(cr, 1.0, 0.96, 0.82, 0.98 * pwr);
        cairo_arc(cr, sp2.x, sp2.y, 3.6f * sc, 0, 2 * pi); cairo_fill(cr);
      }
    }
  }
}

#include "director.inc"


int main(int argc, char** v) {
  W = atoi(v[1]); H = W * 9 / 16;
  buf.resize(W * H); Z.resize(W * H);
  const char* pNames[5] = {"pbr_mud.bin", "pbr_bark.bin", "pbr_moss.bin", "pbr_rock.bin", "pbr_steel.bin"};
  for (int m = 0; m < 5; m++) {
    if (!pbrMats[m].load(pNames[m])) { cerr << "Missing " << pNames[m] << "\n"; return 2; }
  }
  if (!eelHero.load("voltai_hero.bin") || !eelCrowd.load("voltai_crowd.bin")) {
    cerr << "Missing voltai_hero.bin or voltai_crowd.bin\n"; return 3;
  }
  int fps = atoi(v[2]);
  for (int frame = atoi(v[3]); frame < atoi(v[4]); frame++) {
    fill(Z.begin(), Z.end(), 1e8f);
    splashes.clear();
    clipActive = false;
    tl = frame / F(fps); t = (9909 + frame) / F(fps);
    underwaterBg = true; labMode = false; darkDiagBg = false; irMode = false;
    haze = rgb(0x122624); bgTop = rgb(0x284d46); bgBot = rgb(0x081517);
    sunDir = V{-0.45f, 0.82f, 0.35f}.unit(); sunCol = rgb(0xffe9c8);
    fogDensity = 0.17f; causticStr = 0.38f; exposureGain = 1.06f; elecFlash = 0.0f;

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
        if (irMode) { F lum = 0.299f * rgbv.x + 0.587f * rgbv.y + 0.114f * rgbv.z; rgbv = {lum * 0.94f, lum * 1.00f, lum * 1.06f}; }
        buf[py * W + px] = col(acesMap(rgbv));
      }
    }
    fwrite(buf.data(), 4, buf.size(), stdout);
  }
  return 0;
}
