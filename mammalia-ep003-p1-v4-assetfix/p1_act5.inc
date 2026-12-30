void drawAct5() {
  labMode = true; underwaterBg = false; fogDensity = 0.025f;
  haze = rgb(0x182028); bgTop = rgb(0x283440); sunDir = V{-0.35f, 0.85f, 0.42f}.unit(); sunCol = rgb(0xebf4ff);
  if (tl < 256.80f) {
    F u = (tl - 249.84f) / 6.96f;
    cam(easeV({0.28f, 0.24f, 3.05f}, {0.16f, 0.18f, 2.75f}, u), {0.12f, -0.08f, 0.0f}, 0.86f);
    drawLabEnvironment();
    EelPose ep; ep.useHero = true; ep.headPos = easeV({-0.22f, 0.02f, 0.04f}, {-1.12f, -0.02f, -0.04f}, u);
    ep.yaw = 0.04f; ep.scale = 0.58f; ep.sCurve = 0.36f; ep.vWave = 0.16f; ep.sPhase = tl * 2.4f; ep.finPhase = tl * 11.f;
    drawEel(ep); drawLabGlassFront();
    docTitleCard("VANDERBILT UNIVERSITY · KENNETH CATANIA", "CONTROLLED PREY-MOVEMENT EXPERIMENT", ease(250.2f, 251.0f, tl) * (1.f - ease(255.8f, 256.6f, tl)));
  } else if (tl < 268.32f) {
    F u = (tl - 256.80f) / 11.52f, ang = mix(-0.35f, 0.28f, u);
    cam({-0.38f + sinf(ang) * 0.92f, -0.02f, cosf(ang) * 0.92f}, {-0.40f, -0.38f, 0.02f}, 1.08f);
    F trigDemo = (tl > 266.8f && tl < 267.8f) ? sinf((tl - 266.8f) * 18.f) * 0.75f : 0.0f;
    F spark = (tl > 266.2f && tl < 267.0f) ? (tl - 266.2f) / 0.8f : 0.0f;
    drawLabEnvironment(0.0f, 0.0f, 0.0f, trigDemo, spark, 0.0f); drawLabGlassFront();
    drawCallout({-0.42f, -0.39f, 0.02f}, "INSULATED PLASTIC BAG (BLOCKS EEL CURRENT)", -30.f, -125.f, ease(260.4f, 261.2f, tl) * (1.f - ease(264.2f, 264.8f, tl)));
    drawCallout({-0.12f, -0.43f, -0.10f}, "STIMULATOR LEADS", 120.f, -95.f, ease(264.8f, 265.4f, tl) * (1.f - ease(267.6f, 268.2f, tl)));
  } else if (tl < 278.16f) {
    F u = (tl - 268.32f) / 9.84f;
    cam(easeV({0.25f, 0.20f, 2.85f}, {0.18f, 0.16f, 2.65f}, u), {0.12f, -0.12f, 0.0f}, 0.88f);
    drawLabEnvironment(powf(0.5f + 0.5f * sinf(tl * 7.f), 8.f) * ease(274.5f, 275.5f, tl));
    EelPose ep; ep.useHero = true; ep.headPos = easeV({-0.20f, -0.02f, 0.04f}, {-1.18f, -0.04f, 0.02f}, u);
    ep.yaw = 0.02f; ep.scale = 0.58f; ep.sCurve = 0.36f; ep.vWave = 0.15f; ep.sPhase = tl * 2.2f; ep.finPhase = tl * 10.5f;
    drawEel(ep); drawLabGlassFront();
    drawCallout({-0.26f, -0.33f, 0.05f}, "AGAROSE GEL BARRIER · ELECTRICALLY TRANSPARENT", -40.f, -135.f, ease(270.2f, 271.0f, tl) * (1.f - ease(275.0f, 275.8f, tl)));
  } else if (tl < 284.16f) {
    F u = (tl - 278.16f) / 6.00f, sp1 = expf(-sq((tl - 279.8f) * 6.f)), sp2 = expf(-sq((tl - 280.1f) * 6.f));
    elecFlash = sat((sp1 + sp2) * 0.42f);
    cam(easeV({0.22f, 0.18f, 2.75f}, {0.14f, 0.16f, 2.62f}, u), {0.10f, -0.14f, 0.0f}, 0.88f);
    drawLabEnvironment(sp1, sp2);
    EelPose ep; ep.useHero = true; ep.headPos = easeV({-0.22f, -0.04f, 0.04f}, {-1.26f, -0.04f, 0.04f}, u);
    ep.yaw = 0.02f; ep.scale = 0.58f; ep.sCurve = 0.36f; ep.vWave = 0.15f; ep.sPhase = tl * 2.4f; ep.finPhase = tl * 11.f;
    drawEel(ep); drawLabGlassFront();
    docLabel("TRIAL A: NO TWITCH → NO ATTACK", 0.50f, 0.11f, 30.f, ease(280.5f, 281.2f, tl) * (1.f - ease(283.6f, 284.1f, tl)));
  } else if (tl < 294.00f) {
    F u = (tl - 284.16f) / 9.84f, sp1 = expf(-sq((tl - 285.2f) * 6.f)), sp2 = expf(-sq((tl - 285.6f) * 6.f));
    F spark = (tl > 285.6f && tl < 288.8f) ? (tl - 285.6f) / 3.2f : 0.0f;
    F twitch = (tl > 288.85f && tl < 289.85f) ? sinf((tl - 288.85f) * 24.f) * expf(-(tl - 288.85f) * 2.5f) : 0.0f;
    elecFlash = sat((sp1 + sp2) * 0.50f);
    cam(easeV({0.20f, 0.16f, 2.68f}, {-0.18f, 0.04f, 1.92f}, u), {mix(0.10f, -0.28f, u), -0.20f, 0.04f}, 0.92f);
    drawLabEnvironment(sp1, sp2, 0.0f, twitch, spark);
    F snapDown = ease(290.2f, 293.5f, tl);
    EelPose ep; ep.useHero = true;
    ep.headPos = mix(easeV({-0.20f, -0.02f, 0.04f}, {-0.34f, -0.02f, 0.04f}, ease(0.0f, 0.55f, u)), {-0.40f, -0.18f, 0.04f}, snapDown);
    ep.yaw = 0.04f; ep.pitch = 0.45f * snapDown; ep.scale = 0.58f; ep.sCurve = 0.36f; ep.vWave = 0.14f; ep.sPhase = tl * 2.6f; ep.finPhase = tl * 12.f;
    drawEel(ep); drawLabGlassFront();
    docLabel("TRIAL B: TRIGGERED TWITCH · REACTION 20–40 MS", 0.50f, 0.11f, 30.f, ease(291.2f, 291.9f, tl) * (1.f - ease(293.4f, 293.9f, tl)));
  } else if (tl < 299.28f) {
    F u = (tl - 294.00f) / 5.28f, firing = 1.f - ease(297.6f, 298.1f, tl);
    F volleyPulse = firing * (0.45f + 0.55f * powf(0.5f + 0.5f * sinf(tl * 34.f), 2.f)); elecFlash = volleyPulse * 0.48f;
    cam(easeV({-0.18f, 0.04f, 1.78f}, {-0.28f, -0.06f, 1.48f}, u), {-0.36f, -0.24f, 0.04f}, 1.00f);
    drawLabEnvironment(volleyPulse, volleyPulse * 0.8f);
    F dive = ease(294.0f, 297.2f, tl), pullUp = ease(297.6f, 299.2f, tl);
    EelPose ep; ep.useHero = true; ep.headPos = {-0.40f - 0.02f * dive, -0.18f - 0.10f * dive + 0.14f * pullUp, 0.04f};
    ep.yaw = 0.04f; ep.pitch = 0.48f * (1.f - pullUp) - 0.24f * pullUp; ep.scale = 0.58f; ep.sCurve = 0.36f; ep.vWave = 0.14f; ep.sPhase = tl * 3.8f; ep.finPhase = tl * 16.f * (1.f - 0.6f * pullUp);
    EelAnchors anc = drawEel(ep);
    if (volleyPulse > 0.25f) drawSoftWave(anc.midBody, 0.12f + fmodf(tl * 2.5f, 0.45f), volleyPulse * 0.65f);
    drawLabGlassFront();
  } else if (tl < 316.48f) {
    bool bubbleDemo = (tl >= 303.12f && tl < 308.25f);
    if (tl < 303.12f) cam(easeV({-0.28f, -0.08f, 1.38f}, {-0.34f, -0.12f, 1.15f}, (tl - 299.28f) / 3.84f), {-0.32f, -0.20f, 0.04f}, 1.06f);
    else if (bubbleDemo) cam(easeV({-0.46f, -0.14f, 0.88f}, {-0.26f, -0.12f, 0.82f}, (tl - 303.12f) / 5.13f), {-0.32f, -0.20f, 0.04f}, 1.18f);
    else cam(easeV({-0.24f, -0.08f, 1.12f}, {-0.44f, -0.14f, 1.02f}, (tl - 308.25f) / 8.23f), {-0.34f, -0.24f, 0.04f}, 1.08f);
    drawLabEnvironment();
    EelPose ep; ep.useHero = true; ep.headPos = {-0.40f, -0.18f + 0.02f * sinf(tl * 1.6f), 0.04f};
    ep.yaw = 0.04f; ep.pitch = bubbleDemo ? 0.14f : 0.22f; ep.scale = 0.58f;
    ep.jawOpen = bubbleDemo ? (0.36f * ease(303.2f, 304.0f, tl) * (1.f - ease(305.0f, 306.0f, tl))) : 0.0f;
    ep.sCurve = 0.34f; ep.vWave = 0.14f; ep.sPhase = tl * 1.8f; ep.finPhase = tl * 8.0f;
    EelAnchors anc = drawEel(ep);
    if (bubbleDemo) { drawGillBubbles(anc.gillL, anc.gillR, tl - 303.8f, 24); drawCallout(anc.gillL, "NORMAL SUCTION FEEDING · AIR VENTED FROM GILLS", 120.f, -125.f, ease(304.0f, 304.6f, tl)); }
    else if (tl >= 308.30f) drawCallout(anc.gillL, "NO SUCTION BUBBLES · TARGET REJECTED", 120.f, -125.f, ease(308.6f, 309.3f, tl) * (1.f - ease(315.6f, 316.3f, tl)));
    drawLabGlassFront();
  } else if (tl < 322.96f) {
    F u = (tl - 316.48f) / 6.48f, rodDrop = ease(318.6f, 320.2f, tl);
    F tw = (tl > 321.72f && tl < 322.55f) ? sinf((tl - 321.72f) * 24.f) * expf(-(tl - 321.72f) * 2.5f) : 0.0f;
    F spark = (tl > 321.2f && tl < 321.8f) ? (tl - 321.2f) / 0.6f : 0.0f;
    cam(easeV({-0.16f, 0.06f, 1.56f}, {-0.22f, 0.04f, 1.42f}, u), {-0.26f, -0.34f, 0.06f}, 1.04f);
    drawLabEnvironment(0.0f, 0.0f, rodDrop, tw, spark);
    EelPose ep; ep.useHero = true; ep.headPos = {-0.20f, -0.02f, 0.04f}; ep.yaw = 0.06f; ep.scale = 0.58f; ep.sCurve = 0.34f; ep.vWave = 0.14f; ep.sPhase = tl * 2.0f; ep.finPhase = tl * 9.5f;
    drawEel(ep); drawLabGlassFront();
    if (rodDrop > 0.5f) drawCallout({-0.08f, -0.40f, 0.08f}, "CONDUCTIVE CARBON ROD", 155.f, -110.f, ease(319.6f, 320.2f, tl) * (1.f - ease(322.4f, 322.9f, tl)));
  } else {
    F punch = ease(326.55f, 327.45f, tl), zoomIn = ease(327.60f, 329.80f, tl);
    cam(easeV({-0.22f, 0.04f, 1.48f}, {-0.04f, -0.14f, 0.94f}, zoomIn), mix({-0.22f, -0.26f, 0.08f}, {-0.06f, -0.28f, 0.08f}, zoomIn), mix(1.02f, 1.15f, zoomIn));
    F volley = (1.f - ease(327.4f, 327.9f, tl)) * (0.45f + 0.55f * powf(0.5f + 0.5f * sinf(tl * 36.f), 2.f)); elecFlash = volley * 0.42f;
    drawLabEnvironment(volley, volley * 0.8f, 1.0f, 0.0f, 0.0f, punch);
    F swing1 = ease(323.15f, 324.55f, tl), pivot = ease(324.55f, 327.10f, tl);
    EelPose ep; ep.useHero = true;
    ep.headPos = mix(mix({-0.20f, -0.02f, 0.04f}, {-0.38f, -0.18f, 0.04f}, swing1), {-0.10f, -0.39f, 0.08f}, pivot);
    ep.yaw = mix(0.06f, -0.35f, pivot); ep.pitch = mix(0.18f, 0.55f, pivot);
    ep.jawOpen = 0.42f * ease(326.2f, 327.0f, tl) * (1.f - ease(327.7f, 328.4f, tl));
    ep.scale = 0.58f; ep.sCurve = 0.34f; ep.vWave = 0.14f; ep.sPhase = tl * 4.0f; ep.finPhase = tl * 18.f;
    EelAnchors anc = drawEel(ep);
    if (tl > 328.15f) drawGillBubbles(anc.gillL, anc.gillR, tl - 328.15f, 36);
    drawLabGlassFront();
  }
}
