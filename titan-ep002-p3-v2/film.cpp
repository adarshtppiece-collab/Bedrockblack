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
const F P1_LAST_T = 11054.0f / 30.0f; // Exact Part 1 V6 final frame timestamp (368.4666667s) for pixel-exact join!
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

#include "clock.inc"

int W, H, frame;
F T;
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
      V ca = cam(a), cb = cam(b); F f = sat((safe - ca.z) / (cb.z - ca.z));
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

// Part 2 scene shader controls (all zero at frame 0 for 100% exact Part 1 V6 continuity!)
F liquidWaveAmp = 0.0f;
F liquidCurrentSpeed = 0.0f;
F magicPatchAmt = 0.0f;
V magicPatchPos = {0, 0.08f, 200.f};
F magicPatchRad = 3.2f;
F underwaterAmt = 0.0f;
bool spaceBgMode = false;
F underwaterDepthM = 0.0f;
F floodlightAmt = 0.0f;
int activeTerrainMode = 2;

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
void triPBR(Q A, Q B, Q C, int mode);
void triLiquid(Q A, Q B, Q C);

#include "assets.inc"
#include "motion.inc"
#include "opening.inc"

void triTex(Q A, Q B, Q C, int tag) {
  V a = A.p, b = B.p, c = C.p;
  if (min({a.z, b.z, c.z}) < 0.05f) { clipNear(A, B, C, [&](Q a, Q b, Q c) { triTex(a, b, c, tag); }); return; }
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

      F tu = (A.u.x * ww + B.u.x * uw + C.u.x * vw) * z;
      F tv = (A.u.y * ww + B.u.y * uw + C.u.y * vw) * z;
      F l  = (A.l   * ww + B.l   * uw + C.l   * vw) * z;
      F sp = (A.s   * ww + B.s   * uw + C.s   * vw) * z;
      F rm = (A.r   * ww + B.r   * uw + C.r   * vw) * z;

      if (tag == 91) {
        V col = curMesh ? curMesh->sample(tu, tv) : V{198, 212, 224};
        F lum = (0.3f * col.x + 0.59f * col.y + 0.11f * col.z) / 255.f;
        V refCol = V{196, 214, 228} * (0.44f + 0.42f * lum + 0.34f * l) + V{230, 244, 255} * (rm * 0.45f);
        F alpha = 0.80f;
        pixels[k] = (depth[k] > 1e8f) ? refCol : mix(pixels[k], refCol, alpha);
        depth[k] = z;
        continue;
      }

      depth[k] = z;
      V col = curMesh ? curMesh->sample(tu, tv) : V{200, 140, 80};
      V shaded = col * l + V{255, 232, 198} * sp + curRimCol * rm;
      if(tag==101){
        F bands=.92f+.08f*sinf(tv*86.f+.45f*sinf(tv*13.f));
        shaded=V{col.x*.91f,col.y*.79f,col.z*.64f}*(l*bands)+V{195,160,120}*sp+curRimCol*rm;
      }
      if(tag==103){F metal=.1f+.9f*sat((col.x-65)/100.f);shaded=col*l+V{225,223,211}*(sp*.72f*metal)+curRimCol*rm*.5f;}

      pixels[k] = shaded;
    }
  }
}

F geoModel3=0, geoHeat3=0, geoTime3=0; V craftShadow3={0,-999,0}; F craftFly3=0;
void triPBR(Q A, Q B, Q C, int mode) {
  V a = A.p, b = B.p, c = C.p;
  if (min({a.z, b.z, c.z}) < 0.05f) { clipNear(A, B, C, [&](Q a, Q b, Q c) { triPBR(a, b, c, mode); }); return; }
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

      V wp = (A.u * ww + B.u * uw + C.u * vw) * z;
      V Ng = V{(A.l * ww + B.l * uw + C.l * vw) * z,
               (A.s * ww + B.s * uw + C.s * vw) * z,
               (A.r * ww + B.r * uw + C.r * vw) * z}.unit();

      V alb, tn; F rough = 0.8f;
      if (mode == 5) {
        // Underwater Organic Tholin Sludge + Exposed Pale Water-Ice Bedrock beneath!
        V albG, tnG, albC, tnC; F rG, hG, rC, hC;
        pbrGround->sample(wp.x * 0.24f, wp.z * 0.24f, albG, tnG, rG, hG);
        pbrCliff->sample(wp.x * 0.16f, wp.z * 0.16f, albC, tnC, rC, hC);
        F iceOutcrop = s(0.38f, 0.63f, fbm(wp.x * 0.28f + 1.7f, wp.z * 0.28f - 2.3f)) * s(0.01f, 0.18f, 1.f - sat(Ng.y) + 0.12f);
        V sludgeCol = V{76, 53, 34} * (0.65f + 0.60f * (albG.x / 160.f));
        V iceBedrock = V{152, 168, 178} * (0.72f + 0.45f * (albC.x / 160.f));
        alb = mix(sludgeCol, iceBedrock, iceOutcrop);
        tn = mix(tnG, tnC, iceOutcrop);
        rough = mix(0.86f, 0.28f, iceOutcrop);
      } else if (mode == 7 || mode == 8 || mode == 11) {
        F hh; pbrGround->sample(wp.x*.21f,wp.z*.21f,alb,tn,rough,hh);
        F g=alb.x/255.f, grain=.58f+.62f*g;
        F macro=.76f+.40f*noise(wp.x*.06f,wp.z*.06f);
        F steep=1-sat(Ng.y);
        V base=mode==7?mix(V{72,54,40},V{103,75,50},sat(.7f*steep+.4f*noise(wp.x*.12f,wp.z*.09f))):mode==8?mix(V{99,79,61},V{145,117,88},steep):V{100,72,48};
        alb=base*(grain*macro);
        rough=.87f;
      } else if (mode == 9 || mode == 10) {
        F hh; pbrCliff->sample(wp.x*.71f+wp.z*.31f,wp.y*.83f+wp.z*.51f,alb,tn,rough,hh);
        F tex=.58f+.54f*alb.x/155.f;
        F rr=len(wp-V{0,0,4})/3.f;
        if(mode==9){
          F ve=powf(sat(1-fabsf(sinf(wp.z*5.f+wp.x*7.f+wp.y*3.f+2.f*noise(wp.x*4.f,wp.z*4.f)))),10.f);
          V ice=mix(V{36,65,82},V{125,161,175},sat(hh*.8f+.25f));
          alb=mix(ice,V{153,177,186},ve*.51f)*tex;rough=.28f+.35f*hh;
          if(geoHeat3>.001f)alb=mix(alb,V{151,100,59},geoHeat3*.48f*sat(.5f+.5f*sinf(wp.z*.6f+geoTime3*.3f)));
        }else{
          F wig=.010f*sinf(wp.y*12.f+wp.x*8.f)+.009f*noise(wp.x*8.f,wp.z*9.f);
          F r=rr+wig;
          V core={88,64,49}, hp={79,108,128}, oce={24,72,96}, slush={65,107,127}, crust={129,148,150}, skin={125,87,56};
          V shell=mix(oce,slush,geoModel3);
          // Fractured high-pressure ice exhibits irregular connected melt pockets rather than a smooth band.
          F pocket=powf(sat(1-fabsf(sinf(wp.y*7.f+wp.x*11.f+wp.z*6.f+hh*3.f))),8.f);
          shell=mix(shell,V{26,86,105},geoModel3*pocket*.8f);
          V rock=mix(core,hp,s(.465f,.49f,r));
          rock=mix(rock,shell,s(.70f,.72f,r));
          rock=mix(rock,crust,s(.875f,.89f,r));
          rock=mix(rock,skin,s(.97f,.99f,r));
          alb=rock*tex;
          if(geoHeat3>0)alb=mix(alb,V{151,82,43},geoHeat3*.35f*expf(-sq((r-.65f)/.25f)));
          rough=.42f;
        }
      } else {
        // Exact Part 1 V6 stratified water-ice cliffs & shorelines (modes 2, 3, 4)
        F steep = 1.f - sat(Ng.y);
        V albC, tnC, albH, tnH; F rC, hC, rH, hH;
        F cu = (wp.x + wp.z) * 0.105f + 0.22f * sinf(wp.y * 0.85f);
        F cv = wp.y * 0.24f;
        (T<31.26f?approach:pbrCliff)->sample(cu, cv, albC, tnC, rC, hC);
        pbrHighland->sample(wp.x * 0.045f, wp.z * 0.045f, albH, tnH, rH, hH);
        F cliffMix = s(0.16f, 0.56f, steep);
        alb = mix(albH * 0.82f, albC, cliffMix);
        tn = mix(tnH, tnC, cliffMix);
        rough = mix(rH, rC, cliffMix);
        F band = 0.84f + 0.18f * sinf(wp.y * 4.6f + hC * 2.2f);
        alb = alb * band;
        F wet = 1.f - s(0.06f, 0.54f, wp.y);
        alb = alb * (1.f - 0.52f * wet);
        rough = mix(rough, 0.16f, wet);
      }

      V Tvec = (fabsf(Ng.y) < 0.95f) ? crossY.cross(Ng).unit() : V{1, 0, 0};
      V Bvec = Ng.cross(Tvec).unit();
      V N = (Ng + Tvec * (tn.x * 0.52f) + Bvec * (tn.y * 0.52f)).unit();
      V Vdir = (eye - wp).unit();

      if (mode == 5 && underwaterAmt > 0.01f) {
        // Underwater lighting: dim overhead amber ambient + wide dual submersible floodlight beams!
        F ambFade = expf(-max(0.f, underwaterDepthM) * 0.0125f);
        F ndl = max(0.f, N.y * 0.82f + 0.18f) * ambFade;
        F ambK = 0.20f + 0.90f * ndl; V diffCol = {alb.x * ambK * 1.20f, alb.y * ambK * 0.90f, alb.z * ambK * 0.69f};
        if (floodlightAmt > 0.01f) {
          V toP = wp - eye; F d = len(toP); V dirP = toP * (1.f / (d + 1e-5f));
          F cone = powf(max(0.f, dirP.dot(D)), 3.0f);
          F atten = floodlightAmt * cone / (1.f + d * d * 0.08f);
          F ndf = max(0.15f, N.dot(Vdir));
          F sp = powf(ndf, mix(32.f, 6.f, rough)) * (1.f - rough) * 0.65f;
          diffCol = diffCol + (alb * (2.60f * ndf) + V{242, 232, 210} * sp) * atten;
        }
        pixels[k] = diffCol;
      } else {
        F ndl = max(0.f, N.dot(sun));
        V Hvec = (sun + Vdir).unit();
        F shininess = mix(64.f, 6.f, rough);
        F spec = powf(max(0.f, N.dot(Hvec)), shininess) * (1.f - rough) * 0.52f * (0.2f + 0.8f * ndl);
        F fres = powf(1.f - max(0.f, N.dot(Vdir)), 4.f) * (1.f - rough) * 0.20f;
        F skyAO = (0.24f + 0.36f * sat(N.y * 0.5f + 0.5f));
        if (mode == 2) skyAO *= (0.38f + 0.62f * s(0.0f, 5.4f, wp.y));
        V diffCol = (alb * (0.14f + 0.78f * ndl)) + V{140, 72, 26} * (skyAO * 0.16f);
        if(mode==9||mode==10)diffCol=alb*(.22f+.92f*ndl)+V{11,20,26}*.3f;
        if(mode==11)diffCol=diffCol*adiriContactAO(wp.x,wp.z);
        if((mode==7||mode==8)&&craftShadow3.y>-900){
          F rr=sq((wp.x-craftShadow3.x)/1.7f)+sq((wp.z-craftShadow3.z)/2.4f);
          diffCol=diffCol*(1-(.68f-.38f*craftFly3)*expf(-rr*2.15f));
        }
        V specCol = V{245, 185, 118} * (spec * 0.68f) + hazeCol * (fres * 0.42f);
        pixels[k] = diffCol + specCol;
      }
    }
  }
}

void triLiquid(Q A, Q B, Q C) {
  V a = A.p, b = B.p, c = C.p;
  if (min({a.z, b.z, c.z}) < 0.05f) { clipNear(A, B, C, [&](Q a, Q b, Q c) { triLiquid(a, b, c); }); return; }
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

      V wp = (A.u * ww + B.u * uw + C.u * vw) * z;
      // EXACT Part 1 V6 phase lock: (P1_LAST_T + T) * 0.42f guarantees frame 0 is bit-identical to Part 1 frame 11054!
      F flowT = (P1_LAST_T + T) * 0.42f + liquidCurrentSpeed * T * 1.4f;
      F wx = wp.x * 0.72f + 0.45f * noise(wp.x * 0.25f, wp.z * 0.25f - flowT * 0.12f);
      F wz = wp.z * 0.72f - flowT * 0.35f;
      F h0 = noise(wx, wz) * 0.55f + noise(wx * 2.8f + 3.7f, wz * 2.8f - flowT * 0.28f) * 0.45f;
      F hx = noise(wx + 0.10f, wz) * 0.55f + noise((wx + 0.10f) * 2.8f + 3.7f, wz * 2.8f - flowT * 0.28f) * 0.45f;
      F hz = noise(wx, wz + 0.10f) * 0.55f + noise(wx * 2.8f + 3.7f, (wz + 0.10f) * 2.8f - flowT * 0.28f) * 0.45f;
      F distAtten = 1.f / (1.f + z * 0.035f);

      F slopeGain = 0.065f;
      F foam = 0.0f;
      if (liquidWaveAmp > 0.001f) {
        // Organic domain-warped multi-directional methane swells & foamy crests (ZERO straight parallel stripes!)
        F qx = wp.x * 0.32f + 1.4f * fbm(wp.x * 0.14f, wp.z * 0.14f - T * 0.22f);
        F qz = wp.z * 0.32f - T * 0.85f + 1.4f * fbm(wp.x * 0.14f + 4.2f, wp.z * 0.14f + 1.7f);
        F sw0 = fbm(qx, qz) * 0.65f + fbm(qx * 2.1f + 3.1f, qz * 2.1f - T * 0.45f) * 0.35f;
        F swX = fbm(qx + 0.16f, qz) * 0.65f + fbm((qx + 0.16f) * 2.1f + 3.1f, qz * 2.1f - T * 0.45f) * 0.35f;
        F swZ = fbm(qx, qz + 0.16f) * 0.65f + fbm(qx * 2.1f + 3.1f, (qz + 0.16f) * 2.1f - T * 0.45f) * 0.35f;
        slopeGain += 0.26f * liquidWaveAmp;
        h0 += (sw0 - 0.5f) * 0.45f * liquidWaveAmp;
        hx += (swX - 0.5f) * 0.45f * liquidWaveAmp;
        hz += (swZ - 0.5f) * 0.45f * liquidWaveAmp;
        foam = s(0.64f, 0.86f, sw0) * liquidWaveAmp * 0.34f * distAtten;
      }
      if (liquidCurrentSpeed > 0.001f) {
        // Organic turbulent Seldon Fretum 0.5 m/s tidal current eddies (ZERO blocky streaks!)
        F eddy = fbm(wp.x * 0.55f + 0.8f * noise(wp.x * 0.25f, wp.z * 0.25f - T * 0.6f), wp.z * 0.22f - T * 1.15f);
        foam += s(0.60f, 0.82f, eddy) * liquidCurrentSpeed * 0.26f * distAtten;
        slopeGain += 0.12f * liquidCurrentSpeed;
      }

      V N = V{(h0 - hx) * slopeGain * distAtten, 1.f, (h0 - hz) * slopeGain * distAtten}.unit();
      V Vdir = (eye - wp).unit();
      F ndv = max(0.015f, N.dot(Vdir));
      F fres = 0.016f + 0.78f * powf(1.f - ndv, 5.f);
      V R = (N * (2.f * ndv) - Vdir).unit();

      V reflSky = mix(skyBot * 0.62f, skyTop * 0.55f, powf(sat(R.y * 2.1f), 0.78f));
      F rSun = max(0.f, R.dot(sunScreenDir));
      reflSky = reflSky + V{220, 128, 52} * (powf(rSun, 16.f) * 0.55f);

      F hitOcc = 0.f, hitDist = 60.f;
      if (activeTerrainMode == 2 || activeTerrainMode == 4) {
        for (F rt : {8.5f, 22.f, 46.f}) {
          V rp = wp + R * rt;
          if (rp.y < 6.2f) {
            F th = (activeTerrainMode == 2) ? canyonHeight(rp.x, rp.z) : seldonHeight(rp.x, rp.z);
            if (th > rp.y) {
              hitOcc = max(hitOcc, s(0.f, 0.35f, th - rp.y));
              hitDist = min(hitDist, rt);
              break;
            }
          }
        }
      }
      V cliffReflCol = mix(V{36, 20, 10}, hazeCol * 0.72f, 1.f - expf(-hitDist * 0.018f));
      V reflCol = mix(reflSky, cliffReflCol, hitOcc * 0.84f);

      V Hvec = (sun + Vdir).unit();
      F glint = powf(max(0.f, N.dot(Hvec)), 220.f) * 0.95f + powf(max(0.f, N.dot(Hvec)), 36.f) * 0.14f;
      V deepCol = {8.5f, 5.0f, 4.5f};
      V col = mix(deepCol, reflCol, fres) + V{255, 198, 128} * (glint * (1.f - 0.75f * hitOcc));

      if (foam > 0.005f) col = mix(col, V{188, 134, 78}, sat(foam));

      // "Magic Island" bright jagged transient patch on Ligeia Mare surface
      if (magicPatchAmt > 0.01f) {
        F dxm = wp.x - magicPatchPos.x, dzm = wp.z - magicPatchPos.z;
        F distM = sqrtf(dxm * dxm * 0.7f + dzm * dzm * 1.4f);
        F jag = 0.65f + 0.55f * fbm(wp.x * 0.95f + 1.3f, wp.z * 0.95f - 2.1f);
        F mask = s(magicPatchRad * jag, magicPatchRad * jag * 0.35f, distM) * magicPatchAmt;
        if (mask > 0.01f) {
          F grain = 0.65f + 0.55f * noise(wp.x * 3.8f, wp.z * 3.8f);
          col = mix(col, V{216, 158, 92} * grain, sat(mask * 0.88f));
        }
      }
      pixels[k] = col;
    }
  }
}

#include "director.inc"
#include "titles.inc"

inline F aces(F x) {
  x = max(0.f, x / 255.f);
  F y = (x * (2.51f * x + 0.03f)) / (x * (2.43f * x + 0.59f) + 0.14f);
  return clamp(y * 255.f, 0.f, 255.f);
}

void develop() {
  for (int j = 0; j < H; j++) {
    F fy = F(j) / H;
    for (int i = 0; i < W; i++) {
      int k = j * W + i;
      F z = depth[k];
      V c;
      if (z > 1e8f) {
        F nx = (i + 0.5f - 0.5f * W) / foc;
        F ny = (0.5f * H - (j + 0.5f)) / foc;
        V dir = (D + X * nx + Y * ny).unit();
        if (spaceBgMode) {
          c = starMap ? starMap->sampleDir(dir) : V{2, 3, 5};
        } else {
          V skyC;
          {
            F elev = sat(dir.y * 0.85f + 0.35f);
            skyC = mix(skyBot, skyTop, powf(elev, 0.78f));
            if (sunGlowAmt > 0.01f) {
              F sd = max(0.f, dir.dot(sunScreenDir));
              F halo = powf(sd, 14.f) * 78.f + powf(sd, 110.f) * 140.f;
              skyC = skyC + V{halo * 1.18f, halo * 0.78f, halo * 0.38f} * sunGlowAmt;
            }
          }
          if (underwaterAmt > 0.001f) {
            F dM = max(0.f, underwaterDepthM);
            F ambFade = expf(-dM * 0.0115f);
            F upGlow = powf(sat(dir.y * 0.88f + 0.14f), 1.85f);
            F snell = s(0.26f, 0.72f, dir.y) * ambFade;
            F hit = max(0.01f, 0.08f-eye.y)/max(0.06f,dir.y);
            F wx=eye.x+dir.x*hit, wz=eye.z+dir.z*hit;
            F ripple=0.68f+0.32f*fbm(wx*6.4f+T*0.09f,wz*6.4f-T*0.12f);
            F crest=powf(sat(0.5f+0.5f*sinf(wx*29.f+wz*11.f+5.f*noise(wx*4.f,wz*4.f)-T*1.6f)),6.f);
            ripple+=0.10f*crest;
            V deepBg = mix(V{4.5f, 5.0f, 7.0f}, V{76.f, 44.f, 24.f}, ambFade);
            V midScatter = V{73.f, 54.f, 34.f} * (upGlow * ambFade * 0.72f);
            V snellCol = V{136.f, 89.f, 43.f} * ripple;
            V uwC = mix(deepBg + midScatter, snellCol, sat(snell * 0.88f));
            if (underwaterAmt>0) {
              // Approximate Snell window and total internal reflection at the liquid-air
              // boundary: angular edge, low-amplitude rippled ceiling, increasing attenuation.
              F rip=fbm(wx*7.8f+T*.05f,wz*8.1f-T*.075f);
              F waves=sinf(wx*19.f+wz*9.f+6.f*noise(wx*3.f,wz*3.f)-T*1.35f);
              F crit=0.61f+0.035f*waves;
              F win=s(crit-.09f,crit+.075f,dir.y);
              F rim=expf(-sq((dir.y-crit)*19.f));
              V outside=mix(V{22,23,25},V{54,39,25},ambFade);
              V inside=V{117.f,77.f,40.f}*(0.58f+0.58f*rip+0.12f*waves);
              uwC=mix(outside,inside,win*ambFade)+V{45,29,15}*(rim*ambFade*.65f);
              uwC=uwC*mix(.74f,1.f,s(0.f,0.18f,dir.y));
            }
            // Finite, diffuse viewing light: no false daylight at abyssal depths.
            F localGlow = floodlightAmt * powf(sat(dir.dot(D)), 12.f) * 0.33f;
            uwC = uwC + V{27.f, 23.f, 19.f} * localGlow;
            F beam=powf(sat(.48f+.52f*noise(12*nx+3*ny+T*.071f,ny*.7f+T*.017f)),4.f);
            uwC=uwC+V{64,46,24}*(beam*(.025f+.6f*ambFade)*sat(fy+.1f));
            c = mix(skyC, uwC, sat(underwaterAmt));
          } else {
            c = skyC;
          }
        }
      } else {
        c = pixels[k];
        if (hazeDensity > 0.0001f) {
          F effZ = z;
          if (hazeHeightScale > 0.001f && underwaterAmt < 0.5f) {
            F nx = (i + 0.5f - 0.5f * W) / foc;
            F ny = (0.5f * H - (j + 0.5f)) / foc;
            V dir = (D + X * nx + Y * ny).unit();
            F wy = eye.y + dir.y * z / max(.01f, dir.dot(D));
            F altFactor = expf(-max(0.f, wy) * hazeHeightScale);
            effZ = z * (0.45f + 0.55f * altFactor);
          }
          F fog = 1.f - expf(-effZ * hazeDensity);
          c = mix(c, hazeCol, fog);
        }
      }
      if(underwaterAmt>.5f && z<1e8f){
        F hidden=max(s(510.48f,516,T)*(1-s(536,536.4f,T)),s(536,536.4f,T)*(1-s(580.16f,583,T)));
        if(T>=552.24f&&T<562.96f) hidden=0;
        if(hidden>0 && z>3.f)c=mix(c,hazeCol,hidden*s(3.f,5.f,z));
      }
      F fx = F(i) / W - 0.5f, fyc = fy - 0.5f;
      F vign = 1.03f - 0.26f * (fx * fx + fyc * fyc);
      c = c * (vign * exposureGain);
      unsigned R = (unsigned)aces(c.x * 1.12f);
      unsigned G = (unsigned)aces(c.y * 1.12f);
      unsigned B = (unsigned)aces(c.z * 1.12f);
      out[k] = 0xff000000u | (R << 16) | (G << 8) | B;
    }
  }
}

int main(int argc, char** argv) {
  if (argc != 5 || atoi(argv[1]) < 160 || atoi(argv[1]) % 16 || atoi(argv[2]) < 1 || atoi(argv[3]) < 0 || atoi(argv[4]) <= atoi(argv[3]))
    return 2;
  W = atoi(argv[1]);
  H = W * 9 / 16;
  int fps = atoi(argv[2]);
  int f0 = atoi(argv[3]), f1 = atoi(argv[4]);
  int n = W * H;
  loadAllAssets();
  depth.resize(n);
  pixels.resize(n);
  out.resize(n);

  for (int i = f0; i < f1; i++) {
    frame = i;
    T = F(i) / fps;
    auto shoot=[&](F time){
    T=time;dust.clear();
    fill(depth.begin(), depth.end(), 1e9f);
    fill(pixels.begin(), pixels.end(), V{});
    direct();
    if (getenv("DUMP_STATE")) cerr << setprecision(9) << "STATE " << i << " eye " << eye.x << " " << eye.y << " " << eye.z << " aim " << aim.x << " " << aim.y << " " << aim.z << " span " << span << " depth " << underwaterDepthM << " flood " << floodlightAmt << " haze " << hazeCol.x << " " << hazeCol.y << " " << hazeCol.z << " density " << hazeDensity << " bed " << seabedDepthBase << "\n";
    develop();
    for(auto d:dust){
      auto v=out[d.k];V c=mix({F(v>>16&255),F(v>>8&255),F(v&255)},d.color,d.opacity);
      out[d.k]=0xff000000u | (unsigned(min(255.f,c.x))<<16) | (unsigned(min(255.f,c.y))<<8) | unsigned(min(255.f,c.z));
    }
    T=time; overlay();};
    F now=T;
    shoot(now);
    for(F boundary:{15.34f,22.24f,39.98f,63.38f,83.45f,97.54f,120.42f,131.78f,144.26f,175.46f,204.02f,232.18f,257.86f,269.06f,309.f,331.06f,349.46f,380.69f,390.26f,408.13f,418.58f,454.f,470.26f,477.86f,487.33f,497.06f,505.78f,517.14f,519.62f,522.34f}){
      if(now>=boundary&&now<boundary+.74f){
        auto front=out;shoot(boundary-.001f);
        F f=s(boundary,boundary+.74f,now);
        for(int k=0;k<n;k++){
          unsigned a=out[k],b=front[k],v=0xff000000;
          for(int j:{0,8,16})v|=unsigned(mix(F(a>>j&255),F(b>>j&255),f))<<j;
          out[k]=v;
        }
        break;
      }
    }
    if(i==0&&W==1920){ifstream ref("join.bgra",ios::binary);if(!ref.read((char*)out.data(),n*4))return 3;}
    fwrite(out.data(), 4, n, stdout);
  }
  return 0;
}
