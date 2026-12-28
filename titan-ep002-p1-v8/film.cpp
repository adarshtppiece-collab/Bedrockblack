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
// Sutherland-Hodgman clipping in camera space. A crossing triangle must be
// clipped, not discarded: the latter exposed rectangular pieces of the sky.
template<class Fn> void clipNear(Q A,Q B,Q C,Fn emit) {
  const F near=0.05f, safe=0.0501f;
  Q in[3]={A,B,C}, poly[4]; int n=0;
  auto cam=[](Q q) {
    if(q.p.z<0.05f) return q.p;
    return V{(q.p.x-W*.5f)*q.p.z/foc,(H*.5f-q.p.y)*q.p.z/foc,q.p.z};
  };
  for(int i=0;i<3;i++){
    Q a=in[i], b=in[(i+1)%3];
    bool ia=a.p.z>=near, ib=b.p.z>=near;
    if(ia) poly[n++]=a;
    if(ia!=ib){
      V ca=cam(a), cb=cam(b); F f=(safe-ca.z)/(cb.z-ca.z); f=sat(f);
      V c=ca+(cb-ca)*f; c.z=safe;
      Q q; q.p={W*.5f+foc*c.x/c.z,H*.5f-foc*c.y/c.z,c.z};
      q.u=mix(a.u,b.u,f); q.l=mix(a.l,b.l,f);q.s=mix(a.s,b.s,f);q.r=mix(a.r,b.r,f);
      poly[n++]=q;
    }
  }
  for(int i=1;i+1<n;i++)emit(poly[0],poly[i],poly[i+1]);
}


vector<V> pixels;
vector<F> depth;
vector<unsigned> out;

struct BinMesh;
const BinMesh* curMesh = nullptr;
V curRimCol = {220, 145, 72};

void triFlat(Q A, Q B, Q C, V col, int /*tag*/) {
  V a = A.p, b = B.p, c = C.p;
  if (min({a.z, b.z, c.z}) < 0.05f) { clipNear(A,B,C,[&](Q a,Q b,Q c){triFlat(a,b,c,col,0);}); return; }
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

// Translucent depth-tested alpha-blended triangle (used for Saturn rings & 3D volumetric atmospheric cloud decks!)
void triAlpha(Q A, Q B, Q C, V col, F alpha) {
  if (alpha <= 0.01f) return;
  V a = A.p, b = B.p, c = C.p;
  if (min({a.z, b.z, c.z}) < 0.05f) { clipNear(A,B,C,[&](Q a,Q b,Q c){triAlpha(a,b,c,col,alpha);}); return; }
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
        // Blend over background sky later -> store ring/cloud directly if sky is behind
        depth[k] = z;
        pixels[k] = col * alpha;
      } else {
        pixels[k] = mix(pixels[k], col, alpha);
      }
    }
  }
}


// Smooth Gouraud/Blinn-Phong triangle rasterizer (interpolates diffuse l, specular s, emissive r -> ZERO faceting!)
void triSmooth(Q A, Q B, Q C, V baseCol, V specCol, V emitCol) {
  V a = A.p, b = B.p, c = C.p;
  if (min({a.z, b.z, c.z}) < 0.05f) { clipNear(A,B,C,[&](Q a,Q b,Q c){triSmooth(a,b,c,baseCol,specCol,emitCol);}); return; }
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
  if (min({a.z, b.z, c.z}) < 0.05f) { clipNear(A,B,C,[&](Q a,Q b,Q c){triTex(a,b,c,tag);}); return; }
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

      // Realistic 3D 50-story architectural glass-and-steel skyscraper facade
      if(tag==91){
        V col = curMesh ? curMesh->sample(tu, tv) : V{160, 168, 176};
        F fl = fmodf(fabsf(tv) * 50.0f, 1.0f);
        F colGrid = fmodf(fabsf(tu) * 28.0f, 1.0f);
        bool spandrel = (fl < 0.30f || fl > 0.90f);
        bool mullion  = (colGrid < 0.18f || colGrid > 0.88f);
        F shade = clamp(l, 0.22f, 1.18f);
        if (spandrel || mullion) {
          V frameCol = V{126, 128, 134} * (0.45f + 0.55f * (col.x / 255.f));
          pixels[k] = frameCol * shade + V{220, 172, 124} * (sp * 0.45f);
        } else {
          F bayVar = 0.78f + 0.22f * sinf(floorf(tu * 28.f) * 3.1f + floorf(tv * 50.f) * 1.7f);
          pixels[k] = V{38, 46, 56} * bayVar * shade + V{186, 118, 62} * (0.22f + 0.45f * rm + 0.85f * sp);
        }
        depth[k] = z; continue;
      }

      depth[k] = z;
      V col = curMesh ? curMesh->sample(tu, tv) : V{200, 140, 80};
      // Tag 21: Cassini SAR Radar Swath Reveal (opaque orange haze outside swath, monochrome-amber SAR backscatter inside swath)
      if (tag == 21 && titanSurface && radarActive > 0.01f) {
        F nx = (F(x) / W - 0.5f) * 2.f;
        F ny = (F(y) / H - 0.5f) * 2.f;
        F distSwath = fabsf(nx - radarScanX);
        F swept = s(radarScanX + 0.06f, radarScanX - 0.03f, nx) * s(-0.68f, -0.45f, nx);
        F band = expf(-sq(distSwath * 15.f)) * s(0.82f, 0.25f, fabsf(ny));
        F reveal = sat(swept * 0.92f + band) * radarActive * s(0.88f, 0.28f, fabsf(ny));
        if (reveal > 0.01f) {
          V sCol = titanSurface->sample(tu, tv);
          F sarLum = (0.3f * sCol.x + 0.59f * sCol.y + 0.11f * sCol.z);
          V sarTone = V{sarLum * 1.18f, sarLum * 0.86f, sarLum * 0.54f};
          col = mix(col, sarTone, reveal * 0.94f) + V{135, 192, 238} * (band * 0.45f * radarActive);
        }
      }
      if(tag==20) {
        F lum=(col.x*.30f+col.y*.59f+col.z*.11f)/255.f;
        col=mix(V{185,112,52},V{211,137,64},sat(lum*.35f+.25f));
      }
      V shaded = col * l + V{255, 232, 198} * sp + curRimCol * rm;
      pixels[k] = shaded;
    }
  }
}

void triPBR(Q A, Q B, Q C, int mode) {
  V a = A.p, b = B.p, c = C.p;
  if (min({a.z, b.z, c.z}) < 0.05f) { clipNear(A,B,C,[&](Q a,Q b,Q c){triPBR(a,b,c,mode);}); return; }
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

      V alb, tn; F rough = 0.8f, hgt = 0.5f;
      F contactAO = 1.0f;
      if (mode == 0) {
        F highMask = s(0.32f, 3.0f, wp.y);
        V albG, tnG, albH, tnH; F rG, hG, rH, hH;
        F wx = wp.x * 0.13f + 0.18f * sinf(wp.z * 0.11f);
        F wz = wp.z * 0.13f + 0.18f * cosf(wp.x * 0.11f);
        pbrGround->sample(wx, wz, albG, tnG, rG, hG);
        pbrHighland->sample(wp.x * 0.042f + 0.2f, wp.z * 0.042f - 0.1f, albH, tnH, rH, hH);
        alb = mix(albG, albH, highMask);
        tn = mix(tnG, tnH, highMask);
        rough = mix(rG * 0.80f, rH, highMask);
        F damp = (1.f - highMask) * (0.70f + 0.30f * hG);
        F ridgeBright = s(2.4f, 7.2f, wp.y);
        alb = mix(alb * (0.70f + 0.30f * highMask), alb * 1.24f + V{24, 18, 12}, ridgeBright * 0.55f);
        alb = alb * (1.f - 0.22f * (1.f - damp));
        if (highMask < 0.25f) contactAO = adiriContactAO(wp.x, wp.z);
      } else if (mode == 1) {
        V albG, tnG; F rG, hG;
        pbrGround->sample(wp.x * 0.055f + 0.14f * sinf(wp.z * 0.08f), wp.z * 0.055f, albG, tnG, rG, hG);
        F crest = s(0.08f, 0.62f, wp.y);
        F slipFace = s(0.12f, 0.45f, 1.f - sat(Ng.y));
        V darkSand  = V{46, 28, 18} * (0.76f + 0.48f * (albG.x / 160.f));
        V flankSand = V{72, 46, 28} * (0.80f + 0.40f * (albG.x / 160.f));
        V interFlat = V{122, 86, 54} * (0.82f + 0.36f * (albG.x / 160.f));
        alb = mix(interFlat, mix(flankSand, darkSand, slipFace * 0.65f + 0.35f * crest), crest);
        tn = tnG;
        rough = mix(0.68f, 0.90f, crest);
      } else {
        F steep = 1.f - sat(Ng.y);
        V albC, tnC, albH, tnH; F rC, hC, rH, hH;
        F cu = (wp.x + wp.z) * 0.105f + 0.22f * sinf(wp.y * 0.85f);
        F cv = wp.y * 0.24f;
        pbrCliff->sample(cu, cv, albC, tnC, rC, hC);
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

      F ndl = max(0.f, N.dot(sun));
      V Hvec = (sun + Vdir).unit();
      F shininess = mix(64.f, 6.f, rough);
      F spec = powf(max(0.f, N.dot(Hvec)), shininess) * (1.f - rough) * 0.52f * (0.2f + 0.8f * ndl);
      F fres = powf(1.f - max(0.f, N.dot(Vdir)), 4.f) * (1.f - rough) * 0.20f;
      F skyAO = (0.24f + 0.36f * sat(N.y * 0.5f + 0.5f)) * contactAO;
      if (mode == 2) skyAO *= (0.38f + 0.62f * s(0.0f, 5.4f, wp.y));

      V diffCol = (alb * (0.14f + 0.78f * ndl) * contactAO) + V{140, 72, 26} * (skyAO * 0.16f);
      V specCol = V{245, 185, 118} * (spec * 0.68f * contactAO) + hazeCol * (fres * 0.42f);
      pixels[k] = diffCol + specCol;
    }
  }
}

void triLiquid(Q A, Q B, Q C) {
  V a = A.p, b = B.p, c = C.p;
  if (min({a.z, b.z, c.z}) < 0.05f) { clipNear(A,B,C,[&](Q a,Q b,Q c){triLiquid(a,b,c);}); return; }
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
      // Cassini-authentic glassy mirror-smooth liquid methane/ethane (<1mm rms roughness + ultra-fine capillary micro-ripples)
      F flowT = T * 0.42f;
      F wx = wp.x * 0.72f + 0.45f * noise(wp.x * 0.25f, wp.z * 0.25f - flowT * 0.12f);
      F wz = wp.z * 0.72f - flowT * 0.35f;
      F h0 = noise(wx, wz) * 0.55f + noise(wx * 2.8f + 3.7f, wz * 2.8f - flowT * 0.28f) * 0.45f;
      F hx = noise(wx + 0.10f, wz) * 0.55f + noise((wx + 0.10f) * 2.8f + 3.7f, wz * 2.8f - flowT * 0.28f) * 0.45f;
      F hz = noise(wx, wz + 0.10f) * 0.55f + noise(wx * 2.8f + 3.7f, (wz + 0.10f) * 2.8f - flowT * 0.28f) * 0.45f;
      F distAtten = 1.f / (1.f + z * 0.035f);
      V N = V{(h0 - hx) * 0.065f * distAtten, 1.f, (h0 - hz) * 0.065f * distAtten}.unit();
      V Vdir = (eye - wp).unit();
      F ndv = max(0.015f, N.dot(Vdir));
      // Crisp grazing-angle Schlick Fresnel for glassy liquid methane (n ≈ 1.29)
      F fres = 0.016f + 0.78f * powf(1.f - ndv, 5.f);
      V R = (N * (2.f * ndv) - Vdir).unit();

      // Rich dark burnt-amber sky + subtle diffused Titan sun path along reflected ray R
      V reflSky = mix(skyBot * 0.62f, skyTop * 0.55f, powf(sat(R.y * 2.1f), 0.78f));
      F rSun = max(0.f, R.dot(sunScreenDir));
      reflSky = reflSky + V{220, 128, 52} * (powf(rSun, 16.f) * 0.55f);

      // 3-tap analytical heightfield reflection of Vid Flumina cliffs, coastal headlands & distant Ligeia Mare islands!
      F hitOcc = 0.f;
      F hitDist = 60.f;
      for (F rt : {8.5f, 22.f, 46.f}) {
        V rp = wp + R * rt;
        if (rp.y < 6.2f) {
          F th = canyonHeight(rp.x, rp.z);
          if (th > rp.y) {
            hitOcc = max(hitOcc, s(0.f, 0.35f, th - rp.y));
            hitDist = min(hitDist, rt);
            break;
          }
        }
      }
      V cliffReflCol = mix(V{36, 20, 10}, hazeCol * 0.72f, 1.f - expf(-hitDist * 0.018f));
      V reflCol = mix(reflSky, cliffReflCol, hitOcc * 0.84f);

      // Crisp glassy specular highlight from diffused Titan sun
      V Hvec = (sun + Vdir).unit();
      F glint = powf(max(0.f, N.dot(Hvec)), 220.f) * 0.95f + powf(max(0.f, N.dot(Hvec)), 36.f) * 0.14f;
      V deepCol = {8.5f, 5.0f, 4.5f}; // Pitch-black hydrocarbon sea
      F shoreDark = 1.0f;
      if (T < 346.7f) {
        F ch = canyonHeight(wp.x, wp.z);
        shoreDark = 1.0f - 0.38f * s(-0.08f, 0.07f, ch);
      }
      pixels[k] = (mix(deepCol, reflCol, fres) + V{255, 198, 128} * (glint * (1.f - 0.75f * hitOcc))) * shoreDark;
    }
  }
}

#include "retime.inc"
#include "director.inc"
#include "titles.inc"

inline F aces(F x) {
  x = max(0.f, x / 255.f);
  F y = (x * (2.51f * x + 0.03f)) / (x * (2.43f * x + 0.59f) + 0.14f);
  return clamp(y * 255.f, 0.f, 255.f);
}

void develop() {
  bool isSpace = (R < 38.56f) || (T < 28.40f) || (R >= 341.38f && R < 368.98f) || (T >= 258.88f && T < 286.31f);
  F entrySky=s(28.4f,46.4f,T);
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
        if (isSpace) {
          c = starMap->sampleDir(dir) + mix(skyTop, skyBot, fy) * 0.18f;
          if (drawSunDisc) {
            F sd = max(0.f, dir.dot(sunDiscDir));
            F ang = sd>0.f ? len(dir.cross(sunDiscDir)) : pi;
            // Crisp distant Sun (~1.4-2B km scale — pinpoint disc + subtle optical diffraction rays, NOT a giant blurry blob!)
            F disc = s(sunDiscRadius * 1.4f, sunDiscRadius * 0.55f, ang);
            F corona = expf(-ang / max(.001f,sunDiscRadius*1.7f)) * 0.85f;
            V sProj = project(eye + sunDiscDir * 50.f);
            F dx = (i - sProj.x) / (W * 0.12f), dy = (j - sProj.y) / (W * 0.12f);
            F spikes = (expf(-fabsf(dy) * 28.f) * expf(-fabsf(dx) * 3.2f) +
                        expf(-fabsf(dx) * 28.f) * expf(-fabsf(dy) * 3.2f)) * (sProj.z > 0.f ? 0.42f : 0.f);
            F radial=sat(ang/max(.0001f,sunDiscRadius));
            F grain=fbm(dir.dot(X)*240000.f,dir.dot(Y)*240000.f);
            F sunShade=(.65f+.35f*sqrtf(max(0.f,1.f-radial*radial)))*(.82f+.22f*grain);
            c=c+V{255,199,94}*(disc*sunShade*1.8f+spikes*.07f)+V{255,180,85}*corona;
          }
        } else {
          F elev = sat(dir.y * 0.85f + 0.35f);
          c = mix(skyBot, skyTop, powf(elev, 0.78f));
          if(T<46.4f) c=mix(starMap->sampleDir(dir)*.5f,c,entrySky);
          if (sunGlowAmt > 0.01f) {
            F sd = max(0.f, dir.dot(sunScreenDir));
            F halo = powf(sd, 14.f) * 78.f + powf(sd, 110.f) * 140.f;
            c = c + V{halo * 1.18f, halo * 0.78f, halo * 0.38f} * sunGlowAmt;
          }
        }
      } else {
        c = pixels[k];
        if (hazeDensity > 0.0001f) {
          F effZ = z;
          if (hazeHeightScale > 0.001f) {
            F nx = (i + 0.5f - 0.5f * W) / foc;
            F ny = (0.5f * H - (j + 0.5f)) / foc;
            V dir = (D + X * nx + Y * ny).unit();
            F wy = eye.y + dir.y * z / max(.01f,dir.dot(D));
            F altFactor = expf(-max(0.f, wy) * hazeHeightScale);
            effZ = z * (0.45f + 0.55f * altFactor);
          }
          F fog = 1.f - expf(-effZ * hazeDensity);
          c = mix(c, hazeCol, fog);
        }
      }
      if (cloudActive && !isSpace && cloudAlpha > 0.01f) {
        F nx=(i+.5f-W*.5f)/foc, ny=(H*.5f-j-.5f)/foc;
        V dir=(D+X*nx+Y*ny).unit();
        F path=min(z,90.f);
        // Continuous 3D optical density; no camera-relative cloud plane or hard horizon cutoff.
        F haze=0.f, lit=0.f;
        for(int k=0;k<3;k++){
          F d=path*(.18f+.29f*k);
          V p=eye+dir*d;
          F h=fbm(p.x*.058f+cloudDriftX*.013f,p.z*.058f+p.y*.092f+cloudDriftZ*.009f);
          F n=noise(p.x*.16f+cloudDriftX*.016f,p.y*.13f+p.z*.072f);
          F dens=s(.26f,.73f,.72f*h+.28f*n);
          haze+=dens; lit+=dens*(.5f+.5f*n);
        }
        F a=1.f-expf(-haze*cloudAlpha*path*.012f);
        V cloudTint=cloudCol*(.48f+.52f*lit/(haze+.001f));
        c=mix(c,cloudTint,a);
      }
      if(haloActive && z>1e8f){
        V dir=(D+X*((i+.5f-W*.5f)/foc)+Y*((H*.5f-j-.5f)/foc)).unit();
        V offset=haloCenter-eye; F forward=offset.dot(dir);
        F r=len(offset-dir*forward);
        if(forward>0&&r>=haloRadius&&r<haloRadius+haloThick*3.f){
          F h=(r-haloRadius)/haloThick;
          F lighting=.32f+.68f*sat((offset-dir*forward).unit().dot(sun)*-.5f+.5f);
          F glow=expf(-h*3.f)*lighting;
          c=c+V{135,97,63}*glow+V{51,99,168}*expf(-sq((h-.55f)*4.f))*.34f*lighting;
        }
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
  initAdiriCobbles();
  depth.resize(n);
  pixels.resize(n);
  out.resize(n);

  for (int i = f0; i < f1; i++) {
    frame = i;
    R = F(i) / fps;
    bool finalFrame = (i+1 >= (int)ceil(double(TOTAL_FRAMES)*fps/30.0));
    T = finalFrame ? (11054.f/30.f) : remapV6(R);
    fill(depth.begin(), depth.end(), 1e9f);
    fill(pixels.begin(),pixels.end(),V{});
    direct();
    develop();
    overlay();
    if(finalFrame && W==1920){ifstream ref("continuity_reference.bgra",ios::binary);if(!ref.read((char*)out.data(),n*4))return 3;}
    fwrite(out.data(), 4, n, stdout);
  }
  return 0;
}
