// BEDGUY EP002 Part 2 V2 — Acts 5 to 8 (Beats 39..85 | 03:32.720 .. 07:50.320)
// Major visual overhaul: rich industrial port, volumetric fluid saltwater wedge (NO solid blue triangle!),
// asymmetric 7-lobe USGS-inspired Wax Lake Delta with shallow submerged shoals & embayments (NO symmetrical leaves!).

void drawBargeTow(V p, F turn = 0.f) {
  F C = cosf(turn), S = sinf(turn);
  auto tx = [&](V lp) { return p + V{lp.x * C - lp.z * S, lp.y, lp.z * C + lp.x * S}; };
  auto bLoc = [&](V lp, V sz, V col, int mat) { boxRot(tx(lp), sz, col, mat, 0.f, turn, 0.f, 0.0f); };
  for (int ix : {-1, 1}) {
    for (int iz : {0, 1}) {
      V bc = {ix * 6.4f, 0.9f, -18.f - iz * 24.5f};
      bLoc(bc, {11.4f, 3.6f, 23.0f}, rust, 2);
      bLoc({bc.x, 3.0f, bc.z}, {10.2f, 1.2f, 21.0f}, rgb(0xc8a65a), 1);
    }
  }
  bLoc({0.f, 1.6f, 4.f}, {10.8f, 4.2f, 16.f}, rgb(0xb84632), 2);
  bLoc({0.f, 5.2f, 3.f}, {8.2f, 3.4f, 10.f}, rgb(0xdddad2), 0);
  bLoc({0.f, 8.2f, 1.f}, {5.4f, 3.0f, 5.2f}, rgb(0xdddad2), 0);
  bLoc({0.f, 10.6f, 5.5f}, {1.6f, 4.4f, 1.6f}, steel, 2);
}

void drawDredger(V p, F pipeDepth = 6.8f) {
  box({p.x, p.y + 1.4f, p.z}, {14.f, 3.8f, 34.f}, rgb(0xc98a2e), 2, 0.f, 0.0f);
  box({p.x, p.y + 5.2f, p.z + 6.f}, {9.5f, 4.2f, 12.f}, rgb(0xdedbd2), 0);
  box({p.x, p.y + 8.6f, p.z + 6.f}, {5.2f, 3.2f, 6.2f}, rgb(0x3a4d57), 2);
  V pTop = {p.x, p.y + 2.8f, p.z - 8.f}, pBot = {p.x, -pipeDepth, p.z - 22.f};
  F dy = pTop.y - pBot.y, dz = pTop.z - pBot.z;
  boxRot((pTop + pBot) * 0.5f, {1.5f, sqrtf(dy * dy + dz * dz), 1.5f}, steel, 2, atan2f(dz, dy), 0.f, 0.f);
  box({p.x, p.y + 2.0f, p.z + 24.f}, {1.3f, 1.3f, 18.f}, rust, 2);
}

// SECTION 10 REBUILD: Natural Asymmetric Multi-Lobe Wax Lake Delta (USGS/Landsat-inspired chevron islands + embayments!)
// ZERO mirror symmetry, ZERO leaf-shaped wedges, smooth shallow-water shoaling gradients!
struct DeltaLobe { F cx, cz, rx, rz, ang, embay, order; };
static const DeltaLobe WAX_LOBES[7] = {
  // West wing (Campground / Pintail chevron islands pointing back toward Wax Lake Outlet at -34,-50)
  {-66.f, -24.f, 14.f, 24.f,  0.72f, 0.65f, 0.12f},
  {-56.f,   8.f, 13.f, 22.f,  0.42f, 0.72f, 0.32f},
  // Central apex (Mike Island — iconic pointed arrowhead chevron with flooded central embayment!)
  {-34.f, -14.f, 15.f, 29.f,  0.06f, 0.85f, 0.04f},
  // Mid-fan secondary mouth bar splitting Main Pass
  {-24.f,  22.f, 12.f, 19.f, -0.18f, 0.62f, 0.48f},
  // East wing (Greg Island & East Pass chevrons)
  { -8.f, -20.f, 15.f, 26.f, -0.58f, 0.78f, 0.16f},
  {  6.f,  10.f, 13.f, 21.f, -0.78f, 0.64f, 0.36f},
  // Outer emerging bayward mouth bar
  {-44.f,  34.f, 11.f, 15.f,  0.22f, 0.45f, 0.62f},
};

void renderWaxLakeDelta(F sedProg, F vegProg, F stormErode = 0.f, F seaRise = 0.f, F subs = 0.f, bool showRootCut = false) {
  land = true; useFlowField = true;
  waterY = seaRise; waterGulfZ = -48.f; plumeSpread = 0.58f + 0.42f * sedProg;
  haze = mix(rgb(0xbcc9cc), rgb(0x889499), stormErode);
  skyZenith = mix(rgb(0x3b6689), rgb(0x283642), stormErode);
  memset(cuts, 0, sizeof cuts); memset(flowSpd, 0, sizeof flowSpd); memset(chanDepth, 0, sizeof chanDepth);

  // Straight 1941 artificial Wax Lake Outlet (-34) & wider natural Atchafalaya outlet (+62)
  Path wlo = curve({{-34,0,-210},{-34,0,-120},{-34,0,-52}});
  Path atc = curve({{64,0,-210},{60,0,-135},{54,0,-56}});
  carveFlow(wlo, 10.2f, 4.6f);
  carveFlow(atc, 13.8f, 4.4f);

  for (int i = 0; i <= N; i++) {
    for (int j = 0; j <= N; j++) {
      F x = i * 2.f - 210.f, z = j * 2.f - 210.f;
      F n = fbm(x * 0.030f + 1.1f, z * 0.030f - 0.8f);
      F nFine = fbm(x * 0.095f - 2.4f, z * 0.095f + 3.7f);
      // Irregular coastal marsh shoreline north of z = -50 + domain warp
      F coastZ = -48.f + 11.f * (fbm(x * 0.025f, 0.5f) - 0.5f);
      F northMask = s(coastZ + 14.f, coastZ - 16.f, z);
      F northLand = (1.18f + 0.85f * n - cuts[i][j]) * northMask;
      F bayBed = (-2.35f - 0.014f * max(0.f, z - coastZ) + 0.40f * n) * (1.f - northMask);

      // Broad submerged delta platform accumulating first beneath shallow bay water
      F rAll = hypotf((x + 32.f) * 0.85f, max(0.f, z + 42.f));
      F subPlatform = sedProg * 1.95f * s(112.f, 18.f, rAll) * s(coastZ - 8.f, coastZ + 12.f, z);

      // Accumulate 7 unique asymmetric delta islands with irregular edges & shallow flooded central embayments!
      F islandH = 0.f;
      for (int l = 0; l < 7; l++) {
        const auto& lb = WAX_LOBES[l];
        F grow = sat((sedProg - lb.order * 0.55f) / max(0.25f, 1.f - lb.order * 0.55f));
        if (grow < 0.01f) continue;
        // Domain-warped organic coordinates in lobe local frame
        F wx = (x - lb.cx) + 7.5f * (n - 0.5f) + 2.8f * (nFine - 0.5f);
        F wz = (z - lb.cz) + 7.5f * (fbm(x * 0.034f - 3.f, z * 0.034f + 2.f) - 0.5f);
        F ca = cosf(lb.ang), sa = sinf(lb.ang);
        F lx = (wx * ca + wz * sa) / (lb.rx * (0.55f + 0.45f * grow));
        F lz = (-wx * sa + wz * ca) / (lb.rz * (0.55f + 0.45f * grow));
        // True teardrop/arrowhead chevron shape: narrow pointed upstream apex (lz < 0), flared winged flanks (lz > 0)!
        F taper = mix(0.45f, 1.35f, sat((lz + 1.0f) * 0.55f));
        F r2 = sq(lx / max(0.28f, taper)) + sq(lz);
        if (r2 > 1.45f) continue;
        F body = s(1.12f, 0.16f, sqrtf(r2));
        // Flooded interior V-embayment opening bayward (classic Wax Lake chevron marsh morphology!)
        F pond = expf(-sq(lx * 2.1f) - sq((lz - 0.42f) * 1.35f)) * lb.embay * 2.45f;
        F hLobe = (3.55f * body - pond) * grow;
        islandH = max(islandH, hLobe);
      }

      // Storm wave erosion trims outer exposed bayward margins slightly
      F stormTrim = stormErode * 0.95f * s(coastZ + 10.f, coastZ + 68.f, z) * (0.6f + 0.4f * nFine);
      F y = northLand + bayBed + subPlatform + islandH - stormTrim - subs;

      grid[i][j] = {x, y, z};
      if (fabsf(x) > 186.f) grid[i][j].x = x + (x > 0 ? 1 : -1) * sq(fabsf(x) - 186.f) * 1.35f;
      if (fabsf(z) > 186.f) grid[i][j].z = z + (z > 0 ? 1 : -1) * sq(fabsf(z) - 186.f) * 1.35f;
      if (!i || !j) continue;

      // Ecological succession color gradient: wet mud/silt margin -> pale golden reeds -> deep willow/cypress on high upstream heads
      F aboveW = y - seaRise;
      F wetEdge = s(0.32f, -0.06f, aboveW);
      F colVeg = (z > coastZ + 4.f) ? vegProg : 1.0f;
      V bareSilt = rgb(0x947d5e);
      V reedCol  = mix(rgb(0x6d7c42), rgb(0x8c8d4c), nFine);
      V willowC  = mix(rgb(0x3a4d29), rgb(0x526334), n);
      V vegTint  = mix(reedCol, willowC, s(0.45f, 1.35f, aboveW) * colVeg);
      V m = mix(mix(bareSilt, vegTint, colVeg * s(0.04f, 0.65f, aboveW)), rgb(0x6c5942), wetEdge);
      quad(grid[i - 1][j - 1], grid[i][j - 1], grid[i][j], grid[i - 1][j], m, (wetEdge > 0.45f || colVeg < 0.25f) ? 1 : 4, seaRise);
    }
  }

  // Ecological succession shrubs/willows ONLY on highest stable upstream island heads (never popping!)
  for (int k = 0; k < 86; k++) {
    int gi = 36 + int(hsh(k, 141) * 108), gj = 24 + int(hsh(k, 143) * 124);
    V gp = grid[gi][gj];
    if (gp.y < seaRise + 0.48f) continue;
    bool onDelta = (gp.z > -44.f);
    F vGrow = onDelta ? sat((vegProg - 0.15f) / 0.85f * (1.f - 0.72f * stormErode)) : 1.0f;
    if (vGrow < 0.06f) continue;
    F sz = onDelta ? mix(0.8f, 4.6f, powf(vGrow, 1.4f)) * (0.72f + 0.5f * hsh(k, 149)) : (4.8f + 3.2f * hsh(k, 149));
    obj("bald", {gp.x, gp.y - 0.12f, gp.z}, sz, hsh(k, 151) * 6.28f);
  }
  if (showRootCut) {
    box({-34.f, -0.4f, -10.f}, {22.f, 2.2f, 2.4f}, mud, 1);
    for (int r = -8; r <= 8; r++) {
      F rx = -34.f + r * 1.1f;
      line({rx, 0.7f, -8.7f}, {rx + (hsh(r, 9) - 0.5f) * 1.4f, -1.2f, -8.7f}, 2.0f);
    }
  }
  water(false, 0.f, 0.f, 1.f);
}

void drawAct5() {
  t = 582.9f + tl;
  // Beats 39–41 (03:32.720 .. 03:46.080): Rich industrial port, barge tow, grain conveyor & warehouses
  if (tl < 226.08f) {
    if (tl < 217.58f) {
      F u = s(212.72f, 217.58f, tl);
      cam({mix(112.f, 92.f, u), 24.f, mix(118.f, 88.f, u)}, {-30.f, 4.f, -18.f}, 0.78f);
    } else if (tl < 222.36f) {
      F u = s(217.58f, 222.36f, tl);
      cam({mix(62.f, 48.f, u), 26.f, mix(68.f, 52.f, u)}, {-54.f, 8.f, -4.f}, 0.82f);
    } else {
      F u = s(222.36f, 226.08f, tl);
      cam({mix(48.f, 20.f, u), 24.f, mix(-25.f, 72.f, u)}, {-108.f, 10.f, 22.f}, 0.80f);
    }
    embankments(96.f, true);
    obj("bulk", {-46.f, -5.2f + 0.08f * sinf(tl * 1.2f), -12.f}, 148.f, pi * 0.5f, 1.f, 0.006f * sinf(tl), 0.f);
    wakes.push_back({-46.f, -12.f, 0.f, -1.f, 148.f, 24.f, 2.2f, false});
    F bargeZ = mix(98.f, 46.f, s(212.72f, 219.5f, tl));
    drawBargeTow({24.f, -0.4f + 0.08f * sinf(tl * 1.8f), bargeZ}, 0.f);
    wakes.push_back({24.f, bargeZ - 14.f, 0.f, -1.f, 52.f, 22.f, 4.2f, false});
    // Concrete wharf apron, access road, grain silos, steel conveyor gallery, dock crane & warehouses
    box({-128.f, 6.2f, 0.f}, {56.f, 2.2f, 280.f}, darkConc, 0); // Paved terminal yard & road
    for (int i = 0; i < 8; i++) {
      obj("grain", {-118.f, 9.0f, i * 19.f - 66.f}, 21.f);
      box({-104.f, 6.4f, i * 19.f - 66.f}, {18.f, 3.0f, 18.f}, cement, 0);
      groundShadows.push_back({-116.f, i * 19.f - 66.f, 14.f, 0.34f});
    }
    // Dock gantry loading crane & enclosed conveyor spout pouring golden grain into hold
    box({-102.f, 16.f, -10.f}, {6.f, 18.f, 8.f}, rgb(0xb84632), 2);
    boxRot({-78.f, 18.f, -10.f}, {56.f, 2.2f, 2.8f}, steel, 2, 0.f, 0.f, -0.14f);
    boxRot({-52.f, 11.5f, -10.f}, {1.6f, 13.f, 1.6f}, steel, 2, 0.f, 0.f, 0.16f);
    if (tl >= 217.58f && tl < 223.2f) {
      for (int g = 0; g < 160; g++) {
        F ph = fmodf(hsh(g, 501) + tl * 1.4f, 1.f);
        softCircle({-51.f + (hsh(g, 503) - 0.5f) * 1.8f, mix(6.5f, -1.5f, ph), -10.f + (hsh(g, 505) - 0.5f) * 1.8f}, 2.4f, 0.88f, 0.72f, 0.36f, 0.78f);
      }
    }
    // Varied industrial warehouses, pipe rack & cylindrical-style storage tanks
    box({-134.f, 12.f, 52.f}, {26.f, 11.f, 44.f}, rgb(0x7c858c), 2);
    for (int j = 0; j < 3; j++) box({-126.f, 13.f, 96.f + j * 26.f}, {20.f, 13.f, 18.f}, rgb(0xd4d2cb), 0);
    box({-108.f, 9.5f, 92.f}, {2.2f, 2.2f, 88.f}, steel, 2); // Industrial pipeline rack
    water(false, 0.f, 0.f, -1.f);
    return;
  }

  // Beats 42–43 (03:46.080 .. 03:57.990): Same bulk carrier draft & under-keel clearance (constant scale!)
  if (tl < 237.99f) {
    underwaterBg = true;
    F lighter = s(231.52f, 236.8f, tl);
    F hullY = mix(-7.8f, -4.0f, lighter);
    sunDir = V{-0.25f, 0.25f, 0.94f}.unit();
    cam({mix(12.f, 16.f, lighter), -5.5f, mix(66.f, 70.f, lighter)}, {0, -6.5f, 0}, 0.92f);
    quad({-90, 0.f, -18}, {90, 0.f, -18}, {90, 0.f, 18}, {-90, 0.f, 18}, rgb(0x5d8286), -1);
    for (int ix = -36; ix < 36; ix++) {
      F x0 = ix * 2.4f, x1 = (ix + 1) * 2.4f;
      quad({x0, -15.0f, -18.f}, {x1, -15.0f, -18.f}, {x1, -15.0f, 18.f}, {x0, -15.0f, 18.f}, mud, 1);
    }
    obj("bulk", {0, hullY, 0}, 78.f, 0.f);
    dimBracket({26.f, 0.f, 9.f}, {26.f, hullY, 9.f}, "Draft", 36.f, 38.f);
    dimBracket({-26.f, hullY, 9.f}, {-26.f, -15.0f, 9.f}, "Under-keel clearance", -58.f, 34.f);
    return;
  }

  // Beats 44–45 (03:57.990 .. 04:08.470): Cutter-suction dredger physically lowering shoaling sandbar with turbidity plume
  if (tl < 243.41f) {
    F u = s(237.99f, 243.41f, tl);
    cam({mix(64.f, 52.f, u), mix(18.f, 14.f, u), mix(64.f, 42.f, u)}, {-4.f, 1.f, -10.f}, 0.90f);
    embankments(82.f, true);
    drawDredger({0.f, -0.4f + 0.1f * sinf(tl * 1.9f), -4.f}, 6.8f);
    wakes.push_back({0.f, -4.f, 0.f, -1.f, 34.f, 14.f, 2.0f, false});
    water(false, 0.f, 0.f, 1.f);
  } else {
    underwaterBg = true;
    F u = s(243.41f, 248.47f, tl);
    cam({18.f, -4.f, 54.f}, {0, -8.f, 0}, 0.92f);
    for (int ix = -32; ix < 32; ix++) {
      F x0 = ix * 1.5f, x1 = (ix + 1) * 1.5f;
      F mound = 4.2f * expf(-sq(x0 / 12.f)) * (1.f - 0.72f * u);
      quad({x0, -11.f + mound, -14.f}, {x1, -11.f + mound, -14.f}, {x1, -11.f + mound, 14.f}, {x0, -11.f + mound, 14.f}, mud, 1);
    }
    // Cutter-suction ladder extending continuously from vessel above down into the shoaling crest + spinning cutterhead!
    boxRot({-6.5f, 1.5f, 3.f}, {1.7f, 24.f, 1.7f}, steel, 2, 0.f, 0.f, 0.38f);
    boxRot({-1.8f, -7.8f - 1.8f * u, 3.f}, {3.2f, 2.2f, 3.2f}, rgb(0xc88a32), 2, 0.f, tl * 4.5f, 0.38f);
    drawTurbidityCloud({0.f, -7.8f, 4.f}, 18.f, 4.5f, 0.16f, 0.28f);
    drawBedloadGrains(-20.f, 20.f, -10.5f, 1.f, 4.f, 160, 0.25f, 1.6f, true);
  }
}

void drawAct6() {
  t = 582.9f + tl;
  // Beat 46 (04:08.470 .. 04:13.280): Connected riverbank municipal intake approach
  if (tl < 253.28f) {
    F u = s(248.47f, 253.28f, tl);
    cam({mix(62.f, 36.f, u), mix(24.f, 2.5f, u), mix(82.f, 46.f, u)}, {-28.f, mix(2.f, -2.f, u), 0}, 0.88f);
    embankments(68.f, true);
    box({-48.f, 5.f, 0.f}, {10.f, 18.f, 10.f}, cement, 0, 0.f, 0.0f);
    box({-70.f, 7.5f, 0.f}, {36.f, 2.2f, 2.2f}, steel, 2);
    box({-92.f, 12.f, 0.f}, {16.f, 11.f, 18.f}, rgb(0xc8c3b8), 0);
    water(false, 0.f, 0.f, 1.f);
    return;
  }

  // Beat 54–55 (04:55.750 .. 05:06.480): Oblique transverse section showing 620 ft (189 m) navigation passage & passing bulk carrier
  if (tl >= 295.75f && tl < 306.48f) {
    F u = s(295.75f, 306.48f, tl);
    cam({mix(48.f, 24.f, u), mix(14.f, 8.f, u), mix(76.f, 64.f, u)}, {0, -2.5f, 0}, 0.90f);
    box({-32.f, -9.5f, 0.f}, {32.f, 10.5f, 18.f}, mud, 1);
    box({ 32.f, -9.5f, 0.f}, {32.f, 10.5f, 18.f}, mud, 1);
    box({0.f, -13.2f, 0.f}, {36.f, 3.8f, 18.f}, mud, 1);
    embankments(68.f, true);
    F sz = mix(42.f, -34.f, u);
    obj("bulk", {0.f, -3.8f + 0.08f * sinf(tl * 1.4f), sz}, 90.f, pi * 0.5f);
    wakes.push_back({0.f, sz, 0.f, -1.f, 90.f, 16.f, 3.8f, false});
    water(false, 0.f, 0.f, -1.f);
    if (tl >= 301.85f) dimBracket({-18.f, 1.5f, 44.f}, {18.f, 1.5f, 44.f}, "620 ft (189 m)", 28.f, 40.f);
    return;
  }

  // SECTION 9 REBUILD: Continuous 3D Longitudinal River + Volumetric Fluid Saltwater Wedge (ZERO opaque blue triangle!)
  underwaterBg = true;
  F highFresh = (tl >= 265.59f && tl < 270.72f) ? s(265.59f, 269.f, tl) : 0.f;
  F lowFresh  = (tl >= 270.72f && tl < 278.32f) ? s(270.72f, 277.f, tl) : ((tl >= 310.0f) ? s(310.f, 316.f, tl) : 0.f);
  F sillH     = (tl >= 278.32f && tl < 306.5f) ? (s(278.32f, 284.5f, tl) * 6.8f) : 0.f;
  F overtop   = (tl >= 292.32f && tl < 296.0f) ? s(292.32f, 295.0f, tl) : 0.f;

  cam({0.f, -2.2f, 82.f}, {0, -6.8f, 0}, 0.90f);
  // Continuous water surface plane at y = 0 (sea level datum)
  quad({-56, 0.f, -12}, {56, 0.f, -12}, {56, 0.f, 10}, {-56, 0.f, 10}, rgb(0x4f787d), -1);
  line({-48.f, 0.f, 10.f}, {48.f, 0.f, 10.f}, 2.0f);

  // Riverbed lying below sea level + irregular dredged sediment barrier
  for (int ix = -48; ix < 48; ix++) {
    F x0 = ix * 1.1f, x1 = (ix + 1) * 1.1f;
    F b0 = -13.2f - (x0 + 50.f) * 0.03f, b1 = -13.2f - (x1 + 50.f) * 0.03f;
    F s0 = sillH * expf(-sq((x0 - 8.f) / 6.8f)) * (0.94f + 0.06f * fbm(x0 * 0.4f, 0.5f));
    F s1 = sillH * expf(-sq((x1 - 8.f) / 6.8f)) * (0.94f + 0.06f * fbm(x1 * 0.4f, 0.5f));
    quad({x0, b0 + s0, -10.f}, {x1, b1 + s1, -10.f}, {x1, b1 + s1, 10.f}, {x0, b0 + s0, 10.f}, mud, 1);
    quad({x0, b0 + s0, 10.f}, {x1, b1 + s1, 10.f}, {x1, -22.f, 10.f}, {x0, -22.f, 10.f}, rgb(0x5a4532), 1);
  }
  // Connected municipal water intake tower, submerged screen & bank pump house at upstream left (x = -36)
  box({-36.f, -7.2f, 6.f}, {4.6f, 17.5f, 4.6f}, cement, 0);
  box({-33.5f, -10.2f, 6.f}, {2.4f, 2.6f, 2.8f}, steel, 2);
  box({-44.f, 1.2f, 6.f}, {12.f, 1.6f, 1.6f}, steel, 2); // Connecting supply pipe to bank

  // TRUE VOLUMETRIC FLUID SALTWATER DENSITY FIELD (replaces solid blue triangle!)
  F wedgeTipX = 28.f - 58.f * sat(0.45f - 0.35f * highFresh + 0.50f * lowFresh + 0.15f * overtop);
  renderVolumetricSaltFluid(wedgeTipX, 8.f, sillH, overtop, lowFresh, highFresh);

  // Subtle opposing micro-current tracers (outgoing freshwater upper layer vs creeping saline bottom layer)
  for (int i = 0; i < 120; i++) {
    F phF = fmodf(hsh(i, 61) + tl * 0.28f * (1.f + 0.8f * highFresh - 0.5f * lowFresh), 1.f);
    softCircle({mix(-46.f, 48.f, phF), -1.2f - hsh(i, 63) * 4.2f, 9.5f}, 1.5f, 0.86f, 0.74f, 0.52f, 0.45f);
    if (i < 64) {
      F phS = fmodf(hsh(i, 71) + tl * 0.14f, 1.f);
      F sx = mix(50.f, max((sillH > 2.f && overtop < 0.1f) ? 14.f : -34.f, wedgeTipX + 2.f), phS);
      softCircle({sx, -12.6f + hsh(i, 73) * 3.8f * phS, 9.6f}, 1.6f, 0.32f, 0.72f, 0.86f, 0.48f);
    }
  }
  if (tl < 257.24f) title("Sea level datum", 0.14f, 0.14f, 34.f);
  else if (tl >= 278.32f && tl < 285.89f) title("July 2023", 0.10f, 0.12f, 40.f);
  else if (tl >= 292.32f && tl < 296.0f) title("September 20, 2023", 0.16f, 0.12f, 40.f);
}

void drawAct7() {
  t = 582.9f + tl;
  if (tl < 330.98f) {
    F u = s(317.36f, 330.98f, tl);
    cam({mix(48.f, 0.f, u), mix(188.f, 148.f, u), mix(142.f, 124.f, u)}, {-12, 0, -28}, 0.78f);
    renderWaxLakeDelta(0.18f, 0.10f);
    if (tl >= 324.75f) { tag("Wax Lake Outlet", {-38, 6, -68}, 36.f); tag("Atchafalaya", {54, 6, -68}, 36.f); tag("Morgan City", {38, 8, -110}, 34.f); }
    return;
  }
  if (tl < 339.12f) {
    F u = s(330.98f, 339.12f, tl);
    cam({mix(-86.f, -54.f, u), mix(88.f, 64.f, u), mix(-10.f, -34.f, u)}, {-34, 0, -108}, 0.80f);
    renderWaxLakeDelta(0.05f + 0.08f * u, 0.0f);
    title("1941", 0.08f, 0.11f, 44.f);
    return;
  }
  if (tl < 347.20f) {
    underwaterBg = true; F u = s(339.12f, 347.20f, tl);
    cam({mix(-16.f, 8.f, u), -2.5f, 52.f}, {0, -6.5f, 0}, 0.92f);
    for (int ix = -32; ix < 32; ix++) {
      F x0 = ix * 1.6f, x1 = (ix + 1) * 1.6f;
      F plat0 = 3.8f * expf(-sq(x0 / 18.f)) * u, plat1 = 3.8f * expf(-sq(x1 / 18.f)) * u;
      quad({x0, -8.5f + plat0, -12.f}, {x1, -8.5f + plat1, -12.f}, {x1, -8.5f + plat1, 12.f}, {x0, -8.5f + plat0, 12.f}, mud, 1);
    }
    drawTurbidityCloud({0.f, -5.f, 4.f}, 28.f, 4.f, 0.12f, 0.24f);
    drawBedloadGrains(-28.f, 28.f, -7.8f, 3.f, 4.f, 240, 0.28f, 1.0f, true);
    return;
  }
  if (tl < 389.52f) {
    F emerge = s(347.20f, 355.5f, tl), grow80 = s(368.12f, 375.8f, tl), veg = s(361.92f, 368.12f, tl);
    F storm = (tl >= 375.82f && tl < 382.06f) ? s(375.82f, 378.8f, tl) * (1.f - s(379.5f, 382.06f, tl)) : 0.f;
    F u = s(347.20f, 389.52f, tl);
    cam({mix(-68.f, 18.f, u), mix(64.f, 148.f, s(373.f, 386.f, tl)), mix(52.f, 118.f, u)}, {-28.f, 0, -6.f}, 0.78f);
    renderWaxLakeDelta(0.28f + 0.42f * emerge + 0.30f * grow80, veg, storm, 0.f, 0.f, (tl >= 361.92f && tl < 368.12f));
    if (tl < 353.28f) title("1973", 0.08f, 0.10f, 44.f);
    else if (tl >= 368.12f && tl < 375.82f) title("1980s+  •  illustrative reconstruction", 0.5f, 0.90f, 30.f);
    if (storm > 0.15f) {
      for (int i = 0; i < 800; i++) {
        F x = hsh(i, 711) * W, y = fmodf(hsh(i, 713) + tl * 1.1f, 1.f) * H;
        cairo_move_to(cr, x, y); cairo_line_to(cr, x - W * 0.003f, y + W * 0.008f);
      }
      cairo_set_source_rgba(cr, 0.85, 0.92, 0.98, 0.25f * storm); cairo_set_line_width(cr, 1.2f); cairo_stroke(cr);
    }
    return;
  }
  if (tl < 399.36f) {
    F u = s(389.52f, 399.36f, tl), storm = (tl >= 397.01f) ? 1.f : 0.f;
    cam({mix(22.f, 10.f, u), 5.5f, 44.f}, {-8, 0.5f, 0}, 0.94f);
    F subs = 2.4f * u, seaR = 1.6f * u;
    box({-20.f, -4.5f - subs, 0.f}, {44.f, 9.5f, 18.f}, mud, 1);
    box({-20.f, 0.3f - subs, 0.f}, {44.f, 1.2f, 18.f}, rgb(0x4c5d30), 4);
    for (int k = 0; k < 10; k++) obj("bald", {-34.f + k * 3.4f, 0.7f - subs, -2.f + (hsh(k, 8) - 0.5f) * 6.f}, 5.5f + 2.f * hsh(k, 11), k);
    line({-44.f, 0.f, 10.f}, {44.f, 0.f, 10.f}, 2.4f);
    waterY = seaR; water(false, 0.f, -1.5f * storm, 0.f);
    dimBracket({12.f, 0.f, 10.f}, {12.f, seaR, 10.f}, "Sea-level rise", 32.f, 32.f);
    dimBracket({-4.f, 0.f, 10.f}, {-4.f, -subs, 10.f}, "Subsidence", -32.f, 32.f);
    return;
  }
  if (tl < 423.83f) {
    if (tl < 408.64f) {
      cam({-42.f, 22.f, 76.f}, {0, 4.f, 0}, 0.88f);
      embankments(62.f, true); gates(6, 14.f, 1.5f, false); water(false, 0.f, 0.f, 1.f);
    } else if (tl < 413.23f) {
      cam({88.f, 22.f, 84.f}, {-32.f, 4.f, 0}, 0.82f);
      embankments(88.f, true); obj("bulk", {-46.f, -5.2f, 0}, 148.f, pi * 0.5f);
      for (int i = 0; i < 6; i++) obj("grain", {-118.f, 9.f, i * 20.f - 50.f}, 21.f);
      water(false, 0.f, 0.f, -1.f);
    } else {
      F u = s(413.23f, 423.83f, tl);
      cam({mix(-16.f, 24.f, u), mix(42.f, 128.f, u), mix(72.f, 118.f, u)}, {0, 0, -10}, 0.78f);
      renderWaxLakeDelta(0.75f + 0.25f * u, 0.85f);
    }
    return;
  }
  F u = s(423.83f, 443.52f, tl), seaRise = 0.65f * s(438.f, 443.52f, tl);
  cam({mix(-68.f, 12.f, u), mix(68.f, 118.f, u), mix(64.f, 98.f, u)}, {mix(-34.f, -12.f, u), 0, -6.f}, 0.78f);
  renderWaxLakeDelta(0.95f, 0.90f, 0.f, seaRise);
}

void drawAct8() {
  t = 582.9f + tl;
  if (tl < 456.23f) {
    if (tl < 446.6f) {
      F u = s(443.52f, 446.6f, tl);
      cam({mix(26.f, 34.f, u), 26.f, -84.f}, {74.f, 3.f, -24.f}, 0.90f);
      haze = rgb(0x98a6ac); skyZenith = rgb(0x2d4356); sunDir = V{-0.52f, 0.46f, 0.72f}.unit();
      waterHeadDrop = 3.4f; speed = 7.2f;
      embankments(88.f, true); gates(11, 13.4112f, 3.2f, true);
      drawInflowWingWalls(true, 1.0f, 0.85f);
      eddyX = 72.f; eddyZ = -26.f; eddyRad = 28.f; eddyStr = 0.82f;
      water(true, 3.2f, 0.f, 1.f);
      title("1973  •  Old River", 0.14f, 0.10f, 36.f);
    } else {
      underwaterBg = true; F u = s(446.6f, 456.23f, tl);
      cam({mix(16.f, 8.f, u), -12.f, 64.f}, {0, -14.f, 0}, 1.00f);
      box({0, -2.5f, 0}, {58.f, 3.2f, 20.f}, cement, 0);
      for (int i = -5; i <= 5; i++) box({i * 4.6f, -17.716f, 5.5f}, {0.56f, 27.432f, 0.56f}, steel, 2);
      for (int i = -65; i < 65; i++) {
        F x0 = i * 0.72f, x1 = (i + 1) * 0.72f, y0 = -4.0f - 15.0f * s(26.f, 4.f, fabsf(x0));
        quad({x0, y0, -8.f}, {x1, y0, -8.f}, {x1, y0, 8.f}, {x0, y0, 8.f}, mud, 1);
      }
      drawDumpingRocks(u, 14.f, -2.f, 7.f, 6.f, -17.5f, 46, -999.f);
    }
    return;
  }
  if (tl < 462.64f) {
    F u = s(456.23f, 462.64f, tl);
    cam({mix(-68.f, -42.f, u), mix(52.f, 44.f, u), mix(56.f, 42.f, u)}, {-30.f, 0, -8.f}, 0.82f);
    renderWaxLakeDelta(mix(0.32f, 0.72f, u), mix(0.10f, 0.48f, u));
    title("1973  •  Wax Lake Delta", 0.16f, 0.10f, 36.f);
    return;
  }
  if (tl < 466.47f) {
    underwaterBg = true;
    cam({8.f, -11.5f, 48.f}, {0, -13.f, 0}, 1.04f);
    box({0, -2.5f, 0}, {58.f, 3.2f, 20.f}, cement, 0);
    for (int i = -5; i <= 5; i++) {
      box({i * 4.6f, -17.716f, 5.5f}, {0.56f, 27.432f, 0.56f}, steel, 2);
      box({i * 4.6f, -17.716f, 5.82f}, {0.78f, 27.432f, 0.14f}, rust, 2);
    }
    for (int i = -65; i < 65; i++) {
      F x0 = i * 0.72f, x1 = (i + 1) * 0.72f, y0 = -4.0f - 15.2f * s(26.f, 4.f, fabsf(x0));
      quad({x0, y0, 8.f}, {x1, y0, 8.f}, {x1, -34.f, 8.f}, {x0, -34.f, 8.f}, mud, 1);
    }
    drawTurbidityCloud({0.f, -12.f, 8.5f}, 20.f, 4.f, 0.12f, 0.25f);
    drawBedloadGrains(-22.f, 22.f, -17.f, -4.f, 8.5f, 150, 0.25f, 1.8f, false);
    return;
  }
  // Beat 85 (07:46.470 .. 07:50.320): Final cinematic aerial pullback over living asymmetric Wax Lake Delta!
  F u = s(466.47f, 470.32f, tl);
  cam({mix(-48.f, -16.f, u), mix(58.f, 134.f, u), mix(54.f, 126.f, u)}, {-28.f, 0, 2.f}, 0.80f);
  renderWaxLakeDelta(1.0f, 0.94f);
}
