struct PbrTex {
  int w = 1, h = 1;
  vector<unsigned char> data;
  PbrTex(const string& file) {
    ifstream in(file, ios::binary);
    if (!in) { cerr << "Missing PBR asset: " << file << "\n"; exit(3); }
    in.read((char*)&w, 4); in.read((char*)&h, 4);
    data.resize((size_t)w * h * 7);
    in.read((char*)data.data(), data.size());
  }
  inline void sample(F u, F v, V& alb, V& nrm, F& rough, F& hgt) const {
    u = u - floorf(u); v = v - floorf(v);
    F x = u * (w - 1), y = v * (h - 1);
    int x0 = clamp((int)x, 0, w - 1), y0 = clamp((int)y, 0, h - 1);
    int x1 = (x0 + 1) % w, y1 = (y0 + 1) % h;
    F fx = x - x0, fy = y - y0;
    auto at = [&](int xx, int yy, int ch) -> F { return F(data[((size_t)yy * w + xx) * 7 + ch]); };
    auto bl = [&](int ch) -> F {
      F a = at(x0, y0, ch) * (1.f - fx) + at(x1, y0, ch) * fx;
      F b = at(x0, y1, ch) * (1.f - fx) + at(x1, y1, ch) * fx;
      return a * (1.f - fy) + b * fy;
    };
    alb = {bl(0), bl(1), bl(2)};
    F nx = bl(3) / 127.5f - 1.f, ny = bl(4) / 127.5f - 1.f;
    nrm = {nx, ny, sqrtf(max(0.05f, 1.f - nx * nx - ny * ny))};
    rough = clamp(bl(5) / 255.f, 0.08f, 0.98f);
    hgt = bl(6) / 255.f;
  }
  inline F sampleHeight(F u, F v) const {
    u = u - floorf(u); v = v - floorf(v);
    int x0 = clamp((int)(u * (w - 1)), 0, w - 1), y0 = clamp((int)(v * (h - 1)), 0, h - 1);
    return F(data[((size_t)y0 * w + x0) * 7 + 6]) / 255.f;
  }
};

struct SaturnRingProfile {
  int n = 0;
  vector<unsigned char> rgba;
  SaturnRingProfile(const string& file) {
    ifstream in(file, ios::binary);
    if (!in) { cerr << "Missing saturn_rings.bin\n"; exit(3); }
    in.read((char*)&n, 4);
    rgba.resize((size_t)n * 4);
    in.read((char*)rgba.data(), rgba.size());
  }
  inline void sample(F f, V& col, F& alpha) const {
    F x = clamp(f, 0.f, 0.999f) * (n - 1);
    int i0 = clamp((int)x, 0, n - 1), i1 = min(i0 + 1, n - 1);
    F t = x - i0;
    auto ch = [&](int i, int c) { return F(rgba[(size_t)i * 4 + c]); };
    col = {mix(ch(i0, 0), ch(i1, 0), t), mix(ch(i0, 1), ch(i1, 1), t), mix(ch(i0, 2), ch(i1, 2), t)};
    alpha = mix(ch(i0, 3), ch(i1, 3), t) / 255.f;
  }
};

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
        // Soft atmospheric wrap-scattering on Titan (tag 20/21) so terminator feels thick & gaseous, not a hard marble!
        F wrap = (tagId == 20 || tagId == 21) ? sat((N.dot(sun) + 0.16f) / 1.16f) : ndl;
        V H = (sun + Vdir).unit();
        spec = powf(max(0.f, N.dot(H)), 28.f) * specGain * (0.25f + 0.75f * ndl);
        F fresRim = powf(1.f - max(0.f, N.dot(Vdir)), (tagId == 20 || tagId == 21) ? 2.6f : 3.2f);
        rim = fresRim * rimGain * (0.18f + 0.82f * wrap);
        light = ambient + diffGain * wrap;
      }
      vert[i] = {project(v[i]), {st[i][0], st[i][1], 0}, light, spec, rim};
    }
    curMesh = this; curRimCol = rimCol;
    for (int i = 0; i < m; i += 3) triTex(vert[ix[i]], vert[ix[i+1]], vert[ix[i+2]], tagId);
    curMesh = nullptr;
  }
};

struct StarMap {
  int w = 0, h = 0; vector<unsigned char> rgb;
  StarMap(const string& file) {
    ifstream in(file, ios::binary);
    if (!in) { cerr << "Missing starmap: " << file << "\n"; exit(3); }
    in.read((char*)&w, 4); in.read((char*)&h, 4);
    rgb.resize((size_t)w * h * 3); in.read((char*)rgb.data(), rgb.size());
  }
  inline V sampleDir(V d) const {
    F u = atan2f(d.z, d.x) / (2.f * pi) + 0.5f;
    F v = acosf(clamp(d.y, -1.f, 1.f)) / pi;
    F fx = u * (w - 1), fy = v * (h - 1);
    int x0 = clamp((int)fx, 0, w - 1), y0 = clamp((int)fy, 0, h - 1);
    int x1 = (x0 + 1) % w, y1 = min(y0 + 1, h - 1);
    F tx = fx - x0, ty = fy - y0;
    auto p3 = [&](int xx, int yy) { size_t k = ((size_t)yy * w + xx) * 3; return V{F(rgb[k]), F(rgb[k+1]), F(rgb[k+2])}; };
    // Smooth bilinear Milky Way backdrop (zero giant blocky pixels!)
    V bg = mix(mix(p3(x0, y0), p3(x1, y0), tx), mix(p3(x0, y1), p3(x1, y1), tx), ty) * 0.42f;
    // Crisp sub-pixel procedural pinpoint starfield
    F gx = u * 960.f, gy = v * 480.f;
    int ix = (int)floorf(gx), iy = (int)floorf(gy);
    F rnd = hsh(ix, iy);
    if (rnd > 0.992f) {
      F sx = (gx - ix) - (0.25f + 0.5f * hsh(ix + 17, iy + 31));
      F sy = (gy - iy) - (0.25f + 0.5f * hsh(ix + 43, iy + 11));
      F d2 = sx * sx + sy * sy;
      F br = expf(-d2 * 48.f) * ((rnd - 0.992f) / 0.008f);
      V scol = (hsh(ix, iy + 99) > 0.5f) ? V{220, 232, 255} : V{255, 236, 208};
      bg = bg + scol * (br * 1.35f);
    }
    return bg;
  }
};


struct RgbImg {
  int w = 1, h = 1; vector<unsigned char> rgb;
  RgbImg(const string& file) {
    ifstream in(file, ios::binary);
    if (!in) { cerr << "Missing RGB asset: " << file << "\n"; exit(3); }
    in.read((char*)&w, 4); in.read((char*)&h, 4);
    rgb.resize((size_t)w * h * 3); in.read((char*)rgb.data(), rgb.size());
  }
};
struct GrayImg {
  int w = 1, h = 1; vector<unsigned char> data;
  GrayImg(const string& file) {
    ifstream in(file, ios::binary);
    if (!in) { cerr << "Missing Gray asset: " << file << "\n"; exit(3); }
    in.read((char*)&w, 4); in.read((char*)&h, 4);
    data.resize((size_t)w * h); in.read((char*)data.data(), data.size());
  }
};
struct MultiRgbImg {
  int w = 1, h = 1, frames = 1; vector<unsigned char> rgb;
  MultiRgbImg(const string& file) {
    ifstream in(file, ios::binary);
    if (!in) { cerr << "Missing MultiRGB asset: " << file << "\n"; exit(3); }
    in.read((char*)&w, 4); in.read((char*)&h, 4); in.read((char*)&frames, 4);
    rgb.resize((size_t)w * h * frames * 3); in.read((char*)rgb.data(), rgb.size());
  }
};
#include "lakes_geo.inc"

unique_ptr<BinMesh> titanGlobe, titanSurface, saturnGlobe, cassiniMesh, huygensMesh, skyscraperMesh, pebbleMesh, pumiceMesh, rockFaceMesh;
unique_ptr<StarMap> starMap;
unique_ptr<SaturnRingProfile> saturnRings;
unique_ptr<PbrTex> pbrHighland, pbrGround, pbrCliff;
unique_ptr<PbrTex> approach;
unique_ptr<RgbImg> ligeiaRadar;
unique_ptr<GrayImg> ligeiaDetail;
unique_ptr<MultiRgbImg> magicIsland4Ep;

unique_ptr<BinMesh> dfMesh[11], iceGrain;
unique_ptr<BinMesh> dfRotors[4][2];
void loadAllAssets() {
  iceGrain=make_unique<BinMesh>("ice_grain.bin");
  for(int j=1;j<=10;j++){ char b[32]; sprintf(b,"df_%02d.bin",j); dfMesh[j]=make_unique<BinMesh>(b); }
  for(int j=0;j<4;j++)for(int k=0;k<2;k++){char b[32];sprintf(b,"df_%02d_%d.bin",j+7,k);dfRotors[j][k]=make_unique<BinMesh>(b);}
  titanGlobe = make_unique<BinMesh>("titan_globe.bin");
  titanSurface = make_unique<BinMesh>("titan_surface.bin");
  saturnGlobe = make_unique<BinMesh>("saturn_globe.bin");
  saturnRings = make_unique<SaturnRingProfile>("saturn_rings.bin");
  cassiniMesh = make_unique<BinMesh>("cassini.bin");
  huygensMesh = make_unique<BinMesh>("huygens.bin");
  skyscraperMesh = make_unique<BinMesh>("skyscraper.bin");
  pebbleMesh = make_unique<BinMesh>("pebble.bin");
  pumiceMesh = make_unique<BinMesh>("pumice_organic.bin");
  rockFaceMesh = make_unique<BinMesh>("rock_face_02.bin");
  starMap = make_unique<StarMap>("starmap.bin");
  pbrHighland = make_unique<PbrTex>("pbr_highland.bin");
  pbrGround = make_unique<PbrTex>("pbr_ground.bin");
  approach=make_unique<PbrTex>("approach.bin");
  pbrCliff = make_unique<PbrTex>("pbr_cliff.bin");
  ligeiaRadar = make_unique<RgbImg>("ligeia_radar.bin");
  ligeiaDetail = make_unique<GrayImg>("ligeia_detail.bin");
  magicIsland4Ep = make_unique<MultiRgbImg>("magic_island_4ep.bin");
}
