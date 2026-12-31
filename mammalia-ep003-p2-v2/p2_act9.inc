
void drawAct9() {
  if (tl < 274.520f) {
    // S55: Recognizable Mesh-Bag Lab Dip Net — eel presses chin against metal rim & rises cleanly out of water
    labMode = true; underwaterBg = false; fogDensity = 0.025f;
    haze = rgb(0x162028); bgTop = rgb(0x263440); sunDir = V{-0.35f, 0.85f, 0.42f}.unit(); sunCol = rgb(0xebf4ff);
    F u = (tl - 261.240f) / 13.280f;
    F riseU = ease(269.6f, 273.8f, tl);
    F firing = ease(270.2f, 271.0f, tl);
    F hvPulse = firing * (0.50f + 0.50f * powf(0.5f + 0.5f * sinf(tl * 38.f), 2.f));
    elecFlash = hvPulse * 0.36f;

    cam(easeV({0.14f, 0.38f, 2.32f}, {0.06f, 0.48f, 1.94f}, u),
        mix({-0.15f, 0.08f, 0.02f}, {-0.08f, 0.28f, 0.02f}, riseU), 0.96f);
    drawLabTankShell(hvPulse, hvPulse * 0.9f, 1.3f);

    // Recognizable deep mesh-bag dip net lowered into right-center of tank
    V netC = easeV({0.20f, 0.68f, 0.02f}, {0.02f, 0.16f, 0.02f}, ease(264.2f, 267.6f, tl));
    drawLabNetReal(netC, 0.24f, -0.45f, 0.14f, hvPulse);

    // Eel swims cleanly up to the front-left metal rim, presses chin onto it, and rises smoothly along the metal above waterY=0.12
    EelPose ep; ep.useHero = true;
    V startP   = {-0.82f, -0.16f, 0.10f};
    V contactP = netC + V{-0.22f, -0.02f, 0.08f};
    V climbP   = netC + V{-0.10f,  0.34f, 0.08f};
    ep.headPos = (tl < 269.6f) ? easeV(startP, contactP, ease(267.2f, 269.6f, tl)) : easeV(contactP, climbP, riseU);
    ep.yaw = pi; ep.pitch = mix(-0.08f, -0.78f, riseU); ep.pitchTail = mix(0.0f, 0.56f, riseU);
    ep.scale = 0.68f; ep.sCurve = 0.26f; ep.vWave = 0.08f; ep.sPhase = t * 3.6f; ep.finPhase = t * 16.f;
    drawEel(ep);

    // Translucent water volume top surface at y = 0.12
    quad({-1.54f, 0.12f, -0.53f}, {0.84f, 0.12f, -0.53f}, {0.84f, 0.12f, 0.53f}, {-1.54f, 0.12f, 0.53f}, rgb(0x3a6e7c), -1, 0.90f, 0.28f);
    drawLabGlassFront();
    // Redundant narration overlay removed.
  } else if (tl < 287.760f) {
    // S56: Current Path Physics in Grounded Split-Level Lab Tank (NO flat slide!)
    labMode = true; underwaterBg = false; fogDensity = 0.025f;
    haze = rgb(0x121c24); bgTop = rgb(0x1e2c38); sunDir = V{-0.35f, 0.85f, 0.45f}.unit(); sunCol = rgb(0xe4f4ff);
    F u = (tl - 274.520f) / 13.240f;
    F riseU = ease(280.4f, 285.8f, tl);
    F pulse = 0.55f + 0.45f * powf(0.5f + 0.5f * sinf(tl * 26.f), 2.f);
    cam(easeV({-0.06f, 0.34f, 2.22f}, {0.02f, 0.42f, 2.02f}, u), {-0.10f, 0.10f, 0.0f}, 0.98f);
    drawLabTankShell(pulse, pulse * 0.8f, 0.7f + 1.4f * riseU);

    // Grounded conductive aluminum target plate clamped inside tank
    V targetTop = {0.26f, 0.64f, 0.02f}, targetBot = {0.26f, -0.45f, 0.02f};
    drawCylinder3D(targetBot, targetTop, 0.032f, mix(rgb(0xa4b0ba), rgb(0x6ae4ff), riseU * pulse * 0.6f), 4, 0.85f, 1.0f, 12);
    boxRot({0.26f, -0.45f, 0.02f}, {0.16f, 0.04f, 0.16f}, rgb(0x3a434c), 4, 0, 0, 0, 0.7f);

    EelPose ep; ep.useHero = true;
    ep.headPos = mix({0.18f, -0.14f, 0.05f}, {0.20f, 0.44f, 0.05f}, riseU);
    ep.yaw = pi; ep.pitch = mix(-0.14f, -0.84f, riseU); ep.pitchTail = mix(0.06f, 0.64f, riseU);
    ep.scale = 0.68f; ep.sCurve = 0.16f; ep.vWave = 0.05f; ep.sPhase = t * 2.2f; ep.finPhase = t * 12.f;
    EelAnchors anc = drawEel(ep);

    // Translucent water meniscus at y = 0.12
    quad({-1.54f, 0.12f, -0.53f}, {0.84f, 0.12f, -0.53f}, {0.84f, 0.12f, 0.53f}, {-1.54f, 0.12f, 0.53f}, rgb(0x326474), -1, 0.90f, 0.30f);

    if (1.f - riseU > 0.08f) drawDipoleField(anc.snout, anc.tail, pulse * (1.f - riseU) * 0.88f, 0.38f, 0.86f, 1.0f);
    if (riseU > 0.05f) {
      F sc = W / 1920.f;
      for (int k = 0; k < 5; k++) {
        V prev = {0,0,0}; bool ok = false;
        for (int s = 0; s <= 20; s++) {
          F fu = s / 20.f;
          V pt = (fu < 0.45f)
            ? mix(anc.snout, {0.26f, 0.12f, 0.02f + (k - 2) * 0.022f}, fu / 0.45f)
            : mix({0.26f, 0.12f, 0.02f + (k - 2) * 0.022f}, anc.tail, (fu - 0.45f) / 0.55f) + V{0, -0.14f * sinf(((fu - 0.45f) / 0.55f) * pi), (k - 2) * 0.07f};
          V sp2 = proj(pt);
          if (ok && sp2.z > 0.1f) {
            cairo_set_source_rgba(cr, 0.45, 0.94, 1.0, 0.78 * riseU * pulse);
            cairo_set_line_width(cr, 3.2f * sc);
            cairo_move_to(cr, prev.x, prev.y); cairo_line_to(cr, sp2.x, sp2.y); cairo_stroke(cr);
          }
          prev = sp2; ok = (sp2.z > 0.1f);
        }
      }
    }
    drawLabGlassFront();
    // Redundant narration overlay removed.
  } else if (tl < 303.920f) {
    // S57: Grounded Mounted Artificial Crocodile Head + Conducting Strips & LEDs (ZERO snout clipping!)
    labMode = true; underwaterBg = false; fogDensity = 0.025f;
    haze = rgb(0x141e26); bgTop = rgb(0x22303c); sunDir = V{-0.35f, 0.85f, 0.42f}.unit(); sunCol = rgb(0xebf4ff);
    F u = (tl - 287.760f) / 16.160f;
    F riseU = ease(293.8f, 300.5f, tl);
    F ledOn = ease(295.2f, 296.2f, tl) * (0.45f + 0.55f * riseU);
    F hvPulse = ledOn * (0.65f + 0.35f * powf(0.5f + 0.5f * sinf(tl * 36.f), 2.f));
    elecFlash = hvPulse * 0.22f;

    cam(easeV({0.26f, 0.42f, 2.38f}, {0.18f, 0.46f, 2.08f}, u), {0.14f, 0.18f, 0.02f}, 0.96f);
    drawLabTankShell(hvPulse, hvPulse, 0.55f + 1.90f * riseU, true, {-0.04f, 0.0f, 0.04f});

    // Crocodile head firmly clamped to right tank rim at natural shallow wading pitch (pitch = 0.14, NOT nose-up!)
    V crocP = {0.22f, 0.28f, -0.02f};
    drawCrocHeadMounted(crocP, 0.66f, pi, 0.14f, hvPulse);

    // Eel approaches from left and presses its chin cleanly against the LOWER side/jaw conducting strip (z=+0.12, zero clipping!)
    EelPose ep; ep.useHero = true;
    V pStart = {-0.68f, -0.14f, 0.12f};
    V pMid   = crocP + V{-0.34f, -0.06f, 0.12f};
    V pTop   = crocP + V{-0.22f,  0.14f, 0.13f};
    ep.headPos = (riseU < 0.35f) ? easeV(pStart, pMid, riseU / 0.35f) : easeV(pMid, pTop, (riseU - 0.35f) / 0.65f);
    ep.yaw = pi; ep.pitch = mix(-0.08f, -0.76f, riseU); ep.pitchTail = mix(0.0f, 0.56f, riseU);
    ep.scale = 0.66f; ep.sCurve = 0.22f; ep.vWave = 0.06f; ep.sPhase = t * 3.2f; ep.finPhase = t * 15.f;
    drawEel(ep);

    quad({-1.54f, 0.12f, -0.53f}, {0.84f, 0.12f, -0.53f}, {0.84f, 0.12f, 0.53f}, {-1.54f, 0.12f, 0.53f}, rgb(0x3a6a78), -1, 0.90f, 0.28f);
    drawLabGlassFront();
    // Redundant narration overlay removed.
    // Redundant narration overlay removed.
  } else {
    // S58: Dry-Season Shrinking Pool — Organic muddy banks, grounded roots, rich warm golden lighting, curved defensive leap!
    labMode = false; underwaterBg = false; fogDensity = 0.075f;
    haze = rgb(0x70563c); bgTop = rgb(0xbe8d5a); sunDir = V{-0.58f, 0.42f, 0.42f}.unit(); sunCol = rgb(0xffcfa0);
    F u = (tl - 303.920f) / 13.200f;
    F riseU = ease(311.0f, 315.4f, tl);
    F hvPulse = riseU * (0.55f + 0.45f * powf(0.5f + 0.5f * sinf(tl * 34.f), 2.f));
    elecFlash = hvPulse * 0.24f;

    cam(easeV({-0.55f, 0.72f, 2.85f}, {-0.08f, 0.52f, 2.15f}, u), {0.10f, 0.04f, -0.15f}, 0.96f);
    drawDrySeasonPoolV2(-0.48f);

    V crocPos = easeV({1.45f, -0.02f, -0.12f}, {0.74f, -0.03f, -0.06f}, ease(304.8f, 310.8f, tl));
    drawProp("croc_full", crocPos, 2.10f, pi, 0.04f, 0.0f, -1, {0.96f, 0.94f, 0.88f});

    // Organic curved S-arch defensive rise (NOT a rigid straight diagonal stick!)
    EelPose ep; ep.useHero = true;
    ep.headPos = mix({-0.58f, -0.18f, 0.14f}, crocPos + V{-0.82f, 0.24f, 0.14f}, riseU);
    ep.yaw = pi + 0.22f * riseU; ep.pitch = mix(-0.06f, -0.58f, riseU); ep.pitchTail = mix(0.02f, 0.48f, riseU);
    ep.scale = 0.76f; ep.sCurve = 0.34f; ep.vWave = 0.12f; ep.cCoil = 0.35f * riseU;
    ep.sPhase = t * 3.8f; ep.finPhase = t * 16.f;
    drawEel(ep);

    if (riseU > 0.12f) splashes.push_back({ep.headPos.x, ep.headPos.z, 0.10f + fmodf(tl * 0.55f, 0.42f), 0.88f});
    drawWaterSurface(0.0f, false, 0.76f);
  }
}
