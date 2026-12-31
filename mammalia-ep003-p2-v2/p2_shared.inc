
// Part 2 V2 shared helpers — rich biological anatomy, grounded lab apparatus, dense Amazon timber

void drawCylinder3D(V p0, V p1, F rad, V colV, int mat = -1, F gloss = 0.5f, F alpha = 1.0f, int segs = 12) {
  V ax = p1 - p0; F L = len(ax);
  if (L < 1e-5f) return;
  V dir = ax * (1.f / L);
  V u = dir.cross({0, 1, 0}); if (len(u) < 1e-3f) u = dir.cross({1, 0, 0});
  u = u.unit(); V v = dir.cross(u).unit();
  for (int i = 0; i < segs; i++) {
    F a0 = i * 2.f * pi / segs, a1 = (i + 1) * 2.f * pi / segs;
    V d0 = u * (cosf(a0) * rad) + v * (sinf(a0) * rad);
    V d1 = u * (cosf(a1) * rad) + v * (sinf(a1) * rad);
    quad(p0 + d0, p0 + d1, p1 + d1, p1 + d0, colV, mat, gloss, alpha);
    tri(p0, p0 + d1, p0 + d0, colV * 0.92f, mat, gloss, alpha);
    tri(p1, p1 + d0, p1 + d1, colV * 0.92f, mat, gloss, alpha);
  }
}

void drawDisc3D(V center, F rad, F thick, V colV, int mat = -1, F gloss = 0.5f, F alpha = 1.0f, int segs = 20) {
  drawCylinder3D(center - V{0, thick * 0.5f, 0}, center + V{0, thick * 0.5f, 0}, rad, colV, mat, gloss, alpha, segs);
}

void drawLabTankShell(F scopePulse = 0.0f, F secondPulse = 0.0f, F scopeScale = 1.0f, bool withOsc = true, V oscOffset = {0,0,0}) {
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

  if (withOsc) {
    V scPos = V{1.22f, -0.22f, -0.06f} + oscOffset;
    boxRot(scPos, {0.58f, 0.48f, 0.40f}, rgb(0x323a42), 4, 0, -0.22f, 0, 0.45f);
    boxRot(scPos + V{-0.04f, 0.04f, 0.20f}, {0.42f, 0.28f, 0.02f}, rgb(0x0a1612), -1, 0, -0.22f, 0, 0.85f);
    F sc = W / 1920.f;
    V scrCenter = scPos + V{-0.04f, 0.04f, 0.215f};
    V spL = proj(scrCenter + V{-0.18f, 0.0f, 0.04f}), spR = proj(scrCenter + V{0.18f, 0.0f, -0.04f});
    if (spL.z > 0.2f && spR.z > 0.2f && spL.x > 0 && spR.x < W) {
      // Subtle oscilloscope graticule grid
      cairo_set_source_rgba(cr, 0.15, 0.45, 0.30, 0.35);
      cairo_set_line_width(cr, 1.0f * sc);
      cairo_move_to(cr, spL.x, spL.y); cairo_line_to(cr, spR.x, spR.y); cairo_stroke(cr);
      cairo_set_source_rgba(cr, 0.25, 1.0, 0.50, 0.96);
      cairo_set_line_width(cr, 2.5f * sc);
      for (int k = 0; k <= 48; k++) {
        F u = F(k) / 48.f;
        F px = mix(spL.x, spR.x, u), py = mix(spL.y, spR.y, u), spike = 0.0f;
        if (scopePulse > 0.02f) {
          spike += scopePulse * scopeScale * expf(-sq((u - 0.34f) * 18.f)) * 34.f * sc;
          spike += scopePulse * scopeScale * expf(-sq((u - 0.62f) * 18.f)) * 30.f * sc;
        }
        if (secondPulse > 0.02f) {
          spike += secondPulse * scopeScale * (0.40f + 0.60f * powf(0.5f + 0.5f * sinf(u * 68.f + t * 28.f), 4.f)) * 34.f * sc;
        }
        F jitter = sinf(u * 40.f + t * 14.f) * 1.4f * sc;
        if (k == 0) cairo_move_to(cr, px, py - spike + jitter);
        else cairo_line_to(cr, px, py - spike + jitter);
      }
      cairo_stroke(cr);
    }
  }
}

// Convincing Rotary Carbon-Disc Lab Apparatus (motor pedestal, drive shaft, beveled turntable, 1 carbon + 3 plastic discs, framed gel tray)
V drawRotaryDiscApparatus(V plateC, F plateAng) {
  // Motor base & housing underneath turntable
  boxRot(plateC + V{0, -0.055f, 0}, {0.34f, 0.06f, 0.34f}, rgb(0x2d333b), 4, 0, 0, 0, 0.55f);
  drawCylinder3D(plateC + V{0, -0.04f, 0}, plateC + V{0, 0.032f, 0}, 0.032f, rgb(0xb4bec8), 4, 0.85f, 1.0f, 14);
  // Beveled acrylic rotary plate with outer rim ring
  drawDisc3D(plateC, 0.44f, 0.026f, rgb(0x454e56), 4, 0.55f, 1.0f, 28);
  drawDisc3D(plateC + V{0, 0.015f, 0}, 0.41f, 0.008f, rgb(0x636e78), -1, 0.72f, 1.0f, 28);
  // Calibration spoke lines on spinning plate so rotation is unmistakable
  for (int s = 0; s < 4; s++) {
    F a = plateAng + s * (pi * 0.5f);
    drawCylinder3D(plateC + V{0, 0.018f, 0}, plateC + V{cosf(a) * 0.40f, 0.018f, sinf(a) * 0.40f}, 0.005f, rgb(0x88949e), 4, 0.7f, 1.0f, 6);
  }
  // 1 conducting carbon disc (dark matte graphite) + 3 plastic control discs
  V carbonPos = plateC;
  for (int d = 0; d < 4; d++) {
    F a = plateAng + d * (pi * 0.5f);
    V dp = plateC + V{cosf(a) * 0.27f, 0.030f, sinf(a) * 0.27f};
    bool isC = (d == 0);
    if (isC) carbonPos = dp;
    drawDisc3D(dp, 0.072f, 0.024f, isC ? rgb(0x161a1f) : rgb(0xd4dce2), isC ? 4 : -1, isC ? 0.48f : 0.82f, 1.0f, 16);
    if (isC) drawDisc3D(dp + V{0, 0.013f, 0}, 0.056f, 0.004f, rgb(0x303842), 4, 0.7f, 1.0f, 14);
  }
  // Corner support posts holding framed agarose gel barrier above the spinning plate
  const F px[2] = {-0.62f, 0.62f}, pz[2] = {-0.46f, 0.46f};
  for (int ix = 0; ix < 2; ix++) for (int iz = 0; iz < 2; iz++) {
    drawCylinder3D(plateC + V{px[ix], -0.04f, pz[iz]}, plateC + V{px[ix], 0.11f, pz[iz]}, 0.014f, rgb(0x8a96a0), 4, 0.8f, 1.0f, 8);
  }
  // Translucent agarose gel tray + aluminum rim frame
  boxRot(plateC + V{0, 0.105f, 0}, {1.26f, 0.020f, 0.94f}, rgb(0x98c4ce), -1, 0, 0, 0, 0.88f, 0.22f);
  boxRot(plateC + V{0, 0.105f, -0.46f}, {1.28f, 0.024f, 0.020f}, rgb(0x6e7a84), 4, 0, 0, 0, 0.75f);
  boxRot(plateC + V{0, 0.105f,  0.46f}, {1.28f, 0.024f, 0.020f}, rgb(0x6e7a84), 4, 0, 0, 0, 0.75f);
  return carbonPos;
}

// Flattened Biological Electrocyte Tissue Cutaway (replaces hollow blue rings!)
void drawElectrocyteWafer(V center, F radY, F radZ, F thickX, F ionFlow, F voltFrac, F channelOpen, F alpha = 0.95f) {
  int segs = 18;
  // Warm organic muscle-derived membrane (amber-rose at rest -> electric cyan-gold when polarized)
  V outerMem = mix(rgb(0xb86d52), rgb(0xe09668), 0.35f + 0.35f * channelOpen);
  V postFace = mix(rgb(0x8c4438), rgb(0xff7638), channelOpen * 0.85f);
  V antFace  = mix(rgb(0x4a7088), rgb(0x52e0ff), voltFrac * 0.92f);
  V emitPos  = rgb(0x4ad8ff) * (voltFrac * 0.55f);
  V emitNeg  = rgb(0xff6a28) * (channelOpen * 0.45f);
  for (int i = 0; i < segs; i++) {
    F a0 = i * 2.f * pi / segs, a1 = (i + 1) * 2.f * pi / segs;
    // Slightly organic wavy biological perimeter (not a sterile geometric circle)
    F w0 = 1.0f + 0.05f * sinf(a0 * 5.f + center.x * 11.f);
    F w1 = 1.0f + 0.05f * sinf(a1 * 5.f + center.x * 11.f);
    V r0 = {0, cosf(a0) * radY * w0, sinf(a0) * radZ * w0};
    V r1 = {0, cosf(a1) * radY * w1, sinf(a1) * radZ * w1};
    V pL0 = center + V{-thickX * 0.5f, 0, 0} + r0, pL1 = center + V{-thickX * 0.5f, 0, 0} + r1;
    V pR0 = center + V{ thickX * 0.5f, 0, 0} + r0, pR1 = center + V{ thickX * 0.5f, 0, 0} + r1;
    quad(pL0, pL1, pR1, pR0, outerMem, -1, 0.52f, alpha);
    tri(center + V{-thickX * 0.5f, 0, 0}, pL1, pL0, postFace, -1, 0.48f, alpha * 0.92f, 0.0f, emitNeg);
    tri(center + V{ thickX * 0.5f, 0, 0}, pR0, pR1, antFace,  -1, 0.68f, alpha * 0.92f, 0.0f, emitPos);
  }
  // Transmembrane ion channels + rushing Na+ ions on innervated posterior face
  if (channelOpen > 0.04f || ionFlow > 0.04f) {
    F sc = W / 1920.f;
    for (int k = 0; k < 12; k++) {
      F ang = k * 2.f * pi / 12.f + 0.25f;
      F rr = 0.28f + 0.52f * hsh(k, 17);
      V chPos = center + V{-thickX * 0.54f, cosf(ang) * radY * rr, sinf(ang) * radZ * rr};
      V sp = proj(chPos);
      if (sp.z > 0.1f && channelOpen > 0.04f) {
        cairo_set_source_rgba(cr, 1.0, 0.72, 0.24, 0.85 * channelOpen);
        cairo_arc(cr, sp.x, sp.y, (3.8f + 3.2f * channelOpen) * sc, 0, 2 * pi); cairo_fill(cr);
      }
      if (ionFlow > 0.04f) {
        for (int p = 0; p < 3; p++) {
          F u = fmodf(ionFlow * 1.5f + hsh(k * 7 + p, 29), 1.0f);
          V ip = chPos + V{(u - 0.30f) * thickX * 2.6f, sinf(u * 6.f + k) * 0.006f, cosf(u * 5.f + p) * 0.006f};
          V isp = proj(ip);
          if (isp.z > 0.1f) {
            F a = sinf(u * pi) * ionFlow;
            cairo_set_source_rgba(cr, 0.48, 0.95, 1.0, 0.92 * a);
            cairo_arc(cr, isp.x, isp.y, 3.4f * sc, 0, 2 * pi); cairo_fill(cr);
          }
        }
      }
    }
  }
}

void drawOrganicNerveBranch(V startP, V endP, F fireGlow) {
  V prev = startP;
  V ncol = mix(rgb(0xd4b872), rgb(0xffe670), fireGlow);
  for (int s = 1; s <= 6; s++) {
    F u = s / 6.f;
    V cur = mix(startP, endP, u) + V{0.0f, -0.06f * sinf(u * pi), 0.05f * sinf(u * pi * 1.5f)};
    drawCylinder3D(prev, cur, mix(0.014f, 0.006f, u), ncol, -1, 0.55f, 0.94f, 6);
    prev = cur;
  }
}

// Internal organs inside Fresnel X-ray Voltai V6
void drawEelInternalAnatomy(const EelPose& ep, F organAlpha, F stackAlpha, F fireWave) {
  const int NJ = 41; const F TL = 1.60f;
  V C[NJ], T[NJ], Up[NJ], Sd[NJ];
  F ds = (TL * ep.scale) / (NJ - 1);
  C[0] = ep.headPos;
  for (int j = 0; j < NJ; j++) {
    F u = F(j) / (NJ - 1);
    F dyaw = ep.sCurve * (0.20f + 0.80f * u) * sinf(u * 4.8f - ep.sPhase) + ep.cCoil * (u - 0.12f) * 1.65f;
    F dpitch = ep.pitch * (1.f - 0.60f * u) + ep.vWave * sinf(u * 4.2f - ep.sPhase * 0.7f + 0.6f) * (0.25f + 0.75f * u) + ep.pitchTail * u * u;
    F yw = ep.yaw + dyaw;
    T[j] = V{cosf(dpitch) * cosf(yw), sinf(dpitch), cosf(dpitch) * sinf(yw)}.unit();
    V side = T[j].cross({0, 1, 0}); if (len(side) < 1e-4f) side = {0, 0, 1};
    Sd[j] = side.unit(); Up[j] = Sd[j].cross(T[j]).unit();
    if (j > 0) C[j] = C[j - 1] + (T[j - 1] + T[j]) * (0.5f * ds);
  }
  if (organAlpha > 0.02f) {
    F beat = 1.0f + 0.11f * sinf(t * 5.2f);
    V heartPos = C[4] - Up[4] * (0.015f * ep.scale);
    boxRot(heartPos, {0.048f * ep.scale * beat, 0.038f * ep.scale * beat, 0.038f * ep.scale * beat},
           rgb(0xdc2828), -1, 0, ep.yaw, 0, 0.65f, 0.94f * organAlpha);
    drawCylinder3D(C[5] - Up[5] * (0.016f * ep.scale), C[8] - Up[8] * (0.018f * ep.scale),
                   0.028f * ep.scale, rgb(0xc26242), -1, 0.45f, 0.90f * organAlpha, 10);
  }
  if (stackAlpha > 0.02f) {
    for (int j = 9; j <= 36; j++) {
      F u = F(j - 9) / 27.f;
      F taper = 1.0f - 0.62f * u;
      F glow = fireWave * (0.50f + 0.50f * sinf(t * 22.f - u * 10.f));
      V colE = mix(rgb(0xd08858), rgb(0x68e8ff), glow);
      V pA = C[j] - T[j] * (0.009f * ep.scale);
      V pB = C[j] + T[j] * (0.009f * ep.scale);
      drawCylinder3D(pA + Up[j] * (0.010f * ep.scale * taper), pB + Up[j] * (0.010f * ep.scale * taper),
                     0.030f * ep.scale * taper, colE, -1, 0.72f, 0.85f * stackAlpha, 10);
      drawCylinder3D(pA - Up[j] * (0.018f * ep.scale * taper), pB - Up[j] * (0.018f * ep.scale * taper),
                     0.018f * ep.scale * taper, mix(rgb(0x9a5c44), rgb(0x4ac8e8), glow), -1, 0.65f, 0.78f * stackAlpha, 8);
    }
  }
}

void drawPolarityMarker(V worldPos, const char* sym, F r, F g, F b, F alpha) {
  if (alpha < 0.02f) return;
  V sp = proj(worldPos);
  if (sp.z < 0.1f) return;
  F sc = W / 1920.f;
  cairo_set_source_rgba(cr, r, g, b, 0.30 * alpha);
  cairo_arc(cr, sp.x, sp.y, 24.f * sc, 0, 2 * pi); cairo_fill(cr);
  cairo_set_source_rgba(cr, r, g, b, 0.96 * alpha);
  cairo_set_line_width(cr, 2.8f * sc);
  cairo_arc(cr, sp.x, sp.y, 17.f * sc, 0, 2 * pi); cairo_stroke(cr);
  docLabel(sym, sp.x / W, (sp.y + 9.f * sc) / H, 30.f, alpha);
}

// Recognizable Aquarium Dip Net (aluminum frame, handle, deep cross-hatched mesh bag)
void drawLabNetReal(V rimCenter, F radius, F yaw, F pitch, F currentGlow = 0.0f) {
  F cy = cosf(yaw), sy = sinf(yaw), cp = cosf(pitch), sp = sinf(pitch);
  auto xform = [&](V v) -> V {
    F x2 = v.x * cp - v.y * sp, y2 = v.x * sp + v.y * cp;
    return rimCenter + V{x2 * cy - v.z * sy, y2, v.z * cy + x2 * sy};
  };
  V rimCol = mix(rgb(0xbecad4), rgb(0x7ae4ff), currentGlow * 0.60f);
  int segs = 18;
  F sc = W / 1920.f;
  for (int i = 0; i < segs; i++) {
    F a0 = i * 2.f * pi / segs, a1 = (i + 1) * 2.f * pi / segs;
    V p0 = xform({cosf(a0) * radius, sinf(a0) * radius, 0});
    V p1 = xform({cosf(a1) * radius, sinf(a1) * radius, 0});
    drawCylinder3D(p0, p1, 0.013f, rimCol, 4, 0.85f, 1.0f, 6);
    // Deep tapered mesh bag (2 rings deep so it reads unmistakably as a net bag!)
    V m0 = xform({cosf(a0) * radius * 0.82f, sinf(a0) * radius * 0.82f - 0.06f, -0.22f});
    V m1 = xform({cosf(a1) * radius * 0.82f, sinf(a1) * radius * 0.82f - 0.06f, -0.22f});
    V b0 = xform({cosf(a0) * radius * 0.40f, sinf(a0) * radius * 0.40f - 0.14f, -0.44f});
    V b1 = xform({cosf(a1) * radius * 0.40f, sinf(a1) * radius * 0.40f - 0.14f, -0.44f});
    quad(p0, p1, m1, m0, rgb(0x2c423c), -1, 0.15f, 0.46f);
    quad(m0, m1, b1, b0, rgb(0x243630), -1, 0.15f, 0.52f);
    tri(xform({0, -0.16f, -0.50f}), b0, b1, rgb(0x1f302a), -1, 0.15f, 0.55f);
    // Visible mesh grid strands
    V sp0 = proj(p0), sm0 = proj(m0), sb0 = proj(b0), sm1 = proj(m1);
    if (sp0.z > 0.1f && sm0.z > 0.1f && sb0.z > 0.1f) {
      cairo_set_source_rgba(cr, 0.65, 0.78, 0.72, 0.55);
      cairo_set_line_width(cr, 1.3f * sc);
      cairo_move_to(cr, sp0.x, sp0.y); cairo_line_to(cr, sm0.x, sm0.y); cairo_line_to(cr, sb0.x, sb0.y);
      if (sm1.z > 0.1f) { cairo_move_to(cr, sm0.x, sm0.y); cairo_line_to(cr, sm1.x, sm1.y); }
      cairo_stroke(cr);
    }
  }
  // Y-bracket + sturdy aluminum pole rising out of tank
  V topRim = xform({0, radius, 0});
  drawCylinder3D(xform({-0.06f, radius * 0.96f, 0}), topRim + V{0, 0.12f, -0.02f}, 0.011f, rimCol, 4, 0.82f, 1.0f, 6);
  drawCylinder3D(xform({ 0.06f, radius * 0.96f, 0}), topRim + V{0, 0.12f, -0.02f}, 0.011f, rimCol, 4, 0.82f, 1.0f, 6);
  drawCylinder3D(topRim + V{0, 0.12f, -0.02f}, topRim + V{0.18f, 1.05f, -0.14f}, 0.016f, rimCol, 4, 0.82f, 1.0f, 8);
}

// Grounded lab clamp & stand mounting Catania's artificial crocodile head to the tank rim
void drawCrocHeadMounted(V crocP, F size, F yaw, F pitch, F ledPower) {
  // Clamp bolted to right tank frame at x = 0.85, y = 0.48
  boxRot({0.85f, 0.48f, -0.10f}, {0.09f, 0.09f, 0.10f}, rgb(0x4a545e), 4, 0, 0, 0, 0.72f);
  // Vertical stand post & horizontal boom arm firmly holding the back of the crocodile head
  drawCylinder3D({0.85f, -0.46f, -0.10f}, {0.85f, 0.82f, -0.10f}, 0.018f, rgb(0x8c98a4), 4, 0.82f, 1.0f, 8);
  drawCylinder3D({0.85f, 0.62f, -0.10f}, crocP + V{0.26f, 0.08f, -0.02f}, 0.015f, rgb(0x8c98a4), 4, 0.82f, 1.0f, 8);
  boxRot(crocP + V{0.26f, 0.06f, -0.02f}, {0.07f, 0.07f, 0.08f}, rgb(0x3a434c), 4, 0, 0, 0, 0.70f);
  drawCrocHeadLab(crocP, size, yaw, pitch, 0.0f, ledPower);
}

// Dense Flooded Amazon Timber Habitat (reusing Part 1's scanned roots, trunks & weeds in rich depth!)
void drawZoneAmazonTimberDense(F baseY = -1.15f, bool night = false) {
  drawRiverbed(baseY, 14.f, 20, night, night ? V{0.72f, 0.70f, 0.68f} : V{0.96f, 0.90f, 0.82f});
  drawRiverRocks(baseY, night);
  V tWood = night ? V{0.58f, 0.62f, 0.60f} : V{0.84f, 0.78f, 0.68f};
  V tBg   = night ? V{0.44f, 0.48f, 0.48f} : V{0.68f, 0.66f, 0.60f};
  // Layered scanned root systems & fallen sunken trunks (foreground, mid-ground, background!)
  drawProp("root_system", {-2.15f, baseY - 0.04f, -0.85f}, 1.38f, 0.42f, 0, 0, 1, tWood);
  drawProp("root_system", { 2.25f, baseY - 0.04f, -1.10f}, 1.48f, 2.25f, 0, 0, 1, tWood);
  drawProp("root_system", {-0.35f, baseY - 0.04f, -2.95f}, 1.65f, 1.15f, 0, 0, 1, tBg);
  drawProp("root_system", { 3.45f, baseY - 0.04f, -2.65f}, 1.55f, 3.10f, 0, 0, 1, tBg);
  drawProp("trunk_ph",    {-0.65f, baseY + 0.24f, -0.75f}, 2.45f, 0.34f, 0.08f, 0.0f, 1, tWood);
  drawProp("trunk_ph",    { 0.95f, baseY + 0.18f, -1.45f}, 2.25f, -0.48f, 0.06f, 0.0f, 1, tWood);
  drawProp("root_ph",     {-1.25f, baseY + 0.18f, -0.25f}, 1.45f, 0.78f, 0.08f, 0.0f, 2, tWood);
  drawProp("root_ph",     { 1.15f, baseY + 0.16f, -0.45f}, 1.35f, -0.92f, 0.06f, 0.0f, 2, tWood);
  // Natural clustered aquatic vegetation
  const F wp[][3] = {{-1.65f,-0.55f,1.2f}, {-0.95f,-1.25f,1.05f}, {0.35f,-1.55f,1.3f},
                     { 1.45f,-0.75f,1.15f}, { 2.05f,-1.65f,1.25f}, {-2.35f,-1.75f,1.1f}};
  for (int i = 0; i < 6; i++) {
    drawWeed({wp[i][0], baseY, wp[i][1]}, wp[i][2], i * 0.9f, i * 1.1f,
             night ? V{0.58f, 0.68f, 0.62f} : V{0.80f, 0.90f, 0.76f});
  }
}

// Organic Dry-Season Shrinking Pool (sloped muddy banks + grounded driftwood/roots, NO cartoon rock domes!)
void drawDrySeasonPoolV2(F baseY = -0.48f) {
  // Muddy submerged floor + sloped surrounding earthen banks
  F span = 9.0f; int gridN = 22; F step = (span * 2.f) / gridN;
  auto bankY = [&](F x, F z) -> F {
    F r = sqrtf(x * x * 0.55f + (z + 0.5f) * (z + 0.5f) * 0.85f);
    F rim = s(1.45f, 3.60f, r) * 1.05f;
    F n = 0.18f * (fbm(x * 0.55f + 1.3f, z * 0.55f - 2.1f) - 0.5f);
    return baseY + rim + n;
  };
  for (int ix = 0; ix < gridN; ix++) {
    F x0 = -span + ix * step, x1 = x0 + step;
    for (int iz = 0; iz < gridN; iz++) {
      F z0 = -span + iz * step, z1 = z0 + step;
      F ym = bankY((x0 + x1) * 0.5f, (z0 + z1) * 0.5f);
      V c = mix(rgb(0x4d3d2c), rgb(0x785c42), s(-0.35f, 0.25f, ym));
      quad({x0, bankY(x0, z0), z0}, {x1, bankY(x1, z0), z0},
           {x1, bankY(x1, z1), z1}, {x0, bankY(x0, z1), z1}, c, 0, 0.22f);
    }
  }
  // Grounded fallen trunks, exposed tangled roots, and shoreline vegetation along the mud bank
  drawProp("root_system", {-2.45f, -0.05f, -1.85f}, 1.45f, 0.55f, 0, 0, 1, {0.76f, 0.66f, 0.54f});
  drawProp("root_system", { 2.55f, -0.02f, -2.05f}, 1.55f, 2.35f, 0, 0, 1, {0.74f, 0.64f, 0.52f});
  drawProp("trunk_ph",    {-1.75f,  0.02f, -1.55f}, 2.15f, 0.40f, 0.14f, 0.0f, 1, {0.78f, 0.68f, 0.56f});
  drawProp("root_ph",     { 1.85f,  0.00f, -1.45f}, 1.55f, -0.75f, 0.10f, 0.0f, 2, {0.72f, 0.66f, 0.54f});
  drawWeed({-1.55f, -0.18f, -1.10f}, 1.05f, 0.4f, 0.2f, {0.78f, 0.72f, 0.52f});
  drawWeed({ 1.65f, -0.15f, -1.15f}, 1.15f, 1.8f, 1.3f, {0.76f, 0.70f, 0.50f});
}
