void drawAct3() {
  underwaterBg = true; fogDensity = 0.23f; causticStr = 0.22f;
  bgTop = rgb(0x13262e); bgBot = rgb(0x040a0e); haze = rgb(0x091419); sunCol = rgb(0x8cb8d4);
  if (tl < 119.92f) {
    F u = (tl - 111.76f) / 8.16f, ex = mix(0.42f, -0.16f, u);
    cam({ex + 0.32f, -1.16f, 0.72f}, {ex + 0.36f, -0.98f, 0.0f}, 1.15f); sunDir = V{-0.2f, 0.35f, 0.9f}.unit();
    drawZoneRootHabitat(-1.38f, false);
    EelPose ep; ep.useHero = true; ep.headPos = {ex, -0.92f, 0.0f}; ep.yaw = 0.04f; ep.sCurve = 0.24f; ep.vWave = 0.12f; ep.sPhase = tl * 1.8f; ep.finPhase = tl * 15.0f; ep.finAmp = 1.15f;
    drawEel(ep);
    drawCallout({ex + 0.45f, -1.01f, 0.0f}, "VENTRAL ANAL FIN · FORWARD WAVE", 80.f, 110.f, ease(113.0f, 113.8f, tl) * (1.f - ease(119.0f, 119.8f, tl)));
    drawSiltMotes(50, 0.8f, 0.20f);
  } else if (tl < 126.96f) {
    F u = (tl - 119.92f) / 7.04f, ex = -0.16f - 0.14f * ease(119.92f, 122.0f, tl) + 0.46f * ease(122.31f, 126.80f, tl);
    F finPh = (tl < 122.31f) ? (tl * 13.f) : (122.31f * 13.f - (tl - 122.31f) * 14.f);
    cam(easeV({0.06f, -0.88f, 1.05f}, {0.30f, -0.86f, 1.15f}, u), {ex + 0.10f, -0.96f, 0.0f}, 1.08f);
    drawZoneRootHabitat(-1.38f, false);
    drawFish("fish_tetra", {-0.68f, -1.04f, -0.12f}, 0.20f, 0.2f, 0, 0, 0, 0.20f, tl * 9.f);
    EelPose ep; ep.useHero = true; ep.headPos = {ex, -0.94f, 0.0f}; ep.yaw = 0.06f; ep.sCurve = 0.28f; ep.vWave = 0.13f; ep.sPhase = tl * 1.4f; ep.finPhase = finPh; ep.finAmp = 1.10f;
    drawEel(ep);
    drawCallout({ex + 0.35f, -1.02f, 0.0f}, "REVERSE WAVE · ZERO-TURN RETREAT", 110.f, 105.f, ease(122.6f, 123.3f, tl) * (1.f - ease(126.2f, 126.9f, tl)));
    drawSiltMotes(50, 0.8f, 0.20f);
  } else if (tl < 136.80f) {
    F u = (tl - 126.96f) / 9.84f;
    cam(easeV({0.18f, -0.56f, 1.88f}, {-0.08f, -0.60f, 1.66f}, u), {-0.14f, -0.92f, -0.05f}, 0.96f);
    drawZoneRootHabitat(-1.38f, false);
    V woodP = {-0.68f, -1.06f, -0.04f};
    drawProp("trunk_ph", woodP, 1.35f, 0.55f, 0.10f, 0, 1, {0.72f, 0.66f, 0.58f});
    EelPose ep; ep.useHero = true; ep.headPos = {0.06f, -0.94f, 0.0f}; ep.yaw = 0.08f; ep.sCurve = 0.34f; ep.vWave = 0.14f; ep.sPhase = tl * 1.6f; ep.finPhase = tl * 7.5f;
    EelAnchors anc = drawEel(ep);
    F pulse = 0.45f + 0.55f * powf(0.5f + 0.5f * sinf(tl * 7.5f), 2.f);
    drawDipoleField(anc.gillL, anc.tail, pulse, 0.26f, 0.82f, 1.0f, ease(133.2f, 134.8f, tl), 0.0f, woodP);
    docLabel("LOW-VOLTAGE SENSING PULSE · ~10 V", 0.50f, 0.11f, 28.f, ease(127.8f, 128.5f, tl) * (1.f - ease(133.0f, 133.6f, tl)));
    drawCallout(woodP + V{0.0f, 0.14f, 0.0f}, "WOOD = INSULATOR (DEFLECTS CURRENT)", -90.f, -125.f, ease(133.8f, 134.5f, tl) * (1.f - ease(136.2f, 136.8f, tl)));
    drawSiltMotes(55, 0.7f, 0.18f);
  } else if (tl < 145.92f) {
    F u = (tl - 136.80f) / 9.12f;
    cam(easeV({-0.08f, -0.60f, 1.66f}, {-0.22f, -0.72f, 1.32f}, u), {-0.28f, -0.94f, -0.05f}, 1.02f);
    drawZoneRootHabitat(-1.38f, false);
    V fishP = {-0.58f, -1.00f, -0.06f};
    drawFish("fish_tetra", fishP, 0.22f, 0.22f, 0, 0, 0, 0.22f, tl * 9.f);
    EelPose ep; ep.useHero = true; ep.headPos = {0.02f, -0.94f, 0.0f}; ep.yaw = 0.06f; ep.sCurve = 0.32f; ep.vWave = 0.13f; ep.sPhase = tl * 1.6f; ep.finPhase = tl * 8.0f;
    EelAnchors anc = drawEel(ep);
    drawDipoleField(anc.gillL, anc.tail, 0.50f + 0.50f * powf(0.5f + 0.5f * sinf(tl * 8.0f), 2.f), 0.28f, 0.86f, 1.0f, 0.0f, 1.0f, fishP);
    drawCallout(fishP, "FISH TISSUE = CONDUCTOR (DRAWS CURRENT)", -70.f, -125.f, ease(137.4f, 138.2f, tl) * (1.f - ease(145.0f, 145.8f, tl)));
    drawSiltMotes(50, 0.7f, 0.18f);
  } else if (tl < 154.56f) {
    F u = (tl - 145.92f) / 8.64f;
    cam(easeV({-0.06f, -0.86f, 0.52f}, {0.26f, -0.88f, 0.56f}, u), {mix(0.08f, 0.28f, u), -0.94f, 0.0f}, 1.20f);
    drawZoneRootHabitat(-1.38f, false);
    EelPose ep; ep.useHero = true; ep.headPos = {0.0f, -0.94f, 0.0f}; ep.yaw = 0.0f; ep.sCurve = 0.20f; ep.vWave = 0.08f; ep.sPhase = tl * 1.3f; ep.finPhase = tl * 6.5f;
    drawEel(ep);
    F glow = 0.55f + 0.45f * sinf(tl * 6.5f), sc = W / 1920.f;
    for (int i = 0; i < 36; i++) {
      F px = 0.015f + (F(i) / 36.f) * 0.42f, py = -0.94f + 0.014f * sinf(i * 1.7f) + ((i < 12) ? 0.010f : 0.0f), pz = 0.056f * (1.f - px * 0.35f);
      V sp = proj({px, py, pz});
      if (sp.z > 0.1f) {
        cairo_set_source_rgba(cr, 0.38, 0.92, 1.0, 0.32 * glow); cairo_arc(cr, sp.x, sp.y, 4.2f * sc, 0, 2 * pi); cairo_fill(cr);
        cairo_set_source_rgba(cr, 0.85, 0.98, 1.0, 0.88 * glow); cairo_arc(cr, sp.x, sp.y, 1.6f * sc, 0, 2 * pi); cairo_fill(cr);
      }
    }
    drawCallout({0.12f, -0.92f, 0.05f}, "TUBEROUS & AMPULLARY ELECTRORECEPTORS", 140.f, -110.f, ease(146.8f, 147.6f, tl) * (1.f - ease(153.6f, 154.4f, tl)));
    drawSiltMotes(40, 0.6f, 0.18f);
  } else if (tl < 167.76f) {
    F u = (tl - 154.56f) / 13.20f;
    cam(easeV({0.25f, -0.78f, 1.32f}, {-0.10f, -0.84f, 1.04f}, u), {-0.18f, -0.96f, -0.05f}, 1.04f);
    drawZoneRootHabitat(-1.38f, false);
    V kfPos = {-0.18f + 0.06f * sinf(tl * 0.9f), -0.96f + 0.02f * cosf(tl * 1.3f), 0.05f};
    drawFish("fish_knife", kfPos, 0.38f, 0.12f, 0.0f, 0.0f, 0.0f, 0.45f, tl * 12.f);
    F kfPulse = ease(159.2f, 160.5f, tl) * (0.45f + 0.55f * powf(0.5f + 0.5f * sinf(tl * 11.f), 2.f));
    drawDipoleField(kfPos + V{-0.15f, 0, 0}, kfPos + V{0.15f, 0, 0}, kfPulse * 0.65f, 0.95f, 0.68f, 0.25f);
    drawCallout(kfPos, "WEAKLY ELECTRIC KNIFEFISH", 110.f, -110.f, ease(159.5f, 160.4f, tl) * (1.f - ease(166.8f, 167.6f, tl)));
    drawSiltMotes(50, 0.7f, 0.18f);
  } else if (tl < 178.80f) {
    F u = (tl - 167.76f) / 11.04f;
    cam(easeV({-0.10f, -0.74f, 1.52f}, {0.18f, -0.76f, 1.46f}, u), {-0.14f, -0.94f, -0.10f}, 0.98f);
    drawZoneRootHabitat(-1.38f, false);
    V kfPos = {-0.22f, -0.98f, 0.04f};
    drawFish("fish_knife", kfPos, 0.38f, 0.10f, 0, 0, 0, 0.12f, tl * 6.f);
    F kfOn = 1.f - ease(173.60f, 174.60f, tl);
    if (kfOn > 0.02f) drawDipoleField(kfPos + V{-0.15f, 0, 0}, kfPos + V{0.15f, 0, 0}, kfOn * 0.60f, 0.95f, 0.68f, 0.25f);
    EelPose ep; ep.useHero = true; ep.headPos = easeV({1.65f, -0.80f, -0.62f}, {-1.85f, -0.80f, -0.52f}, u);
    ep.yaw = 0.05f; ep.sCurve = 0.36f; ep.vWave = 0.14f; ep.sPhase = tl * 2.5f; ep.finPhase = tl * 11.f;
    EelAnchors anc = drawEel(ep);
    drawDipoleField(anc.gillL, anc.tail, (0.45f + 0.55f * powf(0.5f + 0.5f * sinf(tl * 8.f), 2.f)) * 0.68f, 0.28f, 0.84f, 1.0f);
    docLabel("ELECTRIC SILENCE · FIELD SHUT DOWN", 0.50f, 0.12f, 28.f, ease(174.1f, 174.9f, tl) * (1.f - ease(178.0f, 178.7f, tl)));
    drawSiltMotes(55, 0.7f, 0.18f);
  } else {
    F u = (tl - 178.80f) / 9.52f;
    cam(easeV({0.10f, -0.68f, 1.56f}, {-0.08f, -0.72f, 1.36f}, u), {-0.10f, -0.94f, -0.05f}, 0.98f);
    drawZoneRootHabitat(-1.38f, false);
    V fishP = {-0.58f, -1.00f, -0.04f};
    F flick = (tl > 183.55f && tl < 184.15f) ? sinf((tl - 183.55f) * 16.f) : 0.0f;
    drawFish("fish_tetra", fishP, 0.22f, 0.2f, 0, 0, flick * 0.42f, 0.22f + fabsf(flick) * 0.9f, tl * 12.f);
    EelPose ep; ep.useHero = true; ep.headPos = {0.25f, -0.92f, 0.12f}; ep.yaw = mix(0.45f, 0.12f, ease(186.6f, 188.2f, tl));
    ep.sCurve = 0.34f; ep.vWave = 0.14f; ep.sPhase = tl * 1.8f; ep.finPhase = tl * 8.5f;
    drawEel(ep);
    if (tl > 183.61f) { F rAge = tl - 183.61f; drawSoftWave(fishP, 0.08f + rAge * 0.40f, sat(1.f - rAge * 0.30f) * 0.72f, 0.72f, 0.88f, 0.92f); }
    drawSiltMotes(55, 0.8f, 0.20f);
  }
}

void drawAct4() {
  if (tl < 195.12f) {
    F u = (tl - 188.32f) / 6.80f; underwaterBg = true; fogDensity = 0.22f; causticStr = 0.20f;
    bgTop = rgb(0x13262e); bgBot = rgb(0x040a0e); haze = rgb(0x091419);
    elecFlash = sat((expf(-sq((tl - 191.05f) * 9.f)) + expf(-sq((tl - 191.42f) * 9.f))) * 0.88f);
    cam(easeV({0.18f, -0.62f, 1.68f}, {0.02f, -0.66f, 1.48f}, u), {-0.12f, -0.94f, 0.0f}, 0.98f);
    drawZoneRootHabitat(-1.38f, false);
    F recoil = (tl > 191.45f) ? sinf((tl - 191.45f) * 26.f) * expf(-(tl - 191.45f) * 3.f) * 0.45f : 0.0f;
    drawFish("fish_tetra", {-0.60f, -1.00f, -0.04f}, 0.22f, 0.2f, 0, 0, recoil, 0.25f, tl * 10.f);
    EelPose ep; ep.useHero = true; ep.headPos = {0.15f, -0.92f, 0.05f}; ep.yaw = 0.10f; ep.sCurve = 0.32f; ep.vWave = 0.14f; ep.sPhase = tl * 2.0f; ep.finPhase = tl * 9.f;
    EelAnchors anc = drawEel(ep);
    if (tl > 190.95f) { F r1 = (tl - 190.95f) * 1.40f; drawSoftWave(anc.midBody, r1, sat(1.f - r1 * 0.55f) * 0.90f); }
    if (tl > 191.32f) { F r2 = (tl - 191.32f) * 1.40f; drawSoftWave(anc.midBody, r2, sat(1.f - r2 * 0.55f) * 0.90f); }
    docLabel("HIGH-VOLTAGE DOUBLET · 2 MS INTERVAL", 0.50f, 0.12f, 30.f, ease(191.0f, 191.6f, tl) * (1.f - ease(194.4f, 195.0f, tl)));
    drawSiltMotes(65, 1.0f, 0.24f);
  } else if (tl < 203.84f) {
    F u = (tl - 195.12f) / 8.72f; darkDiagBg = true; underwaterBg = false; fogDensity = 0.02f;
    F xAmt = ease(0.0f, 0.15f, u) * (1.f - ease(0.90f, 1.0f, u)), ang = mix(-0.35f, 0.35f, u);
    cam({sinf(ang) * 0.85f, 0.22f, cosf(ang) * 0.85f}, {0.0f, 0.0f, 0.0f}, 1.08f);
    F jerk = (tl > 202.05f) ? sinf((tl - 202.05f) * 28.f) * expf(-(tl - 202.05f) * 2.2f) : 0.0f;
    F nerveFire = ease(196.8f, 200.8f, tl);
    drawFish("fish_tetra", {0.0f, 0.0f, 0.0f}, 0.56f, 0.0f, 0.0f, 0.0f, jerk * 1.15f, 0.15f + fabsf(jerk) * 0.8f, tl * 14.f, {0.88f, 0.94f, 1.0f}, xAmt, nerveFire * 0.85f);
    F sc = W / 1920.f;
    if (xAmt > 0.15f) {
      V spHead = proj({0.18f, 0.01f, 0.0f}), spTail = proj({-0.20f, 0.0f, 0.0f});
      if (spHead.z > 0.1f && spTail.z > 0.1f) {
        cairo_set_source_rgba(cr, 1.0, 0.68, 0.18, 0.88 * xAmt * (0.4f + 0.6f * nerveFire));
        cairo_set_line_width(cr, 4.0f * sc); cairo_move_to(cr, spHead.x, spHead.y); cairo_line_to(cr, spTail.x, spTail.y); cairo_stroke(cr);
        F pu = fmodf(tl * 1.8f, 1.0f);
        cairo_set_source_rgba(cr, 1.0, 0.92, 0.55, 0.95 * xAmt * nerveFire);
        cairo_arc(cr, mix(spHead.x, spTail.x, pu), mix(spHead.y, spTail.y, pu), 6.5f * sc, 0, 2 * pi); cairo_fill(cr);
      }
    }
    drawCallout({0.0f, 0.04f, 0.0f}, "MOTOR NEURON OVERRIDE", 165.f, -125.f, ease(196.2f, 197.0f, tl) * (1.f - ease(202.8f, 203.6f, tl)));
  } else if (tl < 213.92f) {
    F u = (tl - 203.84f) / 10.08f, volley = ease(207.2f, 208.0f, tl);
    underwaterBg = true; fogDensity = 0.22f; bgTop = rgb(0x13262e); bgBot = rgb(0x040a0e); haze = rgb(0x091419);
    elecFlash = volley * (0.45f + 0.55f * powf(0.5f + 0.5f * sinf(tl * 38.f), 2.f)) * 0.68f;
    cam(easeV({0.25f, -0.62f, 1.75f}, {-0.28f, -0.68f, 1.45f}, u), {-0.20f, -0.94f, -0.05f}, 0.96f);
    drawZoneRootHabitat(-1.38f, false);
    drawFish("fish_tetra", {-0.60f, -0.98f, -0.04f}, 0.22f, 0.2f, 0, 0, 0.52f * volley, 0.0f, 0.0f);
    F lunge = ease(206.8f, 213.5f, tl);
    EelPose ep; ep.useHero = true; ep.headPos = easeV({0.45f, -0.90f, 0.25f}, {-0.38f, -0.95f, -0.02f}, lunge);
    ep.yaw = mix(0.65f, 0.08f, ease(205.2f, 207.5f, tl)); ep.cCoil = -0.35f * ease(205.2f, 207.2f, tl) * (1.f - 0.5f * lunge);
    ep.sCurve = 0.32f; ep.vWave = 0.14f; ep.sPhase = tl * 4.5f; ep.finPhase = tl * 18.f;
    EelAnchors anc = drawEel(ep);
    if (volley > 0.1f) { F r = fmodf(tl * 3.8f, 1.2f); drawSoftWave(anc.midBody, r, (1.f - r / 1.2f) * 0.80f); }
    drawSiltMotes(65, 1.4f, 0.25f);
  } else if (tl < 222.24f) {
    F u = (tl - 213.92f) / 8.32f; darkDiagBg = true; underwaterBg = false; fogDensity = 0.025f;
    cam(easeV({-0.05f, 0.82f, 0.62f}, {0.06f, 0.72f, 0.54f}, u), {0.0f, 0.0f, 0.0f}, 1.08f);
    drawFish("fish_gold", {-0.14f, 0.0f, 0.0f}, 0.38f, 0.15f, 0.0f, 0.0f, ease(219.0f, 222.0f, tl) * 1.45f, 0.08f, tl * 3.f);
    EelPose ep; ep.useHero = true; ep.headPos = easeV({0.78f, -0.02f, 0.04f}, {0.32f, -0.01f, 0.02f}, u);
    ep.yaw = 0.04f; ep.jawOpen = 0.34f * u; ep.sCurve = 0.26f; ep.vWave = 0.06f; ep.sPhase = tl * 0.4f; ep.finPhase = tl * 2.f;
    drawEel(ep);
    docLabel("HIGH-SPEED RECORDING · 1,000 FPS", 0.50f, 0.11f, 28.f, ease(214.3f, 215.0f, tl) * (1.f - ease(221.4f, 222.1f, tl)));
  } else if (tl < 227.20f) {
    F u = (tl - 222.24f) / 4.96f; darkDiagBg = true; underwaterBg = false; fogDensity = 0.025f;
    cam(easeV({0.06f, 0.72f, 0.54f}, {0.14f, 0.76f, 0.48f}, u), {-0.10f, 0.0f, 0.0f}, 1.08f);
    drawFish("fish_gold", {-0.14f, 0.0f, 0.0f}, 0.38f, 0.15f, 0, 0, 1.45f, 0.0f, 0.0f);
    F gA = ease(0.08f, 0.26f, u) * (1.f - ease(0.74f, 0.96f, u));
    if (gA > 0.02f) drawFish("fish_gold", mix({-0.14f, 0.0f, 0.0f}, {-0.52f, 0.0f, -0.32f}, u), 0.38f, 0.65f, 0.0f, 0, mix(1.45f, -0.55f, u), 0, 0, {0.65f, 0.94f, 1.0f}, 0.72f * gA, 0.0f, 0.48f * gA);
    EelPose ep; ep.useHero = true; ep.headPos = {0.30f, -0.01f, 0.02f}; ep.yaw = 0.04f; ep.jawOpen = 0.36f; ep.sCurve = 0.26f; ep.vWave = 0.06f; ep.sPhase = tl * 0.3f; ep.finPhase = tl * 1.5f;
    drawEel(ep);
  } else if (tl < 236.00f) {
    F u = (tl - 227.20f) / 8.80f; darkDiagBg = true; underwaterBg = false; fogDensity = 0.02f;
    F ang = mix(-0.42f, 0.42f, u);
    cam({sinf(ang) * 0.56f, 0.62f, cosf(ang) * 0.56f}, {0.0f, 0.0f, 0.0f}, 1.12f);
    drawFish("fish_gold", {0.0f, 0.0f, 0.0f}, 0.44f, 0.10f, 0, 0, 1.48f, 0.0f, 0.0f, {1.0f, 0.85f, 0.55f}, ease(0.0f, 0.16f, u) * (1.f - ease(0.88f, 1.0f, u)), ease(0.16f, 0.38f, u));
    drawCallout({0.0f, 0.02f, 0.0f}, "BILATERAL TETANUS · BOTH SIDES LOCKED", 145.f, -125.f, ease(229.5f, 230.3f, tl) * (1.f - ease(235.2f, 235.9f, tl)));
  } else if (tl < 238.96f) {
    F u = (tl - 236.00f) / 2.96f; darkDiagBg = true; underwaterBg = false; fogDensity = 0.025f;
    cam(easeV({0.02f, 0.32f, 0.94f}, {-0.10f, 0.24f, 0.82f}, u), {-0.08f, 0.0f, 0.0f}, 1.06f);
    F lunge = ease(0.08f, 0.48f, u);
    F jaw = 0.46f * ease(0.05f, 0.22f, u) * (1.f - ease(0.56f, 0.78f, u));
    EelPose ep; ep.useHero = true;
    ep.headPos = easeV({0.38f, -0.01f, 0.02f}, {-0.08f, 0.0f, 0.0f}, lunge);
    ep.yaw = 0.04f; ep.jawOpen = jaw;
    ep.sCurve = 0.28f; ep.vWave = 0.08f; ep.sPhase = tl * 4.f; ep.finPhase = tl * 18.f;
    EelAnchors anc = drawEel(ep);

    F suction = ease(0.16f, 0.56f, u);
    if (suction < 0.99f) {
      V startP = {-0.24f, -0.028f, 0.0f};
      V mouthMid = anc.mouth - V{0.0f, 0.028f, 0.0f};
      V deepEnd = anc.throat - anc.fwdDir * 0.16f - V{0.0f, 0.022f, 0.0f};
      F q = suction * suction * (2.f - suction);
      V fp = startP * sq(1.f - q) + mouthMid * (2.f * (1.f - q) * q) + deepEnd * sq(q);
      clipActive = true; clipOrigin = anc.mouth - anc.fwdDir * 0.03f; clipNormal = anc.fwdDir;
      drawFish("fish_gold", fp, 0.28f, 0.08f, 0, 0, mix(1.25f, 0.30f, q), 0.0f, 0.0f);
      clipActive = false;
    }
    if (u > 0.62f) drawGillBubbles(anc.gillL, anc.gillR, (u - 0.62f) * 2.6f, 24);
    docLabel("CAPTURE TIME: ~200 MS", 0.50f, 0.11f, 30.f, ease(0.05f, 0.2f, u));
  } else {
    F u = (tl - 238.96f) / 10.88f; underwaterBg = true; fogDensity = 0.23f;
    bgTop = rgb(0x14282e); bgBot = rgb(0x050c10); haze = rgb(0x0a161a);
    cam(easeV({0.25f, -0.66f, 1.58f}, {0.0f, -0.76f, 1.26f}, u), {-0.15f, -1.18f, -0.10f}, 0.98f);
    drawZoneRootHabitat(-1.38f, true);
    F tw = (tl > 244.4f && tl < 245.1f) ? sinf((tl - 244.4f) * 22.f) * 0.55f : 0.0f;
    drawFish("fish_tetra", {-0.16f, -1.24f, -0.12f}, 0.21f, 0.3f, 0, 0, tw, 0.16f, tl * 8.f);
    drawSiltMotes(60, 0.7f, 0.20f);
  }
}
