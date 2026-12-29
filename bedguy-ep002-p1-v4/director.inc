// BEDGUY EP002 Part 1 V4 — Geometry, Physics & Realism Correction
// Historically verified 1973 USACE Low Sill south upstream inflow wing-wall failure (67 ft) + emergency stone dike,
// domain-warped continuous riverbanks (zero polygonal trenches or rectangular edges), reflective multi-wave water.

V cement = rgb(0xc0b9ad), darkConc = rgb(0x827d70), steel = rgb(0x41535c), rust = rgb(0x9a502c), mud = rgb(0x73563c), riprap = rgb(0x6e685c);

// =========================================================================
// 1. OLD RIVER LOW SILL STRUCTURE (11 GATES, ZERO Z-FIGHTING, 1973 VS 1960s)
// =========================================================================
void gates(int count = 11, F gap = 13.4112f, F lift = 2.0f, bool is1973 = true) {
  F step = gap + 2.2f; int n = count; F halfSpan = step * n * 0.5f;
  // Submerged concrete sill slab, upstream inflow apron, downstream stilling basin & baffle blocks
  box({0, -5.2f, 0}, {step * n + 6.f, 2.4f, 24.f}, darkConc, 0, 0, 0.0f);
  box({0, -5.8f, 24.f}, {step * n + 4.f, 1.8f, 28.f}, darkConc, 0, 0, 0.0f);
  for (int i = 0; i < n; i++) {
    F cx = (i - n * 0.5f + 0.5f) * step;
    for (F ox : {-3.6f, 0.f, 3.6f}) box({cx + ox, -4.1f, 26.f}, {1.6f, 2.2f, 2.0f}, darkConc, 0, 0, 0.0f);
  }
  for (int i = 0; i <= n; i++) {
    F x = (i - n * 0.5f) * step;
    F build = s(493.68f + i * 0.49f, 496.8f + i * 0.49f, t);
    if (t >= 493.68f && t < 502.96f && build < 0.001f) continue;
    // Non-overlapping pier shaft (top y=13.1), pier cap (y=13.7, h=1.2), hoist housing (y=15.9, h=3.2)
    box({x, 4.0f, 0}, {2.4f, 18.2f, 16.4f}, cement, 0, 0, 0.0f);
    box({x, 3.0f, -9.8f}, {1.65f, 16.0f, 3.2f}, darkConc, 0, 0, 0.0f);
    box({x, 2.2f,  9.8f}, {1.75f, 14.6f, 3.0f}, darkConc, 0, 0, 0.0f);
    box({x, 13.7f, 0}, {2.9f, 1.2f, 17.6f}, cement, 0);
    box({x, 15.9f, -1.2f}, {2.2f, 3.2f, 3.2f}, steel, 2);
    if (i == n) break;
    F gx = x + step * 0.5f;
    box({gx, lift + 2.8f, 0}, {gap, 13.5f, 1.1f}, steel, 2, 0, 0.0f);
    for (int j = 0; j < 6; j++) box({gx, lift - 2.8f + j * 2.1f, 0.65f}, {gap, 0.34f, 0.55f}, rgb(0x647478), 2);
    for (int j : {-1, 1}) box({gx + j * gap * 0.38f, 10.5f, 0.9f}, {0.22f, 11.5f, 0.22f}, rust, 2);
    box({gx, 12.6f, 4.2f}, {step, 1.2f, 6.6f}, cement, 0);
    box({gx, 13.38f, 1.5f}, {step, 0.32f, 0.32f}, steel, 2);
    box({gx, 13.38f, 6.8f}, {step, 0.32f, 0.32f}, steel, 2);
    for (int j = 0; j < 6; j++) box({gx + (j - 2.5f) * step / 6.f, 13.95f, 7.3f}, {0.10f, 1.45f, 0.10f}, steel, 2);
    box({gx, 14.65f, 7.3f}, {step, 0.14f, 0.14f}, rust, 2);
  }
  F craneX = is1973 ? -24.f : 18.f;
  box({craneX, 18.4f, 3.8f}, {11.5f, 4.6f, 5.4f}, rgb(0xc4942f), 2);
  for (F ox : {-4.8f, 4.8f}) for (F oz : {1.6f, 6.0f}) box({craneX + ox, 15.2f, oz}, {0.75f, 3.6f, 0.75f}, steel, 2);

  // Heavy concrete abutments anchoring both ends into the embankments
  for (int side : {-1, 1}) {
    box({side * (halfSpan + 3.4f), 4.8f, 0.f}, {6.8f, 19.8f, 22.f}, cement, 0, 0, 0.0f);
    groundShadows.push_back({side * (halfSpan + 4.f), 0.f, 14.f, 0.35f});
  }
  // Downstream (outflow, z > 0) concrete training walls (intact in 1973)
  for (int side : {-1, 1}) {
    box({side * (halfSpan + 1.4f), 4.5f, 20.f}, {2.4f, 19.0f, 18.f}, cement, 0, 0, 0.0f);
  }
}

void embankments(F halfChanW, bool cypressBanks = true) {
  waterMinX = -halfChanW; waterMaxX = halfChanW;
  for (int side : {-1, 1}) {
    for (int j = -23; j < 23; j++) {
      F z0 = j * 20.f, z1 = (j + 1) * 20.f;
      F warp0 = 3.6f * (fbm(side * 2.1f, z0 * 0.018f) - 0.5f), warp1 = 3.6f * (fbm(side * 2.1f, z1 * 0.018f) - 0.5f);
      F flare0 = 1.f + 0.20f * s(25.f, 165.f, fabsf(z0)), flare1 = 1.f + 0.20f * s(25.f, 165.f, fabsf(z1));
      F xIn0 = side * (halfChanW * flare0 - 2.2f + warp0), xIn1 = side * (halfChanW * flare1 - 2.2f + warp1);
      F xMid0 = side * (halfChanW * flare0 + 8.f + warp0), xMid1 = side * (halfChanW * flare1 + 8.f + warp1);
      F xTop0 = side * (halfChanW * flare0 + 20.f + warp0), xTop1 = side * (halfChanW * flare1 + 20.f + warp1);
      F xOut0 = side * (halfChanW * flare0 + 620.f), xOut1 = side * (halfChanW * flare1 + 620.f);
      F hCrest0 = 10.2f + 1.2f * fbm(xTop0 * 0.028f, z0 * 0.028f), hCrest1 = 10.2f + 1.2f * fbm(xTop1 * 0.028f, z1 * 0.028f);
      int slopeMat = (fabsf(z0) < 95.f) ? 3 : 1;
      V slopeCol = (fabsf(z0) < 95.f) ? riprap : mud;
      // Two-segment curved embankment slope (natural shoreline shelf -> upper riprap/levee slope -> flat floodplain)
      quad({xIn0, -6.5f, z0}, {xMid0, 3.2f, z0}, {xMid1, 3.2f, z1}, {xIn1, -6.5f, z1}, slopeCol, slopeMat, 0.0f);
      quad({xMid0, 3.2f, z0}, {xTop0, hCrest0, z0}, {xTop1, hCrest1, z1}, {xMid1, 3.2f, z1}, slopeCol, slopeMat, 0.0f);
      quad({xTop0, hCrest0, z0}, {xOut0, 5.2f, z0}, {xOut1, 5.2f, z1}, {xTop1, hCrest1, z1}, rgb(0x546432), 4, -999.f, true);
    }
    if (cypressBanks) {
      for (int k = 0; k < 28; k++) {
        F z = -280.f + k * 21.f + (hsh(k, side + 5) - 0.5f) * 14.f;
        if (fabsf(z) < 48.f) continue;
        if (side == 1 && z > -115.f && z < 115.f && fabsf(eye.x) > 30.f) continue;
        F x = side * (halfChanW + 26.f + hsh(k, side + 17) * 72.f), sz = 14.f + 11.f * hsh(k, side + 29);
        groundShadows.push_back({x, z, sz * 0.32f, 0.36f});
        obj("bald", {x, 7.2f, z}, sz, hsh(k, 41) * 6.28f);
      }
    }
  }
}

void section() {
  F q = (t < 9.f) ? s(3.38f, 9.0f, t) : s(17.28f, 29.5f, t);
  underwaterBg = true;
  cam({14.f - 9.f * q, -10.f, 74.f}, {0, -16.f, 0}, 1.02f);
  box({0, -2.5f, 0}, {58.f, 3.2f, 20.f}, cement, 0);
  box({0,  1.2f, -4.f}, {56.f, 4.2f, 12.f}, darkConc, 0);
  for (int i = -5; i <= 5; i++) {
    F x = i * 4.6f;
    box({x, -17.716f, 5.5f}, {0.56f, 27.432f, 0.56f}, steel, 2);
    box({x, -17.716f, 5.82f}, {0.78f, 27.432f, 0.14f}, rust, 2);
  }
  auto scourY = [&](F a) { return -4.0f - 15.24f * q * s(28.f, 4.f, fabsf(a)) * (0.94f + 0.06f * fbm(a * 0.25f, 0.5f)); };
  for (int i = -75; i < 75; i++) {
    F x0 = i * 0.65f, x1 = (i + 1) * 0.65f, y0 = scourY(x0), y1 = scourY(x1);
    quad({x0, y0, -8.f}, {x1, y1, -8.f}, {x1, y1, 8.f}, {x0, y0, 8.f}, mud, 1);
    F ly0 = y0, ly1 = y1;
    for (int k = 0; k < 4; k++) {
      F low = -20.f - 6.f * k;
      V stratCol = (k == 0) ? rgb(0x7c5a3e) : ((k == 1) ? rgb(0x634832) : ((k == 2) ? rgb(0x886948) : rgb(0x4f3b2a)));
      quad({x0, ly0, 8.f}, {x1, ly1, 8.f}, {x1, low, 8.f}, {x0, low, 8.f}, stratCol, k == 0 ? 1 : 3);
      ly0 = ly1 = low;
    }
  }
  for (int i = 0; i < 380; i++) {
    F ph = fmodf(hsh(i, 7) + t * 0.22f, 1.f), x = -26.f + ph * 52.f;
    F y = -4.2f - hsh(i, 1) * 14.5f * q * s(27.f, 4.f, fabsf(x)) + 0.8f * sinf(ph * 12.f + i);
    V sp = proj({x, y, 9.2f}); if (sp.z < 0.5f) continue;
    cairo_set_source_rgba(cr, 0.82, 0.70, 0.52, 0.42);
    cairo_arc(cr, sp.x, sp.y, max(1.0f, 2.2f * W / 1920.f), 0, 2 * pi); cairo_fill(cr);
  }
  if (t >= 24.15f) { F x = 14.f; line({x, -4.f, 10.f}, {x, -31.432f, 10.f}); for (F y : {-4.f, -31.432f}) line({x - 1.2f, y, 10.f}, {x + 1.2f, y, 10.f}); tag("90 ft", {19.5f, -18.f, 10.f}, 50.f); }
  if (t >= 28.94f) { line({-11.f, -4.f, 10.f}, {-11.f, -19.24f, 10.f}); tag("~50 ft", {-16.5f, -12.f, 10.f}, 48.f); }
}

// Historically verified 1973 South Upstream Inflow Guide Wing Wall (67 ft = 20.42 m) fracture, gravity topple & emergency stone dike!
void drawInflowWingWalls(bool damaged, F failU, F dikeBuild) {
  // North upstream inflow wing wall (x = -86, z = -11..-41): remains intact!
  box({-86.f, 5.2f, -26.f}, {2.6f, 20.42f, 30.f}, cement, 0, 0, 3.4f);

  if (!damaged) {
    // Intact 67-ft south upstream inflow guide wing wall (pre-failure / 1960s)
    box({86.f, 5.2f, -26.f}, {2.6f, 20.42f, 30.f}, cement, 0, 0, 3.4f);
    return;
  }

  // Documented April 1973 failure: eddy scour undermines the south upstream wing wall;
  // it fractures into 3 massive heavy reinforced-concrete monolith sections that tilt & topple into the scour pit!
  // Gravity-accelerated topple curve (slow yield -> heavy accelerating fall -> hard stop resting on riverbed)
  F fOuter = powf(sat(failU * 1.15f), 2.2f);            // Outer monolith (z=-35) undermined first, topples into scour pit
  F fMid   = powf(sat((failU - 0.14f) / 0.86f), 2.1f);  // Middle monolith (z=-25) fractures & tilts heavily inward
  F fInner = powf(sat((failU - 0.35f) / 0.65f), 1.8f);  // Inner monolith (z=-15) cracks & settles slightly at abutment

  // Monolith 1 (inner, near abutment): cracks & settles 1.2 m, slight 9 deg lean
  boxRot({86.f - 1.2f * fInner, 5.2f - 1.4f * fInner, -15.5f}, {2.6f, 20.42f, 9.6f}, cement, 0, 0.04f * fInner, 0.f, 0.16f * fInner, 3.4f);

  // Monolith 2 (middle, 67-ft tall block): fractures away & leans 44 deg inward into the eddy, base sunk into scour pit!
  F midAng = 0.78f * fMid;
  boxRot({86.f - 7.8f * sinf(midAng), -3.5f + 8.8f * cosf(midAng) - 2.2f * fMid, -25.8f}, {2.6f, 20.42f, 10.0f}, darkConc, 0, 0.10f * fMid, -0.08f * fMid, midAng, 3.4f);

  // Monolith 3 (outermost): loses all support, topples 74 deg into the 50-ft scour hole and comes to rest partially submerged!
  F outAng = 1.30f * fOuter;
  boxRot({86.f - 11.2f * sinf(outAng), -4.5f + 9.4f * cosf(outAng) - 3.6f * fOuter, -36.4f}, {2.6f, 20.42f, 10.2f}, darkConc, 0, -0.14f * fOuter, 0.12f * fOuter, outAng, 3.4f);

  // Grounded emergency stone dike & sloped rock dump ramp built from south embankment into the eddy (t >= 35.89s!)
  if (dikeBuild > 0.01f) {
    // Continuous sloped stone ramp extending from south levee (x=104) down into the scour hole (x=68, z=-28)
    F reachX = mix(102.f, 70.f, dikeBuild);
    for (int k = 0; k < 6; k++) {
      F u0 = k / 6.f, u1 = (k + 1) / 6.f;
      F x0 = mix(104.f, reachX, u0), x1 = mix(104.f, reachX, u1);
      F h0 = mix(8.8f, 1.6f, u0), h1 = mix(8.8f, 1.6f, u1);
      F w0 = mix(12.f, 16.f, u0), w1 = mix(12.f, 16.f, u1);
      // Top surface & front/back sloped faces of emergency stone dike
      quad({x0, h0, -26.f - w0}, {x1, h1, -26.f - w1}, {x1, h1, -26.f + w1}, {x0, h0, -26.f + w0}, riprap, 3, 3.4f);
      quad({x0, h0, -26.f - w0}, {x1, h1, -26.f - w1}, {x1, -6.f, -26.f - w1 - 8.f}, {x0, -6.f, -26.f - w0 - 8.f}, riprap, 3, 3.4f);
      quad({x0, h0, -26.f + w0}, {x1, h1, -26.f + w1}, {x1, -6.f, -26.f + w1 + 8.f}, {x0, -6.f, -26.f + w0 + 8.f}, riprap, 3, 3.4f);
    }
    // Heavy riprap boulders grounded along the active dumping nose of the stone dike (rolling DOWN the slope, NEVER floating in sky!)
    for (int j = 0; j < 75; j++) {
      F spawn = hsh(j, 11) * 0.85f;
      if (dikeBuild < spawn) continue;
      F rollU = sat((dikeBuild - spawn) * 3.5f);
      F bx = mix(100.f, reachX - 2.f + (hsh(j, 13) - 0.5f) * 8.f, rollU);
      F bz = -26.f + (hsh(j, 15) - 0.5f) * 20.f;
      F by = mix(9.2f, 1.2f + hsh(j, 17) * 2.2f, rollU);
      F br = 0.85f + hsh(j, 19) * 1.15f;
      boxRot({bx, by, bz}, {br * 1.2f, br * 0.8f, br}, riprap, 3, hsh(j, 21) * 3.f, hsh(j, 23) * 3.f, hsh(j, 25) * 3.f, 3.4f);
    }
  }
}

void facility() {
  if ((t >= 3.38f && t < 8.88f) || (t >= 17.28f && t < 30.32f)) { section(); return; }
  bool is1973 = (t < 53.36f) || (t >= 577.56f);
  bool wallDamage = (t >= 30.32f && t < 53.36f);
  bool wallShot   = (t >= 30.32f && t < 42.16f);
  bool over       = (t >= 508.72f && t < 515.28f);
  bool lock       = (t >= 515.28f && t < 521.64f);
  F end = s(577.56f, 582.88f, t);

  if (is1973) { haze = rgb(0x98a6ac); skyZenith = rgb(0x2d4356); sunDir = V{-0.52f, 0.46f, 0.72f}.unit(); exposureGain = 0.98f; }
  if (t < 3.38f) cam({-28.f + t * 5.f, 7.f, 84.f - t * 5.f}, {0, 4.f, 0});
  else if (t < 17.28f) cam({-92.f + 11.f * (t - 9.f), 36.f + 5.f * (t - 9.f), 178.f}, {0, 2.f, 0}, 0.76f);
  else if (wallShot) {
    // Camera on UPSTREAM INFLOW side framing the 11 gates + swirling eddy + 67-ft south inflow wing wall collapse + emergency stone dike!
    F pan = s(30.32f, 42.16f, t);
    cam({mix(26.f, 38.f, pan), mix(24.f, 30.f, pan), mix(-78.f, -86.f, pan)}, {mix(82.f, 74.f, pan), 3.5f, -22.f}, 0.90f);
  }
  else if (t < 55.f) {
    // Aircraft pullback from upstream side so persistent collapsed wing wall & emergency stone dike remain clearly visible!
    F u = s(42.16f, 53.36f, t);
    cam({mix(45.f, -85.f, u), mix(48.f, 142.f, u), mix(-105.f, -215.f, u)}, {12.f, 0, -10.f}, 0.74f);
  }
  else if (over) cam({-340.f + (t - 508.f) * 48.f, 122.f, 440.f}, {0, 0, 0}, 0.68f);
  else if (lock) cam({46.f, 42.f, 118.f}, {0, 1.f, 0}, 0.90f);
  else if (t >= 577.56f) cam({-86.f + 35.f * end, 38.f - 28.f * end, 168.f - 78.f * end}, {0, 4.f, 0}, 0.88f);
  else if (t >= 544.74f) cam({66.f, 14.f, 14.f}, {0, 2.f, 0}, 1.05f);
  else cam({-74.f + 44.f * s(493.f, 508.f, t) + 38.f * s(521.f, 545.f, t), 44.f, 132.f - 64.f * s(522.f, 544.f, t)}, {0, 2.f, 0}, 0.86f);

  if (lock) {
    F u = t - 515.28f, shipZ = 28.f - u * 5.8f;
    for (int i : {-1, 1}) { box({i * 22.f, 2.5f, 0}, {9.f, 14.f, 230.f}, cement, 0, 0, 0.0f); box({i * 9.5f, 2.5f, -76.f}, {19.f, 11.f, 2.2f}, steel, 2, 0, 0.0f); }
    embankments(26.5f, true);
    drawSteamer({0, -1.35f + 0.08f * sinf(t * 2.1f), shipZ}, 40.f, -pi * 0.5f, t * 2.4f, 0.012f * sinf(t * 1.4f), 0.006f * cosf(t * 1.8f));
    wakes.push_back({0.f, shipZ, 0.f, -1.f, 40.f, 12.f, 5.8f, true});
    water(false, 0.f, 0.f, -1.f); return;
  }
  if (t >= 544.74f && t < 561.55f) {
    F head = 1.2f + 4.8f * s(545.0f, 556.5f, t);
    box({0, -15.f, 0}, {16.f, 18.f, 130.f}, mud, 1); box({0, -5.8f, 0}, {11.f, 2.4f, 112.f}, cement, 0);
    box({0, 5.2f, 0}, {9.5f, 11.5f, 1.2f}, steel, 2);
    box({0, (head - 5.f) * 0.5f, -29.f}, {9.2f, head + 5.f, 56.f}, rgb(0x524533), -1);
    box({0, -2.5f, 29.f}, {9.2f, 5.f, 56.f}, rgb(0x42382b), -1);
    for (int j = 0; j < 110; j++) {
      F u = fmodf(hsh(j, 2) + t * (0.30f + 0.08f * head), 1.f), z = mix(-54.f, 54.f, u);
      F y = (z < 0.f) ? mix(-4.2f, head - 0.6f, hsh(j, 3)) * s(2.f, -22.f, z) - 3.2f * s(-22.f, 2.f, z) : (-3.2f + 2.8f * hsh(j, 3) * s(0.f, 30.f, z));
      box({4.8f, y, z}, {0.14f, 0.14f, 1.3f + 0.25f * head}, rgb(0xd4cbb8), -1);
    }
    if (t > 549.f) { line({5.2f, 0.f, -6.f}, {5.2f, head, -6.f}); tag("Δh", {5.2f, head + 2.2f, -6.f}, 54.f); }
    return;
  }
  if (over) { gates(73, 8.f, 3.5f, false); embankments(374.f, true); water(false, 2.f, 0.f); if (t >= 511.12f) title("73 bays", 0.5f, 0.89f, 56.f); return; }

  F gLift = is1973 ? 3.2f : (2.0f + 3.0f * s(524.f, 536.f, t));
  waterHeadDrop = is1973 ? 3.4f : (1.5f + 1.8f * s(524.f, 536.f, t));
  embankments(88.f, true);
  gates(11, 13.4112f, gLift, is1973);

  F failU = wallDamage ? s(33.4f, 35.89f, t) : 0.f;
  F dikeU = wallDamage ? s(35.89f, 41.80f, t) : 0.f;
  drawInflowWingWalls(wallDamage, failU, dikeU);
  if (wallDamage) { eddyX = 72.f; eddyZ = -26.f; eddyRad = 28.f; eddyStr = 0.85f + 0.35f * sinf(failU * pi); }

  speed = 7.2f; water(true, gLift, 0.f, 1.f);
  if (t >= 1.12f && t < 3.38f) title("1973", 0.5f, 0.87f, 76.f);
  if (t >= 31.8f && t < 34.4f) { line({88, 15.4f, -34}, {88, -4.8f, -34}); tag("67 ft south inflow wing wall", {68, 17.5f, -34}, 42.f); }
  if (t >= 504.32f && t < 508.72f) { line({-6.7056f, 16, 7}, {6.7056f, 16, 7}); tag("44 ft", {0, 19.5f, 7}, 48.f); }
}

void grains() {
  F q = s(120.71f, 133.52f, t); underwaterBg = true;
  cam({16.f - 12.f * q, 7.5f, 44.f}, {0, -1.5f, 0}, 0.90f);
  const int NX = 64, NZ = 20; static V bedG[NX + 1][NZ + 1];
  for (int ix = 0; ix <= NX; ix++) {
    F x = mix(-48.f, 48.f, ix / F(NX));
    F mouthBar = 3.8f * expf(-sq((x + 10.f) / 14.f)) * q, prodelta = 1.6f * expf(-sq((x - 14.f) / 22.f)) * q;
    for (int iz = 0; iz <= NZ; iz++) {
      F z = mix(-18.f, 16.f, iz / F(NZ));
      bedG[ix][iz] = {x, -6.8f + mouthBar + prodelta + 0.42f * fbm(x * 0.14f, z * 0.16f) + 0.14f * sinf(x * 0.7f + z * 0.3f) - 0.04f * fabsf(z), z};
    }
  }
  for (int ix = 1; ix <= NX; ix++)
    for (int iz = 1; iz <= NZ; iz++)
      quad(bedG[ix - 1][iz - 1], bedG[ix][iz - 1], bedG[ix][iz], bedG[ix - 1][iz], mix(rgb(0x6e543b), rgb(0x9a7d58), s(-18.f, 18.f, bedG[ix][iz].x) * 0.45f + 0.25f), 1);
  for (int j = 0; j < 780; j++) {
    bool coarse = (j < 240); F f = fmodf(hsh(j, 3) + t * (coarse ? 0.095f : 0.135f), 1.f);
    F x = mix(-42.f, coarse ? 12.f : 44.f, f), z = mix(-10.f, 12.f, hsh(j, 1));
    F bedY = -6.5f + (3.8f * expf(-sq((x + 10.f) / 14.f)) + 1.6f * expf(-sq((x - 14.f) / 22.f))) * q;
    F y = max(bedY + 0.12f, 6.5f + hsh(j, 6) * 5.5f - (coarse ? 17.5f : 4.2f) * f * f + 0.45f * sinf(t * 2.f + j));
    V p = proj({x, y, z}); if (p.z < 0.5f) continue;
    F rad = (coarse ? (1.8f + 2.2f * hsh(j, 4)) : (0.9f + 1.3f * hsh(j, 4))) * (W / 1920.f) * (32.f / max(8.f, p.z));
    V gc = coarse ? rgb(0xd8b17b) : rgb(0xb49d7a);
    cairo_set_source_rgba(cr, gc.x / 255., gc.y / 255., gc.z / 255., coarse ? 0.82f : 0.42f);
    cairo_arc(cr, p.x, p.y, rad, 0, 2 * pi); cairo_fill(cr);
  }
}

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

// SECTION 2 & 3 FIX: Smooth domain-warped S-curve natural riverbanks (NO vertical trench cut into a thick green polygon!)
void carveFlow(const Path& a, F w, F spd, F progress = 1.f) {
  if (w < 0.25f || progress < 0.01f) return;
  int steps = max(1, int(480 * progress));
  for (int k = 1; k <= steps; k++) {
    F u = k / 480.f; V p = pathAt(a, u), dir = (pathAt(a, min(1.f, u + 0.008f)) - p).unit();
    int i = int((p.x + 210.f) * 0.5f), j = int((p.z + 210.f) * 0.5f), r = int(w * 0.7f) + 9;
    for (int x = max(0, i - r); x <= min(N, i + r); x++)
      for (int z = max(0, j - r); z <= min(N, j + r); z++) {
        F wx = 2.f * x - 210.f, wz = 2.f * z - 210.f;
        // Organic scalloped riverbank jitter (natural point bars & coves!)
        F bankJitter = (fbm(wx * 0.055f + 1.3f, wz * 0.055f - 2.1f) - 0.5f) * 4.5f;
        F d = sqrtf(sq(wx - p.x) + sq(wz - p.z)) + bankJitter;
        // Gentle S-curve depression: shallow margin -> deep thalweg (max depth ~3.8, smooth banks!)
        F frac = s(w + 7.5f, max(0.5f, w * 0.25f), d);
        F cVal = frac * 4.4f;
        if (cVal > cuts[x][z]) {
          cuts[x][z] = cVal;
          chanDepth[x][z] = s(0.15f, 0.92f, frac);
          flowX[x][z] = dir.x; flowZ[x][z] = dir.z; flowSpd[x][z] = spd;
        }
      }
  }
}

void landscape() {
  land = true; useFlowField = true;
  bool region = (t < 109.54f || t >= 403.2f), delta = (t >= 133.52f && t < 158.0f) || (t >= 212.96f && t < 238.88f);
  bool loop = (t >= 238.88f && t < 328.84f), levees = (t >= 158.0f && t < 180.81f), avuls = (t >= 180.81f && t < 212.96f), ghost = (t >= 109.54f && t < 120.71f);
  F a = 0, b = 0; Path upX, downY, downZ, red, cutP, topLoop, lowLoop, sMiss, sAtch;
  memset(cuts, 0, sizeof cuts); memset(flowSpd, 0, sizeof flowSpd); memset(chanDepth, 0, sizeof chanDepth);

  if (t >= 561.55f) {
    F u = s(561.55f, 577.56f, t); waterY = 1.6f * u; haze = rgb(0x9ea8aa); skyZenith = rgb(0x3a4f61);
    upX = curve({{-94,0,-215},{-56,0,-118},{-40,0,-32},{-8,0,-4},{-27,0,41},{-14,0,90},{-37,0,125},{7,0,213}});
    red = curve({{219,0,-135},{137,0,-96},{97,0,-108},{61,0,-54},{-8,0,-4}});
    carveFlow(upX, 12.f, 5.2f); carveFlow(red, 9.5f, 5.8f);
    cam({-12.f + 16.f * u, 212.f - 78.f * s(568, 577, t), 124.f - 18.f * u}, {-5, 0, 82.f * s(571, 577, t)}, 0.76f);
  } else if (region) {
    waterGulfZ = 52.f; plumeSpread = 0.70f;
    upX   = curve({{12,0,-215},{6,0,-135},{18,0,-87},{42,0,-69},{31,0,-40},{58,0,-15},{46,0,16},{75,0,40},{102,0,31},{126,0,41},{142,0,77},{187,0,125}});
    downZ = curve({{-34,0,-87},{-42,0,-53},{-65,0,-29},{-53,0,2},{-29,0,29},{-32,0,67},{-56,0,94}});
    red   = curve({{-215,0,-175},{-132,0,-157},{-89,0,-117},{-34,0,-87}});
    cutP  = curve({{18,0,-87},{-7,0,-81},{-34,0,-87}});
    a = (t < 109.f) ? s(88.f, 99.f, t) : 1.f;
    carveFlow(upX, 9.5f, 3.8f); carveFlow(downZ, 5.5f + 3.2f * a, 4.6f); carveFlow(red, 6.2f, 4.0f);
    carveFlow(cutP, 4.8f - 4.4f * s(486.96f, 491.5f, t), 5.2f);
    if (t >= 82.0f && t < 95.0f) {
      F u = s(82.0f, 95.0f, t);
      cam({mix(25.f, 65.f, u), mix(185.f, 118.f, u), mix(110.f, 68.f, u)}, {mix(18.f, 82.f, u), 0, mix(-10.f, 22.f, u)}, 0.85f);
    } else if (t >= 460.0f && t < 493.68f) {
      F u = s(460.0f, 493.68f, t);
      cam({mix(-40.f, 24.f, u), mix(260.f, 295.f, u), mix(142.f, 134.f, u)}, {mix(-18.f, 8.f, u), 0, -14.f}, 0.86f);
    } else {
      F u = s(53.f, 82.f, t);
      cam({mix(-24.f, 22.f, u), mix(318.f, 246.f, u), mix(162.f, 132.f, u)}, {10, 0, -8}, 0.88f);
    }
  } else if (loop) {
    upX     = curve({{55,0,-220},{82,0,-110},{55,0,-24}});
    topLoop = curve({{55,0,-24},{36,0,-48},{-6,0,-60},{-52,0,-54},{-88,0,-30},{-99,0,6}});
    lowLoop = curve({{-99,0,6},{-84,0,38},{-44,0,54},{4,0,56},{38,0,44},{55,0,24}});
    cutP    = curve({{55,0,-24},{55,0,24}});
    red     = curve({{-222,0,-78},{-145,0,-57},{-99,0,6}});
    sMiss   = curve({{55,0,24},{95,0,100},{43,0,225}});
    sAtch   = curve({{-99,0,6},{-107,0,94},{-145,0,215}});
    a = s(292.0f, 301.0f, t); b = s(306.67f, 311.68f, t);
    carveFlow(upX, 12.f, 4.4f); carveFlow(topLoop, 12.f - 10.8f * b, 4.2f * (1.f - b));
    carveFlow(lowLoop, 12.f - 3.5f * a, (t < 292.f) ? 4.0f : ((t >= 325.08f) ? -4.8f : 4.8f));
    carveFlow(red, 9.5f, 3.6f); carveFlow(cutP, 2.8f + 9.4f * a, 6.2f, s(288.62f, 292.77f, t));
    carveFlow(sMiss, 12.f, 4.4f); carveFlow(sAtch, 8.0f, 4.6f);
    F u = s(239.f, 328.f, t); cam({mix(-28.f, 18.f, u), mix(236.f, 188.f, s(243, 272, t)), mix(120.f, 102.f, u)}, {-6, 0, 2}, 0.78f);
  } else if (delta) {
    a = (t < 158.f) ? s(133.5f, 157.f, t) : (1.f - s(219.f, 236.f, t)); b = s(227.f, 238.8f, t);
    waterGulfZ = -25.f; plumeSpread = (t < 158.f) ? (0.48f + 0.52f * a) : (0.28f + 0.72f * b);
    upX   = curve({{0,0,-214},{6,0,-90},{0,0,-42},{10,0,-13},{44,0,24},{48,0,92}});
    downZ = curve({{0,0,-42},{-17,0,-4},{-46,0,40},{-92,0,88}});
    carveFlow(upX, 9.f + 4.f * a, 4.2f); carveFlow(downZ, 5.5f + 6.f * b, 4.4f);
    cam({44.f - 58.f * a, 86.f + 68.f * a, 146.f}, {0, 0, -8}, 0.76f);
  } else {
    upX   = curve({{-64,0,-212},{-58,0,-102},{-10,0,-39}});
    downY = curve({{-10,0,-39},{-30,0,46},{-81,0,85},{-49,0,210}});
    downZ = curve({{-10,0,-39},{32,0,-12},{60,0,50},{37,0,107},{46,0,220}});
    F capture = avuls ? s(185.0f, 209.0f, t) : 0.f;
    carveFlow(upX, 16.5f, 4.8f);
    carveFlow(downY, 15.8f - 8.2f * capture, 4.8f * (1.f - 0.58f * capture));
    carveFlow(downZ, 3.2f + 11.2f * capture, 2.2f + 4.5f * capture, avuls ? s(180.81f, 192.5f, t) : 0.f);
    if (ghost) { haze = rgb(0xcfc8b4); skyZenith = rgb(0x527285); F u = s(109.5f, 120.7f, t); cam({mix(-98.f, -52.f, u), 34.f, mix(106.f, 78.f, u)}, {-10, 0, -34}, 0.70f); }
    else if (levees) { waterY = 1.4f * s(165.8f, 170.5f, t) * (1.f - s(171.8f, 176.5f, t)); cam({92.f - 2.f * (t - 158.f), 26.f + 1.8f * (t - 158.f), 88.f}, {-26, 0, -22}, 0.80f); }
    else cam({mix(18.f, 52.f, capture), mix(164.f, 205.f, capture), 118.f}, {0, 0, 2}, 0.74f);
  }

  for (int i = 0; i <= N; i++) {
    for (int j = 0; j <= N; j++) {
      F x = i * 2.f - 210.f, z = j * 2.f - 210.f, n = fbm(x * 0.024f, z * 0.024f);
      // Naturally flat low-lying Louisiana floodplain (y = 0.65..1.55m, NEVER a thick polygon slab!)
      F marshDip = (cuts[i][j] < 0.25f) ? (s(0.66f, 0.86f, fbm(x * 0.030f + 4.1f, z * 0.030f - 2.7f)) * 1.9f) : 0.f;
      F y = 0.75f + 0.95f * n - cuts[i][j] - marshDip;
      if (region && t < 561.f) y -= 8.0f * s(42.f, 78.f, z - x * 0.10f + 22.f * n - 12.f - 44.f * s(56.f, 145.f, x));
      if (delta) { F reach = max(-58.f + 126.f * a * s(112.f, 10.f, fabsf(x - 22.f)), -58.f + 128.f * b * s(92.f, 16.f, fabsf(x + 68.f))); y = min(y, (reach - z) * 0.10f + (n - 0.55f) * 2.6f); }
      if (ghost) y = -0.35f + 1.45f * s(0.5f, 2.2f, cuts[i][j]) * s(4.2f, 2.2f, cuts[i][j]) + n * 0.8f;
      else if (levees || avuls) y += 1.25f * s(0.15f, 1.4f, cuts[i][j]) * s(3.2f, 1.4f, cuts[i][j]) * (0.35f + 0.65f * (levees ? s(168.f, 178.f, t) : 1.0f));
      grid[i][j] = {x, y, z};
      // Smooth wide horizon skirt (extends to ~±950 so ZERO rectangular world edge ever appears!)
      if (fabsf(x) > 186.f) grid[i][j].x = x + (x > 0 ? 1 : -1) * sq(fabsf(x) - 186.f) * 1.35f;
      if (fabsf(z) > 186.f) grid[i][j].z = z + (z > 0 ? 1 : -1) * sq(fabsf(z) - 186.f) * 1.35f;
      if (!i || !j) continue;
      // Natural shallow wet sand/mud margin (y = 0..0.42) blending smoothly into lush floodplain marsh/vegetation
      V bankCol = ghost ? rgb(0x4c5d34) : rgb(0x8a7052);
      V m = mix(mix(rgb(0x3f4e2c), rgb(0x7c8149), n), bankCol, s(0.58f, -0.05f, y));
      quad(grid[i - 1][j - 1], grid[i][j - 1], grid[i][j], grid[i - 1][j], m, ghost ? 4 : ((y < 0.32f) ? 1 : 4), 0.0f);
    }
  }
  for (int k = 0; k < 64; k++) {
    int gi = 14 + int(hsh(k, 81) * (N - 28)), gj = 14 + int(hsh(k, 83) * (N - 28));
    V gp = grid[gi][gj]; if (gp.y < 0.68f) continue;
    F vegScale = delta ? s(141.5f, 146.5f, t) : 1.0f; if (vegScale < 0.08f) continue;
    obj("bald", {gp.x, gp.y - 0.12f, gp.z}, (4.4f + 3.6f * hsh(k, 87)) * vegScale, hsh(k, 89) * 6.28f);
  }
  water(false, 0.f, 0.f, 1.f);

  if (loop && t < 288.f) {
    F bf = fmodf(0.15f + (t - 238.88f) * 0.016f, 0.96f);
    V bp = (bf < 0.5f) ? pathAt(topLoop, bf * 2.f) : pathAt(lowLoop, (bf - 0.5f) * 2.f);
    V bn = (bf < 0.5f) ? pathAt(topLoop, min(1.f, bf * 2.f + 0.03f)) : pathAt(lowLoop, min(1.f, (bf - 0.5f) * 2.f + 0.03f));
    V bd = (bn - bp).unit();
    drawSteamer({bp.x, -0.55f, bp.z}, 16.f, atan2f(bd.x, bd.z) - pi * 0.5f, t * 2.8f);
  }

  if (t >= 568.63f && t < 575.f) { tag("Ohio River", {82, 8, -66}, 42.f); tag("Mississippi", {-80, 9, -46}, 42.f); }
  else if (region) {
    if (t < 88.f) {
      if (t >= 67.7f && t < 75.5f) tag("315 mi", {97, 6, -9}, 54.f);
      if (t >= 74.2f && t < 82.0f) tag("142 mi", {-96, 6, 10}, 54.f);
      if (t >= 83.72f) tag("Baton Rouge", {90, 9, -45}, 40.f);
      if (t >= 84.57f) tag("New Orleans", {117, 10, 28}, 40.f);
    }
    if ((t >= 408.13f && t < 419.f) || (t >= 472.81f && t < 486.5f)) {
      title("1950", 0.5f, 0.12f, 56.f);
      if (t < 430.f ? t >= 410.15f : t >= 476.4f) tag("30%", {-104, 10, 10}, 62.f);
      if (t < 430.f ? t >= 415.53f : t >= 473.78f) tag("70%", {105, 10, -17}, 62.f);
    }
    if (t >= 453.43f && t < 464.f) title(t < 462.86f ? "1953" : "1954", 0.5f, 0.87f, 62.f);
    if (t >= 478.f && t < 486.5f) tag("Red River", {-110, 10, -115}, 42.f);
  } else if (loop) {
    if (t >= 246.59f && t < 252.5f) tag("Turnbull's Bend", {-21, 5, 5}, 46.f);
    if (t >= 253.f && t < 265.f) tag("Red River", {-135, 10, -81}, 42.f);
    if (t >= 260.f && t < 265.f) tag("Atchafalaya", {-109, 9, 99}, 42.f);
    if (t >= 283.18f && t < 291.f) title("1831", 0.5f, 0.88f, 60.f);
    if (t >= 319.91f) tag("Old River", {-14, 9, 85}, 46.f);
  }
}

void waterfront() {
  bool logs = (t >= 328.84f && t < 364.88f), boat = (t >= 270.0f && t < 283.18f), port = (t >= 419.0f && t < 443.0f);
  if (boat) cam({24.f - 1.2f * (t - 270.f), 9.2f, 46.f}, {-6.f + 2.2f * (t - 270.f), 3.2f, 0}, 0.92f);
  else if (logs) cam({-28.f + 1.4f * (t - 329.f), 16.f + 11.f * s(334, 342, t), 64.f}, {0, 0.5f, -6.f}, 0.88f);
  else if (port) cam({122.f - 3.2f * (t - 419.f), 28.f + 14.f * s(423, 437, t), 134.f}, {-34, 4.f, 0}, 0.72f);
  else cam({46.f, 11.f + 1.8f * (t - 443.f), 68.f}, {-48, 4.f, 0}, 0.86f);
  embankments(port ? 96.f : 42.f, true);

  if (boat) {
    F u = t - 270.0f, shipX = -20.f + 2.8f * u;
    drawSteamer({shipX, -1.65f + 0.14f * sinf(t * 2.2f), 0.f}, 39.f, 0.f, t * 2.9f, 0.018f * sinf(t * 1.55f), 0.009f * cosf(t * 1.9f));
    wakes.push_back({shipX, 0.f, 1.f, 0.f, 39.f, 12.2f, 5.2f, true});
  }
  if (port) {
    F u = t - 419.0f, shipZ = 52.f - 3.8f * u;
    obj("bulk", {-46.f, -5.2f + 0.10f * sinf(t * 1.2f), shipZ}, 148.f, pi * 0.5f, 1.f, 0.008f * sinf(t * 0.9f), 0.004f * cosf(t * 1.1f));
    wakes.push_back({-46.f, shipZ, 0.f, -1.f, 148.f, 24.f, 4.8f, false});
    for (int i = 0; i < 9; i++) { obj("grain", {-118.f, 9.0f, i * 19.f - 76.f}, 21.f); box({-104.f, 6.2f, i * 19.f - 76.f}, {18.f, 3.0f, 18.f}, cement, 0); groundShadows.push_back({-116.f, i * 19.f - 76.f, 14.f, 0.34f}); }
    for (int j = 0; j < 4; j++) box({-124.f, 13.f, 92.f + j * 24.f}, {26.f, 14.f, 20.f}, darkConc, 0);
  }
  if (logs) {
    F sedBuild = s(341.12f, 347.34f, t), vegGrow = s(347.34f, 356.20f, t);
    for (int j = 0; j < 48; j++) {
      F appearT = 328.84f + hsh(j, 17) * 7.2f, driftIn = s(appearT - 3.5f, appearT + 1.0f, t);
      F zTarget = -34.f + hsh(j, 23) * 58.f;
      F clearStart = 356.66f + (1.f - sat((zTarget + 34.f) / 58.f)) * 4.0f + hsh(j, 29) * 1.3f;
      F release = s(clearStart, clearStart + 5.0f, t), zCur = mix(-140.f, zTarget, driftIn) + release * 115.f;
      if (zCur < -95.f && t < 335.f) continue;
      F bob = (release > 0.05f || driftIn < 0.95f) ? (0.14f * sinf(t * 2.2f + j)) : 0.f;
      obj("drift", {-34.f + hsh(j, 19) * 68.f, -0.45f + hsh(j, 31) * 1.20f + bob, zCur}, 11.5f + hsh(j, 37) * 9.0f, hsh(j, 43) * 6.28f, 0.55f + 0.35f * hsh(j, 47));
    }
    if (sedBuild > 0.02f) {
      for (int i = 0; i < 8; i++) {
        F mx = -26.f + i * 7.4f + (hsh(i, 71) - 0.5f) * 2.8f, mz = -12.f + (hsh(i, 73) - 0.5f) * 24.f;
        F rel = s(357.8f + hsh(i, 79) * 2.8f, 363.8f, t), radX = (3.8f + 1.8f * hsh(i, 81)) * sedBuild, radH = 0.65f * sedBuild;
        V sCol = mix(rgb(0x6e543b), rgb(0x4b5c30), s(347.34f, 353.0f, t)), mc = {mx, -0.10f, mz + rel * 115.f};
        for (int sI = 0; sI < 10; sI++) {
          F a0 = sI * 2.f * pi / 10.f, a1 = (sI + 1) * 2.f * pi / 10.f;
          F w0 = 0.85f + 0.25f * hsh(i, sI), w1 = 0.85f + 0.25f * hsh(i, (sI + 1) % 10);
          tri({mc.x + cosf(a0)*radX*w0, -0.15f, mc.z + sinf(a0)*radX*0.82f*w0}, {mc.x + cosf(a1)*radX*w1, -0.15f, mc.z + sinf(a1)*radX*0.82f*w1}, {mc.x, radH, mc.z}, sCol, 1, 0.0f);
        }
        if (vegGrow > 0.04f) obj("bald", {mx, radH * 0.65f - 0.08f, mz + rel * 115.f}, mix(0.6f, 6.2f, powf(vegGrow, 1.4f)) * (0.75f + 0.45f * hsh(i, 83)), i * 1.3f);
      }
    }
    if (t >= 339.43f && t < 342.5f) title("~30 mi", 0.5f, 0.88f, 56.f);
    if (t >= 356.66f && t < 360.5f) title("1839", 0.5f, 0.88f, 56.f);
  }
  if (!port && !logs && !boat) {
    for (int i = 0; i < 6; i++) { F z = i * 24.f - 58.f; box({-66.f, 10.5f, z}, {12.f, 6.f, 13.f}, cement, 0); box({-66.f, 13.8f, z}, {13.f, 1.2f, 14.f}, rust, 2); groundShadows.push_back({-66.f, z, 11.f, 0.34f}); }
  }
  water(false, 0.f, boat ? 2.6f : 0.f, boat ? 0.f : (port ? -1.f : 1.f));
}

#include "channels.inc"
void direct() {
  if ((t >= 364.88f && t < 371.72f) || (t >= 378.4f && t < 403.2f)) { flume(); return; }
  if (t >= 94.16f && t < 100.63f) { facility(); return; }
  if (t >= 120.71f && t < 133.52f) grains();
  else if (t < 53.36f || (t >= 493.68f && t < 561.55f) || t >= 577.56f) facility();
  else if ((t >= 270.0f && t < 283.18f) || (t >= 328.84f && t < 364.88f) || (t >= 419.0f && t < 448.0f)) waterfront();
  else landscape();
  if (t >= 561.55f && t < 577.56f) {
    for (int i = 0; i < 1500; i++) {
      F x = hsh(i, 54) * W, y = fmodf(hsh(i, 33) + t * (0.85f + 0.40f * hsh(i, 8)), 1.f) * H;
      cairo_move_to(cr, x, y); cairo_line_to(cr, x - W * 0.002f, y + W * 0.009f);
    }
    cairo_set_source_rgba(cr, 0.82, 0.90, 0.98, 0.25); cairo_set_line_width(cr, W * 0.00068f); cairo_stroke(cr);
  }
}
