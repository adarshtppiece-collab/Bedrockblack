void overlay() {
  C sf = cairo_image_surface_create_for_data((unsigned char*)out.data(), 1, W, H, W * 4);
  C g = cairo_create(sf);
  cairo_scale(g, W / 960., W / 960.);
  auto ink = [&](int c, F a) { V v = rgb(c); cairo_set_source_rgba(g, v.x / 255., v.y / 255., v.z / 255., sat(a)); };
  auto dot = [&](F x, F y, F r, int c, F a) { ink(c, a); cairo_arc(g, x, y, r, 0, 2 * pi); cairo_fill(g); };
  auto ring = [&](F x, F y, F r, F lw, int c, F a) { ink(c, a); cairo_set_line_width(g, lw); cairo_arc(g, x, y, r, 0, 2 * pi); cairo_stroke(g); };
  auto line = [&](F x0, F y0, F x1, F y1, F lw, int c, F a) { ink(c, a); cairo_set_line_width(g, lw); cairo_move_to(g, x0, y0); cairo_line_to(g, x1, y1); cairo_stroke(g); };
  auto label = [&](const char* msg, F x, F y, F sz, F a, int c = 0xfff0d8) {
    if (a <= 0.01f) return;
    cairo_select_font_face(g, "DejaVu Sans", 0, 1); cairo_set_font_size(g, sz);
    ink(0x050302, a * 0.70f); cairo_move_to(g, x + 1.2, y + 1.4); cairo_show_text(g, msg);
    ink(c, a); cairo_move_to(g, x, y); cairo_show_text(g, msg);
  };
  F t = min(T, AUDIO_END);

  // 1. Hypersonic bow-shock plasma glow & ionized wake (38.5 - 46.8s)
  if (t >= 38.5f && t <= 47.0f) {
    F fa = s(38.8f, 41.2f, t) * (1.f - s(45.2f, 46.8f, t));
    for (int k = 0; k < 8; k++) dot(476 + 4.f * sinf(t * 11.f + k), 298 + k * 4.f, 32 + k * 22, 0xff9a2e, fa * (0.11f - k * 0.012f));
    for (int i = 0; i < 48; i++) {
      F phase = fmodf(t * 3.2f + hsh(i, 71), 1.f);
      F sx = 260 + hsh(i, 73) * 440, sy = 110 + phase * 340;
      line(sx, sy, sx + 22, sy - 48, 1.0f, 0xffd27c, fa * 0.34f * (1.f - phase));
    }
  }

  // 2. Scientific UV Photochemistry -> Fractal Tholin Aerosol Aggregates (46.4 - 67.04s)
  if (t >= 46.4f && t < 67.04f) {
    F fa = s(46.4f, 48.0f, t) * (1.f - s(65.6f, 67.04f, t));
    F uvPhase = s(46.4f, 48.0f, t) * (1.f - s(51.8f, 54.0f, t));
    F aggPhase = s(51.2f, 55.0f, t);
    F heroLock = s(56.4f, 59.0f, t) * (1.f - s(64.0f, 66.8f, t));

    // Incoming solar UV photon streams breaking CH4 + N2 molecules (46.4 - 53.5s)
    if (uvPhase > 0.01f) {
      for (int i = 0; i < 18; i++) {
        F ph = fmodf((t - 46.4f) * 1.4f + hsh(i, 121), 1.f);
        F sx = 60.f + hsh(i, 123) * 680.f + ph * 220.f;
        F sy = 20.f + hsh(i, 125) * 320.f + ph * 165.f;
        line(sx - 42.f, sy - 30.f, sx, sy, 1.2f, 0xb8d8ff, uvPhase * (1.f - ph) * 0.42f);
        // Dissociating CH4 / N2 molecular pair flash
        if (ph > 0.45f && ph < 0.72f) {
          F pop = sinf((ph - 0.45f) / 0.27f * pi);
          dot(sx, sy, 3.2f, 0xd8ecff, uvPhase * pop * 0.65f);
          dot(sx + 8.f * pop, sy - 6.f * pop, 2.2f, 0xffc878, uvPhase * pop * 0.55f);
          dot(sx - 7.f * pop, sy + 7.f * pop, 2.2f, 0xe88848, uvPhase * pop * 0.55f);
        }
      }
    }

    // Volumetric multi-depth drifting microscopic tholin aerosol haze
    for (int i = 0; i < 230; i++) {
      F depthF = hsh(i, 105);
      F x = fmodf(hsh(i, 101) * 960.f + sinf(t * 0.42f + i) * 16.f + 960.f, 960.f);
      F y = fmodf(hsh(i, 103) * 540.f + (t - 46.4f) * (8.f + 20.f * depthF), 540.f);
      F r = 0.65f + 2.6f * depthF * depthF;
      int col = (i % 4 == 0) ? 0xe89c52 : ((i % 2 == 0) ? 0xb45822 : 0x763012);
      dot(x, y, r * 2.4f, col, fa * 0.08f * (0.4f + 0.6f * aggPhase));
      dot(x, y, r, col, fa * (0.20f + 0.44f * depthF) * (0.35f + 0.65f * aggPhase));
    }

    // Tracked translucent hero fractal tholin aerosol cluster (delicate branched organic chains, NOT a rock!)
    if (heroLock > 0.02f) {
      F hx = 480.f + 18.f * sinf(t * 0.60f), hy = 270.f + 14.f * cosf(t * 0.48f), ang = t * 0.24f;
      dot(hx, hy, 56.f * heroLock, 0xd87a32, heroLock * fa * 0.12f);
      for (int m = 0; m < 28; m++) {
        F branch = F(m % 5) * (2.f * pi / 5.f) + ang + 0.25f * sinf(m * 1.7f);
        F rad = (4.f + (m / 5) * 6.5f + 4.f * hsh(m, 403)) * heroLock;
        F mx = hx + cosf(branch) * rad, my = hy + sinf(branch) * rad * 0.85f;
        F mr = (2.2f + 2.4f * hsh(m, 407)) * heroLock;
        dot(mx, my, mr * 1.6f, 0xb85a24, heroLock * fa * 0.24f);
        dot(mx, my, mr, 0x863614, heroLock * fa * 0.72f);
        dot(mx - mr * 0.28f, my - mr * 0.28f, mr * 0.42f, 0xf6b874, heroLock * fa * 0.58f);
      }
    }
  }

  // 3. 400 km/h Upper-Altitude Wind Shear Streaks (71.8 - 113.5s)
  if (t >= 71.8f && t < 113.8f) {
    F gale = s(72.2f, 74.8f, t) * (1.f - s(106.0f, 113.2f, t));
    for (int i = 0; i < 64; i++) {
      F x = fmodf(hsh(i, 203) * 1240.f + (t - 71.8f) * (620.f + 560.f * hsh(i, 201)), 1240.f) - 140.f;
      F y = hsh(i, 207) * 540.f, lenS = 50.f + 110.f * hsh(i, 211);
      line(x, y, x + lenS, y + 3.5f, 0.85f + 0.85f * hsh(i, 213), 0xeba052, gale * 0.16f);
    }
  }

  // 4. Multi-Depth Refractive Slow-Motion Liquid Methane Rain + Integrated Earth vs Titan Speed Reference (NO cheap split-screen box!)
  if (t >= 117.6f && t < 167.14f) {
    F fa = s(117.6f, 119.8f, t) * (1.f - s(165.6f, 167.14f, t));
    F earthRef = s(127.68f, 128.5f, t) * (1.f - s(134.0f, 135.2f, t));
    F heroDrop = s(135.2f, 137.5f, t) * (1.f - s(157.8f, 159.5f, t));

    // Distant, mid, and foreground translucent oblate methane droplets falling slowly at 1.6 m/s
    for (int i = 0; i < 135; i++) {
      F layer = hsh(i, 315);
      F x = hsh(i, 311) * 960.f + 6.f * sinf(t * 0.65f + i);
      F y = fmodf(hsh(i, 313) * 620.f + (t - 117.6f) * (20.f + 42.f * layer), 620.f) - 40.f;
      F r = 1.1f + 4.8f * layer * layer;
      // Translucent amber-refracting droplet with dark lower meniscus & bright upper specular crescent
      dot(x, y, r, 0x361608, fa * (0.14f + 0.14f * layer));
      ring(x, y, r, 0.85f, 0xf2b870, fa * (0.26f + 0.24f * layer));
      dot(x - r * 0.32f, y - r * 0.34f, r * 0.28f, 0xfff4e0, fa * (0.55f + 0.25f * layer));
    }

    // Integrated translucent Earth (9.0 m/s) ghost velocity streaks in the same atmospheric frame (NO dark box!)
    if (earthRef > 0.01f) {
      for (int i = 0; i < 42; i++) {
        F x = 75.f + hsh(i, 301) * 240.f;
        F y = fmodf(hsh(i, 303) * 680.f + (t - 127.f) * 940.f, 680.f) - 70.f;
        line(x, y, x - 3.f, y + 58.f, 1.1f, 0xbce0ff, earthRef * 0.44f);
      }
      label("EARTH  9.0 m/s", 82, 492, 13, earthRef, 0xcce4ff);
      label("TITAN  1.6 m/s", 660, 492, 13, earthRef, 0xffd8a4);
    }

    // Macro slow-motion wobbling hero methane droplet (135.2 - 159.5s)
    if (heroDrop > 0.01f) {
      F hx = 560.f + 12.f * sinf(t * 0.7f);
      F hy = 250.f + fmodf((t - 135.2f) * 14.f, 120.f) - 40.f;
      F wob = 1.f + 0.06f * sinf(t * 4.5f);
      F r = 15.f * heroDrop;
      dot(hx, hy, r * wob, 0x2a1006, heroDrop * 0.26f);
      ring(hx, hy, r * wob, 1.5f, 0xf6bc78, heroDrop * 0.52f);
      dot(hx - r * 0.32f, hy - r * 0.34f, r * 0.26f, 0xfff6e4, heroDrop * 0.78f);
      dot(hx + r * 0.28f, hy + r * 0.32f, r * 0.14f, 0xe89644, heroDrop * 0.48f);
    }

    // Liquid methane bead striking & sliding slowly down camera glass (159.53 - 167.14s)
    F lensHit = s(159.53f, 160.4f, t) * (1.f - s(166.1f, 167.14f, t));
    if (lensHit > 0.01f) {
      F slide = (t - 159.53f) * 7.8f;
      dot(712, 162 + slide, 21, 0x260e05, lensHit * 0.24f);
      ring(712, 162 + slide, 21, 1.8f, 0xf4b874, lensHit * 0.46f);
      dot(705, 155 + slide, 5.5f, 0xfff4e0, lensHit * 0.72f);
      dot(720, 172 + slide, 2.6f, 0xe89c4c, lensHit * 0.48f);
    }
  }

  // 5. Touchdown Low-Gravity Dust/Mist Puff (188.6 - 191.2s) & Warm-Soil Methane Evaporation Wisps (206.0 - 218.5s)
  if (t >= 188.6f && t <= 191.4f) {
    F pu = s(188.6f, 189.1f, t) * (1.f - s(189.8f, 191.4f, t));
    for (int i = 0; i < 18; i++) {
      F sp = (t - 188.6f) * (24.f + 18.f * hsh(i, 601));
      F ang = (hsh(i, 603) - 0.5f) * pi;
      dot(480.f + sinf(ang) * sp * 2.2f, 345.f - cosf(ang) * sp * 0.35f, 10.f + sp * 0.25f, 0x7c441e, pu * 0.22f);
    }
  }
  if (t >= 206.0f && t <= 218.6f) {
    F ev = s(206.4f, 209.0f, t) * (1.f - s(216.2f, 218.4f, t));
    for (int i = 0; i < 32; i++) {
      F ph = fmodf((t - 206.0f) * (0.26f + 0.14f * hsh(i, 501)) + hsh(i, 503), 1.f);
      dot(450.f + (hsh(i, 507) - 0.5f) * 140.f + sinf(t * 1.5f + i) * 20.f * ph, 342.f - ph * 125.f, 9.f + ph * 26.f, 0xe8a45c, ev * (1.f - ph) * ph * 0.30f);
    }
  }
  // Subtle glint of Cassini dipping below distant highland ridge (235.5 - 242.5s)
  if (t >= 235.0f && t <= 242.8f) {
    F ca = s(235.2f, 236.5f, t) * (1.f - s(240.8f, 242.5f, t));
    F cu = (t - 235.0f) / 7.5f;
    F cx = 560.f + cu * 180.f, cy = 148.f + cu * 115.f;
    dot(cx, cy, 2.2f, 0xfff6e4, ca * 0.85f);
    dot(cx, cy, 8.0f, 0xffd296, ca * 0.22f);
  }

  // 6. Scientific Cassini SAR Microwave Wavefront Arcs (259.6 - 271.8s)
  if (t >= 259.6f && t <= 272.0f) {
    F ra = s(259.8f, 261.2f, t) * (1.f - s(270.4f, 271.8f, t)), u = s(258.88f, 271.04f, t);
    F sx = 240.f + u * 480.f, sy = 112.f;
    for (int k = 0; k < 5; k++) {
      F ph = fmodf((t - 259.6f) * 1.15f + k * 0.2f, 1.f);
      ink(0x88ccf4, ra * (1.f - ph) * 0.34f); cairo_set_line_width(g, 1.1f);
      cairo_arc(g, sx, sy, 28.f + ph * 215.f, pi * 0.22, pi * 0.78); cairo_stroke(g);
    }
  }

  // 7. Scientific Elevation Datum Ticks for Holographic 3x Skyscraper Scale Visualization (309.5 - 325.8s)
  if (t >= 309.5f && t <= 326.0f) {
    F sa = s(309.8f, 311.2f, t) * (1.f - s(324.8f, 326.0f, t));
    F s2 = s(314.2f, 315.6f, t), s3 = s(315.8f, 317.2f, t);
    line(542, 468, 566, 468, 1.2f, 0x9ad8ff, sa * 0.75f);
    label("170 m", 572, 376, 11, sa * 0.85f, 0xb8e4ff);
    if (s2 > 0.05f) label("340 m", 572, 262, 11, sa * s2 * 0.85f, 0xb8e4ff);
    if (s3 > 0.05f) label("510 m  (3 × 50-STORY)", 572, 148, 11, sa * s3 * 0.90f, 0xd4f0ff);
  }

  cairo_destroy(g); cairo_surface_destroy(sf);
}
