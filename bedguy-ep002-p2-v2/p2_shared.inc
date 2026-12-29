// Exact shared Old River Low Sill / embankment / 1973 wing-wall geometry copied verbatim from approved Part 1 V4.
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

