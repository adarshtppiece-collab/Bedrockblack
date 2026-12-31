
void drawAct6() {
  labMode = true; underwaterBg = false; fogDensity = 0.025f;
  haze = rgb(0x182028); bgTop = rgb(0x283440); sunDir = V{-0.35f, 0.85f, 0.42f}.unit(); sunCol = rgb(0xebf4ff);

  if (tl < 6.200f) {
    // S41A: EXACT BIT-IDENTICAL CONTINUITY AT tl=0.000 (t=330.300 == Part 1 frame 9909!)
    // Immediately continues the strike aftermath: clamping on rod, venting final bubbles, releasing & backing off!
    V c0 = easeV({-0.22f, 0.04f, 1.48f}, {-0.04f, -0.14f, 0.94f}, 1.0f);
    V t0 = mix({-0.22f, -0.26f, 0.08f}, {-0.06f, -0.28f, 0.08f}, 1.0f);
    F z0 = mix(1.02f, 1.15f, 1.0f);
    V h0 = mix(mix({-0.20f, -0.02f, 0.04f}, {-0.38f, -0.18f, 0.04f}, 1.0f), {-0.10f, -0.39f, 0.08f}, 1.0f);
    F y0 = mix(0.06f, -0.35f, 1.0f);
    F p0 = mix(0.18f, 0.55f, 1.0f);

    F moveU = ease(0.06f, 5.80f, tl);
    F backU = ease(2.20f, 5.80f, tl);
    cam(easeV(c0, {-0.28f, 0.04f, 1.38f}, moveU),
        mix(t0, {-0.24f, -0.34f, 0.05f}, moveU),
        mix(z0, 1.04f, moveU));

    drawLabEnvironment(0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f);

    EelPose ep; ep.useHero = true;
    ep.headPos = mix(h0, {-0.02f, -0.22f, 0.10f}, backU);
    ep.yaw = mix(y0, -0.18f, backU);
    ep.pitch = mix(p0, 0.22f, backU);
    ep.jawOpen = 0.26f * ease(0.12f, 1.00f, tl) * (1.f - ease(2.80f, 3.80f, tl));
    ep.scale = 0.58f; ep.sCurve = 0.34f; ep.vWave = 0.14f;
    ep.sPhase = t * 4.0f; ep.finPhase = t * 18.f;
    EelAnchors anc = drawEel(ep);
    drawGillBubbles(anc.gillL, anc.gillR, t - 328.15f, 36);
    drawLabGlassFront();
  } else if (tl < 15.160f) {
    // S41B: Dynamic cut to 3/4 overhead view contrasting the insulated plastic bag deflecting electrical pulses
    F u = (tl - 6.200f) / 8.960f;
    cam(easeV({-0.55f, 0.62f, 1.15f}, {-0.32f, 0.52f, 1.08f}, u),
        {-0.38f, -0.38f, 0.04f}, mix(1.06f, 1.12f, u));
    F pulse = (0.45f + 0.55f * powf(0.5f + 0.5f * sinf(tl * 11.f), 2.f)) * ease(6.4f, 7.6f, tl);
    drawLabEnvironment(pulse * 0.7f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f);

    EelPose ep; ep.useHero = true;
    ep.headPos = easeV({-0.12f, -0.18f, 0.10f}, {-0.46f, -0.16f, 0.02f}, u);
    ep.yaw = mix(-0.18f, 0.08f, u); ep.pitch = 0.14f;
    ep.scale = 0.58f; ep.sCurve = 0.34f; ep.vWave = 0.12f; ep.sPhase = t * 2.8f; ep.finPhase = t * 13.f;
    EelAnchors anc = drawEel(ep);
    drawDipoleField(anc.snout, anc.tail, pulse * 0.92f, 0.38f, 0.85f, 1.0f, 1.0f, 0.0f, {-0.42f, -0.40f, 0.02f});
    drawLabGlassFront();
    // Redundant narration overlay removed.
  } else if (tl < 26.440f) {
    // S42: Tight low-angle comparison — carbon rod conducts current brightly while eel pivots back onto it
    F u = (tl - 15.160f) / 11.280f;
    cam(easeV({0.18f, -0.02f, 1.18f}, {-0.08f, 0.08f, 1.38f}, u),
        {-0.18f, -0.36f, 0.06f}, mix(1.08f, 1.00f, u));
    F condPulse = (0.48f + 0.52f * powf(0.5f + 0.5f * sinf(tl * 13.f), 2.f));
    F tw = (tl > 19.3f && tl < 20.5f) ? sinf((tl - 19.3f) * 24.f) * expf(-(tl - 19.3f) * 2.5f) : 0.0f;
    drawLabEnvironment(condPulse * 0.85f, condPulse * 0.55f, 1.0f, tw, 0.0f, 1.0f);

    EelPose ep; ep.useHero = true;
    ep.headPos = easeV({-0.36f, -0.18f, 0.05f}, {-0.10f, -0.32f, 0.08f}, ease(16.0f, 23.5f, tl));
    ep.yaw = mix(0.08f, -0.26f, ease(16.0f, 23.5f, tl));
    ep.pitch = mix(0.14f, 0.36f, ease(16.0f, 23.5f, tl));
    ep.scale = 0.58f; ep.sCurve = 0.32f; ep.vWave = 0.12f; ep.sPhase = t * 3.0f; ep.finPhase = t * 14.f;
    EelAnchors anc = drawEel(ep);
    drawDipoleField(anc.snout, anc.tail, condPulse * 0.96f, 0.48f, 0.94f, 1.0f, 0.0f, 1.0f, {-0.08f, -0.41f, 0.08f});
    drawLabGlassFront();
    // Redundant narration overlay removed.
  } else if (tl < 43.600f) {
    // S43: Seven-Rod Experiment (2 distinct shots: overhead setup -> tighter tracking roundabout route to carbon rod)
    bool trackShot = (tl >= 35.000f);
    if (!trackShot) {
      F u = (tl - 26.440f) / 8.560f;
      cam(easeV({-0.32f, 1.18f, 1.56f}, {-0.30f, 1.04f, 1.44f}, u), {-0.35f, -0.40f, 0.02f}, 0.98f);
    } else {
      F u = (tl - 35.000f) / 8.600f;
      cam(easeV({-0.55f, 0.72f, 1.28f}, {-0.02f, 0.54f, 1.08f}, u),
          mix({-0.45f, -0.36f, 0.04f}, {-0.14f, -0.37f, 0.02f}, u), 1.08f);
    }
    F pulse = 0.40f + 0.60f * powf(0.5f + 0.5f * sinf(tl * 18.f), 4.f);
    drawLabTankShell(pulse * ease(34.0f, 35.0f, tl), pulse * 0.7f * ease(36.0f, 37.0f, tl));

    F fishTw = (tl > 34.1f && tl < 35.8f) ? sinf((tl - 34.1f) * 26.f) * expf(-(tl - 34.1f) * 1.8f) : 0.0f;
    drawFish("fish_gold", {-0.35f, -0.44f, 0.02f}, 0.26f, 0.08f, 0.0f, 1.38f, fishTw * 0.9f, 0.0f, 0.0f, {1.05f, 0.78f, 0.32f});
    boxRot({-0.35f, -0.41f, 0.02f}, {1.68f, 0.024f, 0.66f}, rgb(0x8cd0da), -1, 0, 0, 0, 0.85f, 0.20f);

    const int carbonIdx = 4;
    V rodPos[7];
    for (int i = 0; i < 7; i++) {
      F rx = -1.02f + i * 0.22f, rz = ((i % 2 == 0) ? -0.10f : 0.12f);
      rodPos[i] = {rx, -0.37f, rz};
      bool isC = (i == carbonIdx);
      drawCylinder3D(rodPos[i] - V{0, 0, 0.09f}, rodPos[i] + V{0, 0, 0.09f}, 0.022f,
                     isC ? rgb(0x1c2026) : rgb(0xc8d4da), isC ? 4 : -1, isC ? 0.55f : 0.82f, 1.0f, 10);
    }

    F routeU = ease(35.0f, 41.2f, tl);
    V p0 = {-1.15f, -0.16f, -0.26f}, p1 = {-0.62f, -0.18f, 0.26f}, p2 = {0.06f, -0.24f, 0.22f}, p3 = rodPos[carbonIdx] + V{-0.04f, 0.04f, 0.0f};
    V hp = (routeU < 0.40f) ? easeV(p0, p1, routeU / 0.40f) : ((routeU < 0.72f) ? easeV(p1, p2, (routeU - 0.40f) / 0.32f) : easeV(p2, p3, (routeU - 0.72f) / 0.28f));
    F dyaw = (routeU < 0.40f) ? 0.52f : ((routeU < 0.72f) ? -0.12f : -1.85f);
    EelPose ep; ep.useHero = true;
    ep.headPos = hp; ep.yaw = dyaw; ep.pitch = mix(0.08f, 0.45f, ease(39.0f, 41.2f, tl));
    ep.jawOpen = 0.40f * ease(39.6f, 40.4f, tl) * (1.f - ease(41.2f, 42.2f, tl));
    ep.scale = 0.54f; ep.sCurve = 0.38f; ep.vWave = 0.10f; ep.sPhase = t * 3.4f; ep.finPhase = t * 15.f;
    EelAnchors anc = drawEel(ep);
    if (tl > 36.2f && tl < 42.5f) drawDipoleField(anc.snout, anc.tail, 0.65f * pulse, 0.42f, 0.90f, 1.0f, 0.0f, 1.0f, rodPos[carbonIdx]);
    drawLabGlassFront();
    drawCallout(rodPos[1], "6 PLASTIC RODS (INSULATING)", -120.f, -120.f, ease(30.4f, 31.1f, tl) * (1.f - ease(34.6f, 35.0f, tl)));
    drawCallout(rodPos[carbonIdx], "1 CARBON ROD (CONDUCTING)", 120.f, -120.f, ease(32.0f, 32.8f, tl) * (1.f - ease(41.5f, 42.5f, tl)));
  } else if (tl < 65.040f) {
    // S44: Rotating Carbon-Disc Experiment (IR) — 2 shots: angled 3/4 apparatus view -> overhead IR chase + live oscilloscope
    irMode = true;
    bool chaseShot = (tl >= 54.500f);
    if (!chaseShot) {
      F u = (tl - 43.600f) / 10.900f;
      cam(easeV({-0.30f, 0.52f, 1.56f}, {-0.18f, 0.68f, 1.38f}, u), {-0.32f, -0.34f, 0.02f}, 1.02f);
    } else {
      F u = (tl - 54.500f) / 10.540f;
      cam(easeV({-0.12f, 1.36f, 1.12f}, {-0.06f, 1.24f, 1.02f}, u), {-0.12f, -0.34f, 0.02f}, 0.96f);
    }
    F hvBurst = ease(55.0f, 56.2f, tl) * (0.55f + 0.45f * powf(0.5f + 0.5f * sinf(tl * 46.f), 2.f));
    drawLabTankShell(hvBurst, hvBurst, 1.25f, true, {-0.15f, 0.0f, 0.0f});

    V plateC = {-0.38f, -0.40f, 0.02f};
    F plateAng = (tl - 43.600f) * 0.96f;
    V carbonPos = drawRotaryDiscApparatus(plateC, plateAng);

    F track = ease(54.5f, 56.2f, tl);
    F lagAng = plateAng - 0.14f;
    V targetP = plateC + V{cosf(lagAng) * 0.27f, 0.16f, sinf(lagAng) * 0.27f};
    EelPose ep; ep.useHero = true;
    ep.headPos = mix({-0.94f, -0.08f, 0.18f}, targetP, track);
    ep.yaw = mix(0.25f, -(lagAng + pi * 0.5f), track);
    ep.pitch = mix(0.15f, 0.52f, track);
    ep.jawOpen = track * 0.36f * powf(0.5f + 0.5f * sinf(tl * 8.0f), 2.f);
    ep.scale = 0.52f; ep.sCurve = 0.30f; ep.vWave = 0.10f; ep.sPhase = t * 3.8f; ep.finPhase = t * 18.f;
    drawEel(ep);
    if (hvBurst > 0.20f) drawSoftWave(carbonPos + V{0, 0.09f, 0}, 0.07f + fmodf(tl * 1.9f, 0.28f), hvBurst * 0.72f, 0.75f, 0.95f, 1.0f);
    drawLabGlassFront();
    // Redundant narration overlay removed.
    drawCallout(carbonPos, "CONDUCTING CARBON DISC", 110.f, -95.f, ease(45.5f, 46.3f, tl) * (1.f - ease(54.0f, 54.5f, tl)));
    docLabel("HIGH-VOLTAGE PULSES · 200–400 HZ", 0.50f, 0.10f, 30.f, ease(59.8f, 60.6f, tl) * (1.f - ease(64.2f, 64.9f, tl)));
  } else {
    // S45: High-Voltage Electrolocation & Momentum Slide — 3 active cuts in DENSE flooded-timber habitat (zero dead 15s hold!)
    labMode = false; underwaterBg = true; fogDensity = 0.14f;
    haze = rgb(0x0d1f20); bgTop = rgb(0x203e3e); bgBot = rgb(0x061012); causticStr = 0.34f;
    F hvActive = ease(69.5f, 70.4f, tl);
    F pulse = hvActive * (0.45f + 0.55f * powf(0.5f + 0.5f * sinf(tl * 38.f), 2.f));
    elecFlash = pulse * 0.30f;

    F lockU = ease(79.4f, 80.4f, tl);
    F slideX = mix(-0.18f, 0.78f, ease(65.2f, 87.6f, tl));
    F swallowU = ease(87.7f, 89.4f, tl);
    V fishPos = {slideX, -0.34f + 0.04f * sinf(tl * 2.4f) * (1.f - lockU), 0.04f};
    V eelHead = mix(easeV({-0.82f, -0.36f, 0.10f}, {0.52f, -0.34f, 0.04f}, ease(65.2f, 87.6f, tl)), {0.78f, -0.34f, 0.04f}, swallowU);

    if (tl < 75.680f) {
      // Shot 1 (65.04..75.68): Medium tracking showing eel actively hunting in dense timber; weak pulses stop -> HV shocks start
      F u = (tl - 65.040f) / 10.640f;
      cam(easeV({-0.55f, -0.22f, 1.92f}, {0.05f, -0.24f, 1.72f}, u), mix(eelHead, fishPos, 0.45f), 1.00f);
    } else if (tl < 85.440f) {
      // Shot 2 (75.68..85.44): Dynamic side tracking on darting goldfish locking into C-bend & sliding on momentum
      F u = (tl - 75.680f) / 9.760f;
      cam(easeV({0.20f, -0.18f, 1.48f}, {0.58f, -0.22f, 1.28f}, u), fishPos + V{-0.08f, 0.0f, 0.0f}, 1.06f);
    } else {
      // Shot 3 (85.44..89.72): Tight suction-capture close-up
      F u = (tl - 85.440f) / 4.280f;
      cam(easeV({0.66f, -0.22f, 0.96f}, {0.74f, -0.24f, 0.86f}, u), {0.72f, -0.34f, 0.04f}, 1.14f);
    }
    drawZoneAmazonTimberDense(-1.25f, false);

    EelPose ep; ep.useHero = true;
    ep.headPos = eelHead; ep.yaw = pi; ep.pitch = 0.02f;
    ep.jawOpen = 0.58f * ease(87.2f, 88.1f, tl) * (1.f - ease(89.1f, 89.6f, tl));
    ep.scale = 0.76f; ep.sCurve = 0.34f; ep.vWave = 0.10f; ep.sPhase = t * 4.2f; ep.finPhase = t * 18.f;
    EelAnchors anc = drawEel(ep);

    V curFishP = mix(fishPos, anc.throat, ease(87.8f, 89.2f, tl));
    if (swallowU > 0.05f) { clipActive = true; clipOrigin = anc.throat; clipNormal = anc.fwdDir; }
    drawFish("fish_gold", curFishP, 0.28f, 0.04f, 0.0f, 0.15f * lockU, 0.65f * lockU, 0.60f * (1.f - lockU), tl * 14.f, {1.05f, 0.78f, 0.32f});
    clipActive = false;

    if (swallowU > 0.35f) drawGillBubbles(anc.gillL, anc.gillR, tl - 88.2f, 24);
    F weakP = (1.f - ease(68.2f, 69.5f, tl)) * (0.4f + 0.6f * sinf(tl * 6.f));
    if (weakP > 0.05f) drawDipoleField(anc.snout, anc.tail, weakP * 0.50f, 0.30f, 0.75f, 0.90f);
    if (pulse > 0.10f && swallowU < 0.3f) drawDipoleField(anc.snout, anc.tail, pulse * 0.95f, 0.52f, 0.92f, 1.0f, 0.0f, 1.0f, curFishP);
    drawSiltMotes(36, 1.1f, 0.22f);
    // Redundant narration overlay removed.
  }
}
