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
}

using F = float;
const F pi = 3.14159265359f;
inline F sat(F t) { return min(1.f, max(0.f, t)); }
inline F s(F a, F b, F t) { F q = sat((t - a) / (b - a)); return q * q * (3.f - 2.f * q); }
inline F smoother(F a, F b, F t) { F q = sat((t - a) / (b - a)); return q * q * q * (q * (q * 6.f - 15.f) + 10.f); }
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
  return noise(x, y) * .55f + noise(x * 2.13f + 7.1f, y * 2.13f - 3.4f) * .30f + noise(x * 4.41f - 2.3f, y * 4.41f + 5.7f) * .15f;
}

int W, H, frame;
F T, frameFade = 1.f;
V eye, aim, D, X, Y;
F foc, dist, span;
V sun = V{-0.65f, 0.48f, 0.58f}.unit();
const V crossY{0, 1, 0};

void camera(V p, F w, F az, F el, F radius) {
  eye = p + V{cosf(el) * sinf(az), sinf(el), cosf(el) * cosf(az)} * radius;
  aim = p; span = w; dist = radius;
  D = (p - eye).unit();
  X = D.cross(crossY).unit();
  Y = X.cross(D);
  foc = radius * W / w;
}

inline V project(V p) {
  p = p - eye;
  F z = p.dot(D);
  if (z < 0.05f) return {p.dot(X), p.dot(Y), z};
  return {0.5f * W + foc * p.dot(X) / z, 0.5f * H - foc * p.dot(Y) / z, z};
}

struct P { V p, u; };
struct Q { V p, u; F l = 1.f, s = 0.f, r = 0.f; };
inline Q px(P p, F light) { return {project(p.p), p.u, light, 0.f, 0.f}; }
inline P pos(V p) { return {p, p}; }

template<class Fn> void clipNear(Q A, Q B, Q C, Fn emit) {
  const F near = 0.05f, safe = 0.0501f;
  Q in[3] = {A, B, C}, poly[4]; int n = 0;
  auto cam = [](Q q) {
    if (q.p.z < 0.05f) return q.p;
    return V{(q.p.x - W * .5f) * q.p.z / foc, (H * .5f - q.p.y) * q.p.z / foc, q.p.z};
  };
  for (int i = 0; i < 3; i++) {
    Q a = in[i], b = in[(i + 1) % 3];
    bool ia = a.p.z >= near, ib = b.p.z >= near;
    if (ia) poly[n++] = a;
    if (ia != ib) {
      V ca = cam(a), cb = cam(b); F f = (safe - ca.z) / (cb.z - ca.z); f = sat(f);
      V c = ca + (cb - ca) * f; c.z = safe;
      Q q; q.p = {W * .5f + foc * c.x / c.z, H * .5f - foc * c.y / c.z, c.z};
      q.u = mix(a.u, b.u, f); q.l = mix(a.l, b.l, f); q.s = mix(a.s, b.s, f); q.r = mix(a.r, b.r, f);
      poly[n++] = q;
    }
  }
  for (int i = 1; i + 1 < n; i++) emit(poly[0], poly[i], poly[i + 1]);
}

vector<V> pixels;
vector<F> depth;
vector<unsigned> out;

struct BinMesh;
const BinMesh* curMesh = nullptr;
V curRimCol = {220, 145, 72};

void triFlat(Q A, Q B, Q C, V col, int /*tag*/) {
  V a = A.p, b = B.p, c = C.p;
  if (min({a.z, b.z, c.z}) < 0.05f) { clipNear(A, B, C, [&](Q a, Q b, Q c) { triFlat(a, b, c, col, 0); }); return; }
  int x0 = max(0, (int)floorf(min({a.x, b.x, c.x}))), x1 = min(W - 1, (int)ceilf(max({a.x, b.x, c.x})));
  int y0 = max(0, (int)floorf(min({a.y, b.y, c.y}))), y1 = min(H - 1, (int)ceilf(max({a.y, b.y, c.y})));
  if (x0 > x1 || y0 > y1) return;
  F az = 1.f / a.z, bz = 1.f / b.z, cz = 1.f / c.z;
  V ab = b - a, ac = c - a;
  F det = ab.x * ac.y - ac.x * ab.y;
  if (fabsf(det) < 1e-4f) return;
  F invDet = 1.f / det;
  for (int y = y0; y <= y1; y++) {
    F dy = y + 0.5f - a.y;
    for (int x = x0; x <= x1; x++) {
      F dx = x + 0.5f - a.x;
      F u = (dx * ac.y - dy * ac.x) * invDet;
      F v = (dy * ab.x - dx * ab.y) * invDet;
      F w = 1.f - u - v;
      if (u < -1e-4f || v < -1e-4f || w < -1e-4f) continue;
      F uw = u * bz, vw = v * cz, ww = w * az;
      F z = 1.f / (uw + vw + ww);
      int k = y * W + x;
      if (z >= depth[k]) continue;
      depth[k] = z;
      F l = (A.l * ww + B.l * uw + C.l * vw) * z;
      pixels[k] = col * l;
    }
  }
}

void triAlpha(Q A, Q B, Q C, V col, F alpha) {
  if (alpha <= 0.01f) return;
  V a = A.p, b = B.p, c = C.p;
  if (min({a.z, b.z, c.z}) < 0.05f) { clipNear(A, B, C, [&](Q a, Q b, Q c) { triAlpha(a, b, c, col, alpha); }); return; }
  int x0 = max(0, (int)floorf(min({a.x, b.x, c.x}))), x1 = min(W - 1, (int)ceilf(max({a.x, b.x, c.x})));
  int y0 = max(0, (int)floorf(min({a.y, b.y, c.y}))), y1 = min(H - 1, (int)ceilf(max({a.y, b.y, c.y})));
  if (x0 > x1 || y0 > y1) return;
  F az = 1.f / a.z, bz = 1.f / b.z, cz = 1.f / c.z;
  V ab = b - a, ac = c - a;
  F det = ab.x * ac.y - ac.x * ab.y;
  if (fabsf(det) < 1e-4f) return;
  F invDet = 1.f / det;
  for (int y = y0; y <= y1; y++) {
    F dy = y + 0.5f - a.y;
    for (int x = x0; x <= x1; x++) {
      F dx = x + 0.5f - a.x;
      F u = (dx * ac.y - dy * ac.x) * invDet;
      F v = (dy * ab.x - dx * ab.y) * invDet;
      F w = 1.f - u - v;
      if (u < -1e-4f || v < -1e-4f || w < -1e-4f) continue;
      F uw = u * bz, vw = v * cz, ww = w * az;
      F z = 1.f / (uw + vw + ww);
      int k = y * W + x;
      if (z >= depth[k]) continue;
      if (depth[k] > 1e8f) {
        depth[k] = z;
        pixels[k] = col * alpha;
      } else {
        pixels[k] = mix(pixels[k], col, alpha);
      }
    }
  }
}

void triSmooth(Q A, Q B, Q C, V baseCol, V specCol, V emitCol) {
  V a = A.p, b = B.p, c = C.p;
  if (min({a.z, b.z, c.z}) < 0.05f) { clipNear(A, B, C, [&](Q a, Q b, Q c) { triSmooth(a, b, c, baseCol, specCol, emitCol); }); return; }
  int x0 = max(0, (int)floorf(min({a.x, b.x, c.x}))), x1 = min(W - 1, (int)ceilf(max({a.x, b.x, c.x})));
  int y0 = max(0, (int)floorf(min({a.y, b.y, c.y}))), y1 = min(H - 1, (int)ceilf(max({a.y, b.y, c.y})));
  if (x0 > x1 || y0 > y1) return;
  F az = 1.f / a.z, bz = 1.f / b.z, cz = 1.f / c.z;
  V ab = b - a, ac = c - a;
  F det = ab.x * ac.y - ac.x * ab.y;
  if (fabsf(det) < 1e-4f) return;
  F invDet = 1.f / det;
  for (int y = y0; y <= y1; y++) {
    F dy = y + 0.5f - a.y;
    for (int x = x0; x <= x1; x++) {
      F dx = x + 0.5f - a.x;
      F u = (dx * ac.y - dy * ac.x) * invDet;
      F v = (dy * ab.x - dx * ab.y) * invDet;
      F w = 1.f - u - v;
      if (u < -1e-4f || v < -1e-4f || w < -1e-4f) continue;
      F uw = u * bz, vw = v * cz, ww = w * az;
      F z = 1.f / (uw + vw + ww);
      int k = y * W + x;
      if (z >= depth[k]) continue;
      depth[k] = z;
      F l  = (A.l * ww + B.l * uw + C.l * vw) * z;
      F sp = (A.s * ww + B.s * uw + C.s * vw) * z;
      F em = (A.r * ww + B.r * uw + C.r * vw) * z;
      pixels[k] = baseCol * l + specCol * sp + emitCol * em;
    }
  }
}

void triTex(Q A, Q B, Q C, int tag);

struct BinMesh {
  int n = 0, m = 0, count = 1, w = 1, h = 1;
  vector<array<F, 2>> st; vector<int> ix; vector<unsigned char> map; vector<V> poses;
  BinMesh(const string& file) {
    ifstream in(file, ios::binary);
    if (!in) { cerr << "Missing asset: " << file << "\n"; exit(3); }
    for (int* p : {&n, &m, &count, &w, &h}) in.read((char*)p, 4);
    st.resize(n); in.read((char*)st.data(), n * sizeof(st[0]));
    ix.resize(m); in.read((char*)ix.data(), m * sizeof(ix[0]));
    map.resize((size_t)w * h * 3); in.read((char*)map.data(), map.size());
    poses.resize((size_t)count * n); in.read((char*)poses.data(), poses.size() * sizeof(V));
  }
  inline V sample(F u, F v) const {
    u = u - floorf(u); v = clamp(v, 0.f, 0.9999f);
    F x = u * (w - 1), y = v * (h - 1);
    int x0 = clamp((int)x, 0, w - 1), y0 = clamp((int)y, 0, h - 1);
    int x1 = min(x0 + 1, w - 1), y1 = min(y0 + 1, h - 1);
    F fx = x - x0, fy = y - y0;
    auto px3 = [&](int xx, int yy) { size_t k = ((size_t)yy * w + xx) * 3; return V{F(map[k]), F(map[k+1]), F(map[k+2])}; };
    return mix(mix(px3(x0, y0), px3(x1, y0), fx), mix(px3(x0, y1), px3(x1, y1), fx), fy);
  }
  template<class Fn>
  void draw(int tagId, Fn fn, F ambient = 0.14f, F diffGain = 0.90f, F specGain = 0.20f, F rimGain = 0.18f, V rimCol = {220, 145, 72}, bool unlit = false) const {
    static vector<V> v, norm; static vector<Q> vert;
    v.resize(n); norm.assign(n, V{0, 0, 0}); vert.resize(n);
    for (int i = 0; i < n; i++) v[i] = fn(poses[i]);
    if (!unlit) {
      for (int i = 0; i < m; i += 3) {
        int a = ix[i], b = ix[i+1], c = ix[i+2];
        V N = (v[b] - v[a]).cross(v[c] - v[a]);
        norm[a] = norm[a] + N; norm[b] = norm[b] + N; norm[c] = norm[c] + N;
      }
    }
    for (int i = 0; i < n; i++) {
      F light = 1.f, spec = 0.f, rim = 0.f;
      if (!unlit) {
        V N = norm[i].unit(); V Vdir = (eye - v[i]).unit();
        if (N.dot(Vdir) < 0) N = N * (-1.f);
        F ndl = max(0.f, N.dot(sun));
        V H = (sun + Vdir).unit();
        spec = powf(max(0.f, N.dot(H)), 28.f) * specGain * (0.25f + 0.75f * ndl);
        F fresRim = powf(1.f - max(0.f, N.dot(Vdir)), 3.2f);
        rim = fresRim * rimGain * (0.18f + 0.82f * ndl);
        light = ambient + diffGain * ndl;
      }
      vert[i] = {project(v[i]), {st[i][0], st[i][1], 0}, light, spec, rim};
    }
    curMesh = this; curRimCol = rimCol;
    for (int i = 0; i < m; i += 3) triTex(vert[ix[i]], vert[ix[i+1]], vert[ix[i+2]], tagId);
    curMesh = nullptr;
  }
};

void triTex(Q A, Q B, Q C, int tag) {
  V a = A.p, b = B.p, c = C.p;
  if (min({a.z, b.z, c.z}) < .05f) { clipNear(A, B, C, [&](Q a, Q b, Q c) { triTex(a, b, c, tag); }); return; }
  int x0 = max(0, (int)floorf(min({a.x, b.x, c.x}))), x1 = min(W - 1, (int)ceilf(max({a.x, b.x, c.x})));
  int y0 = max(0, (int)floorf(min({a.y, b.y, c.y}))), y1 = min(H - 1, (int)ceilf(max({a.y, b.y, c.y})));
  V ab = b - a, ac = c - a; F det = ab.x * ac.y - ab.y * ac.x; if (fabsf(det) < 1e-4f) return;
  F ia = 1 / a.z, ib = 1 / b.z, ic = 1 / c.z;
  for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
    F dx = x + .5f - a.x, dy = y + .5f - a.y, u = (dx * ac.y - dy * ac.x) / det, v = (dy * ab.x - dx * ab.y) / det, w = 1 - u - v;
    if (min({u, v, w}) < 0) continue;
    F uw = u * ib, vw = v * ic, ww = w * ia, z = 1 / (uw + vw + ww); int k = y * W + x; if (z >= depth[k]) continue;
    F tu = (A.u.x * ww + B.u.x * uw + C.u.x * vw) * z, tv = (A.u.y * ww + B.u.y * uw + C.u.y * vw) * z;
    F l = (A.l * ww + B.l * uw + C.l * vw) * z, sp = (A.s * ww + B.s * uw + C.s * vw) * z, rm = (A.r * ww + B.r * uw + C.r * vw) * z;
    pixels[k] = curMesh->sample(tu, tv) * l + V{255, 235, 212} * sp + curRimCol * rm; depth[k] = z;
  }
}

struct Tex {
  int w, h; vector<unsigned char> p;
  Tex(string f) {
    ifstream in(f, ios::binary);
    if (!in.read((char*)&w, 4) || !in.read((char*)&h, 4) || w < 1 || h < 1) throw runtime_error(f);
    p.resize((size_t)w * h * 3);
    if (!in.read((char*)p.data(), p.size())) throw runtime_error(f);
  }
  V at(F u, F v) const {
    u -= floorf(u); v = clamp(v, 0.f, .99999f);
    F x = u * w, y = v * (h - 1);
    int a = int(x) % w, b = int(y), c = (a + 1) % w, d = min(h - 1, b + 1);
    F fx = x - floorf(x), fy = y - b;
    auto q = [&](int x, int y) { size_t k = ((size_t)y * w + x) * 3; return V{F(p[k]), F(p[k+1]), F(p[k+2])}; };
    return mix(mix(q(a, b), q(c, b), fx), mix(q(a, d), q(c, d), fx), fy);
  }
  V dir(V n, F rot = 0) const { return at(atan2f(n.z, n.x) / (2 * pi) + .5f + rot, acosf(clamp(n.y, -1.f, 1.f)) / pi); }
};

unique_ptr<Tex> earth, night, moon, jupiter, saturn, neptune, sol, red, cloud, gal, mosaic, sky;
unique_ptr<BinMesh> voyager, cometMesh, probeMesh;
struct Star { V d, col; F size; }; vector<Star> stars;
F localT, progress; int shot;

struct Line { V a, b, col; F width; F alpha = 0.85f; }; vector<Line> lines;
struct Text { string str; string sub; F x, y, size; F alpha = 1.f; bool accent = true; }; vector<Text> texts;

void txt(string a, F x = .055f, F y = .88f, F fs = .031f, F alpha = 1.f, string sub = "", bool accent = true) {
  if (alpha > 0.01f) texts.push_back({a, sub, x, y, fs, sat(alpha), accent});
}
void callout(F t0, F t1, const string& mainStr, const string& subStr = "") {
  if (T < t0 || T > t1) return;
  F fadeIn = s(t0, t0 + 0.18f, T);
  F fadeOut = 1.f - s(t1 - 0.35f, t1, T);
  txt(mainStr, .055f, .88f, .031f, fadeIn * fadeOut, subStr, true);
}
void line(V a, V b, V c, F w = 1.2f, F alpha = 0.85f) { lines.push_back({a, b, c, w, alpha}); }
void dot(F x, F y, F r, V col, F z = 1e8f) {
  int ra = max(1, (int)ceilf(r * 2.2f));
  for (int j = max(0, (int)y - ra); j <= min(H - 1, (int)y + ra); j++)
    for (int i = max(0, (int)x - ra); i <= min(W - 1, (int)x + ra); i++) {
      F d = sq((i + .5f - x) / max(.5f, r)) + sq((j + .5f - y) / max(.5f, r));
      if (d > 4.5f) continue;
      int k = j * W + i; if (depth[k] < z) continue;
      pixels[k] = pixels[k] + col * expf(-d * 2.0f);
    }
}
void starFlare(F x, F y, F r, V col, F z = 1e8f) {
  dot(x, y, r * 1.1f, col * 1.3f, z);
  dot(x, y, r * 3.5f, col * 0.28f, z);
  int sp = max(4, (int)(r * 7.5f));
  for (int d = -sp; d <= sp; d++) {
    F fall = expf(-fabsf(F(d)) / max(1.f, r * 2.2f)) * 0.55f;
    int ix = int(x) + d, iy = int(y);
    if (ix >= 0 && ix < W && iy >= 0 && iy < H && depth[iy * W + ix] >= z)
      pixels[iy * W + ix] = pixels[iy * W + ix] + col * fall;
    ix = int(x); iy = int(y) + d;
    if (ix >= 0 && ix < W && iy >= 0 && iy < H && depth[iy * W + ix] >= z)
      pixels[iy * W + ix] = pixels[iy * W + ix] + col * fall;
  }
}
void pulse(V a, V b, F p, V col = {155, 218, 255}) {
  p = sat(p);
  V head = a + (b - a) * p;
  V tail = a + (b - a) * max(0.f, p - 0.28f);
  // Continuous coherent light pulse with smooth tapered wake (no beaded dots)
  line(a, b, col * .18f, 0.85f, 0.28f);
  const int segs = 12;
  for (int s0 = 0; s0 < segs; s0++) {
    F f0 = s0 / F(segs), f1 = (s0 + 1) / F(segs);
    V p0 = mix(tail, head, f0), p1 = mix(tail, head, f1);
    F al = powf(f1, 1.35f);
    line(p0, p1, col * (0.45f + 0.75f * al), 1.2f + 2.4f * al, 0.88f * al);
    if (f1 > 0.45f) line(p0, p1, V{240, 255, 250}, 1.2f, 0.85f * al);
  }
  V qh = project(head);
  if (qh.z > 0) {
    dot(qh.x, qh.y, W * .0085f, col * 0.95f, qh.z);
    dot(qh.x, qh.y, W * .0038f, V{248, 255, 252}, qh.z);
  }
}
void ring(V center, F r, V color, F w = 1.f, F tilt = 0.f, F alpha = 0.45f) {
  for (int i = 0; i < 96; i++) {
    F a = i * 2 * pi / 96, b = (i + 1) * 2 * pi / 96;
    line(center + V{cosf(a) * r, sinf(a) * r * sinf(tilt), sinf(a) * r * cosf(tilt)},
         center + V{cosf(b) * r, sinf(b) * r * sinf(tilt), sinf(b) * r * cosf(tilt)}, color, w, alpha);
  }
}

void initStars() {
  stars.clear();
  for (int i = 0; i < 1600; i++) {
    F u = hsh(i, 11) * 2.f - 1.f;
    F phi = hsh(i, 23) * 2.f * pi;
    F rr = sqrtf(max(0.f, 1.f - u * u));
    V d = {rr * cosf(phi), u, rr * sinf(phi)};
    F mag = powf(hsh(i, 37), 3.4f);
    F tint = hsh(i, 53);
    V col = tint < 0.25f ? V{195, 215, 255} : tint > 0.78f ? V{255, 228, 195} : V{242, 245, 252};
    stars.push_back({d, col * (45.f + 195.f * mag), 0.45f + 1.15f * mag});
  }
}

#include "v3_director.inc"

void overlay() {
  for (size_t k = 0; k < pixels.size(); k++) {
    V c = pixels[k] * frameFade;
    unsigned r = clamp(int(c.x), 0, 255), g = clamp(int(c.y), 0, 255), b = clamp(int(c.z), 0, 255);
    out[k] = 0xff000000 | (r << 16) | (g << 8) | b;
  }
  C surf = cairo_image_surface_create_for_data((unsigned char*)out.data(), 0, W, H, W * 4), cr = cairo_create(surf);
  for (auto &l : lines) {
    V a = project(l.a), b = project(l.b);
    if (min(a.z, b.z) < .05f) continue;
    if (max({fabsf(a.x), fabsf(a.y), fabsf(b.x), fabsf(b.y)}) > W * 50) continue;
    cairo_set_source_rgba(cr, l.col.x / 255.0, l.col.y / 255.0, l.col.z / 255.0, l.alpha * frameFade);
    cairo_set_line_width(cr, max(.55f, l.width * W / 640.f));
    cairo_move_to(cr, a.x, a.y); cairo_line_to(cr, b.x, b.y); cairo_stroke(cr);
  }
  for (auto &l : texts) {
    F al = l.alpha * frameFade;
    if (al <= 0.01f) continue;
    F px = l.x * W, py = l.y * H;
    F fs = max(11.f, l.size * W);
    if (l.accent) {
      F barH = l.sub.empty() ? fs * 1.05f : fs * 1.75f;
      F barY = py - fs * 0.85f;
      cairo_set_source_rgba(cr, 0.55, 0.78, 1.0, 0.85 * al);
      cairo_rectangle(cr, px - fs * 0.42f, barY, max(2.f, W * 0.0022f), barH);
      cairo_fill(cr);
    }
    cairo_select_font_face(cr, "DejaVu Sans", 0, 1);
    cairo_set_font_size(cr, fs);
    cairo_set_source_rgba(cr, 0, 0, 0, 0.78 * al);
    cairo_move_to(cr, px + 1.5, py + 1.5); cairo_show_text(cr, l.str.c_str());
    cairo_set_source_rgba(cr, 0.94, 0.96, 0.99, 0.97 * al);
    cairo_move_to(cr, px, py); cairo_show_text(cr, l.str.c_str());
    if (!l.sub.empty()) {
      F sfs = fs * 0.58f;
      cairo_select_font_face(cr, "DejaVu Sans", 0, 0);
      cairo_set_font_size(cr, sfs);
      cairo_set_source_rgba(cr, 0, 0, 0, 0.72 * al);
      cairo_move_to(cr, px + 1.0, py + sfs * 1.38f + 1.0); cairo_show_text(cr, l.sub.c_str());
      cairo_set_source_rgba(cr, 0.74, 0.82, 0.92, 0.88 * al);
      cairo_move_to(cr, px, py + sfs * 1.38f); cairo_show_text(cr, l.sub.c_str());
    }
  }
  cairo_destroy(cr); cairo_surface_destroy(surf);
}

int main(int argc, char** argv) {
  if (argc != 5) return 2;
  W = atoi(argv[1]); H = W * 9 / 16;
  int fps = atoi(argv[2]), first = atoi(argv[3]), last = atoi(argv[4]);
  if (W < 160 || W % 32 || fps < 1 || first < 0 || last <= first) return 2;
  auto tx = [](const string& s) { return make_unique<Tex>(s + ".tex"); };
  earth = tx("earth"); night = tx("night"); moon = tx("moon");
  jupiter = tx("jupiter"); saturn = tx("saturn"); neptune = tx("neptune");
  sol = tx("sun"); red = tx("red"); cloud = tx("cloud");
  gal = tx("andromeda"); mosaic = tx("mosaic"); sky = make_unique<Tex>("sky.tex");
  voyager = make_unique<BinMesh>("voyager.bin");
  cometMesh = make_unique<BinMesh>("comet.bin");
  probeMesh = make_unique<BinMesh>("probe.bin");
  initStars();
  depth.resize(W * H); pixels.resize(W * H); out.resize(W * H);
  for (int f = first; f < last; f++) {
    frame = f; T = F(f) / fps; frameFade = 1.f;
    fill(depth.begin(), depth.end(), 1e9f);
    scene();
    overlay();
    if (fwrite(out.data(), 4, out.size(), stdout) != out.size()) return 4;
  }
}
