
void drawAct10() {
  if (tl < 337.080f) {
    // S59: Return to Dense Flooded Amazon Timber at Twilight (2 dynamic cuts; eels approaching from deeper background!)
    labMode = false; underwaterBg = true; fogDensity = 0.13f;
    haze = rgb(0x162e28); bgTop = rgb(0x3f6454); bgBot = rgb(0x091618); causticStr = 0.40f;
    sunDir = V{-0.52f, 0.56f, 0.40f}.unit(); sunCol = rgb(0xffd09a);

    if (tl < 327.000f) {
      F u = (tl - 317.120f) / 9.880f;
      cam(easeV({-0.55f, -0.26f, 2.55f}, {0.15f, -0.34f, 2.15f}, u), {0.0f, -0.46f, -0.55f}, 0.96f);
    } else {
      F u = (tl - 327.000f) / 10.080f;
      cam(easeV({0.65f, -0.24f, 1.85f}, {-0.15f, -0.28f, 2.05f}, u), {-0.10f, -0.42f, -0.45f}, 1.00f);
    }
    drawZoneAmazonTimberDense(-1.12f, false);

    // Dense active school of 60 silver tetras weaving over sunken logs
    for (int i = 0; i < 60; i++) {
      F fx = -1.35f + 2.70f * hsh(i, 11) + 0.22f * sinf(tl * 1.6f + i * 0.7f);
      F fy = -0.30f - 0.42f * hsh(i, 17) + 0.05f * cosf(tl * 2.1f + i);
      F fz = -1.25f + 1.55f * hsh(i, 23);
      drawFish("fish_tetra", {fx, fy, fz}, 0.13f + 0.04f * hsh(i, 29), 0.18f * sinf(tl + i), 0.0f, 0.0f, 0.0f, 0.75f, tl * 13.f + i);
    }
    // 5 dark eel silhouettes gliding in from the deeper background starting at 320.5s!
    F arrU = ease(320.5f, 336.5f, tl);
    if (arrU > 0.01f) {
      for (int i = 0; i < 5; i++) {
        EelPose ep; ep.useHero = (i == 0);
        ep.headPos = {mix(-2.8f + i * 0.65f, -0.9f + i * 0.42f, arrU), -0.48f - 0.12f * (i % 3), mix(-2.6f, -1.35f, arrU)};
        ep.yaw = 0.22f + 0.12f * sinf(i); ep.scale = 0.72f + 0.10f * hsh(i, 7);
        ep.sCurve = 0.34f; ep.vWave = 0.08f; ep.sPhase = t * 2.6f + i; ep.finPhase = t * 13.f + i;
        drawEel(ep);
      }
    }
    drawWaterSurface(0.0f, true, 0.72f);
    drawSiltMotes(38, 1.0f, 0.20f);
    docTitleCard("IRIRI RIVER BASIN · TWILIGHT", "COLLECTIVE HUNTING IN SHALLOW FLOODED TIMBER (<3 FT)",
                 ease(317.8f, 318.6f, tl) * (1.f - ease(324.5f, 325.3f, tl)));
  } else if (tl < 344.880f) {
    // S60A: High-Contrast Overhead Wide — Eels approaching in wide loose group & starting to circle around bright silver baitball
    labMode = false; underwaterBg = false; fogDensity = 0.045f; exposureGain = 1.18f;
    haze = rgb(0x4c584e); bgTop = rgb(0x889480); sunDir = V{-0.45f, 0.68f, 0.42f}.unit(); sunCol = rgb(0xffe0b4);
    F u = (tl - 337.080f) / 7.800f;
    F circleU = ease(341.2f, 344.8f, tl);
    cam(easeV({0.0f, 4.15f, 4.25f}, {0.15f, 3.65f, 3.65f}, u), {0.0f, -0.22f, 0.0f}, 0.94f);
    drawZoneShallows(-0.98f, true);

    V schoolC = {0.0f, -0.20f, 0.0f};
    F schoolR = mix(1.35f, 0.88f, circleU);
    for (int i = 0; i < 72; i++) {
      F a = hsh(i, 31) * 6.283f + tl * (1.0f + 0.4f * hsh(i, 37));
      F r = schoolR * sqrtf(hsh(i, 41));
      drawFish("fish_tetra", schoolC + V{cosf(a) * r, -0.04f - 0.10f * hsh(i, 43), sinf(a) * r},
               0.14f, -(a + pi * 0.5f), 0.0f, 0.0f, 0.0f, 0.85f, tl * 15.f + i, {1.25f, 1.28f, 1.32f});
    }
    for (int i = 0; i < 22; i++) {
      F baseA = i * (2.f * pi / 22.f) + tl * 0.30f;
      F rad = mix(3.15f + 0.45f * hsh(i, 53), 1.55f + 0.25f * hsh(i, 59), circleU);
      EelPose ep; ep.useHero = (i == 0);
      ep.headPos = schoolC + V{cosf(baseA) * rad, -0.22f - 0.08f * hsh(i, 61), sinf(baseA) * rad};
      ep.yaw = -(baseA + pi * 0.5f); ep.scale = 0.78f + 0.14f * hsh(i, 67);
      ep.sCurve = 0.36f; ep.vWave = 0.08f; ep.sPhase = t * 3.2f + i; ep.finPhase = t * 15.f + i;
      drawEel(ep);
    }
    drawWaterSurface(0.0f, false, 0.52f); // Crisp semi-clear surface so eels & silver baitball pop!
  } else if (tl < 353.560f) {
    // S60B: UNDERWATER MID-DEPTH CUT inside the circling ring — probe eels swim into school & back out while herding to shallows!
    labMode = false; underwaterBg = true; fogDensity = 0.12f;
    haze = rgb(0x162e2a); bgTop = rgb(0x3a6458); bgBot = rgb(0x091718); causticStr = 0.42f;
    F u = (tl - 344.880f) / 8.680f;
    cam(easeV({-0.65f, -0.32f, 2.15f}, {0.35f, -0.28f, 1.85f}, u), {0.15f, -0.34f, -0.15f}, 0.98f);
    drawZoneShallows(-0.95f, true);

    V schoolC = {mix(-0.10f, 0.48f, u), -0.32f, -0.10f};
    for (int i = 0; i < 68; i++) {
      F a = hsh(i, 31) * 6.283f + tl * 1.4f;
      F r = 0.68f * sqrtf(hsh(i, 41));
      drawFish("fish_tetra", schoolC + V{cosf(a) * r, -0.05f - 0.18f * hsh(i, 43), sinf(a) * r},
               0.14f, -(a + pi * 0.5f), 0.0f, 0.0f, 0.0f, 0.9f, tl * 15.f + i, {1.20f, 1.24f, 1.28f});
    }
    // 2 probe eels weave cleanly straight into the school and back out + 10 circling outer eels
    for (int i = 0; i < 12; i++) {
      F a = i * (2.f * pi / 12.f) + tl * 0.36f;
      F rad = (i < 2) ? (1.35f - 0.95f * sinf(u * pi)) : (1.28f + 0.25f * hsh(i, 59));
      EelPose ep; ep.useHero = (i == 0);
      ep.headPos = schoolC + V{cosf(a) * rad, -0.36f - 0.12f * (i % 3), sinf(a) * rad};
      ep.yaw = -(a + pi * 0.5f); ep.scale = 0.76f; ep.sCurve = 0.34f; ep.vWave = 0.08f;
      ep.sPhase = t * 3.2f + i; ep.finPhase = t * 15.f + i;
      drawEel(ep);
    }
    drawWaterSurface(0.0f, true, 0.70f);
    drawSiltMotes(34, 1.1f, 0.20f);
  } else if (tl < 369.840f) {
    // S61: Shallow Water Trap (<3 ft), Coordinated C-Curling Along One Edge, Silver Fish Explode Airborne!
    labMode = false; underwaterBg = false; fogDensity = 0.045f; exposureGain = 1.16f;
    haze = rgb(0x46524c); bgTop = rgb(0x7e8a7c); sunDir = V{-0.52f, 0.52f, 0.40f}.unit(); sunCol = rgb(0xffd4a0);
    F u = (tl - 353.560f) / 16.280f;
    F curlU = ease(363.6f, 367.2f, tl);
    F jumpU = ease(367.35f, 369.75f, tl);
    F shimmer = ease(366.8f, 367.4f, tl) * (1.f - ease(368.5f, 369.6f, tl));
    elecFlash = shimmer * 0.34f;

    cam(easeV({-0.30f, 1.28f, 2.88f}, {0.15f, 0.82f, 2.38f}, u), {0.08f, -0.06f, 0.0f}, 0.98f);
    drawZoneShallows(-0.56f, true);

    for (int i = 0; i < 7; i++) {
      EelPose ep; ep.useHero = (i == 3);
      F ez = -0.92f + i * 0.31f;
      F ex = mix(-1.42f, -0.62f, ease(360.0f, 363.6f, tl));
      ep.headPos = {ex, -0.20f, ez};
      ep.yaw = pi + 0.14f * sinf(i); ep.scale = 0.78f;
      ep.sCurve = mix(0.32f, 0.08f, curlU); ep.cCoil = 1.32f * curlU;
      ep.sPhase = t * 3.2f + i * 0.4f; ep.finPhase = t * 15.f + i;
      drawEel(ep);
    }

    for (int i = 0; i < 60; i++) {
      if (i < 26 && jumpU > 0.01f) {
        F jt = sat((tl - (367.35f + hsh(i, 71) * 0.48f)) / 1.45f);
        F sx = 0.06f + 0.58f * hsh(i, 73) + jt * (0.45f + 0.65f * hsh(i, 79));
        F sy = -0.10f + 1.18f * sinf(jt * pi) * (0.65f + 0.55f * hsh(i, 83));
        F sz = -0.65f + 1.30f * hsh(i, 89) + (hsh(i, 91) - 0.5f) * 0.6f * jt;
        drawFish("fish_tetra", {sx, sy, sz}, 0.14f, 0.3f, 0.9f * cosf(jt * pi), jt * 4.5f, 0.25f, 0.4f, tl * 16.f + i, {1.28f, 1.30f, 1.35f});
        if (jt > 0.02f && jt < 0.20f) splashes.push_back({sx, sz, 0.06f + jt * 1.4f, 0.75f});
        if (jt > 0.84f) splashes.push_back({sx, sz, (jt - 0.84f) * 1.8f, 0.65f});
      } else {
        F a = hsh(i, 31) * 6.283f + tl * 1.8f;
        F r = 0.50f * sqrtf(hsh(i, 41));
        drawFish("fish_tetra", {0.26f + cosf(a) * r, -0.18f - 0.10f * hsh(i, 43), sinf(a) * r},
                 0.13f, -(a + pi * 0.5f), 0.0f, 0.0f, 0.0f, 0.9f, tl * 16.f + i, {1.22f, 1.25f, 1.30f});
      }
    }
    drawWaterSurface(0.0f, false, 0.58f);
  } else if (tl < 382.880f) {
    // S62: Underwater Surface Feeding + Organic 3D Regrouping Ring (NO flat horizontal chain of eels!)
    labMode = false; underwaterBg = true; fogDensity = 0.14f;
    haze = rgb(0x142826); bgTop = rgb(0x32544c); bgBot = rgb(0x071315); causticStr = 0.34f;
    F u = (tl - 369.840f) / 13.040f;
    F takeU = ease(374.6f, 376.8f, tl);

    cam(easeV({-0.28f, -0.30f, 1.72f}, {0.20f, -0.36f, 2.15f}, u),
        mix({0.02f, -0.12f, 0.02f}, {0.18f, -0.22f, -0.15f}, u), 1.02f);
    drawZoneAmazonTimberDense(-1.18f, false);

    EelPose ep; ep.useHero = true;
    ep.headPos = mix({-0.32f, -0.56f, 0.06f}, {0.02f, -0.09f, 0.02f}, ease(373.2f, 376.0f, tl));
    ep.yaw = pi; ep.pitch = mix(-0.48f, -0.12f, ease(375.5f, 377.2f, tl));
    ep.jawOpen = 0.56f * ease(374.4f, 375.5f, tl) * (1.f - ease(376.5f, 377.3f, tl));
    ep.scale = 0.78f; ep.sCurve = 0.32f; ep.vWave = 0.12f; ep.sPhase = t * 3.4f; ep.finPhase = t * 15.f;
    EelAnchors anc = drawEel(ep);

    V preyP = mix({0.06f, -0.07f + 0.01f * sinf(tl * 2.5f), 0.02f}, anc.throat, takeU);
    if (takeU > 0.08f) { clipActive = true; clipOrigin = anc.throat; clipNormal = anc.fwdDir; }
    drawFish("fish_tetra", preyP, 0.16f, 0.25f, 0.0f, 1.48f, 0.12f, 0.0f, 0.0f, {1.25f, 1.28f, 1.32f});
    clipActive = false;
    if (takeU > 0.35f) drawGillBubbles(anc.gillL, anc.gillR, tl - 375.6f, 22);

    for (int i = 0; i < 6; i++) {
      drawFish("fish_tetra", {-0.85f + i * 0.38f, -0.08f, -0.55f - 0.3f * hsh(i, 19)}, 0.13f, i * 0.8f, 0.0f, 1.50f, 0.1f, 0.0f, 0.0f);
    }
    // Organic 3D depth-staggered eels circling surviving school in background (varied depth, yaw, and radius!)
    for (int i = 0; i < 9; i++) {
      F a = i * (2.f * pi / 9.f) + tl * 0.38f + hsh(i, 13) * 0.5f;
      EelPose ce; ce.useHero = false;
      ce.headPos = {0.75f + cosf(a) * (1.25f + 0.35f * hsh(i, 21)), -0.32f - 0.42f * hsh(i, 29), -1.75f + sinf(a) * 1.05f};
      ce.yaw = -(a + pi * 0.5f); ce.pitch = (hsh(i, 37) - 0.5f) * 0.22f;
      ce.scale = 0.68f + 0.10f * hsh(i, 41); ce.sCurve = 0.34f; ce.vWave = 0.10f; ce.sPhase = t * 2.8f + i; ce.finPhase = t * 13.f + i;
      drawEel(ce);
    }
    drawWaterSurface(0.0f, true, 0.72f);
    drawSiltMotes(34, 0.9f, 0.20f);
  } else if (tl < 410.600f) {
    // S63: Successive Attacks (2-10 Rotating Eels) + Bending Together — 2 distinct high-contrast shots (NO 30s stagnant hold, NO invented pulse-sync!)
    labMode = false; underwaterBg = false; fogDensity = 0.05f; exposureGain = 1.15f;
    haze = rgb(0x3a4844); bgTop = rgb(0x6c7a72); sunDir = V{-0.52f, 0.48f, 0.38f}.unit(); sunCol = rgb(0xffca96);

    if (tl < 397.840f) {
      // Shot 1 (382.88..397.84): Elevated angled aerial tracking rotating strike groups of 2-10 eels
      F u = (tl - 382.880f) / 14.960f;
      cam(easeV({-0.45f, 3.25f, 3.45f}, {0.45f, 2.75f, 2.95f}, u), {0.0f, -0.22f, 0.0f}, 0.96f);
    } else {
      // Shot 2 (397.84..410.60): Tighter 3/4 surface observational shot on eels bending together (honest camera view, zero invented sync overlays!)
      F u = (tl - 397.840f) / 12.760f;
      cam(easeV({-0.65f, 1.38f, 2.08f}, {-0.15f, 1.24f, 1.88f}, u), {-0.10f, -0.20f, 0.0f}, 1.04f);
    }
    drawZoneShallows(-0.92f, true);

    for (int i = 0; i < 56; i++) {
      F a = hsh(i, 31) * 6.283f + tl * 1.5f;
      F r = 0.56f * sqrtf(hsh(i, 41));
      drawFish("fish_tetra", {cosf(a) * r, -0.18f, sinf(a) * r}, 0.13f, -(a + pi * 0.5f), 0.0f, 0.0f, 0.0f, 0.85f, tl * 15.f + i, {1.25f, 1.28f, 1.32f});
    }
    F bendPhase = powf(0.5f + 0.5f * sinf((tl - 383.0f) * 0.72f), 2.f);
    for (int i = 0; i < 16; i++) {
      F a = i * (2.f * pi / 16.f) + tl * 0.24f;
      bool inStrike = (i < 8);
      F rad = inStrike ? mix(1.42f, 0.80f, bendPhase) : 2.10f;
      EelPose ep; ep.useHero = (i == 0);
      ep.headPos = {cosf(a) * rad, -0.22f, sinf(a) * rad};
      ep.yaw = -(a + pi * 0.5f); ep.scale = 0.76f + 0.12f * hsh(i, 47);
      ep.sCurve = mix(0.32f, 0.08f, inStrike ? bendPhase : 0.0f);
      ep.cCoil = inStrike ? (1.22f * bendPhase) : 0.0f;
      ep.sPhase = t * 3.0f + i; ep.finPhase = t * 14.f + i;
      drawEel(ep);
    }
    drawWaterSurface(0.0f, false, 0.54f);
    docLabel("5–7 STRIKES PER HUNT · 2 TO 10 EELS PER GROUP", 0.50f, 0.10f, 28.f,
             ease(385.0f, 385.8f, tl) * (1.f - ease(392.8f, 393.6f, tl)));
  } else if (tl < 425.160f) {
    // S64A: Dense Flooded Timber Night Rest (10-12 ft down) + Graceful S-Curve Air-Breathing Ascent (2 shots!)
    labMode = false; underwaterBg = true; fogDensity = 0.16f;
    haze = rgb(0x0b1a1e); bgTop = rgb(0x1a343a); bgBot = rgb(0x040c10); causticStr = 0.20f;
    sunDir = V{-0.35f, 0.85f, 0.35f}.unit(); sunCol = rgb(0xa8c4dc);

    if (tl < 420.600f) {
      F u = (tl - 410.600f) / 10.000f;
      cam(easeV({0.35f, -0.52f, 2.55f}, {-0.15f, -0.46f, 2.25f}, u), {0.0f, -0.78f, -0.55f}, 0.96f);
    } else {
      // Tracking tilt up with the rising air-breathing eel!
      F u = (tl - 420.600f) / 4.560f;
      cam(easeV({-0.25f, -0.58f, 2.15f}, {-0.10f, -0.18f, 1.95f}, u), {-0.08f, mix(-0.85f, -0.15f, sinf(u * pi)), -0.25f}, 1.00f);
    }
    drawZoneAmazonTimberDense(-1.52f, true);

    const F restP[][4] = {{-1.05f,-1.38f,-0.55f,0.4f}, {0.92f,-1.40f,-0.65f,2.6f}, {-0.38f,-1.44f,-1.15f,1.2f}, {0.46f,-1.42f,-0.95f,3.8f}};
    for (int i = 0; i < 4; i++) {
      EelPose ep; ep.useHero = false;
      ep.headPos = {restP[i][0], restP[i][1], restP[i][2]}; ep.yaw = restP[i][3];
      ep.scale = 0.74f; ep.sCurve = 0.24f; ep.vWave = 0.06f; ep.sPhase = t * 0.7f + i; ep.finPhase = t * 4.5f + i;
      drawEel(ep);
    }
    // Organic S-curve ascent (gentle pitch + pronounced living S-wave, NOT a rigid diagonal stick!)
    F breathU = ease(420.8f, 423.2f, tl) * (1.f - ease(423.4f, 425.1f, tl));
    EelPose hero; hero.useHero = true;
    hero.headPos = mix({-0.18f, -1.24f, -0.25f}, {-0.04f, -0.02f, -0.18f}, breathU) + V{0.12f * sinf(breathU * pi * 2.f), 0, 0};
    hero.yaw = 0.42f + 0.35f * sinf(breathU * pi);
    hero.pitch = mix(0.04f, -0.44f, sinf(breathU * pi));
    hero.pitchTail = mix(0.0f, 0.36f, breathU);
    hero.jawOpen = 0.36f * ease(422.5f, 423.0f, tl) * (1.f - ease(423.3f, 423.8f, tl));
    hero.scale = 0.76f; hero.sCurve = 0.42f; hero.vWave = 0.16f; hero.sPhase = t * 2.6f; hero.finPhase = t * 13.f;
    drawEel(hero);
    drawWaterSurface(0.0f, true, 0.70f);
    drawSiltMotes(32, 0.7f, 0.18f);
  } else {
    // S64B: Rich Warm Night-to-Dawn Progression — Golden-peach morning sky reflecting on calm shoreline as first heads stay at surface
    labMode = false; underwaterBg = false; fogDensity = 0.06f; exposureGain = 1.14f;
    F u = (tl - 425.160f) / 2.960f;
    haze  = mix(rgb(0x3a3d4c), rgb(0xb87854), u);
    bgTop = mix(rgb(0x5e586e), rgb(0xf0a86e), u);
    sunDir = V{-0.68f, 0.20f + 0.12f * u, -0.52f}.unit(); sunCol = mix(rgb(0xffc490), rgb(0xffe0aa), u);
    cam(easeV({0.0f, 0.40f, 2.68f}, {0.0f, 0.36f, 2.48f}, u), {0.0f, -0.04f, -0.45f}, 0.96f);
    drawZoneShoreline(-1.25f);

    for (int i = 0; i < 4; i++) {
      F ex = -0.82f + i * 0.54f, ez = -0.20f - 0.32f * (i % 2);
      F rise = ease(425.2f + i * 0.20f, 426.5f + i * 0.20f, tl);
      EelPose ep; ep.useHero = (i == 1);
      ep.headPos = {ex, mix(-0.32f, -0.015f, rise), ez};
      ep.yaw = 1.45f + 0.25f * sinf(i * 1.7f); ep.pitch = mix(-0.42f, -0.16f, rise);
      ep.scale = 0.78f; ep.sCurve = 0.18f; ep.vWave = 0.05f; ep.sPhase = t * 1.2f + i; ep.finPhase = t * 6.f + i;
      drawEel(ep);
      if (rise > 0.35f) splashes.push_back({ex, ez, 0.06f + 0.24f * rise, 0.42f * (1.f - 0.45f * rise)});
    }
    drawWaterSurface(0.0f, false, 0.76f);
  }
}
