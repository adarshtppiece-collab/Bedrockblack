inline F ease(F a, F b, F x) { return s(a, b, x); }
inline V easeV(V a, V b, F u) { F q = sat(u); q = q * q * (3.f - 2.f * q); return mix(a, b, q); }

void drawRiverbed(F baseY = -1.35f, F span = 14.0f, int gridN = 18, bool night = false, V tint = {1,1,1}) {
  V mudC = night ? rgb(0x3a3228) : rgb(0x6c5942);
  mudC = {mudC.x * tint.x, mudC.y * tint.y, mudC.z * tint.z};
  F step = (span * 2.f) / gridN;
  auto bedY = [&](F x, F z) -> F {
    return baseY + 0.16f * (fbm(x * 0.35f + 2.1f, z * 0.35f - 1.4f) - 0.5f)
                 + 0.05f * sinf(x * 1.1f) * cosf(z * 0.9f);
  };
  for (int ix = 0; ix < gridN; ix++) {
    F x0 = -span + ix * step, x1 = x0 + step;
    for (int iz = 0; iz < gridN; iz++) {
      F z0 = -span + iz * step, z1 = z0 + step;
      quad({x0, bedY(x0, z0), z0}, {x1, bedY(x1, z0), z0},
           {x1, bedY(x1, z1), z1}, {x0, bedY(x0, z1), z1}, mudC, 0, 0.18f);
    }
  }
}

void drawRiverRocks(F baseY = -1.35f, bool night = false) {
  V tint = night ? V{0.58f, 0.62f, 0.60f} : V{0.92f, 0.90f, 0.86f};
  const F pts[][4] = {
    {-1.45f, -0.85f, 0.52f, 0.5f}, {0.95f, -1.25f, 0.65f, 1.3f}, {-0.35f, -1.85f, 0.58f, 2.1f},
    {1.85f, 0.45f, 0.60f, 0.8f},   {-2.15f, 0.72f, 0.70f, 2.7f}, {0.42f, 1.35f, 0.50f, 1.9f},
    {2.45f, -1.55f, 0.76f, 0.4f},  {-2.55f, -1.45f, 0.72f, 1.5f}
  };
  for (int i = 0; i < 8; i++) {
    drawProp("rock", {pts[i][0], baseY + pts[i][2] * 0.10f, pts[i][1]}, pts[i][2], pts[i][3], 0.08f, 0.05f, 3, tint);
  }
}

void drawZoneShallows(F baseY = -1.25f, bool withPerimeter = true) {
  drawRiverbed(baseY, 14.f, 16, false, {1.06f, 1.02f, 0.94f});
  drawRiverRocks(baseY, false);
  if (withPerimeter) {
    drawProp("root_system", {-3.8f, baseY - 0.04f, -3.4f}, 1.35f, 0.4f, 0, 0, 1, {0.82f, 0.78f, 0.70f});
    drawProp("root_system", { 4.1f, baseY - 0.04f, -3.2f}, 1.45f, 1.9f, 0, 0, 1, {0.80f, 0.76f, 0.68f});
    drawWeed({-1.8f, baseY, -1.4f}, 1.15f, 0.5f, 0.2f);
    drawWeed({ 1.6f, baseY, -1.8f}, 1.25f, 1.8f, 1.4f);
    drawWeed({-2.2f, baseY,  0.9f}, 1.05f, 2.5f, 2.7f);
  }
}

void drawZoneShoreline(F baseY = -1.25f) {
  drawRiverbed(baseY, 14.f, 14, false);
  drawProp("root_system", {-1.45f, baseY - 0.04f, -1.55f}, 1.35f, 0.35f, 0, 0, 1, {0.82f, 0.75f, 0.65f});
  drawProp("root_system", { 1.25f, baseY - 0.04f, -2.05f}, 1.45f, 2.15f, 0, 0, 1, {0.78f, 0.72f, 0.62f});
  drawProp("trunk_ph",    { 0.15f, -0.08f, -1.35f}, 2.45f, 0.62f, 0.22f, 0.10f, 1, {0.85f, 0.78f, 0.68f});
  drawProp("root_ph",     {-0.55f, -0.18f, -0.95f}, 1.65f, -0.85f, 0.08f, 0.0f, 2, {0.76f, 0.80f, 0.68f});
  drawProp("rock", {-2.55f, -0.08f, -2.05f}, 1.95f, 0.5f, 0, 0, 2, {0.72f, 0.78f, 0.64f});
  drawProp("rock", { 2.45f, -0.10f, -2.25f}, 2.05f, 1.2f, 0, 0, 2, {0.70f, 0.76f, 0.62f});
  const F lp[][3] = {{-1.85f, -0.45f, 0.36f}, {-1.42f, -0.22f, 0.28f}, {1.62f, -0.65f, 0.34f},
                     {1.98f, -0.35f, 0.26f},  {-0.85f, -0.58f, 0.30f}, {0.95f, -0.82f, 0.32f}};
  for (int i = 0; i < 6; i++) {
    drawProp("lily", {lp[i][0], 0.004f + 0.006f * sinf(t * 1.8f + i), lp[i][1]}, lp[i][2], i * 1.1f, 0, 0, -1, {0.92f, 0.96f, 0.86f});
  }
}

void drawZoneDeepForest(F baseY = -1.55f, bool night = false) {
  drawRiverbed(baseY, 13.f, 20, night, {0.88f, 0.84f, 0.78f});
  V tint = night ? V{0.62f, 0.65f, 0.62f} : V{0.90f, 0.85f, 0.76f};
  drawProp("root_system", {-1.75f, baseY - 0.04f, -1.25f}, 1.30f, 0.55f, 0, 0, 1, tint);
  drawProp("root_system", { 1.65f, baseY - 0.04f, -1.45f}, 1.38f, 2.35f, 0, 0, 1, tint);
  drawProp("trunk_ph",    { 0.10f, baseY + 0.14f, -1.85f}, 2.10f, 0.25f, 0.05f, 0.0f, 1, tint);
  drawProp("rock",        {-0.85f, baseY + 0.06f, -0.75f}, 0.62f, 1.1f, 0, 0, 3, tint);
  drawProp("rock",        { 0.95f, baseY + 0.08f, -0.65f}, 0.55f, 2.4f, 0, 0, 3, tint);
  drawWeed({-1.15f, baseY, -0.35f}, 1.15f, 0.4f, 0.3f);
  drawWeed({ 1.10f, baseY, -0.45f}, 1.25f, 1.7f, 1.8f);
  drawWeed({-0.25f, baseY, -1.10f}, 1.05f, 2.9f, 3.1f);
}

void drawZoneRootHabitat(F baseY = -1.38f, bool withLeaves = false) {
  drawRiverbed(baseY, 11.f, 24, true);
  V tint = {0.68f, 0.65f, 0.58f};
  drawProp("root_system", {-1.08f, baseY - 0.04f, -0.42f}, 1.08f, 0.35f, 0, 0, 1, tint);
  drawProp("root_system", { 1.45f, baseY - 0.04f, -1.65f}, 1.25f, 2.10f, 0, 0, 1, {0.54f, 0.56f, 0.52f});
  drawProp("root_ph",     {-0.72f, baseY + 0.14f, -0.82f}, 1.35f, 0.65f, 0.06f, 0.0f, 2, {0.60f, 0.64f, 0.56f});
  drawProp("rock",        {-1.35f, baseY + 0.06f,  0.22f}, 0.52f, 0.8f, 0, 0, 3, tint);
  drawProp("rock",        { 0.65f, baseY + 0.05f, -0.95f}, 0.58f, 2.2f, 0, 0, 3, tint);
  drawWeed({-1.25f, baseY,  0.08f}, 0.95f, 0.5f, 0.4f, {0.62f, 0.72f, 0.64f});
  drawWeed({-0.35f, baseY, -0.88f}, 1.05f, 1.9f, 1.5f, {0.60f, 0.70f, 0.62f});
  drawWeed({ 0.85f, baseY, -0.75f}, 0.90f, 2.8f, 2.6f, {0.58f, 0.68f, 0.60f});
  if (withLeaves) {
    for (int i = 0; i < 28; i++) {
      F lx = (hsh(i, 7) - 0.5f) * 2.2f, lz = (hsh(i, 13) - 0.5f) * 1.8f;
      F ang = hsh(i, 19) * 6.28f, sz = 0.08f + 0.06f * hsh(i, 23);
      V c = mix(rgb(0x4a3822), rgb(0x6e522e), hsh(i, 29));
      V dx = {cosf(ang) * sz, 0.008f, sinf(ang) * sz}, dz = {-sinf(ang) * sz * 0.48f, 0.004f, cosf(ang) * sz * 0.48f};
      V p = {lx, baseY + 0.04f + 0.02f * hsh(i, 31), lz};
      quad(p - dx, p + dz, p + dx, p - dz, c, -1, 0.15f);
    }
  }
}

void drawLabEnvironment(F scopePulse = 0.0f, F secondPulse = 0.0f, F carbonRodDrop = 0.0f,
                        F fishTwitch = 0.0f, F wireSpark = 0.0f, F gelHole = 0.0f) {
  boxRot({0.15f, -0.56f, 0.0f}, {5.6f, 0.14f, 2.8f}, rgb(0x7c8690), 4, 0, 0, 0, 0.60f);
  quad({-3.8f, -0.49f, -1.35f}, {4.2f, -0.49f, -1.35f}, {4.2f, 2.2f, -1.35f}, {-3.8f, 2.2f, -1.35f}, rgb(0x242e38), 4, 0.18f);
  boxRot({-0.35f, -0.48f, 0.0f}, {2.44f, 0.04f, 1.12f}, rgb(0x1b2127), 4, 0, 0, 0, 0.35f);
  quad({-1.55f, -0.46f, -0.54f}, {0.85f, -0.46f, -0.54f}, {0.85f, 0.48f, -0.54f}, {-1.55f, 0.48f, -0.54f}, rgb(0x26444e), -1, 0.85f, 0.30f);

  const F fx[2] = {-1.55f, 0.85f}, fz[2] = {-0.54f, 0.54f};
  for (int ix = 0; ix < 2; ix++) for (int iz = 0; iz < 2; iz++) {
    boxRot({fx[ix], 0.01f, fz[iz]}, {0.026f, 0.96f, 0.026f}, rgb(0x3a434c), 4, 0, 0, 0, 0.7f);
  }
  boxRot({-0.35f,  0.48f, -0.54f}, {2.44f, 0.026f, 0.026f}, rgb(0x3a434c), 4, 0, 0, 0, 0.7f);
  boxRot({-0.35f,  0.48f,  0.54f}, {2.44f, 0.026f, 0.026f}, rgb(0x3a434c), 4, 0, 0, 0, 0.7f);
  boxRot({-0.35f, -0.46f,  0.54f}, {2.44f, 0.026f, 0.026f}, rgb(0x3a434c), 4, 0, 0, 0, 0.7f);
  boxRot({-1.51f, -0.02f, 0.0f}, {0.016f, 0.42f, 0.36f}, rgb(0x9ca6b0), 4, 0, 0, 0, 0.82f);
  boxRot({ 0.81f, -0.02f, 0.0f}, {0.016f, 0.42f, 0.36f}, rgb(0x9ca6b0), 4, 0, 0, 0, 0.82f);

  V fishPos = {-0.42f, -0.40f, 0.02f};
  drawFish("fish_gold", fishPos, 0.28f, 0.12f, 0.0f, 1.38f, fishTwitch * 0.85f, 0.0f, 0.0f, {1.05f, 0.78f, 0.32f});
  boxRot(fishPos, {0.34f, 0.062f, 0.15f}, rgb(0xcde2ea), -1, 0, 0.12f, 0, 0.92f, 0.20f);

  if (carbonRodDrop > 0.01f) {
    F rodY = mix(0.55f, -0.41f, ease(0.0f, 1.0f, carbonRodDrop));
    boxRot({-0.08f, rodY, 0.08f}, {0.20f, 0.042f, 0.042f}, rgb(0x262a30), 4, 0, 0.15f, 0, 0.52f);
  }

  F gelAlpha = 0.22f * (1.f - 0.35f * gelHole);
  boxRot({-0.26f, -0.33f, 0.05f}, {0.72f, 0.036f, 0.38f}, rgb(0x8cd0da), -1, 0, 0.06f, 0, 0.88f, gelAlpha);

  V scPos = {1.26f, -0.24f, -0.08f};
  boxRot(scPos, {0.58f, 0.48f, 0.40f}, rgb(0x323a42), 4, 0, -0.20f, 0, 0.45f);
  boxRot(scPos + V{-0.04f, 0.04f, 0.20f}, {0.42f, 0.28f, 0.02f}, rgb(0x0a1612), -1, 0, -0.20f, 0, 0.85f);

  F sc = W / 1920.f;
  auto wireSeg = [&](V a, V b, F r, F g, F bl) {
    V pa = proj(a), pb = proj(b);
    if (pa.z < 0.1f || pb.z < 0.1f) return;
    cairo_set_source_rgba(cr, r, g, bl, 0.88);
    cairo_set_line_width(cr, 2.2f * sc);
    cairo_move_to(cr, pa.x, pa.y); cairo_line_to(cr, pb.x, pb.y); cairo_stroke(cr);
  };
  V w0 = fishPos + V{0.16f, -0.03f, -0.02f};
  V w1 = {0.35f, -0.45f, -0.36f}, w2 = {0.82f, -0.45f, -0.48f};
  V w3 = {0.84f,  0.46f, -0.48f}, w4 = {1.02f, -0.20f, -0.18f};
  wireSeg(w0, w1, 0.78f, 0.20f, 0.16f); wireSeg(w1, w2, 0.78f, 0.20f, 0.16f);
  wireSeg(w2, w3, 0.78f, 0.20f, 0.16f); wireSeg(w3, w4, 0.78f, 0.20f, 0.16f);
  wireSeg(w0 + V{0, 0, 0.02f}, w1 + V{0, 0, 0.02f}, 0.16f, 0.18f, 0.20f);
  wireSeg(w1 + V{0, 0, 0.02f}, w2 + V{0, 0, 0.02f}, 0.16f, 0.18f, 0.20f);

  if (wireSpark > 0.02f) {
    V sp = proj(mix(w2, w0, sat(wireSpark)));
    if (sp.z > 0.1f) {
      cairo_set_source_rgba(cr, 1.0, 0.72, 0.20, 0.55); cairo_arc(cr, sp.x, sp.y, 11.f * sc, 0, 2 * pi); cairo_fill(cr);
      cairo_set_source_rgba(cr, 1.0, 0.96, 0.78, 0.95); cairo_arc(cr, sp.x, sp.y, 4.5f * sc, 0, 2 * pi); cairo_fill(cr);
    }
  }

  V scrCenter = scPos + V{-0.04f, 0.04f, 0.215f};
  V spL = proj(scrCenter + V{-0.18f, 0.0f, 0.035f}), spR = proj(scrCenter + V{ 0.18f, 0.0f, -0.035f});
  if (spL.z > 0.2f && spR.z > 0.2f && spL.x > 0 && spR.x < W) {
    cairo_set_source_rgba(cr, 0.25, 0.98, 0.48, 0.92);
    cairo_set_line_width(cr, 2.2f * sc);
    for (int k = 0; k <= 40; k++) {
      F u = F(k) / 40.f;
      F px = mix(spL.x, spR.x, u), py = mix(spL.y, spR.y, u), spike = 0.0f;
      if (scopePulse > 0.02f) spike += scopePulse * expf(-sq((u - 0.36f) * 18.f)) * 40.f * sc;
      if (secondPulse > 0.02f) spike += secondPulse * expf(-sq((u - 0.50f) * 18.f)) * 44.f * sc;
      F jitter = sinf(u * 40.f + t * 14.f) * 1.4f * sc;
      if (k == 0) cairo_move_to(cr, px, py - spike + jitter);
      else cairo_line_to(cr, px, py - spike + jitter);
    }
    cairo_stroke(cr);
  }
}

void drawLabGlassFront() {
  quad({-1.55f, -0.46f, 0.54f}, {0.85f, -0.46f, 0.54f}, {0.85f, 0.48f, 0.54f}, {-1.55f, 0.48f, 0.54f}, rgb(0xa8d4e0), -1, 0.95f, 0.05f);
}

void drawGillBubbles(V gillL, V gillR, F ageSec, int count = 26) {
  if (ageSec <= 0.0f) return;
  for (int i = 0; i < count; i++) {
    F dt = ageSec - hsh(i, 71) * 0.48f;
    if (dt <= 0.0f) continue;
    V origin = (i % 2 == 0) ? gillL : gillR;
    F rise = dt * (0.28f + 0.26f * hsh(i, 83));
    F wx = (hsh(i, 91) - 0.5f) * 0.06f + sinf(dt * 8.f + i) * 0.015f;
    F wz = (hsh(i, 97) - 0.5f) * 0.06f + cosf(dt * 7.f + i) * 0.014f;
    F rad = 0.004f + 0.008f * hsh(i, 103);
    F a = sat(1.f - dt * 0.45f) * s(0.f, 0.06f, dt);
    drawBubble(origin + V{wx, rise, wz}, rad, a);
  }
}
