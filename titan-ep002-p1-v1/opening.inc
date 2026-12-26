V skyTop = {3, 5, 10}, skyBot = {7, 8, 12}, hazeCol = {185, 102, 36};
F hazeDensity = 0.0f, hazeHeightScale = 0.0f, exposureGain = 1.0f;
F radarScanX = -10.f, radarActive = 0.0f, sunGlowAmt = 0.0f;
V sunScreenDir = {0, 0.7f, 0.7f};
bool drawSunDisc = false;
V sunDiscDir = {0, 0, -1};
F sunDiscRadius = 0.008f;
bool cloudActive = false;
F cloudDriftX = 0.f, cloudDriftZ = 0.f, cloudAltOff = 0.f, cloudAlpha = 0.f;
V cloudCol = {180, 96, 34};

// Real NASA Saturn Rings (512 radial RGBA samples from saturn_rings_radial.png + accurate planetary shadow)
void drawSaturnRings(V center, F rIn, F rOut, F tiltX, F tiltZ, F satRadius) {
  const int NSEG = 112, NRAD = 44;
  for (int ir = 0; ir < NRAD; ir++) {
    F f0 = F(ir) / NRAD, f1 = F(ir + 1) / NRAD, fm = 0.5f * (f0 + f1);
    V col; F alpha = 0.f;
    saturnRings->sample(fm, col, alpha);
    if (alpha < 0.03f) continue;
    F r0 = rIn + (rOut - rIn) * f0, r1 = rIn + (rOut - rIn) * f1;
    for (int j = 0; j < NSEG; j++) {
      F a0 = 2.f * pi * j / NSEG, a1 = 2.f * pi * (j + 1) / NSEG;
      auto pt = [&](F rr, F aa) {
        V p = {rr * cosf(aa), 0, rr * sinf(aa)};
        return rotZ(rotX(p, tiltX), tiltZ) + center;
      };
      V p00 = pt(r0, a0), p01 = pt(r0, a1), p10 = pt(r1, a0), p11 = pt(r1, a1);
      V mid = (p00 + p11) * 0.5f - center;
      // Accurate cylindrical planetary shadow cast by oblate Saturn onto the rings
      F projSun = mid.dot(sun);
      F shad = 1.0f;
      if (projSun < 0.f) {
        V perp = mid - sun * projSun;
        F distAxis = sqrtf(perp.x * perp.x + (perp.y / 0.902f) * (perp.y / 0.902f) + perp.z * perp.z);
        shad = s(satRadius * 0.96f, satRadius * 1.03f, distAxis);
        shad = 0.06f + 0.94f * shad;
      }
      V shadedCol = col * (0.94f * shad);
      triAlpha(px(pos(p00), 1.f), px(pos(p01), 1.f), px(pos(p11), 1.f), shadedCol, alpha * 0.92f);
      triAlpha(px(pos(p00), 1.f), px(pos(p11), 1.f), px(pos(p10), 1.f), shadedCol, alpha * 0.92f);
    }
  }
}

// High-Resolution Smooth-Shaded 60-deg Blunt Front Heat Shield (72x16, AQ60 tiles + smooth plasma ablation glow)
void drawHeatShield(V center, F scale, F spin, F pitch, F heatGlow) {
  const int NS = 72, NR = 16;
  static vector<V> pts, nrms;
  static vector<Q> ras;
  int cnt = (NR + 1) * (NS + 1);
  pts.resize(cnt); nrms.resize(cnt); ras.resize(cnt);

  for (int ir = 0; ir <= NR; ir++) {
    F u = F(ir) / NR;
    // Authentic 60-deg coni-spherical nosecap blending smoothly into blunt cone
    F r = (0.015f + 1.24f * u) * scale;
    F y = (-0.48f + 0.50f * powf(u, 1.12f)) * scale;
    // Smooth analytical outward normal on cone/nosecap
    F dr = 1.24f;
    F dy = 0.50f * 1.12f * powf(max(0.02f, u), 0.12f);
    for (int j = 0; j <= NS; j++) {
      F th = 2.f * pi * j / NS;
      F c = cosf(th), si = sinf(th);
      V pLoc = {r * c, y, r * si};
      V nLoc = V{dy * c, -dr, dy * si}.unit();
      int k = ir * (NS + 1) + j;
      pts[k] = rotZ(rotY(pLoc, spin), pitch) + center;
      nrms[k] = rotZ(rotY(nLoc, spin), pitch).unit();
      V N = nrms[k];
      V Vdir = (eye - pts[k]).unit();
      if (N.dot(Vdir) < 0) N = N * (-1.f);
      F ndl = max(0.f, N.dot(sun));
      V Hvec = (sun + Vdir).unit();
      F sp = powf(max(0.f, N.dot(Hvec)), 22.f) * 0.22f * (0.25f + 0.75f * ndl);
      F glow = heatGlow * (0.42f + 0.58f * (1.f - u * 0.85f));
      ras[k] = {project(pts[k]), {u, F(j) / NS, 0}, 0.22f + 0.82f * ndl, sp, glow};
    }
  }
  for (int ir = 0; ir < NR; ir++) {
    F seam = (ir == 4 || ir == 9 || ir == 14) ? 0.86f : 1.0f;
    V tileCol = V{44, 40, 38} * seam;
    for (int j = 0; j < NS; j++) {
      int k00 = ir * (NS + 1) + j, k01 = k00 + 1;
      int k10 = k00 + (NS + 1), k11 = k10 + 1;
      triSmooth(ras[k00], ras[k01], ras[k11], tileCol, {255, 225, 190}, {255, 162, 62});
      triSmooth(ras[k00], ras[k11], ras[k10], tileCol, {255, 225, 190}, {255, 162, 62});
    }
  }
}

// High-Resolution Smooth-Shaded Conical Aluminum/Thermal Back Cover (72x12)
void drawBackCover(V center, F scale, F spin, F pitch) {
  const int NS = 72, NR = 12;
  static vector<Q> ras;
  int cnt = (NR + 1) * (NS + 1);
  ras.resize(cnt);

  for (int ir = 0; ir <= NR; ir++) {
    F u = F(ir) / NR;
    F r = (1.22f * (1.f - 0.68f * u)) * scale;
    F y = (0.03f + 0.70f * u) * scale;
    F dr = -1.22f * 0.68f, dy = 0.70f;
    for (int j = 0; j <= NS; j++) {
      F th = 2.f * pi * j / NS;
      F c = cosf(th), si = sinf(th);
      V wp = rotZ(rotY({r * c, y, r * si}, spin), pitch) + center;
      V N = rotZ(rotY(V{dy * c, -dr, dy * si}.unit(), spin), pitch).unit();
      V Vdir = (eye - wp).unit();
      if (N.dot(Vdir) < 0) N = N * (-1.f);
      F ndl = max(0.f, N.dot(sun));
      V Hvec = (sun + Vdir).unit();
      F sp = powf(max(0.f, N.dot(Hvec)), 34.f) * 0.34f * (0.2f + 0.8f * ndl);
      ras[ir * (NS + 1) + j] = {project(wp), {u, F(j) / NS, 0}, 0.24f + 0.80f * ndl, sp, 0.f};
    }
  }
  for (int ir = 0; ir < NR; ir++) {
    V bandCol = (ir < 2) ? V{176, 148, 98} : ((ir == NR - 1) ? V{138, 134, 128} : V{210, 204, 196});
    for (int j = 0; j < NS; j++) {
      int k00 = ir * (NS + 1) + j, k01 = k00 + 1;
      int k10 = k00 + (NS + 1), k11 = k10 + 1;
      V col = (j % 12 == 0) ? (bandCol * 0.91f) : bandCol;
      triSmooth(ras[k00], ras[k01], ras[k11], col, {255, 240, 215}, {0, 0, 0});
      triSmooth(ras[k00], ras[k11], ras[k10], col, {255, 240, 215}, {0, 0, 0});
    }
  }
}

// Smooth-Shaded High-Resolution Multi-Part Huygens Descent Module (64-segment smooth normals, Kapton MLI, anodized lower hull, 24 beveled spin vanes, HASI booms & DISR turret)
void drawHuygensDescentModule(V center, F scale, F spin, F tiltZ, F tiltX = 0.f) {
  auto xf = [&](V p) { return rotZ(rotX(rotY(p * scale, spin), tiltX), tiltZ) + center; };
  auto xfN = [&](V n) { return rotZ(rotX(rotY(n, spin), tiltX), tiltZ).unit(); };
  const int NS = 64;

  auto drawSmoothBand = [&](F r0, F y0, F r1, F y1, V baseCol, F metalSpec, bool kaptonCrinkle) {
    static vector<Q> q0, q1;
    q0.resize(NS + 1); q1.resize(NS + 1);
    F dr = r1 - r0, dy = y1 - y0;
    for (int j = 0; j <= NS; j++) {
      F a = 2.f * pi * j / NS;
      F ca = cosf(a), sa = sinf(a);
      V nLoc = V{dy * ca, -dr, dy * sa}.unit();
      if (kaptonCrinkle) {
        // Subtle smooth foil crinkle perturbation without flat faceting
        F cr = 0.14f * sinf(a * 11.f + y0 * 18.f) + 0.08f * cosf(a * 23.f - y1 * 12.f);
        nLoc = (nLoc + V{-sa * cr, cr * 0.4f, ca * cr}).unit();
      }
      V N = xfN(nLoc);
      auto makeQ = [&](F rr, F yy) -> Q {
        V wp = xf({rr * ca, yy, rr * sa});
        V Vdir = (eye - wp).unit();
        V Nuse = (N.dot(Vdir) < 0) ? (N * -1.f) : N;
        F ndl = max(0.f, Nuse.dot(sun));
        V Hvec = (sun + Vdir).unit();
        F sp = powf(max(0.f, Nuse.dot(Hvec)), kaptonCrinkle ? 18.f : 32.f) * metalSpec * (0.25f + 0.75f * ndl);
        return {project(wp), {0, 0, 0}, 0.22f + 0.82f * ndl, sp, 0.f};
      };
      q0[j] = makeQ(r0, y0);
      q1[j] = makeQ(r1, y1);
    }
    V specTint = kaptonCrinkle ? V{255, 222, 138} : V{245, 232, 210};
    for (int j = 0; j < NS; j++) {
      triSmooth(q0[j], q0[j + 1], q1[j + 1], baseCol, specTint, {0, 0, 0});
      triSmooth(q0[j], q1[j + 1], q1[j], baseCol, specTint, {0, 0, 0});
    }
  };

  // Smooth lower dark anodized thermal fore-dome & instrument bay
  drawSmoothBand(0.01f, -0.25f, 0.42f, -0.23f, {44, 40, 38}, 0.28f, false);
  drawSmoothBand(0.42f, -0.23f, 0.72f, -0.17f, {54, 49, 46}, 0.30f, false);
  drawSmoothBand(0.72f, -0.17f, 0.90f, -0.09f, {68, 62, 58}, 0.34f, false);
  // Machined aluminum perimeter spin-vane collar
  drawSmoothBand(0.90f, -0.09f, 0.97f,  0.02f, {154, 150, 144}, 0.48f, false);
  // Smooth multi-band crinkled gold Kapton MLI thermal blanket dome
  drawSmoothBand(0.94f,  0.02f, 0.86f,  0.15f, {212, 160, 56}, 0.72f, true);
  drawSmoothBand(0.86f,  0.15f, 0.72f,  0.29f, {204, 152, 50}, 0.70f, true);
  drawSmoothBand(0.72f,  0.29f, 0.54f,  0.39f, {192, 142, 46}, 0.65f, true);
  // Upper dark composite top deck & parachute mortar housing
  drawSmoothBand(0.54f,  0.39f, 0.24f,  0.46f, {56, 52, 50}, 0.30f, false);
  drawSmoothBand(0.24f,  0.46f, 0.01f,  0.48f, {124, 118, 110}, 0.38f, false);

  // 24 Angled Aerodynamic Spin Vanes around perimeter collar
  for (int v = 0; v < 24; v++) {
    F a = 2.f * pi * v / 24.f;
    F ca = cosf(a), sa = sinf(a);
    V b0 = xf({0.95f * ca, -0.05f, 0.95f * sa});
    V b1 = xf({1.08f * ca, -0.01f, 1.08f * sa});
    V b2 = xf({1.08f * ca - 0.035f * sa,  0.045f, 1.08f * sa + 0.035f * ca});
    V b3 = xf({0.95f * ca - 0.035f * sa,  0.015f, 0.95f * sa + 0.035f * ca});
    V vc = {166, 160, 150};
    triFlat(px(pos(b0), 0.74f), px(pos(b1), 0.74f), px(pos(b2), 0.74f), vc, 3);
    triFlat(px(pos(b0), 0.74f), px(pos(b2), 0.74f), px(pos(b3), 0.74f), vc, 3);
  }

  // Two Articulated HASI Atmospheric Sensor Booms + DISR Optical Head
  for (int b = -1; b <= 1; b += 2) {
    V p0 = xf({0.86f * b, 0.01f, 0.10f});
    V p1 = xf({1.28f * b, -0.07f, 0.14f});
    V sd = (p1 - p0).cross(D).unit() * (0.016f * scale);
    V bc = {152, 146, 138};
    triFlat(px(pos(p0 - sd), 0.78f), px(pos(p0 + sd), 0.78f), px(pos(p1 + sd), 0.78f), bc, 3);
    triFlat(px(pos(p0 - sd), 0.78f), px(pos(p1 + sd), 0.78f), px(pos(p1 - sd), 0.78f), bc, 3);
  }
  V d0 = xf({0.0f, -0.05f, 0.88f}), d1 = xf({0.0f, -0.12f, 1.04f});
  V ds = (d1 - d0).cross(D).unit() * (0.062f * scale);
  triFlat(px(pos(d0 - ds), 0.65f), px(pos(d0 + ds), 0.65f), px(pos(d1 + ds), 0.65f), {36, 38, 44}, 3);
  triFlat(px(pos(d0 - ds), 0.65f), px(pos(d1 + ds), 0.65f), px(pos(d1 - ds), 0.65f), {36, 38, 44}, 3);
}

// Rebuilt Deformable 32-Gore Disk-Gap-Band Parachute (curved dome, vent gap, wind-driven ripples, swivel & 3-point bridle)
void drawDeformableParachute(V probeTop, F radius, F openFrac, F swayX, F swayZ, F gustAmp) {
  if (openFrac <= 0.01f) return;
  F r = radius * (0.16f + 0.84f * openFrac), h = radius * 0.64f * openFrac;
  F riserLen = radius * (1.72f + 0.32f * openFrac);
  V swivel = probeTop + rotZ(rotX(V{0, radius * 0.42f, 0}, swayZ * 0.7f), swayX * 0.7f);
  V apex = probeTop + rotZ(rotX(V{0, riserLen, 0}, swayZ), swayX);

  const int NS = 32, NR = 8;
  auto cPt = [&](int ir, int j) {
    F u = F(ir) / NR, phi = u * (pi * 0.52f), th = 2.f * pi * j / NS;
    F goreBillow = 1.f + 0.072f * fabsf(sinf(th * 8.f)) * sinf(u * pi);
    F wave = 1.f + gustAmp * (0.14f * sinf(th * 2.f - T * 5.2f + u * 3.f) + 0.08f * cosf(th * 3.f + T * 7.8f)) * u;
    F breathe = 1.f + 0.045f * sinf(T * 2.9f + u * 2.2f) * (0.35f + gustAmp);
    F rr = r * sinf(phi) * goreBillow * wave * breathe;
    F yy = -h * (1.f - cosf(phi)) * (1.f + 0.07f * gustAmp * sinf(T * 5.0f + th));
    return apex + rotZ(rotX({rr * cosf(th), yy, rr * sinf(th)}, swayZ * 1.18f), swayX * 1.18f);
  };

  for (int ir = 0; ir < NR; ir++) {
    if (ir == 5) continue; // Authentic Huygens Disk-Gap-Band vent gap
    for (int j = 0; j < NS; j++) {
      V col = ((j % 4 < 2) ? V{228, 214, 192} : V{204, 102, 36}) * (ir == 0 ? 0.78f : 1.0f);
      V p00 = cPt(ir, j), p01 = cPt(ir, j + 1), p10 = cPt(ir + 1, j), p11 = cPt(ir + 1, j + 1);
      V N = (p01 - p00).cross(p10 - p00).unit();
      if (N.dot((eye - p00).unit()) < 0) N = N * (-1.f);
      F ndl = max(0.f, N.dot(sun));
      F backLit = 0.28f * max(0.f, -(N.dot(sun)));
      F l = 0.30f + 0.66f * ndl + backLit;
      triFlat(px(pos(p00), l), px(pos(p01), l), px(pos(p11), l), col, 3);
      triFlat(px(pos(p00), l), px(pos(p11), l), px(pos(p10), l), col, 3);
    }
  }

  // 3-point bridle risers from probe deck to swivel
  for (int k = 0; k < 3; k++) {
    F a = 2.f * pi * k / 3.f + T * 0.25f;
    V b0 = probeTop + V{0.32f * cosf(a), -0.05f, 0.32f * sinf(a)};
    V s0 = (swivel - b0).cross(D).unit() * 0.013f;
    triFlat(px(pos(b0 - s0), 0.78f), px(pos(b0 + s0), 0.78f), px(pos(swivel + s0), 0.78f), {164, 150, 132}, 3);
    triFlat(px(pos(b0 - s0), 0.78f), px(pos(swivel + s0), 0.78f), px(pos(swivel - s0), 0.78f), {164, 150, 132}, 3);
  }
  // 16 suspension shroud lines from swivel to canopy rim with dynamic wind-tension catenary bow
  for (int j = 0; j < NS; j += 2) {
    V rim = cPt(NR, j);
    F bow = (0.04f + 0.14f * gustAmp) * sinf(T * 5.8f + j * 0.7f);
    V mid = (swivel + rim) * 0.5f + V{bow, 0.f, bow * 0.4f};
    V s1 = (mid - swivel).cross(D).unit() * 0.009f, s2 = (rim - mid).cross(D).unit() * 0.009f;
    V col = {174, 154, 130};
    triFlat(px(pos(swivel - s1), 0.72f), px(pos(swivel + s1), 0.72f), px(pos(mid + s1), 0.72f), col, 3);
    triFlat(px(pos(swivel - s1), 0.72f), px(pos(mid + s1), 0.72f), px(pos(mid - s1), 0.72f), col, 3);
    triFlat(px(pos(mid - s2), 0.72f), px(pos(mid + s2), 0.72f), px(pos(rim + s2), 0.72f), col, 3);
    triFlat(px(pos(mid - s2), 0.72f), px(pos(rim + s2), 0.72f), px(pos(rim - s2), 0.72f), col, 3);
  }
}

// Volumetric per-pixel cloud strata configured via globals (rendered smoothly in develop() — zero blocky quads!)
void drawCloudLayer(F yPlane, F driftX, F driftZ, V col, F baseAlpha) {
  cloudActive = true;
  cloudAltOff = yPlane;
  cloudDriftX = driftX;
  cloudDriftZ = driftZ;
  cloudCol = col;
  cloudAlpha = max(cloudAlpha, baseAlpha);
}

// High-Resolution Per-Pixel PBR Terrain Patch (with adaptive non-linear X-grid for Vid Flumina canyon walls!)
void drawPbrTerrain(F x0, F x1, F z0, F z1, int nx, int nz, int mode) {
  static vector<V> pts; static vector<Q> ras;
  int cnt = (nx + 1) * (nz + 1);
  pts.resize(cnt); ras.resize(cnt);
  F halfSpanX = 0.5f * (x1 - x0);
  for (int iz = 0; iz <= nz; iz++) {
    F z = z0 + (z1 - z0) * iz / nz;
    F cx = (mode == 2) ? canyonCenter(z) : 0.5f * (x0 + x1);
    for (int ix = 0; ix <= nx; ix++) {
      F u = F(ix) / nx * 2.f - 1.f; // -1..1
      F x;
      if (mode == 2) {
        // Non-linear cubic-blended X distribution: packs high mesh density onto steep inner canyon walls & jagged shorelines!
        F uWarp = 0.24f * u + 0.76f * (u * u * u);
        x = cx + uWarp * halfSpanX;
      } else {
        x = x0 + (x1 - x0) * ix / nx;
      }
      F y = (mode == 0) ? adiriHeight(x, z) : (mode == 1 ? duneHeight(x, z) : canyonHeight(x, z));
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
      if (mode == 2 && pts[k].y < -0.05f && pts[k1].y < -0.05f && pts[k2].y < -0.05f && pts[k3].y < -0.05f) continue;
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
