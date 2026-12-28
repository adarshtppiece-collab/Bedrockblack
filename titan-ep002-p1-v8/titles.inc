void overlay() {
  C sf = cairo_image_surface_create_for_data((unsigned char*)out.data(), 1, W, H, W * 4);
  C g = cairo_create(sf);
  cairo_scale(g, W / 960., W / 960.);
  auto label = [&](F a, F b, const char* str, F size = 21.f) {
    F x = s(a, a + 0.35f, R) * (1.f - s(b - 0.38f, b, R));
    if (x < 0.01f) return;
    cairo_select_font_face(g, "DejaVu Sans", 0, 1); cairo_set_font_size(g, size);
    cairo_set_source_rgba(g, 0, 0, 0, 0.78f * x); cairo_move_to(g, 41, 496); cairo_show_text(g, str);
    cairo_set_source_rgba(g, 1.0, 0.94, 0.84, x); cairo_move_to(g, 40, 495); cairo_show_text(g, str);
  };
  label(19.04f, 23.44f, "Titan");
  label(39.12f, 46.00f, "December 25, 2004");
  label(49.40f, 54.03f, "January 14, 2005");
  label(176.16f, 182.88f, "−179°C", 26);
  label(270.75f, 276.45f, "11:38 UTC", 24);
  label(334.58f, 341.38f, "1.5 bar", 26);
  label(416.69f, 423.44f, "May 2013");
  label(428.96f, 435.00f, "Vid Flumina");
  if (R >= 58.5f && R < 72.5f) {
    F a = s(58.5f, 62.0f, R) * (1.f - s(69.5f, 72.5f, R));
    for (int i = 0; i < 64; i++) {
      F sp = 420.f + 460.f * hsh(i, 201), x = fmodf(hsh(i, 203)*1160.f - (R-58.5f)*sp + 9600.f, 1160.f) - 100.f;
      F y = hsh(i, 205)*540.f + 10.f*sinf(R*6.f+i), ln = 28.f + 68.f*hsh(i, 207);
      cairo_set_source_rgba(g, 1.0, 0.72, 0.36, a*(0.10f+0.16f*hsh(i, 209))); cairo_set_line_width(g, 0.8f+1.4f*hsh(i, 211));
      cairo_move_to(g, x, y); cairo_line_to(g, x+ln, y-ln*0.18f); cairo_stroke(g);
    }
  }
  if (R >= 89.5f && R < 96.5f) {
    F a = s(89.5f, 91.0f, R) * (1.f - s(95.0f, 96.5f, R));
    for (int i = 0; i < 16; i++) {
      F u = fmodf((R-89.5f)*0.45f + hsh(i, 231), 1.f), x = mix(-40.f, 980.f, u), y = hsh(i, 233)*480.f + 30.f;
      cairo_set_source_rgba(g, 0.72, 0.82, 1.0, a*0.24f*sinf(u*pi)); cairo_set_line_width(g, 1.2f);
      cairo_move_to(g, x-48.f, y-14.f); cairo_line_to(g, x, y); cairo_stroke(g);
    }
  }
  if (R >= 139.0f && R < 150.5f) {
    F a = s(139.0f, 142.5f, R) * (1.f - s(148.0f, 150.5f, R));
    for (int i = 0; i < 48; i++) {
      F sp = 280.f + 260.f*hsh(i, 251), x = fmodf(hsh(i, 253)*1120.f - (R-139.0f)*sp + 9600.f, 1120.f) - 80.f;
      F y = hsh(i, 255)*540.f, ln = 32.f + 56.f*hsh(i, 257);
      cairo_set_source_rgba(g, 0.92, 0.62, 0.32, a*0.14f); cairo_set_line_width(g, 1.0f);
      cairo_move_to(g, x, y); cairo_line_to(g, x+ln, y+3.f); cairo_stroke(g);
    }
  }
  if (R >= 191.0f && R < 221.0f) {
    F a = s(191.0f, 194.0f, R) * (1.f - s(219.2f, 221.0f, R));
    F slowMode = s(199.6f, 202.0f, R) * (1.f - s(213.5f, 215.5f, R));
    for (int i = 0; i < 110; i++) {
      F depthL = hsh(i, 315), speed = mix(46.f+62.f*depthL, 14.f+24.f*depthL, slowMode);
      F x = fmodf(hsh(i, 311)*960.f + 6.f*sinf(R*0.55f+i) + 960.f, 960.f);
      F y = fmodf(hsh(i, 313)*620.f + (R-191.0f)*speed, 620.f) - 40.f, r = 0.8f + 3.4f*depthL*depthL;
      if (slowMode > 0.35f) { cairo_set_source_rgba(g, 0.94, 0.72, 0.44, a*(0.20f+0.25f*depthL)); cairo_arc(g, x, y, r*0.78f, 0, 2*pi); cairo_fill(g); }
      else { cairo_set_source_rgba(g, 0.89, 0.72, 0.50, a*0.28f); cairo_set_line_width(g, r*0.32f); cairo_move_to(g, x, y); cairo_line_to(g, x-2.0f, y+6.5f*r); cairo_stroke(g); }
    }
  }
  if (R >= 318.5f && R < 328.5f) {
    F a = s(318.5f, 320.5f, R) * (1.f - s(326.8f, 328.5f, R));
    for (int i = 0; i < 24; i++) {
      F ph = fmodf((R-318.5f)*(0.18f+0.12f*hsh(i, 341)) + hsh(i, 343), 1.f);
      F x = 480.f + (hsh(i, 345)-0.5f)*260.f + sinf(R*0.9f+i)*14.f, y = mix(420.f, 240.f, ph);
      cairo_set_source_rgba(g, 0.86, 0.66, 0.46, a*0.08f*sinf(ph*pi)); cairo_arc(g, x, y, 10.f+22.f*ph, 0, 2*pi); cairo_fill(g);
    }
  }
  if (R >= 341.5f && R < 352.0f) {
    F a = s(341.5f, 343.0f, R) * (1.f - s(349.5f, 352.0f, R));
    for (int k = 0; k < 3; k++) {
      F u = fmodf((R-341.5f)*0.45f + k*0.33f, 1.f);
      cairo_set_source_rgba(g, 0.64, 0.86, 1.0, a*0.32f*(1.f-u)); cairo_set_line_width(g, 1.4f);
      cairo_arc(g, 480.f, 390.f, 35.f+u*260.f, -pi*0.78, -pi*0.22); cairo_stroke(g);
    }
  }
  F t = min(T, 366.f);
  if (R >= 469.5f && R < 486.5f) {
    F a = s(469.5f, 470.5f, R) * (1.f - s(485.5f, 486.5f, R));
    F z = 53.f, x = canyonCenter(z) - 0.68f, top = 1.78f + 1.7f*s(314.44f, 315.23f, t) + 1.7f*s(315.23f, 316.36f, t);
    V p = project({x, 0.08f, z}), q = project({x, top, z});
    if (p.z > 0.05f && q.z > 0.05f) {
      F sc = 960.f/W, px = p.x*sc, py = p.y*sc, qx = q.x*sc, qy = q.y*sc;
      cairo_set_source_rgba(g, 0.86, 0.94, 1.0, a); cairo_set_line_width(g, 1.6f);
      cairo_move_to(g, px, py); cairo_line_to(g, qx, qy); cairo_stroke(g);
      cairo_move_to(g, px-6, py); cairo_line_to(g, px+6, py); cairo_move_to(g, qx-6, qy); cairo_line_to(g, qx+6, qy); cairo_stroke(g);
    }
    if (R < 478.55f) label(469.5f, 478.55f, "170 m", 24);
    else if (R >= 480.40f) label(480.40f, 486.5f, "510 m  (canyon rim ~570 m)", 22);
  }
  cairo_destroy(g); cairo_surface_destroy(sf);
}
