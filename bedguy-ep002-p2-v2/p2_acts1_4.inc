// BEDGUY EP002 Part 2 V2 — Acts 1 to 4 (Beats 01..38 | 00:00.000 .. 03:32.720)
// Major visual overhaul: realistic scour turbidity clouds, irregular multi-lobe grout injection,
// enclosed architectural hydroelectric cutaway (ZERO external propeller), no colored strips on Edmonds model, minimal text.

void drawBedloadGrains(F x0, F x1, F yBed, F yTop, F zPlane, int count, F spd, F swirlAmt, bool saltate) {
  for (int i = 0; i < count; i++) {
    bool coarse = saltate ? (i % 3 == 0) : (i % 4 == 0);
    F ph = fmodf(hsh(i, 13) + tl * spd * (coarse ? 0.44f : 0.82f), 1.f);
    F x = mix(x0, x1, ph);
    // Coarse sand rolls/saltates close to bed; fine silt stays suspended higher in water column
    F hop = coarse ? fabsf(sinf(ph * pi * (5.f + 3.f * hsh(i, 17)))) * (0.55f + 0.55f * hsh(i, 21))
                   : (0.8f + hsh(i, 19) * max(1.f, yTop - yBed - 0.8f));
    F eddyLift = swirlAmt * sinf(ph * 10.f + i * 0.7f) * expf(-sq((x - (x0 + x1) * 0.5f) * 0.08f));
    F y = clamp(yBed + 0.08f + hop + eddyLift, yBed + 0.06f, yTop);
    F z = zPlane + (hsh(i, 23) - 0.5f) * 5.0f;
    F rad = coarse ? (1.4f + 1.2f * hsh(i, 29)) : (0.75f + 0.85f * hsh(i, 31));
    softCircle({x, y, z}, rad, coarse ? 0.78f : 0.66f, coarse ? 0.64f : 0.55f, coarse ? 0.44f : 0.40f, coarse ? 0.78f : 0.36f);
  }
}

void drawDumpingRocks(F u, F xFrom, F xTo, F zCenter, F yTop, F yFloor, int nRocks, F wetY) {
  for (int j = 0; j < nRocks; j++) {
    F spawn = hsh(j, 311) * 0.78f;
    if (u < spawn) continue;
    F loc = sat((u - spawn) * 2.6f);
    // Gravity fall in air -> slower terminal velocity underwater -> solid rest on cavity bed
    F fall = min(1.f, loc * loc * 1.45f);
    F x = mix(xFrom, xTo + (hsh(j, 313) - 0.5f) * 14.f, sat(loc * 0.92f));
    F z = zCenter + (hsh(j, 317) - 0.5f) * 18.f;
    F restY = yFloor + (j / F(nRocks)) * 4.4f + 0.55f * hsh(j, 319);
    F y = mix(yTop, restY, fall);
    F r = 0.72f + 1.05f * hsh(j, 321);
    F tumble = (1.f - fall) * (j * 0.7f + tl * 3.0f) + hsh(j, 323) * 3.0f;
    boxRot({x, y, z}, {r * 1.28f, r * 0.76f, r * 0.94f}, (j % 4 == 0) ? darkConc : riprap, 3, tumble * 0.6f, tumble, tumble * 0.4f, wetY);
  }
}

void drawCraneBarge(V p, F boomAngle) {
  box({p.x, p.y, p.z}, {28.f, 3.0f, 11.5f}, rust, 2, 0.f, p.y + 0.6f);
  box({p.x + 6.f, p.y + 3.4f, p.z}, {8.2f, 4.4f, 6.2f}, rgb(0xb88b2e), 2);
  V base = {p.x + 4.f, p.y + 4.6f, p.z};
  V tip = {base.x - cosf(boomAngle) * 26.f, base.y + sinf(boomAngle) * 26.f, p.z};
  boxRot((base + tip) * 0.5f, {26.f, 1.35f, 1.45f}, steel, 2, 0.f, 0.f, -boomAngle);
  line(tip, {tip.x, p.y - 1.5f, tip.z}, 2.4f);
  for (int k = 0; k < 12; k++) {
    boxRot({p.x - 6.f + (hsh(k, 41) - 0.5f) * 9.5f, p.y + 2.1f + 0.75f * hsh(k, 43), p.z + (hsh(k, 47) - 0.5f) * 6.5f},
           {2.1f, 1.35f, 1.85f}, riprap, 3, k * 0.4f, k * 0.7f, 0.2f);
  }
}

void drawAux6Gates(V origin, F gateLift = 2.6f, F yaw = 0.f) {
  const int nBays = 6;
  const F gap = 14.2f, step = 16.8f, halfSpan = nBays * step * 0.5f;
  F C = cosf(yaw), S = sinf(yaw);
  auto tx = [&](V lp) { return origin + V{lp.x * C - lp.z * S, lp.y, lp.z * C + lp.x * S}; };
  auto bLoc = [&](V lp, V sz, V col, int mat, F rx = 0.f) { boxRot(tx(lp), sz, col, mat, rx, yaw, 0.f, 0.0f); };
  bLoc({0, -4.8f, 0}, {nBays * step + 10.f, 2.6f, 26.f}, darkConc, 0);
  bLoc({0, -5.5f, 24.f}, {nBays * step + 6.f, 1.8f, 26.f}, darkConc, 0);
  for (int i = 0; i <= nBays; i++) {
    F x = (i - nBays * 0.5f) * step;
    bLoc({x, 4.6f, 0}, {2.6f, 19.6f, 18.f}, cement, 0);
    bLoc({x, 3.2f, -10.5f}, {1.9f, 16.6f, 3.6f}, darkConc, 0);
    bLoc({x, 14.5f, 0}, {3.2f, 1.4f, 19.f}, cement, 0);
    bLoc({x, 16.6f, 2.2f}, {2.2f, 2.8f, 3.2f}, steel, 2);
    if (i == nBays) break;
    F gx = x + step * 0.5f;
    bLoc({gx, gateLift + 3.2f, -2.2f}, {gap, 11.2f, 1.2f}, rgb(0x3a4d57), 2, -0.22f);
    for (F ox : {-gap * 0.34f, gap * 0.34f}) bLoc({gx + ox, gateLift + 3.0f, 3.0f}, {0.5f, 0.65f, 11.0f}, steel, 2);
    bLoc({gx, 13.6f, 5.2f}, {step, 1.4f, 7.6f}, cement, 0);
    bLoc({gx, 14.8f, 8.6f}, {step, 0.9f, 0.25f}, steel, 2);
  }
  for (int sd : {-1, 1}) {
    bLoc({sd * (halfSpan + 4.0f), 5.2f, 0.f}, {8.0f, 20.6f, 28.f}, cement, 0);
    bLoc({sd * (halfSpan + 1.8f), 4.5f, -20.f}, {2.6f, 18.6f, 20.f}, cement, 0);
  }
}

// SECTION 5 REBUILD: Recognizable Sidney A. Murray Jr.-style Concrete Hydroelectric Powerhouse
// with ENCLOSED recessed architectural cutaway (intake -> enclosed turbine chamber -> drive shaft -> generator hall -> tailrace!)
void drawHydroPowerhouse(V origin, bool showCutaway, F headDiff) {
  // Left intact bays (x = -34 .. +14)
  box({origin.x - 10.f, 8.5f, origin.z}, {48.f, 23.f, 32.f}, cement, 0, 0.f, 0.0f);
  box({origin.x - 10.f, 20.8f, origin.z}, {50.f, 2.0f, 34.f}, darkConc, 0);
  // Upstream concrete intake piers & steel trash racks
  for (int k = -3; k <= 1; k++) {
    F px = origin.x + k * 10.f;
    box({px, 5.5f, origin.z - 19.f}, {2.2f, 18.f, 8.f}, darkConc, 0, 0.f, 0.0f);
    if (k < 1) box({px + 5.f, 4.0f, origin.z - 16.5f}, {7.8f, 12.f, 0.9f}, steel, 2);
  }
  // Stepped upper turbine hall roof + gantry crane rails + switchyard transformers
  box({origin.x - 12.f, 24.5f, origin.z - 2.f}, {42.f, 5.5f, 16.f}, rgb(0xb4afa4), 0);
  box({origin.x - 22.f, 29.2f, origin.z - 2.f}, {10.f, 4.0f, 14.f}, rgb(0xc29232), 2); // Overhead gantry crane
  for (int k = -2; k <= 0; k++) {
    box({origin.x + k * 12.f, 24.2f, origin.z + 11.f}, {5.0f, 5.2f, 4.4f}, rgb(0x4f5f68), 2);
  }

  if (!showCutaway) {
    // Intact right bay when viewed from far combined aerial
    box({origin.x + 22.f, 8.5f, origin.z}, {18.f, 23.f, 32.f}, cement, 0, 0.f, 0.0f);
    box({origin.x + 22.f, 20.8f, origin.z}, {20.f, 2.0f, 34.f}, darkConc, 0);
    return;
  }

  // ENCLOSED RECESSED ARCHITECTURAL CUTAWAY on the right bay (x = +14 .. +34, viewed from +X/+Z!):
  // Concrete roof slab, floor slab, and back wall enclosing the entire turbine & generator chambers!
  F cx = origin.x + 23.f;
  box({cx, 20.8f, origin.z}, {19.f, 2.2f, 34.f}, darkConc, 0);          // Cutaway concrete roof deck
  box({cx, -5.8f, origin.z}, {19.f, 3.0f, 36.f}, darkConc, 0);          // Submerged foundation floor
  box({origin.x + 14.2f, 8.0f, origin.z}, {1.8f, 24.f, 32.f}, rgb(0x6c6860), 0); // Recessed interior concrete back wall
  box({cx, 10.2f, origin.z}, {17.f, 1.8f, 30.f}, darkConc, 0);          // Intermediate floor separating generator hall from turbine pit

  // Upper Generator Hall (y = 11.2 .. 19.5): Enclosed stator ring & rotating copper/red rotor core!
  box({cx, 15.0f, origin.z}, {9.5f, 6.2f, 9.5f}, rgb(0x465862), 2);     // Outer steel generator stator housing
  box({cx + 1.8f, 15.0f, origin.z}, {6.4f, 4.4f, 6.4f}, rgb(0xa8422e), 2); // Cutaway inner stator/rotor core

  // Submerged Intake Passage (z < 0, high water) -> Scroll Case -> Draft Tube -> Tailrace (z > 0, lower water)
  box({cx - 1.5f, 3.2f, origin.z - 10.5f}, {12.f, 11.5f, 11.5f}, rgb(0x285662), -1); // High-head intake water column
  box({cx - 1.5f, -0.8f, origin.z + 10.5f}, {12.f, 6.5f, 11.5f}, rgb(0x1b3f4a), -1); // Lower-head tailrace discharge
  // Recessed dark steel turbine pit back-shell (open on +X cutaway side so enclosed Kaplan runner is 100% visible!)
  box({cx - 4.2f, 2.4f, origin.z}, {4.5f, 9.2f, 10.5f}, rgb(0x222c32), 2);
  box({cx + 0.5f, 2.4f, origin.z - 5.2f}, {9.5f, 9.2f, 1.2f}, rgb(0x2c3840), 2);
  box({cx + 0.5f, 2.4f, origin.z + 5.2f}, {9.5f, 9.2f, 1.2f}, rgb(0x2c3840), 2);

  // Physically driven enclosed 5-blade brass Kaplan turbine runner rotating smoothly INSIDE the open-front chamber!
  F ang = tl * (4.2f + headDiff * 0.45f);
  boxRot({cx + 1.8f, 8.5f, origin.z}, {1.5f, 14.5f, 1.5f}, rgb(0xc4ccd2), 2); // Vertical steel drive shaft
  boxRot({cx + 1.8f, 2.0f, origin.z}, {2.8f, 3.2f, 2.8f}, rgb(0xd4ae48), -1); // Runner hub cone
  for (int b = 0; b < 5; b++) {
    F a = ang + b * 2.f * pi / 5.f;
    V bp = {cx + 1.8f + cosf(a) * 3.1f, 2.0f, origin.z + sinf(a) * 3.1f};
    boxRot(bp, {3.8f, 0.72f, 1.75f}, rgb(0xe0b950), -1, 0.38f, a, 0.f);
  }
  // Flowing translucent water-path streamlines passing from intake -> through enclosed runner -> out tailrace!
  for (int i = 0; i < 42; i++) {
    F ph = fmodf(hsh(i, 621) + tl * 0.55f, 1.f);
    F pz = mix(origin.z - 15.f, origin.z + 15.f, ph);
    F py = mix(5.8f, -1.2f, s(0.25f, 0.72f, ph)) + (hsh(i, 623) - 0.5f) * 3.0f;
    softCircle({cx + 4.8f, py, pz}, 2.4f, 0.55f, 0.82f, 0.88f, 0.45f);
  }
  dimBracket({cx + 8.f, 0.f, origin.z + 16.f}, {cx + 8.f, headDiff, origin.z + 16.f}, "Head Δh", 22.f, 36.f);
}

void drawAct1() {
  // 00:00.000 .. 00:00.150: EXACT BIT-IDENTICAL CONTINUATION FROM PART 1 V4 FRAME 17486!
  if (tl < 0.150f) {
    t = p1DupCheck ? P1_LAST_T : (P1_NEXT_T + tl);
    haze = rgb(0x98a6ac); skyZenith = rgb(0x2d4356);
    sunDir = V{-0.52f, 0.46f, 0.72f}.unit(); exposureGain = 0.98f;
    F endP1 = s(577.56f, 582.88f, min(t, 582.88f));
    cam({-86.f + 35.f * endP1, 38.f - 28.f * endP1, 168.f - 78.f * endP1}, {0.0f, 4.0f, 0.0f}, 0.88f);
    waterHeadDrop = 3.4f; speed = 7.2f;
    embankments(88.f, true); gates(11, 13.4112f, 3.2f, true); drawInflowWingWalls(false, 0.f, 0.f);
    water(true, 3.2f, 0.f, 1.f);
    return;
  }

  // Beat 01 (00:00.150 .. 00:06.320): Seamless camera track into turbulent water & bed
  if (tl < 6.320f) {
    t = P1_NEXT_T + tl;
    F u = s(0.150f, 3.40f, tl), sub = s(3.10f, 4.20f, tl);
    underwaterBg = (sub > 0.55f);
    haze = mix(rgb(0x98a6ac), rgb(0x3a645e), sub);
    skyZenith = rgb(0x2d4356); sunDir = V{-0.52f, 0.46f, 0.72f}.unit(); exposureGain = 0.98f;
    if (!underwaterBg) {
      cam(mix(V{-51.f, 10.f, 90.f}, V{56.f, 2.2f, -14.f}, u), mix(V{0, 4.f, 0}, V{80.f, -2.f, -28.f}, u), mix(0.88f, 0.96f, u));
      waterHeadDrop = 3.4f; speed = 7.2f;
      embankments(88.f, true); gates(11, 13.4112f, 3.2f, true); drawInflowWingWalls(false, 0.f, 0.f);
      water(true, 3.2f, 0.f, 1.f);
    } else {
      F u2 = s(3.40f, 6.32f, tl);
      cam({mix(26.f, 16.f, u2), -6.2f, mix(36.f, 28.f, u2)}, {0, -8.5f, 0}, 0.96f);
      for (int ix = -28; ix < 28; ix++) {
        F x0 = ix * 1.8f, x1 = (ix + 1) * 1.8f;
        F y0 = -8.5f + 0.65f * fbm(x0 * 0.16f, 0.2f), y1 = -8.5f + 0.65f * fbm(x1 * 0.16f, 0.2f);
        quad({x0, y0, -14.f}, {x1, y1, -14.f}, {x1, y1, 12.f}, {x0, y0, 12.f}, mud, 1);
      }
      drawTurbidityCloud({0, -7.2f, 4.f}, 24.f, 4.5f, 0.14f, 0.32f);
      drawBedloadGrains(-28.f, 28.f, -8.5f, 2.f, 4.f, 240, 0.36f, 2.2f, true);
    }
    return;
  }

  // Beats 02–05 (00:06.320 .. 00:24.960): Progressive 3D irregular scour cavity beneath intact concrete sill & wing-wall toe
  if (tl < 24.960f) {
    underwaterBg = true; t = P1_NEXT_T + tl;
    F q = s(13.02f, 23.8f, tl), camU = s(6.32f, 24.96f, tl);
    cam({mix(22.f, 11.f, camU), mix(-5.5f, -11.0f, q), mix(46.f, 58.f, q)}, {0, -11.f - 4.f * q, 0}, 0.98f);
    box({0, -2.5f, 0}, {58.f, 3.2f, 20.f}, cement, 0);
    box({22.f, 4.0f, -2.f}, {16.f, 12.f, 18.f}, darkConc, 0);
    // Steel H-piles physically anchored into concrete foundation slab above!
    for (int i = -5; i <= 5; i++) {
      F x = i * 4.6f;
      box({x, -17.716f, 5.5f}, {0.56f, 27.432f, 0.56f}, steel, 2);
      box({x, -17.716f, 5.82f}, {0.78f, 27.432f, 0.14f}, rust, 2);
    }
    auto scourY = [&](F a, F z) {
      F asym = 1.f + 0.14f * sinf(a * 0.22f + z * 0.15f);
      return -4.0f - 14.8f * q * s(27.f * (0.38f + 0.62f * q), 3.f, fabsf(a - 2.f)) * asym * (0.92f + 0.08f * fbm(a * 0.25f, z * 0.2f));
    };
    for (int i = -65; i < 65; i++) {
      F x0 = i * 0.72f, x1 = (i + 1) * 0.72f;
      F y0b = scourY(x0, -8.f), y1b = scourY(x1, -8.f), y0 = scourY(x0, 8.f), y1 = scourY(x1, 8.f);
      quad({x0, y0b, -8.f}, {x1, y1b, -8.f}, {x1, y1, 8.f}, {x0, y0, 8.f}, mud, 1);
      F ly0 = y0, ly1 = y1;
      for (int k = 0; k < 4; k++) {
        F low = -22.f - 6.f * k;
        V sCol = (k == 0) ? rgb(0x7c5a3e) : ((k == 1) ? rgb(0x634832) : ((k == 2) ? rgb(0x886948) : rgb(0x4f3b2a)));
        quad({x0, ly0, 8.f}, {x1, ly1, 8.f}, {x1, low, 8.f}, {x0, low, 8.f}, sCol, k == 0 ? 1 : 3);
        ly0 = ly1 = low;
      }
    }
    drawTurbidityCloud({0.f, -5.f - 9.f * q, 8.5f}, 24.f, 6.f * max(0.3f, q), 0.14f, 0.30f);
    drawBedloadGrains(-26.f, 26.f, -4.5f - 13.f * q, -2.f, 8.8f, 260, 0.34f, 2.8f, true);
    if (tl >= 24.29f) tag("SCOUR", {0, -10.5f, 9.5f}, 52.f);
    return;
  }

  // Beats 06–07 (00:24.960 .. 00:37.600): Approved Part 1 V4 1973 localized south wing wall failure (11 gates stand intact!)
  if (tl < 37.600f) {
    t = 582.9f + tl;
    haze = rgb(0x98a6ac); skyZenith = rgb(0x2d4356); sunDir = V{-0.52f, 0.46f, 0.72f}.unit(); exposureGain = 0.98f;
    F pan = s(24.96f, 37.60f, tl);
    cam({mix(26.f, 36.f, pan), mix(24.f, 29.f, pan), mix(-78.f, -88.f, pan)}, {mix(82.f, 74.f, pan), 3.0f, -22.f}, 0.90f);
    waterHeadDrop = 3.4f; speed = 7.2f;
    embankments(88.f, true); gates(11, 13.4112f, 3.2f, true);
    drawInflowWingWalls(true, s(31.60f, 35.40f, tl), 0.f);
    eddyX = 72.f; eddyZ = -26.f; eddyRad = 28.f; eddyStr = 0.90f;
    water(true, 3.2f, 0.f, 1.f);
    title("1973", 0.08f, 0.10f, 44.f);
    return;
  }

  // Beats 08–09 (00:37.600 .. 00:47.840): 90-ft steel H-piles & lost lateral soil support
  if (tl < 47.840f) {
    underwaterBg = true; t = 582.9f + tl;
    F u = s(37.60f, 47.84f, tl);
    cam({mix(12.f, 6.f, u), -14.f, mix(78.f, 68.f, u)}, {0, -16.5f, 0}, 1.00f);
    box({0, -2.5f, 0}, {58.f, 3.2f, 20.f}, cement, 0);
    for (int i = -5; i <= 5; i++) {
      F x = i * 4.6f;
      box({x, -17.716f, 5.5f}, {0.56f, 27.432f, 0.56f}, steel, 2);
      box({x, -17.716f, 5.82f}, {0.78f, 27.432f, 0.14f}, rust, 2);
    }
    F scourAmt = mix(0.68f, 1.0f, s(41.36f, 45.8f, tl));
    for (int i = -65; i < 65; i++) {
      F x0 = i * 0.72f, x1 = (i + 1) * 0.72f;
      F y0 = -4.0f - 15.24f * scourAmt * s(27.f, 4.f, fabsf(x0)), y1 = -4.0f - 15.24f * scourAmt * s(27.f, 4.f, fabsf(x1));
      quad({x0, y0, -8.f}, {x1, y1, -8.f}, {x1, y1, 8.f}, {x0, y0, 8.f}, mud, 1);
      quad({x0, y0, 8.f}, {x1, y1, 8.f}, {x1, -34.f, 8.f}, {x0, -34.f, 8.f}, rgb(0x634832), 1);
    }
    drawTurbidityCloud({0.f, -13.f, 8.5f}, 24.f, 5.f, 0.12f, 0.25f);
    drawBedloadGrains(-26.f, 26.f, -18.5f, -4.f, 8.8f, 160, 0.24f, 1.6f, false);
    if (tl >= 40.17f && tl < 44.5f) dimBracket({26.f, -4.f, 9.2f}, {26.f, -31.432f, 9.2f}, "90 ft (27.4 m)", 38.f, 40.f);
    return;
  }

  // Beat 10 (00:47.840 .. 00:51.580): Crane barge depositing heavy irregular riprap into cavity
  if (tl < 51.580f) {
    t = 582.9f + tl;
    haze = rgb(0x98a6ac); skyZenith = rgb(0x2d4356); sunDir = V{-0.52f, 0.46f, 0.72f}.unit();
    F u = s(47.84f, 51.58f, tl);
    cam({mix(16.f, 26.f, u), 26.f, -98.f}, {76.f, 2.f, -26.f}, 0.84f);
    waterHeadDrop = 3.4f; speed = 6.8f;
    embankments(88.f, true); gates(11, 13.4112f, 3.2f, true);
    drawInflowWingWalls(true, 1.0f, u * 0.42f);
    drawCraneBarge({98.f, 2.7f, -44.f}, 0.44f + 0.06f * sinf(tl * 1.4f));
    drawDumpingRocks(u, 84.f, 70.f, -26.f, 11.f, -4.5f, 54, 3.4f);
    wakes.push_back({98.f, -44.f, -1.f, 0.f, 28.f, 11.f, 1.5f, false});
    eddyX = 72.f; eddyZ = -26.f; eddyRad = 28.f; eddyStr = 0.78f;
    water(true, 3.2f, 0.f, 1.f);
    return;
  }

  // Beats 11 & 13 (00:51.580 .. 00:58.400, 01:04.600 .. 01:07.620): Post-flood rock barrier & irregular multi-lobe grout injection!
  if (tl < 58.400f || (tl >= 64.600f && tl < 67.620f)) {
    underwaterBg = (tl >= 54.4f); t = 582.9f + tl;
    if (!underwaterBg) {
      cam({34.f, 28.f, -88.f}, {76.f, 4.f, -24.f}, 0.90f);
      waterHeadDrop = 2.8f; speed = 5.4f;
      embankments(88.f, true); gates(11, 13.4112f, 2.8f, false);
      drawInflowWingWalls(true, 1.0f, 1.0f);
      water(true, 2.8f, 0.f, 1.f);
      title("Post-1973", 0.09f, 0.10f, 40.f);
    } else {
      F gFill = (tl < 58.4f) ? s(55.0f, 58.2f, tl) : 1.0f;
      cam({mix(15.f, 8.f, s(54.4f, 67.6f, tl)), -11.5f, 62.f}, {0, -13.f, 0}, 1.00f);
      box({0, -2.5f, 0}, {58.f, 3.2f, 20.f}, cement, 0);
      for (int i = -5; i <= 5; i++) box({i * 4.6f, -17.716f, 5.5f}, {0.56f, 27.432f, 0.56f}, steel, 2);
      for (int i = -65; i < 65; i++) {
        F x0 = i * 0.72f, x1 = (i + 1) * 0.72f;
        F vFloor0 = -4.0f - 13.2f * s(24.f, 3.f, fabsf(x0)), vFloor1 = -4.0f - 13.2f * s(24.f, 3.f, fabsf(x1));
        quad({x0, vFloor0, 8.f}, {x1, vFloor1, 8.f}, {x1, -34.f, 8.f}, {x0, -34.f, 8.f}, rgb(0x5e4733), 1);
      }
      // Settled riprap boulders resting at bottom of scour cavity
      for (int k = 0; k < 24; k++) {
        F bx = -16.f + hsh(k, 401) * 32.f, by = -14.8f - (1.f - fabsf(bx) / 22.f) * 2.0f + hsh(k, 403) * 1.8f;
        boxRot({bx, by, 7.2f}, {2.4f, 1.4f, 2.0f}, riprap, 3, k * 0.4f, k * 0.9f, 0.3f);
      }
      // Three steel grout injection drill pipes penetrating through the concrete sill into the void!
      for (F px : {-9.f, 0.f, 9.f}) box({px, -1.5f, 8.3f}, {0.72f, 15.f, 0.72f}, steel, 2);
      // Smooth continuous fluid cementitious grout infiltrating the void from the 3 injection pipes (NO blocky cubes!)
      if (gFill > 0.02f) {
        auto groutTop = [&](F x) {
          F p1 = expf(-sq((x + 9.f) / (3.5f + 9.5f * gFill)));
          F p2 = expf(-sq((x)       / (3.5f + 10.5f * gFill)));
          F p3 = expf(-sq((x - 9.f) / (3.5f + 9.5f * gFill)));
          F env = sat(max({p1, p2, p3}) * 1.15f);
          F vBot = -4.0f - 13.2f * s(24.f, 3.f, fabsf(x));
          F fillY = mix(vBot, -4.05f, sat(env * gFill * 1.28f));
          return fillY + 0.32f * sinf(x * 0.65f) * (1.f - gFill);
        };
        for (int i = -32; i < 32; i++) {
          F x0 = i * 0.72f, x1 = (i + 1) * 0.72f;
          F vb0 = -4.0f - 13.2f * s(24.f, 3.f, fabsf(x0)), vb1 = -4.0f - 13.2f * s(24.f, 3.f, fabsf(x1));
          F gt0 = groutTop(x0), gt1 = groutTop(x1);
          if (gt0 <= vb0 + 0.12f && gt1 <= vb1 + 0.12f) continue;
          // Smooth light-gray cementitious grout body filling from cavity floor upward around steel H-piles!
          quad({x0, gt0, 7.85f}, {x1, gt1, 7.85f}, {x1, vb1, 7.85f}, {x0, vb0, 7.85f}, rgb(0xb6bab7), 0);
          quad({x0, gt0, 6.2f},  {x1, gt1, 6.2f},  {x1, gt1, 7.85f}, {x0, gt0, 7.85f}, rgb(0xc4c8c5), 0);
        }
        // Soft pressurized grout plumes emerging right at the 3 pipe nozzles while actively pumping
        if (tl < 58.2f) {
          for (F px : {-9.f, 0.f, 9.f}) softCircle({px, -8.5f, 8.4f}, 18.f * (0.4f + 0.6f * gFill), 0.78f, 0.80f, 0.78f, 0.35f);
        }
      }
    }
    return;
  }

  // Beat 12 (00:58.400 .. 01:04.600): Gate flow redistribution across 11 bays
  if (tl < 64.600f) {
    t = 582.9f + tl; F u = s(58.40f, 64.60f, tl);
    cam({mix(-68.f, 68.f, u), 24.f, 82.f}, {mix(-32.f, 32.f, u), 3.f, 4.f}, 0.90f);
    waterHeadDrop = 2.6f; speed = 5.6f;
    embankments(88.f, true);
    F balanced = mix(4.2f, 2.4f, u);
    gates(11, 13.4112f, balanced, false); drawInflowWingWalls(true, 1.0f, 1.0f);
    water(true, balanced, 0.f, 1.f);
    return;
  }

  // Beats 14–15 (01:07.620 .. 01:18.560): 37 ft design head vs 22 ft operating head limit (water elevation difference!)
  t = 582.9f + tl;
  F reduceU = s(74.47f, 77.6f, tl);
  F headM = mix(37.f, 22.f, reduceU) * 0.3048f;
  cam({68.f, 15.f, 12.f}, {0, 3.5f, 0}, 1.04f);
  box({0, -14.f, 0}, {16.f, 18.f, 130.f}, mud, 1);
  box({0, -5.0f, 0}, {11.f, 2.4f, 114.f}, cement, 0);
  box({0, 8.2f, 0}, {9.5f, 16.5f, 1.2f}, steel, 2);
  box({0, (headM - 4.f) * 0.5f, -30.f}, {9.2f, headM + 4.f, 58.f}, rgb(0x49656d), -1);
  box({0, -2.0f, 30.f}, {9.2f, 4.0f, 58.f}, rgb(0x3a4f55), -1);
  line({5.2f, 0.f, -26.f}, {5.2f, 0.f, 26.f}, 2.4f);
  if (tl >= 70.36f && tl < 77.54f) dimBracket({5.2f, 0.f, -10.f}, {5.2f, headM, -10.f}, "37 ft", 36.f, 44.f);
  if (tl >= 77.54f) dimBracket({5.2f, 0.f, -10.f}, {5.2f, headM, -10.f}, "22 ft limit", 44.f, 42.f);
}

void drawAct2() {
  t = 582.9f + tl;
  // Beats 16–17 (01:18.560 .. 01:28.660): 1986 6-gate Auxiliary Structure on separate channel
  if (tl < 88.66f) {
    if (tl < 85.2f) {
      F p = s(78.56f, 85.2f, tl);
      cam({mix(-68.f, 68.f, p), 24.f, mix(78.f, 94.f, p)}, {mix(-24.f, 24.f, p), 3.f, 0.f}, 0.90f);
    } else {
      F p = s(85.2f, 88.66f, tl);
      cam({mix(68.f, -120.f, p), mix(24.f, 118.f, p), mix(94.f, 240.f, p)}, {mix(24.f, -55.f, p), 2.f, 0.f}, 0.78f);
    }
    waterHeadDrop = 2.4f; speed = 5.2f;
    embankments(62.f, true); drawAux6Gates({0, 0, 0}, 2.6f, 0.f);
    if (tl >= 85.2f) gates(11, 13.4112f, 2.4f, false);
    water(true, 2.6f, 0.f, 1.f);
    if (tl >= 81.57f && tl < 85.0f) title("1986  •  Auxiliary Structure", 0.5f, 0.89f, 40.f);
    return;
  }
  // Beat 18 (01:28.660 .. 01:35.760): Enclosed Hydroelectric Powerhouse Architectural Cutaway!
  if (tl < 95.76f) {
    F u = s(88.66f, 95.76f, tl);
    cam({mix(76.f, 64.f, u), mix(18.f, 11.f, u), mix(46.f, 34.f, u)}, {22.f, 8.5f, 0.f}, 0.94f);
    waterHeadDrop = 2.8f; speed = 4.6f;
    embankments(76.f, true);
    drawHydroPowerhouse({0, 0, 0}, true, 7.2f);
    water(false, 0.f, 0.f, 1.f);
    return;
  }
  // Beat 19 (01:35.760 .. 01:39.060): Combined 3-facility cinematic aerial
  if (tl < 99.06f) {
    F u = s(95.76f, 99.06f, tl);
    cam({mix(-90.f, -142.f, u), mix(98.f, 146.f, u), mix(220.f, 290.f, u)}, {0, 0, 0}, 0.72f);
    waterHeadDrop = 2.2f; speed = 4.4f;
    embankments(210.f, true);
    drawAux6Gates({-125.f, 0, 20.f}, 2.4f, 0.12f);
    drawHydroPowerhouse({115.f, 0, -18.f}, false, 6.f);
    gates(11, 13.4112f, 2.2f, false);
    water(true, 2.2f, 0.f, 1.f);
    return;
  }
  // Beat 20 (01:39.060 .. 01:42.240): Dive toward evolving riverbed bars
  underwaterBg = true;
  F u = s(99.06f, 102.24f, tl);
  cam({mix(22.f, 8.f, u), mix(1.f, -5.5f, u), mix(42.f, 28.f, u)}, {0, -7.f, 0}, 0.96f);
  for (int ix = -32; ix < 32; ix++) {
    F x0 = ix * 1.6f, x1 = (ix + 1) * 1.6f;
    F y0 = -8.5f + 2.4f * expf(-sq((x0 - (-10.f + 16.f * u)) / 10.f)) + 0.35f * fbm(x0 * 0.2f, 0.3f);
    F y1 = -8.5f + 2.4f * expf(-sq((x1 - (-10.f + 16.f * u)) / 10.f)) + 0.35f * fbm(x1 * 0.2f, 0.3f);
    quad({x0, y0, -14.f}, {x1, y1, -14.f}, {x1, y1, 12.f}, {x0, y0, 12.f}, mud, 1);
  }
  drawBedloadGrains(-26.f, 26.f, -8.f, 2.f, 3.f, 220, 0.30f, 1.4f, true);
}

// SECTION 7 REBUILD: Geographically accurate Mississippi (east) & Atchafalaya (west) junction, Q_X = Q_Y + Q_Z, ZERO colored strips!
void renderJunctionWorld(F captureFrac, F floodPulse, bool showSlopes = false, F slopeTilt = 0.f) {
  land = true; useFlowField = true;
  memset(cuts, 0, sizeof cuts); memset(flowSpd, 0, sizeof flowSpd); memset(chanDepth, 0, sizeof chanDepth);
  // Upstream Mississippi X enters from NNW -> splits at Old River junction (-10,-39) into longer winding Mississippi (east) & shorter steeper Atchafalaya (west)
  Path upX   = curve({{-12,0,-212},{-24,0,-124},{-10,0,-39}});
  Path dMiss = curve({{-10,0,-39},{28,0,-14},{64,0,26},{48,0,84},{88,0,136},{72,0,210}});
  Path dAtch = curve({{-10,0,-39},{-52,0,-18},{-68,0,36},{-58,0,104},{-72,0,210}});
  carveFlow(upX, 16.0f, 4.8f + 1.8f * floodPulse);                                     // Constant upstream X!
  carveFlow(dMiss, 15.2f - 3.6f * captureFrac, 4.6f * (1.f - 0.34f * captureFrac));    // Downstream Mississippi (always downstream!)
  carveFlow(dAtch, 7.0f + 6.4f * captureFrac, 3.6f + 3.0f * captureFrac);              // Downstream Atchafalaya (always downstream!)
  waterY = 0.72f * floodPulse;

  for (int i = 0; i <= N; i++) {
    for (int j = 0; j <= N; j++) {
      F x = i * 2.f - 210.f, z = j * 2.f - 210.f, n = fbm(x * 0.024f, z * 0.024f);
      // Connected low-lying Atchafalaya backswamp sloughs (floods ONLY connected low terrain, leaving levees dry!)
      F backswamp = (cuts[i][j] < 0.25f) ? (s(0.56f, 0.82f, fbm(x * 0.028f + 4.1f, z * 0.028f - 2.7f)) * 1.45f) : 0.f;
      F leveeBerm = 1.15f * s(0.15f, 1.3f, cuts[i][j]) * s(3.0f, 1.3f, cuts[i][j]);
      F y = 0.85f + 0.90f * n + leveeBerm - cuts[i][j] - backswamp;
      grid[i][j] = {x, y, z};
      if (fabsf(x) > 186.f) grid[i][j].x = x + (x > 0 ? 1 : -1) * sq(fabsf(x) - 186.f) * 1.35f;
      if (fabsf(z) > 186.f) grid[i][j].z = z + (z > 0 ? 1 : -1) * sq(fabsf(z) - 186.f) * 1.35f;
      if (!i || !j) continue;
      V m = mix(mix(rgb(0x3c4c2a), rgb(0x787e46), n), rgb(0x886e50), s(0.58f, -0.05f, y));
      quad(grid[i - 1][j - 1], grid[i][j - 1], grid[i][j], grid[i - 1][j], m, (y < 0.32f) ? 1 : 4, waterY);
    }
  }
  for (int k = 0; k < 64; k++) {
    int gi = 14 + int(hsh(k, 81) * (N - 28)), gj = 14 + int(hsh(k, 83) * (N - 28));
    if (grid[gi][gj].y < waterY + 0.65f) continue;
    obj("bald", {grid[gi][gj].x, grid[gi][gj].y - 0.12f, grid[gi][gj].z}, 4.5f + 3.5f * hsh(k, 87), hsh(k, 89) * 6.28f);
  }
  water(false, 0.f, 0.f, 1.f);

  // Clean, thin 3D longitudinal water-surface slope lines (ZERO painted colored strips!)
  if (showSlopes) {
    for (int k = 0; k < 14; k++) {
      F u0 = k / 14.f, u1 = (k + 1) / 14.f;
      V m0 = pathAt(dMiss, u0), m1 = pathAt(dMiss, u1);
      V a0 = pathAt(dAtch, u0), a1 = pathAt(dAtch, u1);
      F hm0 = 13.f - 8.5f * u0 + 3.2f * slopeTilt * (1.f - u0), hm1 = 13.f - 8.5f * u1 + 3.2f * slopeTilt * (1.f - u1);
      F ha0 = 13.f - 10.2f * u0 - 2.6f * slopeTilt * (1.f - u0), ha1 = 13.f - 10.2f * u1 - 2.6f * slopeTilt * (1.f - u1);
      line({m0.x, hm0, m0.z}, {m1.x, hm1, m1.z}, 3.6f);
      line({a0.x, ha0, a0.z}, {a1.x, ha1, a1.z}, 3.6f);
      if (k % 4 == 0) {
        line({m0.x, waterY + 0.3f, m0.z}, {m0.x, hm0, m0.z}, 1.4f);
        line({a0.x, waterY + 0.3f, a0.z}, {a0.x, ha0, a0.z}, 1.4f);
      }
    }
  }
}

void drawAct3() {
  t = 582.9f + tl;
  if (tl < 105.60f) {
    F u = s(102.24f, 105.60f, tl);
    cam({mix(-16.f, 0.f, u), mix(132.f, 64.f, u), mix(98.f, 44.f, u)}, {-10, 0, -28}, 0.80f);
    renderJunctionWorld(0.28f, 0.f);
    return;
  }
  if (tl < 131.10f) {
    underwaterBg = true; F u = s(105.60f, 131.10f, tl);
    cam({mix(-14.f, 18.f, u), mix(-2.5f, -5.2f, u), mix(46.f, 38.f, u)}, {0, -6.5f, 0}, 0.94f);
    F depo = s(121.62f, 126.42f, tl), erod = s(126.42f, 131.10f, tl);
    for (int ix = -36; ix < 36; ix++) {
      F x0 = ix * 1.4f, x1 = (ix + 1) * 1.4f;
      F y0 = -8.5f + 3.2f * expf(-sq((x0 + 14.f) / 11.f)) * depo - 3.0f * expf(-sq((x0 - 16.f) / 10.f)) * erod + 0.35f * fbm(x0 * 0.2f, 0.2f);
      F y1 = -8.5f + 3.2f * expf(-sq((x1 + 14.f) / 11.f)) * depo - 3.0f * expf(-sq((x1 - 16.f) / 10.f)) * erod + 0.35f * fbm(x1 * 0.2f, 0.2f);
      quad({x0, y0, -14.f}, {x1, y1, -14.f}, {x1, y1, 12.f}, {x0, y0, 12.f}, mud, 1);
      quad({x0, y0, 12.f}, {x1, y1, 12.f}, {x1, -22.f, 12.f}, {x0, -22.f, 12.f}, rgb(0x5a4532), 1);
    }
    drawTurbidityCloud({-6.f, -2.2f, 4.f}, 34.f, 5.5f, 0.11f, 0.26f);
    drawBedloadGrains(-32.f, 32.f, -8.2f, 3.5f, 4.f, 320, 0.32f, 1.1f, true);
    return;
  }
  if (tl < 149.92f) {
    F u = s(136.78f, 149.92f, tl);
    cam({mix(18.f, 38.f, u), mix(155.f, 190.f, u), 116.f}, {-6, 0, 2}, 0.76f);
    renderJunctionWorld(0.30f + 0.34f * u, 0.45f * u);
    return;
  }
}

void drawAct4() {
  t = 582.9f + tl;
  if (tl < 194.93f) {
    F highQ = (tl < 167.38f) ? s(163.03f, 167.38f, tl) : (1.f - s(167.38f, 170.64f, tl));
    F tilt = (tl >= 167.38f && tl < 178.57f) ? mix(0.8f, -1.0f, s(167.38f, 174.5f, tl)) : 0.4f;
    F u = s(149.92f, 194.93f, tl);
    cam({mix(-32.f, 44.f, u), mix(185.f, 148.f, s(168.f, 178.f, tl)), mix(128.f, 118.f, u)}, {-4, 0, 4}, 0.78f);
    renderJunctionWorld(0.32f + 0.32f * highQ, 0.55f * highQ, (tl >= 170.64f && tl < 178.57f), tilt);
    if (tl >= 150.08f && tl < 155.0f) title("Edmonds (2012)", 0.12f, 0.11f, 36.f);
    if (tl >= 185.52f && tl < 187.20f) title("~300 years (model)", 0.5f, 0.88f, 42.f);
    return;
  }
  if (tl < 204.69f) {
    F u = s(194.93f, 204.69f, tl);
    cam({mix(35.f, 12.f, u), mix(142.f, 92.f, u), 124.f}, {-8, 0, 12}, 0.80f);
    renderJunctionWorld(0.45f, s(198.66f, 204.69f, tl) * 0.92f);
    return;
  }
  // Beat 38 (03:24.690 .. 03:32.720): Low-water exposed bank + connected riverbank intake station
  F u = s(204.69f, 212.72f, tl);
  cam({mix(64.f, 48.f, u), 22.f, mix(88.f, 66.f, u)}, {-26.f, 2.f, 0.f}, 0.86f);
  waterY = mix(0.f, -2.4f, u);
  embankments(62.f, true);
  // Riverbank pump house + concrete intake pier + connecting pipe
  box({-44.f, 5.f, 0.f}, {9.5f, 18.f, 9.5f}, cement, 0, 0.f, waterY);
  box({-39.f, -0.5f, 0.f}, {3.6f, 2.8f, 3.6f}, steel, 2);
  box({-66.f, 7.5f, 0.f}, {36.f, 2.2f, 2.2f}, steel, 2);
  box({-86.f, 12.f, 0.f}, {16.f, 11.f, 18.f}, rgb(0xc8c3b8), 0);
  water(false, 0.f, 0.f, 1.f);
}
