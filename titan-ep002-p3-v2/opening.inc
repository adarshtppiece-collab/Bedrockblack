V skyTop = {50, 24, 9}, skyBot = {128, 64, 21}, hazeCol = {118, 56, 18};
F hazeDensity = 0.015f, hazeHeightScale = 0.085f, exposureGain = 1.0f;
F sunGlowAmt = 0.24f;
V sunScreenDir = V{-0.22f, 0.42f, 0.88f}.unit();

void drawThinLine(V a, V b, F worldHalfW, V col, F light = 0.78f) {
  V mid = (a + b) * 0.5f;
  F zCam = max(0.25f, (mid - eye).dot(D));
  F pxWorld = (zCam / max(1.f, foc)) * 0.62f;
  F hw = min(worldHalfW, max(pxWorld, 0.0011f));
  V side = (b - a).cross(D).unit() * hw;
  triFlat(px(pos(a - side), light), px(pos(a + side), light), px(pos(b + side), light), col, 3);
  triFlat(px(pos(a - side), light), px(pos(b + side), light), px(pos(b - side), light), col, 3);
}

void drawPorousTholinSlab(V center, F scale, F saturation, F sinkY, F tilt) {
  const int NR = 14, NS = 36;
  static vector<Q> ras;
  ras.resize((NR + 1) * (NS + 1));
  for (int ir = 0; ir <= NR; ir++) {
    F u = F(ir) / NR;
    for (int j = 0; j <= NS; j++) {
      F th = 2.f * pi * j / NS;
      F c = cosf(th), si = sinf(th);
      F edgeMod = 0.78f + 0.28f * fbm(c * 2.2f + 1.4f, si * 2.2f - 0.8f) + 0.14f * sinf(th * 5.f + 0.7f);
      F r = u * edgeMod * scale;
      F pore = fbm(c * r * 6.5f + 3.1f, si * r * 6.5f - 2.4f);
      F pit = s(0.54f, 0.76f, pore) * 0.12f * scale;
      F topH = (0.20f * (1.f - 0.65f * u * u) - pit + 0.045f * noise(c * r * 10.f, si * r * 10.f)) * scale;
      V pLoc = {r * c, topH - sinkY, r * si};
      V wp = rotZ(pLoc, tilt) + center;
      V N = V{c * 0.28f * u, 1.0f, si * 0.28f * u}.unit();
      F ndl = max(0.f, N.dot(sun));
      F pitDark = 1.f - 0.68f * s(0.52f, 0.74f, pore);
      ras[ir * (NS + 1) + j] = {project(wp), {u, pore, 0}, (0.20f + 0.80f * ndl) * pitDark, 0.08f * saturation, 0.f};
    }
  }
  V slabCol = mix(V{148, 84, 44}, V{66, 36, 20}, sat(saturation));
  for (int ir = 0; ir < NR; ir++) {
    for (int j = 0; j < NS; j++) {
      int k00 = ir * (NS + 1) + j, k01 = k00 + 1;
      int k10 = k00 + (NS + 1), k11 = k10 + 1;
      triSmooth(ras[k00], ras[k01], ras[k11], slabCol, {235, 175, 110}, {0, 0, 0});
      triSmooth(ras[k00], ras[k11], ras[k10], slabCol, {235, 175, 110}, {0, 0, 0});
    }
  }
}

void drawPbrTerrain(F x0, F x1, F z0, F z1, int nx, int nz, int mode) {
  static vector<V> pts; static vector<Q> ras;
  int cnt = (nx + 1) * (nz + 1);
  pts.resize(cnt); ras.resize(cnt);
  F halfSpanX = 0.5f * (x1 - x0);
  for (int iz = 0; iz <= nz; iz++) {
    F z = z0 + (z1 - z0) * iz / nz;
    F cx = (mode == 2) ? canyonCenter(z) : ((mode == 4) ? seldonCenter(z) : 0.5f * (x0 + x1));
    for (int ix = 0; ix <= nx; ix++) {
      F u = F(ix) / nx * 2.f - 1.f;
      F x = (mode == 2 || mode == 4) ? (cx + (0.24f * u + 0.76f * u * u * u) * halfSpanX) : (x0 + (x1 - x0) * ix / nx);
      F y = (mode == 11) ? adiriHeight(x,z) : (mode == 7) ? duneHeight(x,z) : (mode == 8) ? craterHeight(x,z) : (mode == 2) ? canyonHeight(x, z) : ((mode == 3) ? krakenBasinHeight(x, z) : ((mode == 4) ? seldonHeight(x, z) : ((mode == 6) ? erosionShoreHeight(x, z) : seabedHeight(x, z))));
      pts[iz * (nx + 1) + ix] = {x, y, z};
    }
  }
  for (int iz = 0; iz <= nz; iz++) {
    for (int ix = 0; ix <= nx; ix++) {
      int k = iz * (nx + 1) + ix;
      V dx = pts[k + (ix < nx ? 1 : 0)] - pts[k - (ix > 0 ? 1 : 0)];
      V dz = pts[k + (iz < nz ? nx + 1 : 0)] - pts[k - (iz > 0 ? nx + 1 : 0)];
      V N = dz.cross(dx).unit(); if (N.y < 0) N = N * (-1.f);
      ras[k] = {project(pts[k]), pts[k], N.x, N.y, N.z};
    }
  }
  for (int iz = 0; iz < nz; iz++) {
    for (int ix = 0; ix < nx; ix++) {
      int k = iz * (nx + 1) + ix, k1 = k + 1, k2 = k + nx + 1, k3 = k2 + 1;
      if ((mode == 2 || mode == 3 || mode == 4 || mode == 6) && pts[k].y < -0.05f && pts[k1].y < -0.05f && pts[k2].y < -0.05f && pts[k3].y < -0.05f) continue;
      triPBR(ras[k], ras[k1], ras[k3], mode);
      triPBR(ras[k], ras[k3], ras[k2], mode);
    }
  }
}

void drawMethaneLiquid(F x0, F x1, F z0, F z1, int nx, int nz, F seaY) {
  static vector<Q> ras;
  ras.resize((nx + 1) * (nz + 1));
  for (int iz = 0; iz <= nz; iz++) {
    F z = z0 + (z1 - z0) * iz / nz;
    for (int ix = 0; ix <= nx; ix++) {
      F x = x0 + (x1 - x0) * ix / nx;
      V p = {x, seaY, z};
      ras[iz * (nx + 1) + ix] = {project(p), p, 0.f, 1.f, 0.f};
    }
  }
  for (int iz = 0; iz < nz; iz++) {
    for (int ix = 0; ix < nx; ix++) {
      int k = iz * (nx + 1) + ix;
      triLiquid(ras[k], ras[k + 1], ras[k + nx + 2]);
      triLiquid(ras[k], ras[k + nx + 2], ras[k + nx + 1]);
    }
  }
}
