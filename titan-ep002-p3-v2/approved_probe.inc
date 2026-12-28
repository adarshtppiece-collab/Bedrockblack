// Exact approved Part 1 V6 exposed Huygens renderer.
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

