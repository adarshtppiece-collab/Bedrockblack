V skyTop = {3, 5, 10}, skyBot = {7, 8, 12}, hazeCol = {185, 102, 36};
F hazeDensity = 0.0f, hazeHeightScale = 0.0f, exposureGain = 1.0f;
F radarScanX = -10.f, radarActive = 0.0f, sunGlowAmt = 0.0f;
V sunScreenDir = {0, 0.7f, 0.7f};
bool drawSunDisc = false;
V sunDiscDir = {0, 0, -1};
F sunDiscRadius = 0.008f;
bool haloActive = false; V haloCenter{}; F haloRadius = 1.f, haloThick = .06f;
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

// Physically Thin Suspension Cord / Strut Helper (clamps screen-space width to crisp ~1.2px hairline)
void drawThinLine(V a, V b, F worldHalfW, V col, F light = 0.76f, bool visibleHairline = false) {
  V mid = (a + b) * 0.5f;
  F zCam = max(0.25f, (mid - eye).dot(D));
  F pxWorld = (zCam / max(1.f, foc)) * 0.62f;
  F hw = visibleHairline ? max(worldHalfW, pxWorld) : min(worldHalfW, max(pxWorld, 0.0011f));
  V side = (b - a).cross(D).unit() * hw;
  triFlat(px(pos(a - side), light), px(pos(a + side), light), px(pos(b + side), light), col, 3);
  triFlat(px(pos(a - side), light), px(pos(b + side), light), px(pos(b - side), light), col, 3);
}

// High-Resolution Smooth-Shaded 60-deg Blunt Front Heat Shield (96x20, AQ60 silica-fiber tiles + physical stagnation heating)
void drawHeatShield(V center, F scale, F spin, F pitch, F heatGlow, F yawX = 0.f) {
  const int NS = 96, NR = 20;
  static vector<Q> ras;
  ras.resize((NR + 1) * (NS + 1));

  for (int ir = 0; ir <= NR; ir++) {
    F u = F(ir) / NR;
    // Authentic 60-deg coni-spherical nosecap blending smoothly into 2.7m blunt cone + machined rim flange
    F r = (0.012f + 1.245f * u) * scale;
    F y = (-0.49f + 0.515f * powf(u, 1.14f)) * scale;
    F dr = 1.245f, dy = 0.515f * 1.14f * powf(max(0.02f, u), 0.14f);
    for (int j = 0; j <= NS; j++) {
      F th = 2.f * pi * j / NS;
      F c = cosf(th), si = sinf(th);
      V pLoc = {r * c, y, r * si};
      V nLoc = V{dy * c, -dr, dy * si}.unit();
      V wp = rotX(rotZ(rotY(pLoc, spin), pitch), yawX) + center;
      V N  = rotX(rotZ(rotY(nLoc, spin), pitch), yawX).unit();
      V Vdir = (eye - wp).unit();
      if (N.dot(Vdir) < 0) N = N * (-1.f);
      F ndl = max(0.f, N.dot(sun));
      V Hvec = (sun + Vdir).unit();
      F sp = powf(max(0.f, N.dot(Hvec)), 26.f) * 0.22f * (0.25f + 0.75f * ndl);
      F glow = heatGlow * (0.24f + 0.76f * powf(1.f - u, 1.45f));
      ras[ir * (NS + 1) + j] = {project(wp), {u, F(j) / NS, 0}, 0.20f + 0.82f * ndl, sp, glow};
    }
  }
  for (int ir = 0; ir < NR; ir++) {
    F ringSeam = (ir == 5 || ir == 10 || ir == 15) ? 0.90f : 1.0f;
    V tileCol = (ir == NR - 1) ? V{126, 120, 112} : (V{44, 40, 38} * ringSeam);
    for (int j = 0; j < NS; j++) {
      int k00 = ir * (NS + 1) + j, k01 = k00 + 1;
      int k10 = k00 + (NS + 1), k11 = k10 + 1;
      // Subtle AQ60 tile modulation (no harsh zebra stripes!)
      F tileVar = 0.95f + 0.08f * hsh(ir, j / 3);
      V col = tileCol * tileVar;
      triSmooth(ras[k00], ras[k01], ras[k11], col, {255, 226, 192}, {255, 146, 50});
      triSmooth(ras[k00], ras[k11], ras[k10], col, {255, 226, 192}, {255, 146, 50});
    }
  }
}

// High-Resolution Smooth-Shaded Protective Back Cover (96x18, smooth thermal aluminum/white dome + subtle panel seams + mortar cap)
void drawBackCover(V center, F scale, F spin, F pitch, F yawX = 0.f) {
  const int NS = 96, NR = 18;
  static vector<Q> ras;
  ras.resize((NR + 1) * (NS + 1));

  for (int ir = 0; ir <= NR; ir++) {
    F u = F(ir) / NR;
    F r, y, dr, dy;
    if (u < 0.82f) {
      F q = u / 0.82f;
      // Smooth curved-conical protective back shell matching ESA Huygens aeroshell silhouette
      r = (1.245f - 0.81f * powf(q, 0.94f)) * scale;
      y = (0.025f + 0.56f * sinf(q * pi * 0.48f)) * scale;
      dr = -0.81f * 0.94f * powf(max(0.02f, q), -0.06f);
      dy = 0.56f * (pi * 0.48f) * cosf(q * pi * 0.48f);
    } else {
      F q = (u - 0.82f) / 0.18f;
      r = (0.435f * (1.f - 0.97f * q)) * scale;
      y = (0.585f + 0.032f * q) * scale;
      dr = -0.435f; dy = 0.032f;
    }
    for (int j = 0; j <= NS; j++) {
      F th = 2.f * pi * j / NS;
      F c = cosf(th), si = sinf(th);
      // Gentle physical surface corrugation via smooth normal perturbation (ZERO harsh dark stripes!)
      F ribN = (u > 0.08f && u < 0.78f) ? (0.045f * sinf(th * 24.f)) : 0.f;
      V pLoc = {r * c, y, r * si};
      V nLoc = (V{dy * c, -dr, dy * si}.unit() + V{-si * ribN, 0.f, c * ribN}).unit();
      V wp = rotX(rotZ(rotY(pLoc, spin), pitch), yawX) + center;
      V N  = rotX(rotZ(rotY(nLoc, spin), pitch), yawX).unit();
      V Vdir = (eye - wp).unit();
      if (N.dot(Vdir) < 0) N = N * (-1.f);
      F ndl = max(0.f, N.dot(sun));
      V Hvec = (sun + Vdir).unit();
      F sp = powf(max(0.f, N.dot(Hvec)), 34.f) * 0.34f * (0.2f + 0.8f * ndl);
      ras[ir * (NS + 1) + j] = {project(wp), {u, F(j) / NS, 0}, 0.22f + 0.80f * ndl, sp, 0.f};
    }
  }
  for (int ir = 0; ir < NR; ir++) {
    V bandCol = (ir < 2) ? V{142, 134, 120} : ((ir >= 15) ? V{112, 108, 104} : V{196, 190, 178});
    if (ir == 14) bandCol = {152, 146, 138};
    for (int j = 0; j < NS; j++) {
      int k00 = ir * (NS + 1) + j, k01 = k00 + 1;
      int k10 = k00 + (NS + 1), k11 = k10 + 1;
      // Ultra-subtle thermal panel shade variation (4% max, smooth aerospace finish)
      F pVar = (j % 8 == 0) ? 0.95f : (0.98f + 0.03f * hsh(ir / 2, j / 8));
      V col = bandCol * pVar;
      triSmooth(ras[k00], ras[k01], ras[k11], col, {255, 242, 222}, {0, 0, 0});
      triSmooth(ras[k00], ras[k11], ras[k10], col, {255, 242, 222}, {0, 0, 0});
    }
  }
}

// Complete Enclosed Huygens Entry Aeroshell (Heat Shield + Back Cover + Optional Gold Cruise MLI Collar)
void drawEnclosedAeroshell(V center, F scale, F spin, F pitch, F heatGlow, F yawX = 0.f) {
  drawHeatShield(center, scale, spin, pitch, heatGlow, yawX);
  drawBackCover(center, scale, spin, pitch, yawX);
}

// Scientifically Accurate Exposed ESA Huygens Scientific Descent Probe (NASA/ESA reference hardware)
// Features: smooth 72-seg brushed aluminum ribbed sidewalls, flat circular aluminum upper instrument deck,
// concentric structural ring & recessed central mortar canister, 3D cylindrical S-band antennas with ceramic
// hemispherical domes, 3 bridle lugs, 36 perimeter spin vanes, articulated HASI booms, DISR turret, dark anodized base.
void drawHuygensScientificProbe(V center, F scale, F spin, F tiltZ, F tiltX = 0.f) {
  auto xf  = [&](V p) { return rotZ(rotX(rotY(p * scale, spin), tiltX), tiltZ) + center; };
  auto xfN = [&](V n) { return rotZ(rotX(rotY(n, spin), tiltX), tiltZ).unit(); };
  const int NS = 72;

  auto drawSmoothRing = [&](F r0, F y0, F r1, F y1, V baseCol, F metalSpec, bool ribbed) {
    static vector<Q> q0, q1;
    q0.resize(NS + 1); q1.resize(NS + 1);
    F dr = r1 - r0, dy = y1 - y0;
    for (int j = 0; j <= NS; j++) {
      F a = 2.f * pi * j / NS;
      F ca = cosf(a), sa = sinf(a);
      F rOff = ribbed ? (0.016f * powf(fabsf(cosf(a * 18.f)), 3.f)) : 0.f;
      F nRip = ribbed ? (0.18f * sinf(a * 36.f)) : 0.f;
      V nLoc = (V{dy * ca, -dr, dy * sa}.unit() + V{-sa * nRip, 0.f, ca * nRip}).unit();
      V N = xfN(nLoc);
      auto mk = [&](F rr, F yy) -> Q {
        V wp = xf({(rr + rOff) * ca, yy, (rr + rOff) * sa});
        V Vdir = (eye - wp).unit();
        V Nu = (N.dot(Vdir) < 0) ? (N * -1.f) : N;
        F ndl = max(0.f, Nu.dot(sun));
        V Hvec = (sun + Vdir).unit();
        F sp = powf(max(0.f, Nu.dot(Hvec)), 38.f) * metalSpec * (0.25f + 0.75f * ndl);
        return {project(wp), {0, 0, 0}, 0.22f + 0.80f * ndl, sp, 0.f};
      };
      q0[j] = mk(r0, y0);
      q1[j] = mk(r1, y1);
    }
    for (int j = 0; j < NS; j++) {
      // Subtle metallic brushed panel tone (no harsh zebra stripes!)
      F pTone = ribbed ? (0.94f + 0.08f * ((j % 6 == 0) ? -0.6f : 0.4f)) : 1.0f;
      V col = baseCol * pTone;
      triSmooth(q0[j], q0[j + 1], q1[j + 1], col, {248, 240, 224}, {0, 0, 0});
      triSmooth(q0[j], q1[j + 1], q1[j], col, {248, 240, 224}, {0, 0, 0});
    }
  };

  // Helper for 3D cylindrical/domed instrument hardware on the flat upper deck
  auto drawSmallCyl = [&](V baseLoc, F rad, F h, V col, F spec, bool domeTop) {
    const int NC = 16;
    static Q bq[17], tq[17], aq[17];
    for (int j = 0; j <= NC; j++) {
      F a = 2.f * pi * j / NC;
      V nLoc = {cosf(a), 0.15f, sinf(a)};
      V N = xfN(nLoc.unit());
      auto mk = [&](V lp, V Nu) -> Q {
        V wp = xf(lp); V Vdir = (eye - wp).unit();
        if (Nu.dot(Vdir) < 0) Nu = Nu * -1.f;
        F ndl = max(0.f, Nu.dot(sun));
        F sp = powf(max(0.f, Nu.dot((sun + Vdir).unit())), 28.f) * spec * (0.3f + 0.7f * ndl);
        return {project(wp), {0, 0, 0}, 0.24f + 0.78f * ndl, sp, 0.f};
      };
      bq[j] = mk(baseLoc + V{rad * cosf(a), 0.f, rad * sinf(a)}, N);
      tq[j] = mk(baseLoc + V{rad * cosf(a), h,   rad * sinf(a)}, N);
      aq[j] = mk(baseLoc + V{0.f, domeTop ? (h + rad * 0.75f) : h, 0.f}, xfN({0, 1, 0}));
    }
    for (int j = 0; j < NC; j++) {
      triSmooth(bq[j], bq[j + 1], tq[j + 1], col, {250, 244, 232}, {0, 0, 0});
      triSmooth(bq[j], tq[j + 1], tq[j], col, {250, 244, 232}, {0, 0, 0});
      triSmooth(tq[j], tq[j + 1], aq[j], domeTop ? V{228, 224, 214} : (col * 1.06f), {255, 250, 240}, {0, 0, 0});
    }
  };

  // 1. Dark Anodized Lower Experiment Platform & Fore-Dome
  drawSmoothRing(0.02f, -0.22f, 0.46f, -0.19f, {36, 34, 34}, 0.26f, false);
  drawSmoothRing(0.46f, -0.19f, 0.80f, -0.13f, {46, 44, 42}, 0.30f, false);
  drawSmoothRing(0.80f, -0.13f, 0.93f, -0.07f, {64, 60, 56}, 0.36f, false);

  // 2. Machined Aluminum Spin-Vane Collar & Smooth Ribbed Metallic Sidewall Drum
  drawSmoothRing(0.93f, -0.07f, 0.96f,  0.00f, {154, 150, 144}, 0.52f, false);
  drawSmoothRing(0.94f,  0.00f, 0.91f,  0.14f, {170, 166, 158}, 0.54f, true);  // brushed ribbed aluminum sidewall
  drawSmoothRing(0.91f,  0.14f, 0.88f,  0.22f, {186, 144, 62},  0.58f, false); // authentic partial Kapton MLI thermal band
  drawSmoothRing(0.88f,  0.22f, 0.85f,  0.27f, {146, 142, 136}, 0.48f, true);  // upper structural ring

  // 3. Detailed Flat Circular Aluminum Upper Instrument Deck
  drawSmoothRing(0.85f,  0.27f, 0.78f,  0.285f,{122, 118, 112}, 0.42f, false); // beveled deck flange
  drawSmoothRing(0.78f,  0.285f,0.52f,  0.290f,{182, 178, 170}, 0.46f, false); // outer flat aluminum deck
  drawSmoothRing(0.52f,  0.290f,0.34f,  0.285f,{142, 138, 132}, 0.40f, false); // recessed inner bay ring
  drawSmoothRing(0.34f,  0.285f,0.29f,  0.355f,{68, 64, 60},    0.34f, false); // central parachute mortar housing
  drawSmoothRing(0.29f,  0.355f,0.02f,  0.360f,{128, 124, 118}, 0.40f, false); // mortar cap

  // 4. Twin 3D S-Band Telemetry Antennas (cylindrical aluminum mast + white ceramic hemispherical radome — NOT 2D triangles!)
  for (int side = -1; side <= 1; side += 2) {
    drawSmallCyl({0.56f * side, 0.285f, 0.14f * side}, 0.036f, 0.11f, {168, 164, 156}, 0.50f, false);
    drawSmallCyl({0.56f * side, 0.395f, 0.14f * side}, 0.072f, 0.045f, {218, 214, 206}, 0.36f, true);
  }
  // GCMS / ACP Top Deck Cylindrical Instrument Inlets
  drawSmallCyl({-0.16f, 0.285f, -0.54f}, 0.068f, 0.085f, {126, 122, 116}, 0.46f, false);
  drawSmallCyl({ 0.22f, 0.285f, -0.48f}, 0.052f, 0.065f, {182, 142, 62},  0.52f, false);

  // 5. 3 Bridle Mount Lugs on upper deck (120 deg apart)
  for (int k = 0; k < 3; k++) {
    F a = 2.f * pi * k / 3.f;
    drawSmallCyl({0.46f * cosf(a), 0.285f, 0.46f * sinf(a)}, 0.024f, 0.048f, {136, 130, 122}, 0.44f, false);
  }

  // 6. 36 Aerodynamic Spin Vanes around lower perimeter ring
  for (int v = 0; v < 36; v++) {
    F a = 2.f * pi * v / 36.f;
    F ca = cosf(a), sa = sinf(a);
    V b0 = xf({0.95f * ca, -0.045f, 0.95f * sa});
    V b1 = xf({1.06f * ca, -0.018f, 1.06f * sa});
    V b2 = xf({1.06f * ca - 0.026f * sa,  0.024f, 1.06f * sa + 0.026f * ca});
    V b3 = xf({0.95f * ca - 0.026f * sa,  0.004f, 0.95f * sa + 0.026f * ca});
    triFlat(px(pos(b0), 0.74f), px(pos(b1), 0.74f), px(pos(b2), 0.74f), {168, 162, 152}, 3);
    triFlat(px(pos(b0), 0.74f), px(pos(b2), 0.74f), px(pos(b3), 0.74f), {168, 162, 152}, 3);
  }

  // 7. Two Articulated HASI Atmospheric Sensor Booms + DISR Optical Sensor Turret
  for (int b = -1; b <= 1; b += 2) {
    V p0 = xf({0.89f * b, 0.02f, 0.08f});
    V p1 = xf({1.34f * b, -0.05f, 0.12f});
    drawThinLine(p0, p1, 0.015f * scale, {162, 156, 148}, 0.80f);
    V t0 = xf({1.34f * b, -0.09f, 0.06f}), t1 = xf({1.34f * b, -0.09f, 0.18f}), t2 = xf({1.34f * b, -0.01f, 0.12f});
    triFlat(px(pos(t0), 0.82f), px(pos(t1), 0.82f), px(pos(t2), 0.82f), {194, 168, 108}, 3);
  }
  drawSmallCyl({0.0f, 0.00f, 0.92f}, 0.075f, 0.09f, {48, 50, 56}, 0.42f, false);
}

void drawHuygensDescentModule(V center, F scale, F spin, F tiltZ, F tiltX = 0.f) {
  drawHuygensScientificProbe(center, scale, spin, tiltZ, tiltX);
}

// Small 2.6m Pilot Parachute (deploys first to pull rear back cover off!)
void drawPilotParachute(V coverTop, F radius, F openFrac, F swayX) {
  if (openFrac <= 0.01f) return;
  F r = radius * (0.20f + 0.80f * openFrac), h = radius * 0.55f * openFrac;
  V apex = coverTop + rotZ({0, radius * 2.3f * (0.12f + 0.88f * openFrac), 0}, swayX);
  const int NS = 24, NR = 6;
  auto cPt = [&](int ir, int j) {
    F u = F(ir) / NR, phi = u * (pi * 0.50f), th = 2.f * pi * j / NS;
    return apex + rotZ({r * sinf(phi) * cosf(th), -h * (1.f - cosf(phi)), r * sinf(phi) * sinf(th)}, swayX);
  };
  for (int ir = 0; ir < NR; ir++) {
    for (int j = 0; j < NS; j++) {
      V col = (j % 2 == 0) ? V{224, 214, 198} : V{198, 114, 52};
      V p00 = cPt(ir, j), p01 = cPt(ir, j + 1), p10 = cPt(ir + 1, j), p11 = cPt(ir + 1, j + 1);
      triFlat(px(pos(p00), 0.74f), px(pos(p01), 0.74f), px(pos(p11), 0.74f), col, 3);
      triFlat(px(pos(p00), 0.74f), px(pos(p11), 0.74f), px(pos(p10), 0.74f), col, 3);
    }
  }
  for (int j = 0; j < NS; j += 4) drawThinLine(coverTop, cPt(NR, j), 0.0020f, {174, 158, 137}, 0.75f, true);
}

// Rebuilt Deformable Disk-Gap-Band Parachute (8.3m Main OR 3.0m Stabilizer) with THIN cords.
// When detached == true, the swivel & shroud lines separate cleanly upward with the discarded canopy (no cords attached to probe!).
void drawDeformableParachute(V probeCenter, F probeScale, F probeSpin, F probeTiltZ, F probeTiltX,
                             F radius, F openFrac, F swayX, F swayZ, F gustAmp,
                             bool isStabilizer = false, bool detached = false) {
  if (openFrac <= 0.01f) return;
  auto deckPt = [&](V p) { return rotZ(rotX(rotY(p * probeScale, probeSpin), probeTiltX), probeTiltZ) + probeCenter; };
  V deckCenter = deckPt({0, 0.34f, 0});
  F r = radius * (0.16f + 0.84f * openFrac), h = radius * 0.62f * openFrac;
  F riserLen = radius * (isStabilizer ? 2.10f : 1.78f) * (0.45f + 0.55f * openFrac);
  V swivel = deckCenter + rotZ(rotX(V{0, radius * 0.44f, 0}, swayZ * 0.75f), swayX * 0.75f);
  V apex   = deckCenter + rotZ(rotX(V{0, riserLen, 0}, swayZ), swayX);

  const int NS = 48, NR = 14;
  auto cPt = [&](int ir, int j) {
    F u = F(ir) / NR, phi = u * (pi * 0.52f), th = 2.f * pi * j / NS;
    F goreBillow = 1.f + 0.068f * fabsf(sinf(th * 8.f)) * sinf(u * pi);
    F wave = 1.f + gustAmp * (0.13f * sinf(th * 2.f - T * 5.0f + u * 3.f) + 0.07f * cosf(th * 3.f + T * 7.4f)) * u;
    F breathe = 1.f + 0.038f * sinf(T * 2.8f + u * 2.0f) * (0.35f + gustAmp);
    F rr = r * sinf(phi) * goreBillow * wave * breathe;
    F yy = -h * (1.f - cosf(phi)) * (1.f + 0.06f * gustAmp * sinf(T * 4.8f + th));
    return apex + rotZ(rotX({rr * cosf(th), yy, rr * sinf(th)}, swayZ * 1.15f), swayX * 1.15f);
  };

  for (int ir = 0; ir < NR; ir++) {
    if (ir == 9) continue; // Authentic Huygens Disk-Gap-Band vent gap
    for (int j = 0; j < NS; j++) {
      V col = isStabilizer
        ? (((j % 4 < 2) ? V{224, 212, 194} : V{186, 118, 56}) * (ir == 0 ? 0.80f : 1.0f))
        : (((j % 4 < 2) ? V{230, 216, 194} : V{204, 102, 36}) * (ir == 0 ? 0.78f : 1.0f));
      V p00 = cPt(ir, j), p01 = cPt(ir, j + 1), p10 = cPt(ir + 1, j), p11 = cPt(ir + 1, j + 1);
      auto shade = [&](int rr, int kk, V p) {
        int j0 = (kk + NS - 1) % NS, j1 = (kk + 1) % NS;
        V N = (cPt(rr, j1) - cPt(rr, j0)).cross(cPt(min(NR, rr + 1), kk) - cPt(max(0, rr - 1), kk)).unit();
        if (rr == 0) N = V{0, 1, 0};
        if (N.dot(eye - p) < 0) N = N * -1.f;
        F nd = N.dot(sun);
        return px(pos(p), 0.36f + 0.62f * max(0.f, nd) + 0.22f * max(0.f, -nd));
      };
      triFlat(shade(ir, j, p00), shade(ir, j + 1, p01), shade(ir + 1, j + 1, p11), col, 3);
      triFlat(shade(ir, j, p00), shade(ir + 1, j + 1, p11), shade(ir + 1, j, p10), col, 3);
    }
  }

  // Only draw 3-point bridle risers to probe deck lugs while actively attached!
  if (!detached) {
    for (int k = 0; k < 3; k++) {
      F a = 2.f * pi * k / 3.f;
      V lug = deckPt({0.46f * cosf(a), 0.32f, 0.46f * sinf(a)});
      drawThinLine(lug, swivel, 0.0028f, {172, 158, 140}, 0.78f);
    }
  }
  for (int j = 0; j < NS; j += 3) {
    V rim = cPt(NR, j);
    F bow = (0.022f + 0.09f * gustAmp) * sinf(T * 5.4f + j * 0.7f);
    V mid = (swivel + rim) * 0.5f + V{bow, 0.f, bow * 0.4f};
    drawThinLine(swivel, mid, 0.0020f, {176, 160, 140}, 0.74f);
    drawThinLine(mid, rim, 0.0020f, {176, 160, 140}, 0.74f);
  }
}

// Continuous Touchdown-to-Ground Stabilizer Parachute Collapse (smoothly interpolates from upright inflated canopy at collapse=0 to terrain-draped fabric at collapse=1 — ZERO instant pop!)
void drawContinuousCollapseParachute(V probeCenter, F probeScale, F probeSpin, F probeTiltZ, F collapseFrac) {
  auto deckPt = [&](V p) { return rotZ(rotY(p * probeScale, probeSpin), probeTiltZ) + probeCenter; };
  F c = sat(collapseFrac);
  F cTilt = s(0.f, 0.75f, c);
  F cFlat = s(0.35f, 1.0f, c);

  V deckC = deckPt({0, 0.34f, 0});
  V swUp  = deckC + V{0, 0.42f, 0};
  F swGx  = probeCenter.x - 0.82f, swGz = probeCenter.z - 0.38f;
  V swGnd = {swGx, adiriHeight(swGx, swGz) + 0.035f, swGz};
  V swivel = mix(swUp, swGnd, cTilt);

  V apexUp  = deckC + V{0, 2.02f, 0};
  F restX = probeCenter.x - 1.85f, restZ = probeCenter.z - 0.85f;
  V apexGnd = {restX, adiriHeight(restX, restZ) + 0.14f, restZ};
  V apex    = mix(apexUp, apexGnd, cTilt);

  const int NS = 32, NR = 9;
  auto cPt = [&](int ir, int j) {
    F u = F(ir) / NR, th = 2.f * pi * j / NS;
    // Upright inflated stabilizer canopy point
    F phi = u * (pi * 0.52f);
    F rUp = 0.96f * sinf(phi);
    F yUp = -0.60f * (1.f - cosf(phi));
    V pAir = apex + rotZ({rUp * cosf(th), yUp, rUp * sinf(th)}, 1.25f * cTilt);
    // Terrain-draped deflated canopy point conforming smoothly to adiriHeight(x, z)
    F radG = (0.04f + 0.90f * u) * (0.86f + 0.22f * sinf(th * 3.f + 1.1f));
    F gx = restX + radG * cosf(th) * 1.12f;
    F gz = restZ + radG * sinf(th) * 0.74f;
    F gy = adiriHeight(gx, gz) + max(0.015f, 0.11f * (1.f - u * 0.72f) + 0.035f * sinf(th * 6.f + u * 4.f));
    V pGnd = {gx, gy, gz};
    V p = mix(pAir, pGnd, cFlat);
    // Never allow fabric to sink below terrain
    p.y = max(p.y, adiriHeight(p.x, p.z) + 0.012f);
    return p;
  };

  for (int ir = 0; ir < NR; ir++) {
    for (int j = 0; j < NS; j++) {
      V col = ((j % 4 < 2) ? V{210, 194, 172} : V{176, 104, 48}) * (0.80f + 0.20f * (1.f - F(ir) / NR));
      V p00 = cPt(ir, j), p01 = cPt(ir, j + 1), p10 = cPt(ir + 1, j), p11 = cPt(ir + 1, j + 1);
      triFlat(px(pos(p00), 0.70f), px(pos(p01), 0.70f), px(pos(p11), 0.70f), col, 3);
      triFlat(px(pos(p00), 0.70f), px(pos(p11), 0.70f), px(pos(p10), 0.70f), col, 3);
    }
  }
  for (int k = 0; k < 3; k++) {
    F a = 2.f * pi * k / 3.f;
    V lug = deckPt({0.46f * cosf(a), 0.32f, 0.46f * sinf(a)});
    V mid = (lug + swivel) * 0.5f;
    mid.y = max(adiriHeight(mid.x, mid.z) + 0.02f, mid.y - 0.10f * cFlat);
    drawThinLine(lug, mid, 0.0024f, {170, 154, 136}, 0.74f);
    drawThinLine(mid, swivel, 0.0024f, {170, 154, 136}, 0.74f);
  }
  for (int j = 0; j < NS; j += 4) {
    V rim = cPt(NR, j);
    V mid = (swivel + rim) * 0.5f;
    mid.y = max(adiriHeight(mid.x, mid.z) + 0.018f, mid.y - 0.06f * cFlat);
    drawThinLine(swivel, mid, 0.0018f, {168, 152, 134}, 0.70f);
    drawThinLine(mid, rim, 0.0018f, {168, 152, 134}, 0.70f);
  }
}

void drawCloudLayer(F yPlane, F driftX, F driftZ, V col, F baseAlpha) {
  cloudActive = true;
  cloudAltOff = yPlane;
  cloudDriftX = driftX;
  cloudDriftZ = driftZ;
  cloudCol = col;
  cloudAlpha = max(cloudAlpha, baseAlpha);
}

void drawPbrTerrain(F x0, F x1, F z0, F z1, int nx, int nz, int mode) {
  static vector<V> pts; static vector<Q> ras;
  int cnt = (nx + 1) * (nz + 1);
  pts.resize(cnt); ras.resize(cnt);
  F halfSpanX = 0.5f * (x1 - x0);
  for (int iz = 0; iz <= nz; iz++) {
    F z = z0 + (z1 - z0) * iz / nz;
    F cx = (mode == 2) ? canyonCenter(z) : 0.5f * (x0 + x1);
    for (int ix = 0; ix <= nx; ix++) {
      F u = F(ix) / nx * 2.f - 1.f;
      F x = (mode == 2) ? (cx + (0.24f * u + 0.76f * u * u * u) * halfSpanX) : (x0 + (x1 - x0) * ix / nx);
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
