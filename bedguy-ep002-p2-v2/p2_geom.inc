using Path = vector<V>;
Path curve(initializer_list<V> in) {
  Path a(in), out;
  for (int j = 0; j + 1 < (int)a.size(); j++) {
    V p = a[j], q = a[j + 1], m = (q - a[max(0, j - 1)]) * 0.5f, n = (a[min(j + 2, int(a.size() - 1))] - p) * 0.5f;
    for (int k = 0; k < 16; k++) { F f = k / 16.f; out.push_back(p + (q - p) * s(0, 1, f) + m * (f * sq(1 - f)) - n * (f * f * (1 - f))); }
  }
  out.push_back(a.back()); return out;
}
V pathAt(const Path& a, F f) { F v = sat(f) * (a.size() - 1); int i = (int)v; return mix(a[i], a[min(i + 1, (int)a.size() - 1)], v - i); }

const int N = 210; F cuts[N + 1][N + 1]; V grid[N + 1][N + 1];
void carveFlow(const Path& a, F w, F spd, F progress = 1.f) {
  if (w < 0.25f || progress < 0.01f) return;
  int steps = max(1, int(480 * progress));
  for (int k = 1; k <= steps; k++) {
    F u = k / 480.f; V p = pathAt(a, u), dir = (pathAt(a, min(1.f, u + 0.008f)) - p).unit();
    int i = int((p.x + 210.f) * 0.5f), j = int((p.z + 210.f) * 0.5f), r = int(w * 0.7f) + 9;
    for (int x = max(0, i - r); x <= min(N, i + r); x++)
      for (int z = max(0, j - r); z <= min(N, j + r); z++) {
        F wx = 2.f * x - 210.f, wz = 2.f * z - 210.f;
        F bankJitter = (fbm(wx * 0.055f + 1.3f, wz * 0.055f - 2.1f) - 0.5f) * 4.5f;
        F d = sqrtf(sq(wx - p.x) + sq(wz - p.z)) + bankJitter;
        F frac = s(w + 7.5f, max(0.5f, w * 0.25f), d);
        F cVal = frac * 4.4f;
        if (cVal > cuts[x][z]) { cuts[x][z] = cVal; chanDepth[x][z] = s(0.15f, 0.92f, frac); flowX[x][z] = dir.x; flowZ[x][z] = dir.z; flowSpd[x][z] = spd; }
      }
  }
}
