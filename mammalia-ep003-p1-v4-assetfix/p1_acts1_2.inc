void drawAct1() {
  if (tl < 4.40f) {
    F u = tl / 4.40f;
    underwaterBg = false; haze = rgb(0xc48b64); bgTop = rgb(0x284359); sunDir = V{-0.6f, 0.32f, -0.7f}.unit(); sunCol = rgb(0xffcf96); fogDensity = 0.055f;
    cam(easeV({-0.10f, 0.46f, 2.80f}, {0.18f, 0.34f, 2.28f}, u), {0.05f, 0.10f, 0.0f}, 0.94f);
    drawZoneShallows(-1.25f, true);
    for (int i = 0; i < 5; i++) {
      F fU = (tl - (0.62f + i * 0.25f)) / 1.95f, bx = -0.95f + i * 0.38f, bz = -0.25f + (i % 2) * 0.42f;
      if (fU >= -0.05f && fU <= 1.05f) {
        F arc = max(0.f, 4.f * fU * (1.f - fU));
        drawFish("fish_tetra", {bx + fU * 0.85f, -0.05f + arc * (0.46f + 0.14f * (i % 3)), bz},
                 0.23f, 0.0f, (0.5f - fU) * 1.25f, 0.12f * sinf(tl * 18.f + i), 0.16f * sinf(tl * 18.f + i), 0.85f, tl * 22.f + i * 1.7f);
      }
      if (fU > 0.0f && fU < 0.7f) splashes.push_back({bx, bz, fU * 0.65f, sat(1.f - fU * 1.4f)});
      if (fU > 0.95f) { F sd = fU - 0.95f; splashes.push_back({bx + 0.85f, bz, sd * 0.95f, sat(1.f - sd * 1.5f)}); }
    }
    drawWaterSurface(0.0f, false, 0.74f);
  } else if (tl < 6.88f) {
    F u = (tl - 4.40f) / 2.48f; underwaterBg = true; fogDensity = 0.21f; causticStr = 0.45f;
    cam(easeV({-0.22f, -0.32f, 1.48f}, {0.14f, -0.26f, 1.25f}, u), {0.0f, -0.15f, 0.0f}, 0.98f);
    drawZoneShallows(-1.38f, true);
    drawWaterSurface(0.0f, true, 0.64f);
    for (int i = 0; i < 3; i++) {
      F px = -0.38f + i * 0.40f + u * 0.10f;
      F py = -0.12f - i * 0.05f + sinf(tl * 2.2f + i) * 0.020f;
      F pz = -0.12f + (i % 2) * 0.24f;
      drawFish("fish_tetra", {px, py, pz}, 0.22f, 0.20f + i * 0.45f, -0.05f, 1.28f + 0.18f * sinf(tl * 2.4f + i),
               0.10f, 0.22f, tl * 9.f + i * 2.f);
    }
    drawSiltMotes(55, 1.0f, 0.22f);
  } else if (tl < 10.48f) {
    F u = (tl - 6.88f) / 3.60f; underwaterBg = true; fogDensity = 0.20f; causticStr = 0.42f;
    cam(easeV({0.18f, -0.28f, 1.25f}, {0.08f, -0.20f, 0.96f}, u), {-0.08f, -0.20f, 0.0f}, 1.02f);
    drawZoneShallows(-1.42f, true);
    drawWaterSurface(0.0f, true, 0.60f);

    F approach = ease(6.88f, 9.05f, tl);
    F followThrough = ease(9.05f, 10.48f, tl);
    V headP = easeV({0.58f, -0.96f, -0.22f}, {-0.04f, -0.20f, 0.0f}, approach) + V{-0.14f * followThrough, 0.02f * followThrough, 0.0f};
    F jaw = 0.45f * ease(8.45f, 9.05f, tl) * (1.f - ease(9.68f, 10.08f, tl));

    EelPose ep; ep.useHero = true;
    ep.headPos = headP;
    ep.yaw = mix(0.28f, 0.04f, approach);
    ep.pitch = mix(-0.48f, -0.18f, approach);
    ep.jawOpen = jaw;
    ep.finPhase = tl * 15.f; ep.sCurve = 0.36f; ep.vWave = 0.14f; ep.sPhase = tl * 3.6f;
    EelAnchors anc = drawEel(ep);

    F suction = ease(8.90f, 9.72f, tl);
    if (suction < 0.99f) {
      V startP = {-0.24f, -0.19f, 0.0f};
      V mouthMid = anc.mouth - V{0.0f, 0.024f, 0.0f};
      V deepEnd = anc.throat - anc.fwdDir * 0.15f - V{0.0f, 0.020f, 0.0f};
      F q = suction * suction * (2.f - suction);
      // 2-stage quadratic Bezier through the exact center of the open mouth into the throat!
      V preyP = startP * sq(1.f - q) + mouthMid * (2.f * (1.f - q) * q) + deepEnd * sq(q);
      clipActive = true; clipOrigin = anc.mouth - anc.fwdDir * 0.03f; clipNormal = anc.fwdDir;
      drawFish("fish_tetra", preyP, 0.20f, mix(0.18f, 0.04f, q), -0.10f, mix(1.15f, 0.30f, q), 0.06f, 0.18f * (1.f - q), tl * 14.f);
      clipActive = false;
    }
    if (tl > 9.80f) drawGillBubbles(anc.gillL, anc.gillR, tl - 9.80f, 22);
    drawSiltMotes(60, 1.2f, 0.24f);
  } else if (tl < 15.68f) {
    F u = (tl - 10.48f) / 5.20f; underwaterBg = true; fogDensity = 0.23f;
    cam(easeV({-0.32f, -0.48f, 1.92f}, {0.32f, -0.44f, 1.72f}, u), {0.10f, -0.46f, -0.10f}, 0.94f);
    drawZoneShallows(-1.45f, true);
    drawWaterSurface(0.0f, true, 0.54f);
    V predP = easeV({-1.85f, -0.56f, -1.75f}, {1.85f, -0.36f, 0.28f}, u);
    V predDir = V{3.70f, 0.20f, 2.03f}.unit();
    V predMouth = predP + predDir * 0.28f;
    F grab = ease(13.05f, 13.68f, tl);
    if (grab < 0.99f) {
      V tPos = mix({0.18f, -0.46f, -0.54f}, predP - predDir * 0.06f, grab * grab);
      clipActive = true; clipOrigin = predMouth - predDir * 0.14f; clipNormal = predDir;
      drawFish("fish_tetra", tPos, 0.20f, 0.5f, 0.05f, 1.15f, 0.12f, 0.16f, tl * 12.f);
      clipActive = false;
    }
    drawFish("fish_pred", predP, 0.68f, -0.50f, 0.06f, 0.0f, 0.0f, 0.72f, tl * 14.f);
    if (tl > 13.55f) drawGillBubbles(predP + V{0.08f, 0, -0.05f}, predP + V{0.08f, 0, 0.05f}, tl - 13.55f, 10);
    drawSiltMotes(58, 1.0f, 0.22f);
  } else if (tl < 24.00f) {
    F u = (tl - 15.68f) / 8.32f; underwaterBg = false; fogDensity = 0.04f; haze = rgb(0x889b94); bgTop = rgb(0x284b5a); sunDir = V{-0.5f, 0.65f, 0.4f}.unit();
    cam(easeV({0.0f, 2.35f, 5.25f}, {0.35f, 3.95f, 4.65f}, u), {0.0f, -0.35f, 0.0f}, 0.88f);
    drawZoneShallows(-1.25f, true);
    V eelHeads[26];
    for (int i = 0; i < 26; i++) {
      F ang = hsh(i, 101) * 6.283f, r = mix(2.65f + hsh(i, 21) * 2.45f, 1.22f + hsh(i, 27) * 1.35f, ease(0.0f, 1.0f, sat(u * (0.75f + 0.45f * hsh(i, 31)))));
      eelHeads[i] = {cosf(ang) * r + 0.3f * sinf(tl * 0.6f + i), -0.56f - hsh(i, 33) * 0.38f, sinf(ang) * r};
      EelPose ep; ep.useHero = false; ep.headPos = eelHeads[i];
      ep.yaw = ang + (hsh(i, 37) - 0.5f) * 0.72f; ep.scale = 0.76f + hsh(i, 39) * 0.38f;
      ep.sCurve = 0.38f + 0.14f * hsh(i, 43); ep.vWave = 0.06f; ep.sPhase = tl * 3.2f + i * 1.7f; ep.finPhase = tl * 12.f + i;
      drawEel(ep);
    }
    for (int i = 0; i < 44; i++) {
      F spd = 0.34f + 0.28f * hsh(i, 8), ang = hsh(i, 5) * 6.283f + tl * spd;
      F rad = 0.18f + 1.12f * sqrtf(hsh(i, 9)) * (1.f - 0.18f * u);
      V fp = {cosf(ang) * rad + 0.15f * sinf(tl * 1.3f + i), -0.34f + (hsh(i, 13) - 0.5f) * 0.22f, sinf(ang) * rad + 0.15f * cosf(tl * 1.1f + i)};
      V flee = {0, 0, 0};
      for (int e = 0; e < 26; e++) {
        V d = fp - eelHeads[e]; d.y = 0; F dl = len(d) + 1e-4f;
        if (dl < 0.95f) flee = flee + d * ((0.95f - dl) * 0.45f / dl);
      }
      fp = fp + flee;
      drawFish("fish_tetra", fp, 0.17f + 0.03f * hsh(i, 17), -ang + pi * 0.5f + 0.25f * sinf(tl * 2.5f + i), 0.0f, 0.15f * sinf(tl * 3.f + i), 0.0f, 0.65f, tl * 18.f + i * 1.9f);
    }
    drawWaterSurface(0.0f, false, 0.40f);
    docTitleCard("IRIRI RIVER BASIN · NORTHERN BRAZIL", "100+ ELECTROPHORUS VOLTAI CONVERGING IN SHALLOWS", ease(19.5f, 20.4f, tl) * (1.f - ease(23.2f, 23.9f, tl)));
  } else if (tl < 33.44f) {
    F u = (tl - 24.00f) / 9.44f; underwaterBg = false; fogDensity = 0.035f; haze = rgb(0x6d8078); bgTop = rgb(0x223e4a);
    cam(easeV({-0.42f, 5.10f, 1.45f}, {0.22f, 4.35f, 0.78f}, u), {0.0f, -0.45f, 0.0f}, 0.90f);
    drawZoneShallows(-1.25f, false);
    for (int i = 0; i < 18; i++) {
      F ang = hsh(i, 201) * 6.283f, r = mix(2.45f + hsh(i, 205) * 0.9f, 0.25f + hsh(i, 209) * 1.1f, u);
      EelPose ep; ep.useHero = (i == 0); ep.headPos = {cosf(ang) * r, -0.68f - (i % 3) * 0.14f, sinf(ang) * r};
      ep.yaw = ang + (hsh(i, 213) - 0.5f) * 0.65f + 0.15f * sinf(tl + i); ep.scale = (i == 0) ? 1.12f : (0.80f + hsh(i, 45) * 0.34f);
      ep.sCurve = 0.40f; ep.vWave = 0.05f; ep.sPhase = tl * 3.4f + i * 1.3f; ep.finPhase = tl * 13.f + i;
      drawEel(ep);
    }
    for (int i = 0; i < 48; i++) {
      F ang = hsh(i, 7) * 6.283f + tl * (0.55f + 0.25f * hsh(i, 11)), rad = 0.10f + 0.98f * sqrtf(hsh(i, 19));
      drawFish("fish_tetra", {cosf(ang) * rad, -0.22f + 0.06f * sinf(tl * 2.f + i), sinf(ang) * rad}, 0.17f, -ang + pi * 0.5f, 0, 0, 0, 0.72f, tl * 20.f + i * 1.7f);
    }
    drawWaterSurface(0.0f, false, 0.32f);
    docLabel("LENGTH: UP TO 1.8 M (6 FT)", 0.50f, 0.12f, 30.f, ease(24.8f, 25.5f, tl) * (1.f - ease(28.0f, 28.8f, tl)));
  } else if (tl < 41.36f) {
    F u = (tl - 33.44f) / 7.92f, slowT = 33.44f + (tl - 33.44f) * 0.25f, syncCurl = ease(0.22f, 0.78f, u);
    underwaterBg = false; fogDensity = 0.04f; elecFlash = 0.42f * ease(0.66f, 0.86f, u) * (0.6f + 0.4f * sinf(tl * 24.f));
    cam(easeV({0.0f, 4.00f, 1.15f}, {0.75f, 3.55f, 1.05f}, u), {0.0f, -0.45f, 0.0f}, 0.94f);
    drawZoneShallows(-1.25f, false);
    const F cPos[][3] = {{-1.15f,-0.52f,-0.65f},{0.95f,-0.56f,-0.82f},{1.28f,-0.50f,0.42f},{-0.25f,-0.58f,1.18f},{-1.32f,-0.54f,0.55f},{0.32f,-0.62f,-1.25f},{0.58f,-0.55f,1.05f}};
    for (int i = 0; i < 7; i++) {
      EelPose ep; ep.useHero = (i < 2); ep.headPos = {cPos[i][0], cPos[i][1], cPos[i][2]};
      ep.yaw = atan2f(cPos[i][2], cPos[i][0]) + pi * 0.35f; ep.scale = 0.94f + 0.14f * hsh(i, 61);
      ep.sCurve = 0.24f * (1.f - syncCurl); ep.cCoil = 0.88f * syncCurl; ep.vWave = 0.04f; ep.sPhase = slowT * 2.5f + i; ep.finPhase = slowT * 10.f + i;
      drawEel(ep);
    }
    F leap = ease(0.68f, 1.0f, u);
    for (int i = 0; i < 32; i++) {
      F ang = hsh(i, 3) * 6.283f + slowT * 0.5f, rad = (0.12f + 0.78f * sqrtf(hsh(i, 12))) * (1.f + 0.45f * leap);
      drawFish("fish_tetra", {cosf(ang) * rad, -0.22f + leap * (0.42f + 0.28f * hsh(i, 29)), sinf(ang) * rad},
               0.17f, -ang + 0.8f, leap * 0.85f, 0, 0.35f * leap, 0.85f, tl * 22.f + i);
    }
    drawWaterSurface(0.0f, false, 0.34f);
    if (syncCurl > 0.35f) drawSoftWave({0.0f, -0.45f, 0.0f}, 0.45f + syncCurl * 1.45f, syncCurl * 0.65f);
  } else {
    F u = (tl - 41.36f) / 14.48f; underwaterBg = false; fogDensity = 0.055f;
    haze = mix(rgb(0xa47458), rgb(0x3a4856), u); bgTop = mix(rgb(0x2d435a), rgb(0x101c2a), u);
    sunDir = V{-0.65f, 0.22f, -0.72f}.unit(); sunCol = mix(rgb(0xffb878), rgb(0x8aa8c4), u);
    if (tl < 48.68f) cam(easeV({-2.35f, 1.15f, 3.45f}, {-1.55f, 0.95f, 2.85f}, (tl - 41.36f) / 7.32f), {0.0f, 0.08f, -0.55f}, 0.90f);
    else cam(easeV({1.55f, 0.65f, 2.35f}, {1.05f, 0.55f, 2.05f}, (tl - 48.68f) / 7.16f), {-0.20f, -0.05f, -0.55f}, 0.96f);
    drawZoneShoreline(-1.25f);
    for (int i = 0; i < 4; i++) {
      EelPose ep; ep.useHero = false; ep.headPos = {-1.4f + i * 0.95f + u * 1.15f, -0.22f - (i % 2) * 0.14f, -0.35f - i * 0.38f};
      ep.yaw = 3.14f + 0.18f * sinf(tl + i); ep.sCurve = 0.36f; ep.vWave = 0.08f; ep.sPhase = tl * 2.5f + i; ep.finPhase = tl * 10.f;
      drawEel(ep);
    }
    drawWaterSurface(0.0f, false, 0.64f);
    docTitleCard("IRIRI RIVER · FIRST OBSERVED 2012", "2014 FIELD EXPEDITION · 5 MASS HUNTS RECORDED IN 3 DAYS", ease(43.2f, 44.2f, tl) * (1.f - ease(53.0f, 54.5f, tl)));
  }
}

void drawAct2() {
  if (tl < 63.04f) {
    F u = (tl - 55.84f) / 7.20f; underwaterBg = true; fogDensity = 0.19f; causticStr = 0.44f;
    bgTop = rgb(0x2e4a44); bgBot = rgb(0x091618); haze = rgb(0x142624);
    cam(easeV({-0.58f, -0.58f, 2.48f}, {0.18f, -0.72f, 2.08f}, u), {0.0f, -0.95f, -0.35f}, 0.92f);
    drawZoneDeepForest(-1.55f, false);
    drawWaterSurface(0.0f, true, 0.56f);
    const F ePos[][4] = {{-0.92f,-1.22f,0.18f,0.22f},{0.38f,-1.30f,-0.42f,0.55f},{-0.18f,-1.08f,-1.18f,2.85f}};
    for (int i = 0; i < 3; i++) {
      EelPose ep; ep.useHero = (i == 0); ep.headPos = {ePos[i][0], ePos[i][1], ePos[i][2]}; ep.yaw = ePos[i][3];
      ep.pitch = 0.08f * sinf(tl * 1.4f + i); ep.pitchTail = -0.10f; ep.sCurve = 0.44f; ep.vWave = 0.15f; ep.sPhase = tl * 1.1f + i * 2.f; ep.finPhase = tl * 5.5f + i; ep.finAmp = 0.38f;
      drawEel(ep);
    }
    drawSiltMotes(60, 0.8f, 0.22f);
  } else if (tl < 71.52f) {
    F u = (tl - 63.04f) / 8.48f; underwaterBg = false; fogDensity = 0.075f; haze = rgb(0x526564); bgTop = rgb(0x1f3644); sunDir = V{-0.5f, 0.42f, 0.7f}.unit();
    cam(easeV({-0.58f, 0.22f, 0.96f}, {-0.34f, 0.16f, 0.84f}, u), {0.0f, 0.02f, 0.0f}, 1.08f);
    drawZoneDeepForest(-1.55f, false);
    F rise = ease(63.40f, 65.50f, tl), sink = ease(69.10f, 71.40f, tl);
    EelPose ep; ep.useHero = true; ep.headPos = {0.0f, -0.42f + 0.54f * rise - 0.56f * sink, 0.0f};
    ep.yaw = 0.22f; ep.pitch = -0.58f * (1.f - 0.35f * sink); ep.pitchTail = -0.22f;
    ep.jawOpen = 0.44f * ease(66.50f, 67.45f, tl) * (1.f - ease(68.25f, 68.95f, tl));
    ep.sCurve = 0.34f; ep.vWave = 0.10f; ep.sPhase = tl * 2.2f; ep.finPhase = tl * 9.0f;
    drawEel(ep);
    if (tl > 64.1f && tl < 70.5f) { F rAge = fmodf(tl - 64.1f, 1.5f); splashes.push_back({0.0f, 0.0f, 0.06f + rAge * 0.36f, sat(1.f - rAge * 0.7f)}); }
    drawWaterSurface(0.0f, false, 0.62f);
  } else if (tl < 82.32f) {
    F u = (tl - 71.52f) / 10.80f; darkDiagBg = true; underwaterBg = false; fogDensity = 0.025f;
    F xAmt = ease(0.0f, 0.16f, u) * (1.f - ease(0.88f, 1.0f, u)), ang = mix(-0.46f, 0.36f, u);
    cam({sinf(ang) * 0.62f, 0.06f + 0.05f * sinf(u * pi), cosf(ang) * 0.62f}, {0.11f, -0.01f, 0.0f}, 1.15f);
    EelPose ep; ep.useHero = true; ep.headPos = {0.0f, 0.0f, 0.0f}; ep.yaw = 0.0f; ep.pitch = 0.04f;
    ep.jawOpen = 0.34f * (0.72f + 0.28f * sinf(tl * 1.8f)); ep.sCurve = 0.26f; ep.vWave = 0.10f; ep.sPhase = tl * 1.4f; ep.finPhase = tl * 6.0f;
    ep.xray = xAmt; ep.buccalGlow = xAmt;
    EelAnchors anc = drawEel(ep);
    F sc = W / 1920.f;
    if (xAmt > 0.15f) {
      for (int i = 0; i < 16; i++) {
        F pu = fmodf(tl * 0.65f + hsh(i, 19), 1.0f), a = hsh(i, 23) * 6.283f;
        V sp = proj(anc.mouth + V{(hsh(i, 29) - 0.3f) * 0.06f, sinf(a) * 0.025f * pu, cosf(a) * 0.035f * pu});
        if (sp.z > 0.1f) { cairo_set_source_rgba(cr, 0.52, 0.94, 1.0, (1.f - pu) * 0.88 * xAmt); cairo_arc(cr, sp.x, sp.y, 2.8f * sc, 0, 2 * pi); cairo_fill(cr); }
      }
    }
    drawCallout(anc.mouth, "BUCCAL CAVITY · ~80% OXYGEN FROM AIR", 190.f, -125.f, ease(72.5f, 73.5f, tl) * (1.f - ease(81.0f, 82.0f, tl)));
  } else if (tl < 85.60f) {
    F u = (tl - 82.32f) / 3.28f; underwaterBg = true; fogDensity = 0.21f;
    cam(easeV({0.55f, -0.92f, 1.52f}, {0.32f, -0.72f, 1.36f}, u), {0.0f, -1.10f, 0.0f}, 0.96f);
    drawZoneDeepForest(-1.55f, false);
    EelPose ep; ep.headPos = easeV({-0.12f, -1.36f, 0.0f}, {-0.32f, -0.92f, 0.08f}, u);
    ep.yaw = 0.18f; ep.pitch = mix(-0.08f, -0.45f, u); ep.pitchTail = 0.16f; ep.sCurve = 0.40f; ep.vWave = 0.16f; ep.sPhase = tl * 2.2f; ep.finPhase = tl * 9.5f;
    drawEel(ep); drawSiltMotes(55, 0.9f, 0.22f);
  } else if (tl < 96.72f) {
    F u = (tl - 85.60f) / 11.12f, depart = ease(94.6f, 96.7f, tl);
    underwaterBg = false; fogDensity = 0.045f; haze = rgb(0x465a6a); bgTop = rgb(0x1a2d40); sunDir = V{-0.4f, 0.35f, 0.8f}.unit(); sunCol = rgb(0xa8c8e0);
    cam(easeV({0.0f, 2.25f, 3.80f}, {0.62f, 2.60f, 3.45f}, u), {depart * 1.4f, -0.15f, 0.0f}, 0.90f);
    drawZoneDeepForest(-1.55f, true);
    for (int i = 0; i < 16; i++) {
      F ang = hsh(i, 301) * 6.283f + tl * (0.20f + 0.12f * hsh(i, 307)), rad = 0.38f + hsh(i, 41) * 1.45f;
      EelPose ep; ep.useHero = (i < 2);
      ep.headPos = mix({cosf(ang) * rad, -0.04f - (i % 3) * 0.07f, sinf(ang) * rad}, {1.8f + hsh(i, 47) * 1.6f, -0.22f, (hsh(i, 53) - 0.5f) * 1.8f}, depart);
      ep.yaw = mix(ang + pi * 0.5f + (hsh(i, 311) - 0.5f) * 0.4f, pi, depart); ep.pitch = -0.18f * (1.f - depart);
      ep.scale = 0.85f + hsh(i, 59) * 0.25f; ep.sCurve = 0.38f; ep.vWave = 0.08f; ep.sPhase = tl * 2.8f + i; ep.finPhase = tl * 11.f + i;
      drawEel(ep);
    }
    drawWaterSurface(0.0f, false, 0.50f);
  } else if (tl < 103.84f) {
    F u = (tl - 96.72f) / 7.12f; underwaterBg = true; fogDensity = 0.23f; causticStr = 0.26f;
    bgTop = rgb(0x162b34); bgBot = rgb(0x050c10); haze = rgb(0x0b171d); sunCol = rgb(0x98c2dc);
    cam(easeV({0.62f, -0.64f, 1.95f}, {-0.28f, -0.68f, 1.65f}, u), {-0.10f, -0.94f, -0.15f}, 0.94f);
    drawZoneRootHabitat(-1.38f, false);
    drawFish("fish_tetra", {-0.78f, -1.10f, -0.28f}, 0.21f, 0.35f, 0, 0, 0, 0.22f, tl * 8.f);
    drawFish("fish_tetra", {-0.50f, -1.15f, -0.45f}, 0.19f, -0.25f, 0, 0, 0, 0.22f, tl * 8.5f + 1.5f);
    EelPose ep; ep.useHero = true; ep.headPos = easeV({1.15f, -0.88f, 0.18f}, {-0.12f, -0.96f, -0.04f}, u);
    ep.yaw = 0.12f + 0.08f * sinf(tl * 1.2f); ep.sCurve = 0.38f; ep.vWave = 0.15f; ep.sPhase = tl * 2.6f; ep.finPhase = tl * 11.5f;
    drawEel(ep); drawSiltMotes(55, 0.7f, 0.18f);
  } else {
    F u = (tl - 103.84f) / 7.92f; underwaterBg = true; fogDensity = 0.24f; causticStr = 0.24f;
    bgTop = rgb(0x142830); bgBot = rgb(0x050b0f); haze = rgb(0x0a151a); sunCol = rgb(0x90bad4);
    F ang = mix(-0.22f, 0.18f, u);
    cam({sinf(ang) * 1.48f, -0.76f, cosf(ang) * 1.48f}, {-0.18f, -0.96f, -0.10f}, 1.02f);
    drawZoneRootHabitat(-1.38f, false);
    drawFish("fish_tetra", {-0.68f, -1.04f, -0.14f}, 0.21f, 0.20f, 0, 0, 0, 0.24f, tl * 9.f);
    EelPose ep; ep.useHero = true; ep.headPos = easeV({0.35f, -0.94f, 0.06f}, {-0.16f, -0.96f, -0.04f}, u);
    ep.yaw = 0.08f; ep.sCurve = 0.36f; ep.vWave = 0.14f; ep.sPhase = tl * 2.2f; ep.finPhase = tl * 10.f;
    drawEel(ep); drawSiltMotes(50, 0.7f, 0.18f);
  }
}
