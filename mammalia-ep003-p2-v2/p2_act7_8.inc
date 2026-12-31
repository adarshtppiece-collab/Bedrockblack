
void drawAct7And8() {
  if (tl < 101.560f) {
    // S46: Crayfish rapid backward escape via abdominal flexion (89.72 -> 101.56s)
    labMode = true; underwaterBg = false; fogDensity = 0.03f;
    haze = rgb(0x141e24); bgTop = rgb(0x202d36); sunDir = V{-0.35f, 0.85f, 0.42f}.unit(); sunCol = rgb(0xeaf4ff);
    F u = (tl - 89.720f) / 11.840f;
    F firing = ease(95.2f, 95.8f, tl) * (1.f - ease(100.8f, 101.4f, tl));
    F hvPulse = firing * (0.45f + 0.55f * powf(0.5f + 0.5f * sinf(tl * 38.f), 2.f));
    elecFlash = hvPulse * 0.35f;

    cam(easeV({-0.24f, 0.16f, 1.56f}, {-0.08f, 0.12f, 1.44f}, u),
        mix({-0.22f, -0.30f, 0.04f}, {0.10f, -0.30f, 0.04f}, u), 1.02f);
    drawLabTankShell(hvPulse, hvPulse * 0.9f);

    F flexSnap = ease(97.35f, 98.15f, tl) * (1.f - ease(99.8f, 101.2f, tl));
    F escapeX  = mix(-0.18f, 0.58f, ease(97.60f, 100.80f, tl));
    F escapeY  = -0.40f + 0.12f * sinf(ease(97.60f, 100.80f, tl) * pi);
    drawCrayfish({escapeX, escapeY, 0.05f}, 0.34f, pi, -0.18f * flexSnap, 0.0f, flexSnap, firing * 0.35f, 0.0f, {1.05f, 0.98f, 0.92f});

    EelPose ep; ep.useHero = true;
    ep.headPos = easeV({-0.78f, -0.26f, 0.05f}, {-0.32f, -0.34f, 0.05f}, ease(92.0f, 98.2f, tl));
    ep.yaw = pi; ep.pitch = -0.14f;
    ep.jawOpen = 0.38f * ease(96.8f, 97.8f, tl) * (1.f - ease(99.0f, 100.2f, tl));
    ep.scale = 0.56f; ep.sCurve = 0.34f; ep.vWave = 0.12f; ep.sPhase = t * 4.4f; ep.finPhase = t * 18.f;
    EelAnchors anc = drawEel(ep);
    if (hvPulse > 0.25f) drawSoftWave(anc.snout, 0.10f + fmodf(tl * 2.2f, 0.38f), hvPulse * 0.65f);
    drawLabGlassFront();
    // Redundant narration overlay removed.
  } else if (tl < 122.880f) {
    // S47: Transverse Crayfish Grasp & VISIBLE Tail-Tip Curl (3 active shots — NO 20s frozen hold!)
    labMode = true; underwaterBg = false; fogDensity = 0.028f;
    haze = rgb(0x141e24); bgTop = rgb(0x202d36); sunDir = V{-0.35f, 0.85f, 0.42f}.unit(); sunCol = rgb(0xeaf4ff);
    F curlU = ease(118.0f, 122.4f, tl);

    if (tl < 111.800f) {
      // Shot 1 (101.56..111.80): Tight macro on jaws gripping crayfish across the middle with kicking legs & claws
      F u = (tl - 101.560f) / 10.240f;
      cam(easeV({-0.02f, -0.10f, 0.82f}, {-0.14f, -0.06f, 0.78f}, u), {-0.16f, -0.26f, 0.05f}, 1.16f);
    } else if (tl < 117.520f) {
      // Shot 2 (111.80..117.52): 3/4 side medium showing eel adjusting grip to swallow lengthwise
      F u = (tl - 111.800f) / 5.720f;
      cam(easeV({-0.48f, 0.14f, 1.15f}, {-0.26f, 0.22f, 1.18f}, u), {-0.28f, -0.26f, 0.05f}, 1.04f);
    } else {
      // Shot 3 (117.52..122.88): Wide 3/4 overhead framing the ENTIRE eel body so the tail tip visibly swings around against the far side of the crayfish!
      F u = (tl - 117.520f) / 5.360f;
      cam(easeV({-0.38f, 1.08f, 1.24f}, {-0.22f, 1.18f, 1.06f}, u), {-0.32f, -0.26f, 0.05f}, 0.96f);
    }
    drawLabTankShell(0.38f * curlU, 0.30f * curlU);

    EelPose ep; ep.useHero = true;
    ep.headPos = {-0.16f, -0.26f + 0.014f * sinf(tl * 2.1f), 0.05f};
    ep.yaw = mix(pi, pi + 0.42f, curlU); ep.pitch = 0.05f;
    ep.jawOpen = 0.24f + 0.06f * sinf(tl * 3.5f);
    ep.scale = 0.56f; ep.sCurve = mix(0.26f, 0.06f, curlU); ep.vWave = 0.07f;
    ep.cCoil = mix(0.0f, 1.85f, curlU);
    ep.sPhase = t * 2.6f; ep.finPhase = t * 12.f;
    EelAnchors anc = drawEel(ep);

    V crayP = anc.mouth + anc.fwdDir * 0.02f;
    drawCrayfish(crayP, 0.32f, pi * 0.5f, 0.08f * sinf(tl * 6.f), 0.10f, 0.15f, 0.72f, 0.0f, {1.05f, 0.98f, 0.92f});
    drawLabGlassFront();
    // Redundant narration overlay removed.
    // Redundant narration overlay removed.
  } else if (tl < 141.000f) {
    // S48: Internal Organ Distribution & Electrocyte Columns — 3D Fresnel X-Ray (122.88 -> 141.00s)
    darkDiagBg = true; underwaterBg = false; labMode = false; fogDensity = 0.035f;
    haze = rgb(0x06101a); bgTop = rgb(0x102a42); sunDir = V{-0.35f, 0.85f, 0.45f}.unit(); sunCol = rgb(0xe4f4ff);
    F u = (tl - 122.880f) / 18.120f;
    cam(easeV({-0.38f, 0.16f, 2.22f}, {0.18f, 0.14f, 1.98f}, u),
        mix({-0.12f, -0.02f, 0.0f}, {0.24f, -0.02f, 0.0f}, u), 0.98f);

    F xrayU = ease(124.0f, 126.8f, tl);
    F orgU  = ease(128.4f, 129.8f, tl);
    F stkU  = ease(135.0f, 136.6f, tl);
    EelPose ep; ep.useHero = true;
    ep.headPos = {-0.72f, 0.0f, 0.0f}; ep.yaw = 0.0f; ep.pitch = 0.0f;
    ep.scale = 0.92f; ep.sCurve = 0.12f; ep.vWave = 0.04f;
    ep.sPhase = t * 1.4f; ep.finPhase = t * 8.f; ep.xray = xrayU;
    drawEelInternalAnatomy(ep, orgU, stkU, 0.55f * stkU);
    EelAnchors anc = drawEel(ep);

    drawCallout(anc.snout + V{0.20f, 0.04f, 0.0f}, "HEART & VITAL ORGANS · ANTERIOR 20%", -100.f, -135.f,
                ease(128.8f, 129.6f, tl) * (1.f - ease(134.8f, 135.5f, tl)));
    drawCallout(anc.midBody, "ELECTRIC ORGANS · STACKED ELECTROCYTES (~80% LENGTH)", 30.f, -140.f,
                ease(135.8f, 136.6f, tl) * (1.f - ease(140.3f, 140.9f, tl)));
  } else if (tl < 169.760f) {
    // S49: Flattened Biological Electrocyte Tissue Cutaway — 2 distinct shots (NO hollow blue rings, NO floating stick!)
    darkDiagBg = true; underwaterBg = false; labMode = false; fogDensity = 0.03f;
    haze = rgb(0x0a1018); bgTop = rgb(0x162436); sunDir = V{-0.30f, 0.85f, 0.55f}.unit(); sunCol = rgb(0xfff0dc);

    F chOpen = ease(156.6f, 158.2f, tl);
    F ionF   = ease(159.8f, 161.5f, tl);
    F vFrac  = ease(162.8f, 164.5f, tl);

    if (tl < 155.800f) {
      // Shot 1 (141.00..155.80): Longitudinal biological tissue cutaway showing 15 densely stacked flat wafer cells inside organic muscle sheath
      F u = (tl - 141.000f) / 14.800f;
      cam(easeV({-0.55f, 0.36f, 1.52f}, {0.22f, 0.24f, 1.18f}, u), {0.0f, 0.0f, 0.0f}, 1.02f);
      // Organic translucent muscular/connective tissue housing along bottom & back
      quad({-1.15f, -0.26f, -0.30f}, {1.15f, -0.26f, -0.30f}, {1.15f, -0.26f, 0.30f}, {-1.15f, -0.26f, 0.30f}, rgb(0x522a24), -1, 0.35f, 0.88f);
      quad({-1.15f, -0.26f, -0.30f}, {1.15f, -0.26f, -0.30f}, {1.15f,  0.28f, -0.30f}, {-1.15f,  0.28f, -0.30f}, rgb(0x3e201c), -1, 0.30f, 0.85f);
      for (int k = -7; k <= 7; k++) {
        F cx = k * 0.125f;
        F wave = 0.25f + 0.25f * sinf(tl * 3.5f - k * 0.45f);
        drawElectrocyteWafer({cx, 0.0f, 0.0f}, 0.21f, 0.20f, 0.045f, 0.0f, wave * 0.35f, wave * 0.25f, 0.94f);
        if (k % 2 == 0) drawOrganicNerveBranch({cx - 0.10f, -0.25f, 0.22f}, {cx - 0.025f, -0.05f, 0.06f}, 0.25f);
      }
      // Redundant narration overlay removed.
    } else {
      // Shot 2 (155.80..169.76): Tight macro orbit on 5 hero flattened electrocytes with branched spinal nerve axons, ion channels & ~0.15V across faces
      F u = (tl - 155.800f) / 13.960f;
      F orb = mix(-0.34f, 0.30f, u);
      cam({sinf(orb) * 0.98f, 0.18f, cosf(orb) * 0.98f}, {0.0f, 0.0f, 0.0f}, 1.08f);
      quad({-0.85f, -0.28f, -0.28f}, {0.85f, -0.28f, -0.28f}, {0.85f, -0.28f, 0.28f}, {-0.85f, -0.28f, 0.28f}, rgb(0x4a2420), -1, 0.35f, 0.85f);
      for (int k = -2; k <= 2; k++) {
        F cx = k * 0.18f;
        drawElectrocyteWafer({cx, 0.0f, 0.0f}, 0.22f, 0.21f, 0.052f,
                             (k == 0) ? ionF : ionF * 0.65f,
                             (k == 0) ? vFrac : vFrac * 0.72f,
                             (k == 0) ? chOpen : chOpen * 0.65f, 0.96f);
        drawOrganicNerveBranch({cx - 0.14f, -0.27f, 0.20f}, {cx - 0.028f, -0.04f, 0.05f}, chOpen);
      }
      drawPolarityMarker({ 0.07f, 0.26f, 0.0f}, "+", 0.35f, 0.90f, 1.0f, vFrac);
      drawPolarityMarker({-0.07f, 0.26f, 0.0f}, "-", 1.0f, 0.45f, 0.28f, vFrac);
      // Redundant narration overlay removed.
      docLabel("~0.15 VOLTS PER ELECTROCYTE", 0.50f, 0.10f, 30.f,
               ease(166.2f, 167.0f, tl) * (1.f - ease(169.1f, 169.7f, tl)));
    }
  } else if (tl < 185.920f) {
    // S50: Thousands Stacked in Series — Sequential Wave Summing to 860 Volts (169.76 -> 185.92s)
    darkDiagBg = true; underwaterBg = false; labMode = false; fogDensity = 0.03f;
    haze = rgb(0x06101a); bgTop = rgb(0x102a42); sunDir = V{-0.35f, 0.85f, 0.45f}.unit(); sunCol = rgb(0xdcf0ff);
    F u = (tl - 169.760f) / 16.160f;
    F fireU = ease(173.0f, 174.5f, tl);
    F pulse = fireU * (0.55f + 0.45f * powf(0.5f + 0.5f * sinf(tl * 26.f), 2.f));
    elecFlash = pulse * 0.28f;

    cam(easeV({-0.42f, 0.22f, 1.50f}, {0.10f, 0.22f, 2.30f}, u), {0.05f, 0.0f, 0.0f}, mix(1.02f, 0.94f, u));
    EelPose ep; ep.useHero = true;
    ep.headPos = {-0.74f, 0.0f, 0.0f}; ep.yaw = 0.0f; ep.scale = 0.92f;
    ep.sCurve = 0.08f; ep.vWave = 0.03f; ep.sPhase = t * 1.6f; ep.finPhase = t * 9.f; ep.xray = 0.88f;
    drawEelInternalAnatomy(ep, 0.88f, 1.0f, pulse);
    EelAnchors anc = drawEel(ep);
    if (pulse > 0.1f) drawDipoleField(anc.snout, anc.tail, pulse * 0.96f, 0.45f, 0.92f, 1.0f);
    drawPolarityMarker(anc.snout + V{-0.08f, 0.15f, 0.0f}, "+", 0.35f, 0.90f, 1.0f, fireU);
    drawPolarityMarker(anc.tail  + V{ 0.08f, 0.15f, 0.0f}, "-", 1.0f, 0.45f, 0.28f, fireU);
    docTitleCard("860 VOLTS RECORDED IN BRAZIL", "ELECTROPHORUS VOLTAI · 1.2 M (4 FT) SERIES DISCHARGE",
                 ease(179.6f, 180.4f, tl) * (1.f - ease(185.1f, 185.8f, tl)));
  } else if (tl < 207.600f) {
    // S51: Stretched vs Curled Dipole in GROUNDED LAB TANK CONTEXT (2 shots, visible eel skin + internal organ glow, NOT invisible black void!)
    labMode = true; underwaterBg = false; fogDensity = 0.025f;
    haze = rgb(0x121e26); bgTop = rgb(0x1e2e3a); sunDir = V{-0.35f, 0.85f, 0.45f}.unit(); sunCol = rgb(0xe4f4ff);
    F curlU = ease(201.5f, 206.4f, tl);
    F pulse = 0.55f + 0.45f * powf(0.5f + 0.5f * sinf(tl * 22.f), 2.f);

    if (tl < 198.000f) {
      // Shot 1 (185.92..198.00): Wide side-elevated tank view showing full stretched eel (+ head to - tail several feet apart)
      F u = (tl - 185.920f) / 12.080f;
      cam(easeV({-0.25f, 0.48f, 1.88f}, {-0.15f, 0.72f, 1.68f}, u), {-0.28f, -0.22f, 0.04f}, 0.98f);
    } else {
      // Shot 2 (198.00..207.60): Overhead 3/4 view watching the eel curl up and shrink the dipole distance to the width of the crayfish!
      F u = (tl - 198.000f) / 9.600f;
      cam(easeV({-0.25f, 1.24f, 1.18f}, {-0.34f, 1.08f, 0.94f}, u), {-0.34f, -0.24f, 0.04f}, 1.04f);
    }
    drawLabTankShell(pulse * 0.6f, pulse * 0.5f, 0.8f + 1.0f * curlU, false);

    EelPose ep; ep.useHero = true;
    ep.headPos = {-0.62f, -0.24f, 0.04f}; ep.yaw = mix(0.0f, 0.34f, curlU);
    ep.scale = 0.62f; ep.sCurve = mix(0.14f, 0.04f, curlU); ep.vWave = 0.04f;
    ep.cCoil = mix(0.0f, 1.90f, curlU); ep.jawOpen = 0.24f;
    ep.sPhase = t * 2.0f; ep.finPhase = t * 10.f; ep.xray = 0.0f; // Full readable wet-skin eel!
    EelAnchors anc = drawEel(ep);
    V crayP = anc.mouth + anc.fwdDir * 0.02f;
    drawCrayfish(crayP, 0.32f, pi * 0.5f, 0.0f, 0.0f, 0.12f, 0.45f * pulse, 0.0f, {1.05f, 0.98f, 0.92f});

    drawDipoleField(anc.snout, anc.tail, pulse * (0.68f + 0.32f * curlU), 0.42f, 0.92f, 1.0f, 0.0f, 0.95f, crayP);
    drawPolarityMarker(anc.snout + V{0, 0.15f, 0}, "+", 0.35f, 0.92f, 1.0f, ease(194.2f, 195.0f, tl));
    drawPolarityMarker(anc.tail  + V{0, 0.15f, 0}, "-", 1.0f, 0.45f, 0.28f, ease(196.0f, 196.8f, tl));
    drawLabGlassFront();
    // Redundant narration overlay removed.
  } else if (tl < 227.960f) {
    // S52: Catania's Electrode-in-Fish Test — Wide balanced framing keeping BOTH curling eel AND oscilloscope waveform doubling clearly in frame!
    labMode = true; underwaterBg = false; fogDensity = 0.025f;
    haze = rgb(0x162028); bgTop = rgb(0x263440); sunDir = V{-0.35f, 0.85f, 0.42f}.unit(); sunCol = rgb(0xebf4ff);
    F u = (tl - 207.600f) / 20.360f;
    F curlU = ease(215.6f, 220.4f, tl);
    F pulse = 0.50f + 0.50f * powf(0.5f + 0.5f * sinf(tl * 26.f), 2.f);
    elecFlash = pulse * (0.16f + 0.24f * curlU);

    // Framed wide & centered at x=0.32 so tank on left + oscilloscope at x=1.18 on right are BOTH 100% visible!
    cam(easeV({0.36f, 0.28f, 2.48f}, {0.32f, 0.24f, 2.24f}, u), {0.32f, -0.20f, 0.0f}, 0.94f);
    drawLabTankShell(pulse, pulse * 0.85f, mix(0.85f, 2.40f, curlU), true, {-0.04f, 0.0f, 0.04f});

    EelPose ep; ep.useHero = true;
    ep.headPos = {-0.34f, -0.18f, 0.05f}; ep.yaw = mix(0.0f, 0.34f, curlU);
    ep.scale = 0.56f; ep.sCurve = mix(0.24f, 0.05f, curlU); ep.vWave = 0.06f;
    ep.cCoil = mix(0.0f, 1.82f, curlU); ep.jawOpen = 0.24f;
    ep.sPhase = t * 2.8f; ep.finPhase = t * 14.f;
    EelAnchors anc = drawEel(ep);

    V fishP = anc.mouth + anc.fwdDir * 0.03f;
    drawFish("fish_gold", fishP, 0.28f, pi * 0.5f, 0.0f, 0.0f, 0.15f, 0.0f, 0.0f, {1.05f, 0.78f, 0.32f});
    // Neatly routed electrode leads from fish over tank rim directly into oscilloscope input
    F sc = W / 1920.f;
    V pts[4] = {fishP, {0.42f, 0.48f, -0.06f}, {0.86f, 0.48f, -0.06f}, {0.98f, -0.22f, 0.04f}};
    for (int k = 0; k < 3; k++) {
      V pa = proj(pts[k]), pb = proj(pts[k + 1]);
      if (pa.z > 0.1f && pb.z > 0.1f) {
        cairo_set_source_rgba(cr, 0.90, 0.24, 0.18, 0.92); cairo_set_line_width(cr, 2.2f * sc);
        cairo_move_to(cr, pa.x, pa.y); cairo_line_to(cr, pb.x, pb.y); cairo_stroke(cr);
      }
    }
    drawDipoleField(anc.snout, anc.tail, pulse * (0.50f + 0.50f * curlU), 0.42f, 0.92f, 1.0f, 0.0f, 0.85f, fishP);
    drawLabGlassFront();
    drawCallout({1.14f, -0.14f, 0.18f}, "FIELD AMPLITUDE >2× WHEN CURLED", -160.f, -150.f,
                ease(218.2f, 219.0f, tl) * (1.f - ease(227.0f, 227.8f, tl)));
  } else {
    // S53-S54: Crayfish Muscular Fatigue (tight leg shot -> release & swallow -> juvenile eel curl)
    labMode = true; underwaterBg = false; fogDensity = 0.028f;
    haze = rgb(0x141e24); bgTop = rgb(0x202d36); sunDir = V{-0.35f, 0.85f, 0.42f}.unit(); sunCol = rgb(0xeaf4ff);

    if (tl < 249.200f) {
      F burstOn = (1.f - ease(239.2f, 240.0f, tl));
      F hvPulse = burstOn * (0.45f + 0.55f * powf(0.5f + 0.5f * sinf(tl * 34.f), 2.f));
      elecFlash = hvPulse * 0.26f;
      F fatigue  = ease(233.5f, 239.6f, tl);
      F releaseU = ease(240.1f, 242.5f, tl);
      F turnU    = ease(242.5f, 246.2f, tl);
      F swallowU = ease(246.8f, 249.0f, tl);

      if (tl < 239.880f) {
        // Shot 1 (227.96..239.88): Tight macro on crayfish legs contracting & fatiguing inside curled grip
        F u = (tl - 227.960f) / 11.920f;
        cam(easeV({-0.06f, 0.06f, 0.88f}, {-0.14f, 0.14f, 0.84f}, u), {-0.22f, -0.24f, 0.05f}, 1.14f);
      } else {
        // Shot 2 (239.88..249.20): Medium side-3/4 showing release, limp legs, lengthwise turn & clean suction swallow
        F u = (tl - 239.880f) / 9.320f;
        cam(easeV({-0.36f, 0.10f, 1.14f}, {-0.18f, 0.04f, 0.96f}, u), {-0.20f, -0.24f, 0.05f}, 1.08f);
      }
      drawLabTankShell(hvPulse, hvPulse * 0.8f);

      EelPose ep; ep.useHero = true;
      ep.headPos = {-0.26f, -0.24f, 0.05f};
      ep.yaw = mix(pi + 0.35f, pi, releaseU); ep.pitch = 0.04f;
      ep.cCoil = mix(1.76f, 0.18f, releaseU);
      ep.jawOpen = mix(0.22f, 0.54f, ease(240.1f, 241.0f, tl) * (1.f - ease(248.4f, 249.1f, tl)));
      ep.scale = 0.56f; ep.sCurve = 0.18f; ep.vWave = 0.06f; ep.sPhase = t * 2.4f; ep.finPhase = t * 12.f;
      EelAnchors anc = drawEel(ep);

      V pHeld = anc.mouth + anc.fwdDir * 0.02f;
      V pRel  = anc.snout + anc.fwdDir * 0.14f + V{0, -0.02f, 0};
      V crayP = mix(mix(pHeld, pRel, releaseU * (1.f - ease(246.4f, 247.4f, tl))), anc.throat, swallowU);
      F crayYaw = mix(pi * 0.5f, pi, turnU);

      if (swallowU > 0.08f) { clipActive = true; clipOrigin = anc.throat; clipNormal = anc.fwdDir; }
      drawCrayfish(crayP, 0.31f, crayYaw, 0.0f, 0.0f, 0.0f, hvPulse * (1.f - fatigue) * 0.95f, fatigue, {1.05f, 0.98f, 0.92f});
      clipActive = false;
      if (swallowU > 0.30f) drawGillBubbles(anc.gillL, anc.gillR, tl - 247.5f, 24);
      drawLabGlassFront();
      // Redundant narration overlay removed.
    } else {
      // S54: Juvenile eel (scale 0.40) from elevated 3/4 overhead angle curling tightly
      F u = (tl - 249.200f) / 12.040f;
      F curlU = ease(252.2f, 256.8f, tl);
      F pulse = 0.5f + 0.5f * powf(0.5f + 0.5f * sinf(tl * 24.f), 2.f);
      cam(easeV({-0.18f, 0.68f, 1.06f}, {-0.26f, 0.82f, 0.92f}, u), {-0.24f, -0.26f, 0.05f}, 1.08f);
      drawLabTankShell(pulse * 0.55f, pulse * 0.45f, 0.65f + 0.65f * curlU);

      EelPose ep; ep.useHero = true;
      ep.headPos = {-0.26f, -0.26f, 0.05f}; ep.yaw = pi + 0.25f * curlU; ep.pitch = 0.05f;
      ep.scale = 0.40f; ep.sCurve = mix(0.26f, 0.05f, curlU); ep.vWave = 0.06f;
      ep.cCoil = mix(0.0f, 1.90f, curlU); ep.jawOpen = 0.22f;
      ep.sPhase = t * 3.0f; ep.finPhase = t * 14.f;
      EelAnchors anc = drawEel(ep);
      V crayP = anc.mouth + anc.fwdDir * 0.02f;
      drawCrayfish(crayP, 0.22f, pi * 0.5f, 0.0f, 0.0f, 0.08f, pulse * 0.4f, 0.3f, {1.05f, 0.98f, 0.92f});
      drawDipoleField(anc.snout, anc.tail, pulse * (0.45f + 0.45f * curlU), 0.42f, 0.92f, 1.0f, 0.0f, 0.85f, crayP);
      drawLabGlassFront();
      // Redundant narration overlay removed.
    }
  }
}
