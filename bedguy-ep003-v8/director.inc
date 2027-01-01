#include "cues.inc"
const F duration = 634.801563f;
int beat;
F u;

V red = rgb(0xa85d3c), ochre = rgb(0xc27f4c), scrub = rgb(0x5e703a), salt = rgb(0xf0eadc);
V iron = rgb(0x635042), blue = rgb(0x3f849e), steelC = rgb(0x5a656c);

F ease(F q) { return q * q * (3.f - 2.f * q); }
F progress(int a, int b) { return sat((t - cue[a]) / max(0.001f, cue[b] - cue[a])); }

void tube(V a, V b, F r, V c, int mat = -1, int sides = 8) {
  V d = (b - a).unit(), r1 = d.cross(fabsf(d.y) > .8f ? V{1, 0, 0} : V{0, 1, 0}).unit(), r2 = d.cross(r1);
  for (int j = 0; j < sides; j++) {
    F a1 = 2 * pi * j / sides, a2 = 2 * pi * (j + 1) / sides;
    V p = r1 * (r * cosf(a1)) + r2 * (r * sinf(a1)), q = r1 * (r * cosf(a2)) + r2 * (r * sinf(a2));
    quad(a + p, a + q, b + q, b + p, c, mat);
    tri(a, a + q, a + p, c, mat);
    tri(b, b + p, b + q, c, mat);
  }
}

void oval(V p, V radii, V c, int rings = 6, int seg = 10, int mat = -1) {
  auto pt = [&](F a, F b) { return p + V{radii.x * cosf(a) * cosf(b), radii.y * sinf(a), radii.z * cosf(a) * sinf(b)}; };
  for (int j = 0; j < rings; j++)
    for (int k = 0; k < seg; k++) {
      F a = -pi / 2 + pi * j / rings, b = -pi / 2 + pi * (j + 1) / rings, c0 = 2 * pi * k / seg, c1 = 2 * pi * (k + 1) / seg;
      quad(pt(a, c0), pt(b, c0), pt(b, c1), pt(a, c1), c, mat);
    }
}

// INFINITE CAMERA-CENTERED LOD TERRAIN — ZERO EXPOSED SLAB EDGES EVER!
bool skipCutawayBox = false;
void groundInf(F (*height)(F, F), V (*color)(F, F), int mat = 1, F fineStep = 4.0f) {
  surfaceHeight = height;
  surfaceColor = color;
  struct Ring { F rIn, rOut, step, yBias; };
  Ring rings[5] = {
    {0.f,     95.f, fineStep,         0.00f},
    {80.f,   230.f, fineStep * 2.0f, -0.04f},
    {200.f,  540.f, fineStep * 5.0f, -0.10f},
    {480.f, 1150.f, fineStep * 12.f, -0.22f},
    {1040.f,2400.f, fineStep * 28.f, -0.45f}
  };
  for (int ri = 0; ri < 5; ri++) {
    F st = rings[ri].step;
    F yb = rings[ri].yBias;
    F cx = floorf(eye.x / st) * st, cz = floorf(eye.z / st) * st;
    int n = int(rings[ri].rOut / st) + 2;
    F rIn2 = rings[ri].rIn * rings[ri].rIn;
    F rOut2 = rings[ri].rOut * rings[ri].rOut;
    for (int i = -n; i < n; i++) {
      for (int j = -n; j < n; j++) {
        F x = cx + i * st, z = cz + j * st;
        F midX = x + st * .5f, midZ = z + st * .5f;
        if (skipCutawayBox && fabsf(midX) < 69.f && midZ < 41.f) continue;
        F mx = midX - eye.x, mz = midZ - eye.z;
        F d2 = mx * mx + mz * mz;
        if (d2 < rIn2 || d2 > rOut2) continue;
        if (mx * D.x + mz * D.z < -st * 3.0f) continue;
        V a{x, height(x, z) + yb, z}, b{x + st, height(x + st, z) + yb, z};
        V c{x + st, height(x + st, z + st) + yb, z + st}, d{x, height(x, z + st) + yb, z + st};
        V m = color(midX, midZ);
        quad(a, b, c, d, m, mat, -999, ri <= 1);
      }
    }
  }
  surfaceHeight = nullptr;
  surfaceColor = nullptr;
}

void shadow(F x, F z, F r, F str = .45f) { groundShadows.push_back({x, z, r, str}); }

// REAL USER 3D TREES ONLY (ZERO BALLOON SPHERES!)
void realTree(F x, F z, F y, F ht, F seed, bool useAcacia = false) {
  F sway = 0.018f * sinf(t * 1.1f + seed * 3.7f);
  F turn = seed * 2.399f;
  shadow(x, z, ht * 0.52f, .42f);
  if (useAcacia) {
    obj("acacia", {x, y - 0.15f, z}, ht * 1.25f, turn, 1.f, sway, sway * 0.6f);
  } else {
    obj("eucalyptus", {x, y - 0.20f, z}, ht * 1.45f, turn, 1.f, sway * 0.8f, sway * 0.5f);
  }
}

void shrubs(F (*hf)(F, F), int n, F span, F green = 0, F avoidRiver = 0);

// === TERRAIN FUNCTIONS ===
F riverX(F z) { return 12.f * sinf(z * .020f) + 6.f * sinf(z * .009f + 1.1f); }
F riverW(F z) { return 14.f + 4.f * noise(z * .05f, 9.f); }

F toddH(F x, F z) {
  F d = fabsf(x - riverX(z));
  F b = riverW(z);
  F y = -1.9f + 3.5f * s(b - 4.f, b + 18.f, d) + 1.2f * (fbm(x * .038f, z * .038f) - .5f);
  // Flat alluvial terrace for Alice Springs town & airport (x > 32, z in [-90, 210]) — zero hill-clipping!
  F flatMask = s(28.f, 44.f, x) * s(-140.f, -80.f, z) * s(300.f, 240.f, z);
  y = mix(y, 1.85f + 0.12f * (fbm(x * .03f, z * .03f) - .5f), flatMask);
  // MacDonnell Ranges red quartzite escarpment set cleanly behind the town & airport plateau
  F ridge1 = 34.f * expf(-sq((z - 335.f) / 65.f)) * s(22.f, 55.f, d) * (0.45f + fbm(x * .014f, z * .014f));
  F ridge2 = 26.f * expf(-sq((z - 390.f) / 95.f)) * (0.5f + fbm(x * .010f, z * .010f));
  return y + ridge1 + ridge2;
}
V toddC(F x, F z) {
  F d = fabsf(x - riverX(z));
  V sand = mix(rgb(0xe0b688), rgb(0xc99666), fbm(x * .09f, z * .09f));
  V bank = mix(rgb(0xb86a3e), rgb(0x986444), fbm(x * .035f, z * .035f));
  V rock = mix(rgb(0x9e462a), rgb(0xc66b42), fbm(x * .022f, z * .022f));
  V col0 = mix(sand, bank, s(riverW(z) - 4.f, riverW(z) + 6.f, d));
  return mix(col0, rock, s(10.f, 24.f, toddH(x, z)));
}

F plainH(F x, F z) { return 1.2f + 2.8f * (fbm(x * .016f, z * .019f) - .5f) + 0.8f * sinf(x * .014f + z * .011f); }
V desertC(F x, F z) { return mix(rgb(0xa85d3a), rgb(0xd49458), fbm(x * .042f, z * .042f)); }
V greenC(F x, F z) { return mix(desertC(x, z), rgb(0x5a7a42), .76f * fbm(x * .072f, z * .072f) + .18f); }

void shrubs(F (*hf)(F, F), int n, F span, F green, F avoidRiver) {
  for (int j = 0; j < n; j++) {
    F x = (hsh(j, 76) - .5f) * span, z = (hsh(j, 71) - .5f) * span;
    if (avoidRiver && fabsf(x - riverX(z)) < riverW(z) + 4.f) continue;
    F y = hf(x, z), k = .4f + 1.2f * hsh(j, 25);
    V c = mix(rgb(0x9a8852), rgb(0x5a753d), green * .68f + hsh(j, 60) * .25f);
    for (int a = 0; a < 5; a++) {
      F th = a * 2.4f;
      V p{x, y, z}, q{x + cosf(th) * k * .88f, y + k * (.42f + .35f * hsh(j, a)), z + sinf(th) * k * .88f};
      tri(p + V{.14f, 0, 0}, p - V{.14f, 0, 0}, q, c);
    }
  }
}

// === NATURAL ARCHITECTURE & PROPS ===
void house(V p, F w, F l, F h, V c, bool historic = false, int variant = 0, F yaw = 0.f) {
  boxRot(p + V{0, h * .5f, 0}, {w, h, l}, c, 0, 0, yaw);
  V roof = historic ? rgb(0x7c5844) : (variant % 3 == 0 ? rgb(0x884836) : (variant % 3 == 1 ? rgb(0x637178) : rgb(0x7a7466)));
  // Pitched roof
  boxRot(p + V{0, h + 0.55f, 0}, {w * 1.08f, 0.55f, l * 1.06f}, roof, 2, 0, yaw);
  boxRot(p + V{0, h + 1.05f, 0}, {w * 0.68f, 0.55f, l * 1.02f}, roof * 0.94f, 2, 0, yaw);
  if (historic) {
    // Timber veranda
    boxRot(p + V{0, h * .68f, -l * .60f}, {w * 1.02f, 0.14f, l * .26f}, roof * 0.88f, 2, 0, yaw);
    for (int k : {-1, 1}) tube(p + V{k * w * .45f, 0, -l * .68f}, p + V{k * w * .45f, h * .68f, -l * .68f}, .08f, iron, 1, 5);
  }
  boxRot(p + V{0, h * .38f, -l * .51f}, {w * .16f, h * .72f, .08f}, rgb(0x543a2c), 1, 0, yaw);
}

void tent(V p, F w, F l, F h, F yaw = 0.f) {
  shadow(p.x, p.z, max(w, l) * 0.62f, 0.48f);
  obj("tent", p, max(w, l), yaw);
}

void road(F x, F z, F len, F wid, F (*hf)(F, F), bool dirt = false) {
  V colR = dirt ? rgb(0x9a5838) : rgb(0x3c3e40);
  F st = 8.f;
  for (F a = z - len * .5f; a < z + len * .5f; a += st) {
    F b = min(a + st, z + len * .5f);
    F yal = hf(x - wid * .5f, a) + 0.28f, yar = hf(x + wid * .5f, a) + 0.28f;
    F ybl = hf(x - wid * .5f, b) + 0.28f, ybr = hf(x + wid * .5f, b) + 0.28f;
    quad({x - wid * .5f, yal, a}, {x + wid * .5f, yar, a}, {x + wid * .5f, ybr, b}, {x - wid * .5f, ybl, b}, colR, dirt ? 1 : 3);
    if (!dirt && (int(floorf((a - z) / 16.f)) % 2 == 0)) {
      F yc0 = (yal + yar) * 0.5f + 0.03f, yc1 = (ybl + ybr) * 0.5f + 0.03f;
      quad({x - .13f, yc0, a + 1.f}, {x + .13f, yc0, a + 1.f}, {x + .13f, yc1, min(b, a + 6.f)}, {x - .13f, yc1, min(b, a + 6.f)}, rgb(0xe6d8b2));
    }
  }
}
void runway(F x, F z, F len, F wid, F (*hf)(F, F), bool dirt = false) {
  road(x, z, len, wid, hf, dirt);
  // Crisp white threshold bars at both ends
  for (F endZ : {z - len * .46f, z + len * .46f}) {
    F y0 = hf(x, endZ) + 0.34f;
    for (int k = -2; k <= 2; k++) {
      F bx = x + k * (wid * 0.17f);
      quad({bx - .45f, y0, endZ - 3.f}, {bx + .45f, y0, endZ - 3.f}, {bx + .45f, y0, endZ + 3.f}, {bx - .45f, y0, endZ + 3.f}, rgb(0xf0eee8));
    }
  }
}

void car(V p, F yaw, V c, bool usePickup = false) {
  (void)c;
  shadow(p.x, p.z, 3.0f, 0.50f);
  obj(usePickup ? "pickup" : "car", p, usePickup ? 5.6f : 5.0f, yaw);
}

void charterPlane(V p, F yaw, bool smallPlane = false) {
  shadow(p.x, p.z, smallPlane ? 5.8f : 13.f, 0.44f);
  obj(smallPlane ? "cessna" : "q400", p, smallPlane ? 11.5f : 28.f, yaw);
}

void runner(V p, F phase, V shirt, F scale = 1.f) {
  F k = sinf(phase), bob = fabsf(cosf(phase)) * 0.08f * scale;
  V hip = p + V{0, 1.0f * scale + bob, 0}, head = p + V{0, 1.68f * scale + bob, .02f};
  V skin = rgb(0xc28a63);
  oval(head, {.12f * scale, .16f * scale, .12f * scale}, skin, 5, 8);
  tube(hip, hip + V{0, .44f * scale, 0}, .18f * scale, shirt, -1, 7);
  for (int side : {-1, 1}) {
    F swing = k * side;
    V a = hip + V{side * .10f * scale, 0, 0};
    V knee = a + V{0, -.45f * scale, .28f * scale * swing};
    V foot = knee + V{0, -.43f * scale, -.18f * scale * swing + .08f};
    tube(a, knee, .082f * scale, rgb(0x364249), -1, 6);
    tube(knee, foot, .060f * scale, skin, -1, 6);
    oval(foot, {.085f * scale, .05f * scale, .14f * scale}, rgb(0x2e3336), 4, 6);
    V shoulder = hip + V{side * .24f * scale, .39f * scale, 0};
    V elbow = shoulder + V{side * .09f * scale, -.22f * scale, -swing * .14f * scale};
    V hand = elbow + V{0, .05f, .30f * scale};
    tube(shoulder, elbow, .058f * scale, skin, -1, 6);
    tube(elbow, hand, .045f * scale, skin, -1, 6);
  }
}

void cloud(V p, F width, F ht, F opacity = 0.78f) {
  V a = proj(p);
  if (a.z < 1.f) return;
  F rx = focal * width / a.z, ry = focal * ht / a.z;
  for (int k = 0; k < 5; k++) {
    F q = 1.f - k * .13f;
    cairo_set_source_rgba(cr, .94, .96, .98, opacity * .10f);
    cairo_arc(cr, a.x, a.y, max(1.f, rx * q * .68f), 0, 2 * pi);
    cairo_fill(cr);
  }
  for (int j = 0; j < 5; j++) {
    F x = a.x + (j - 2) * rx * .46f, y = a.y + sinf(j * 1.7f) * ry * .32f;
    for (int k = 0; k < 4; k++) {
      F q = 1.f - k * .16f;
      cairo_set_source_rgba(cr, .95, .97, .99, opacity * .09f);
      cairo_arc(cr, x, y, max(1.f, ry * q * .86f), 0, 2 * pi);
      cairo_fill(cr);
    }
  }
}

void rain(F strength, F span = 130.f) {
  for (int j = 0; j < int(strength * 400); j++) {
    F x = eye.x + (hsh(j, 1) - .5f) * span, z = eye.z + 25.f + (hsh(j, 7) - .5f) * span;
    F y = 1.f + fmodf(hsh(j, 20) * 80.f + 10000.f - t * 20.f, 80.f);
    V a{x, y, z}, b = a + V{.24f, -2.0f, .12f};
    V A = proj(a), B = proj(b);
    if (min(A.z, B.z) < .2f) continue;
    cairo_set_source_rgba(cr, .76, .84, .90, .40);
    cairo_set_line_width(cr, max(.6f, W * .0007f));
    cairo_move_to(cr, A.x, A.y);
    cairo_line_to(cr, B.x, B.y);
    cairo_stroke(cr);
  }
}

void dustPuff(V p, F rad, F alpha = 0.24f) {
  V a = proj(p);
  if (a.z < 0.8f) return;
  F r = focal * rad / a.z;
  cairo_set_source_rgba(cr, 0.78, 0.54, 0.36, alpha);
  cairo_arc(cr, a.x, a.y, max(1.f, r), 0, 2 * pi);
  cairo_fill(cr);
}

// Spinning 12-blade steel windmill rotor mounted at hub of windmill.bin
void drawSpinningWindmill(V p, F scale, F yaw) {
  obj("windmill", p, scale, yaw);
  // Hub is near (0, 0.855, -0.145) in normalized windmill coords
  F C = cosf(yaw), S = sinf(yaw);
  F hz = -0.145f * scale;
  V hub = p + V{-hz * S, 0.855f * scale, hz * C};
  V ax = {-S, 0.f, C}; // rotor spin axis
  V u1 = {C, 0.f, S}, u2 = {0.f, 1.f, 0.f};
  F rad = 0.16f * scale;
  F spin = t * 2.4f;
  for (int b = 0; b < 12; b++) {
    F a0 = spin + b * (2.f * pi / 12.f);
    F a1 = a0 + 0.24f;
    V p0 = hub + (u1 * cosf(a0) + u2 * sinf(a0)) * (rad * 0.22f);
    V p1 = hub + (u1 * cosf(a0) + u2 * sinf(a0)) * rad;
    V p2 = hub + (u1 * cosf(a1) + u2 * sinf(a1)) * rad + ax * (0.015f * scale);
    V p3 = hub + (u1 * cosf(a1) + u2 * sinf(a1)) * (rad * 0.22f);
    quad(p0, p1, p2, p3, rgb(0xbfc7ca), 2);
  }
}

// === SCENE 1: TODD RIVER FLOOD / HENLEY-ON-TODD / NATURAL ALICE SPRINGS ===
void todd(bool flood, bool race, bool town) {
  F q = race ? progress(1, 2) : (beat >= 103 ? progress(103, 105) : (beat == 46 ? u : progress(0, 2)));
  if (beat == 0 || (beat == 104 && flood)) {
    haze = rgb(0x98a6aa);
    skyZenith = rgb(0x4c6876);
    waterTint = rgb(0x7c5c44); // Muddy red-ochre Australian outback floodwater!
    cam({-28.f + q * 10.f, 11.f - q * 1.5f, -44.f + q * 18.f}, {riverX(14.f), 0.5f, 14.f + q * 8.f}, .92f);
  } else if (race) {
    haze = rgb(0xd8c6b0);
    skyZenith = rgb(0x285a92);
    F rz = 4.f + q * 18.f;
    cam({riverX(rz) - 14.f, 5.5f, rz - 14.f}, {riverX(rz), 1.4f, rz + 2.f}, .96f);
  } else if (town) {
    haze = rgb(0xd4c8b6);
    skyZenith = rgb(0x28588e);
    cam({-58.f + q * 24.f, 38.f - q * 5.f, -82.f + q * 30.f}, {32.f, 2.5f, 16.f}, .86f);
  } else {
    cam({-22.f + q * 6.f, 12.f, -60.f + q * 10.f}, {riverX(12.f), 0, 14.f + q * 7.f}, .90f);
  }

  groundInf(toddH, toddC, 1, race ? 2.4f : 3.5f);
  shrubs(toddH, 160, 200, .32f, 1);

  // Real Eucalyptus & Acacia along riverbanks (keep town terrace clear)
  for (int j = 0; j < 18; j++) {
    F z = -90.f + j * 14.f;
    F side = (j % 2) ? 1.f : -1.f;
    if (town && side > 0 && z > -35.f && z < 75.f) continue;
    F x = riverX(z) + side * (riverW(z) + 7.f + hsh(j, 1) * 14.f);
    realTree(x, z, toddH(x, z), 8.f + 4.f * hsh(j, 4), j * .7f, (j % 3 == 0));
  }

  if (town) {
    // Terrain-hugging 600m highway running seamlessly past Alice Springs into the horizon (never cuts off!)
    road(48.f, 40.f, 620.f, 7.2f, toddH, false);
    // Real textured cars & pickups following terrain height along the road
    F zc1 = -24.f + q * 42.f, zc2 = 48.f - q * 36.f;
    car({46.2f, toddH(46.2f, zc1) + 0.12f, zc1}, 0.f, rgb(0xd8d6ce), true);
    car({49.8f, toddH(49.8f, zc2) + 0.12f, zc2}, pi, rgb(0x526b7a), false);
    for (int c = 0; c < 3; c++) {
      F px = 62.f + c * 5.2f, pz = -14.f;
      car({px, toddH(px, pz) + 0.05f, pz}, 0.f, rgb(0xd8d6ce), (c % 2 == 0));
    }

    // 100% real textured 3D buildings (ZERO primitive boxes/houses! Front windowed facades turned toward camera!)
    const F tx[6] = {66.f, 92.f, 64.f, 94.f, 68.f, 92.f};
    const F tz[6] = {-24.f, -16.f, 10.f, 18.f, 42.f, 48.f};
    for (int j = 0; j < 6; j++) {
      F bx = tx[j], bz = tz[j], by = toddH(bx, bz);
      shadow(bx, bz, 10.f, 0.44f);
      if (j % 3 == 0) {
        obj("farmhouse", {bx, by - 0.12f, bz}, 15.5f, -1.65f + (hsh(j, 5) - .5f) * 0.25f);
      } else if (j % 3 == 1) {
        obj("barn", {bx, by - 0.12f, bz}, 14.5f, (j % 2 ? pi * 0.5f : -pi * 0.5f));
      } else {
        obj("farmhouse", {bx, by - 0.12f, bz}, 14.5f, -2.15f);
      }
    }
    for (int j = 0; j < 8; j++) {
      F bx = 36.f + (j % 2) * 62.f, bz = -32.f + j * 14.f;
      realTree(bx, bz, toddH(bx, bz), 7.5f + hsh(j, 9) * 3.f, j, j % 2 == 0);
    }
    // Marked airport runway set cleanly back on the plain (terrain-hugging, 420m long, never cuts off!)
    runway(144.f, 30.f, 420.f, 13.f, toddH, false);
    charterPlane({144.f, toddH(144.f, 20.f) + 0.14f, 20.f}, 0.0f, false);
    charterPlane({128.f, toddH(128.f, -12.f) + 0.14f, -12.f}, -0.35f, true);
  }

  if (flood) {
    waterY = .30f;
    land = true;
    speed = 2.1f;
    F bpos[3][3] = {{-6.5f, -6.f, 0.22f}, {4.2f, 10.f, -0.25f}, {-2.8f, 26.f, 0.30f}};
    for (int j = 0; j < 3; j++) {
      F bz = bpos[j][1] + q * 2.f;
      F bx = riverX(bz) + bpos[j][0];
      F heave = 0.12f * sinf(t * 2.2f + j * 1.9f);
      F roll = 0.07f * sinf(t * 1.8f + j * 2.3f);
      F pitch = 0.05f * cosf(t * 1.5f + j * 1.3f);
      wakes.push_back({bx, bz, 0.f, 1.f, 5.0f, 2.0f, 1.4f, false});
      obj("boat", {bx, waterY - 0.22f + heave, bz}, 5.2f, bpos[j][2] + 0.12f * sinf(t * 0.6f + j), 1.f, roll, pitch);
    }
    water();
    if (beat == 0 || beat == 104) rain(.58f);
  }

  if (race) {
    // Henley-on-Todd: OARLESS, BOTTOMLESS boats aligned strictly with sprinting crews INSIDE the open hull!
    for (int j = 0; j < 4; j++) {
      F z = 4.f + q * 20.f - j * 5.8f;
      F x = riverX(z) + (-6.0f + j * 4.0f);
      F slopeAng = atan2f(riverX(z + 2.f) - riverX(z - 2.f), 4.f);
      F y = toddH(x, z) + .02f;
      shadow(x, z, 2.8f, .46f);
      for (int k = 0; k < 3; k++) {
        F oz = (k - 1) * 0.92f;
        runner({x + sinf(slopeAng) * oz, y, z + cosf(slopeAng) * oz}, t * 13.f + j * 1.7f + k * 0.9f, rgb(j % 2 ? 0xe8b44c : 0x3b768e), 1.05f);
      }
      F bob = 0.08f * fabsf(sinf(t * 13.f + j));
      // boat_open.bin local +X maps to (+cos(turn), +sin(turn)) in (x,z), so turn = pi*0.5f - slopeAng aligns +X strictly along (sin(slopeAng), cos(slopeAng))!
      obj("boat_open", {x, y + 0.72f + bob, z}, 4.8f, pi * 0.5f - slopeAng, 1.32f, 0.02f * sinf(t * 13.f + j), 0.02f * cosf(t * 13.f + j));
      dustPuff({x - sinf(slopeAng) * 2.5f, y + 0.35f, z - cosf(slopeAng) * 2.5f}, 0.85f + 0.25f * sinf(t * 9.f + j), 0.24f);
    }
  }
}

// === SCENE 2: REAL AUSTRALIA GLOBE WITH REGION HIGHLIGHTING ===
vector<unsigned char> earth, night;
void initGeo() {
  if (!earth.empty()) return;
  auto load = [](string n, vector<unsigned char>& a) {
    ifstream f("data/" + n + ".rgb", ios::binary);
    a.assign(4096 * 2048 * 3, 0);
    f.read((char*)a.data(), a.size());
    if (!f) throw runtime_error("Missing Earth data: " + n);
  };
  load("earth", earth);
  load("night", night);
}
V geoPt(F lat, F lon, F rad = 1000) { F a = lat * pi / 180, b = lon * pi / 180; return {rad * cosf(a) * sinf(b), rad * sinf(a), rad * cosf(a) * cosf(b)}; }
V tex(vector<unsigned char>& a, F lat, F lon) {
  int x = (int((lon / 360.f + .5f) * 4096) + 4096) % 4096;
  int y = clamp(int((.5f - lat / 180.f) * 2048), 0, 2047);
  auto p = &a[(y * 4096 + x) * 3];
  return {F(p[0]), F(p[1]), F(p[2])};
}

void globe(F lat, F lon, F alt, bool dark = false, bool desertBand = false) {
  initGeo();
  eye = geoPt(lat, lon, 1000 + alt);
  D = (eye * -1).unit();
  R = D.cross({0, 1, 0}).unit();
  U = R.cross(D);
  focal = W * .87f;
  V sun = geoPt(lat + 18, lon - 24, 1);
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) {
      int i = y * W + x;
      V ray = (D + R * ((x - W * .5f) / focal) + U * ((H * .5f - y) / focal)).unit();
      F b = eye.dot(ray), c = eye.dot(eye) - 1000000, det = b * b - c;
      if (det < 0) {
        F limb = max(0.f, 1 + det / (1000.f * 36.f));
        buf[i] = col(rgb(0x050a14) + rgb(0x3266a0) * limb * limb);
        continue;
      }
      F k = -b - sqrtf(det);
      if (k < 0) continue;
      V p = eye + ray * k, n = p.unit();
      F la = asinf(clamp(n.y, -1.f, 1.f)) * 180 / pi, lo = atan2f(n.x, n.z) * 180 / pi;
      V a = tex(earth, la, lo), b0 = tex(night, la, lo);
      F diff = max(0.f, n.dot(sun));
      F edge = powf(1 - max(0.f, n.dot(ray * -1)), 3);
      V c0 = dark ? a * .12f + b0 * 1.18f + rgb(0x28568a) * edge * .45f
                  : a * (.48f + .62f * diff) + rgb(0x4b85ba) * edge * .42f;
      if (desertBand) {
        F band = expf(-sq((fabsf(la) - 24.f) / 7.5f));
        c0 = mix(c0, rgb(0xf0a848), band * 0.28f);
      }
      if (!dark) {
        F cl = fbm(lo * .09f + t * .008f, la * .11f);
        c0 = mix(c0, rgb(0xd4e0e8), s(.70f, .89f, cl) * .30f);
      }
      buf[i] = col(c0);
      Z[i] = k;
    }
}

bool visibleGeo(F la, F lo) { V p = geoPt(la, lo); return (eye - p).dot(p) > 0; }
void geoLabel(string txt, F la, F lo, F size = 32, F dxPx = 0.f, F dyPx = 18.f) {
  if (!visibleGeo(la, lo)) return;
  V p = proj(geoPt(la, lo, 1005));
  if (p.x < W * .04 || p.x > W * .96 || p.y < H * .07 || p.y > H * .90) return;
  cairo_set_source_rgba(cr, .98, .82, .42, 1);
  cairo_arc(cr, p.x, p.y, 3.2 * W / 640, 0, 2 * pi);
  cairo_fill(cr);
  if (fabsf(dxPx) > 4.f || fabsf(dyPx) > 22.f) {
    cairo_set_source_rgba(cr, .98, .86, .56, 0.72);
    cairo_set_line_width(cr, max(1.0, 1.3 * W / 640.0));
    cairo_move_to(cr, p.x, p.y);
    cairo_line_to(cr, p.x + dxPx * W / 640.f, p.y + (dyPx - 6.f) * W / 640.f);
    cairo_stroke(cr);
  }
  title(txt, (p.x + dxPx * W / 640.f) / W, (p.y + dyPx * W / 640.f) / H, size, true);
}
void geoRegionName(string txt, F la, F lo, F size = 44.f, V colTxt = rgb(0xfff7e2)) {
  if (!visibleGeo(la, lo)) return;
  V p = proj(geoPt(la, lo, 1008));
  if (p.x < W * .06 || p.x > W * .94 || p.y < H * .08 || p.y > H * .90) return;
  cairo_select_font_face(cr, "DejaVu Sans", 0, 1);
  F fs = max(13.f, size * W / 1920.f);
  cairo_set_font_size(cr, fs);
  double a[6]; cairo_text_extents(cr, txt.c_str(), a);
  F tw = (F)a[2], th = (F)a[3];
  F px = p.x - tw * 0.5f;
  F py = p.y + th * 0.35f;
  F d = max(1.5f, fs * 0.055f);
  cairo_set_source_rgba(cr, 0.02, 0.04, 0.06, 0.90);
  for (int ox = -1; ox <= 1; ox++) for (int oy = -1; oy <= 1; oy++) {
    if (ox == 0 && oy == 0) continue;
    cairo_move_to(cr, px + ox * d, py + oy * d);
    cairo_show_text(cr, txt.c_str());
  }
  cairo_move_to(cr, px, py);
  cairo_set_source_rgba(cr, colTxt.x / 255.0, colTxt.y / 255.0, colTxt.z / 255.0, 0.98);
  cairo_show_text(cr, txt.c_str());
}
void geoPoly(const vector<pair<F, F>>& pts, V strokeC, V fillC, F fillAlpha = 0.20f, F strokeW = 2.4f) {
  auto trace = [&]() -> bool {
    bool started = false;
    for (size_t i = 0; i < pts.size(); i++) {
      if (!visibleGeo(pts[i].first, pts[i].second)) continue;
      V p = proj(geoPt(pts[i].first, pts[i].second, 1007));
      if (p.z < 0) continue;
      if (!started) { cairo_move_to(cr, p.x, p.y); started = true; }
      else cairo_line_to(cr, p.x, p.y);
    }
    if (started) cairo_close_path(cr);
    return started;
  };
  if (fillAlpha > 0.001f && trace()) {
    cairo_set_source_rgba(cr, fillC.x / 255, fillC.y / 255, fillC.z / 255, fillAlpha);
    cairo_fill(cr);
  }
  if (trace()) {
    cairo_set_source_rgba(cr, strokeC.x / 255, strokeC.y / 255, strokeC.z / 255, 0.26);
    cairo_set_line_width(cr, strokeW * 2.2f * W / 640);
    cairo_stroke(cr);
  }
  if (trace()) {
    cairo_set_source_rgba(cr, strokeC.x / 255, strokeC.y / 255, strokeC.z / 255, 0.96);
    cairo_set_line_width(cr, strokeW * W / 640);
    cairo_stroke(cr);
  }
}

void geoLine(F la1, F lo1, F la2, F lo2, V color, F thick = 2.8f, bool animate = true) {
  for (int i = 0; i < 40; i++) {
    F q = i / 40.f, r = (i + 1) / 40.f;
    F la = mix(la1, la2, q), lo = mix(lo1, lo2, q);
    if (!visibleGeo(la, lo)) continue;
    V a = proj(geoPt(la, lo, 1008)), b = proj(geoPt(mix(la1, la2, r), mix(lo1, lo2, r), 1008));
    if (min(a.z, b.z) < 0) continue;
    F k = animate ? .45f + .55f * sinf(q * 18.f - t * 2.6f) : 1.f;
    cairo_set_source_rgba(cr, color.x / 255, color.y / 255, color.z / 255, .45 + .55 * k);
    cairo_set_line_width(cr, thick * W / 640);
    cairo_move_to(cr, a.x, a.y);
    cairo_line_to(cr, b.x, b.y);
    cairo_stroke(cr);
  }
}

void mapScene() {
  // Exact 193-pt Mainland Australia + 18-pt Tasmania coastlines extracted directly from NASA Blue Marble!
static const vector<pair<F, F>> ausPoly = {
  {-25.22f, 153.02f}, {-25.22f, 152.67f}, {-23.99f, 151.70f}, {-23.99f, 151.44f}, {-23.47f, 151.08f}, {-23.38f, 150.73f}, {-22.32f, 150.64f}, {-22.41f, 150.21f}, {-22.15f, 150.03f}, {-22.32f, 149.77f}, {-22.24f, 149.50f}, {-20.92f, 149.06f}, {-20.74f, 148.71f}, {-20.21f, 148.71f}, {-19.86f, 147.83f}, {-19.34f, 147.39f}, {-19.25f, 146.78f}, {-18.90f, 146.25f}, {-18.28f, 146.25f}, {-18.11f, 145.99f}, {-17.31f, 145.99f}, {-16.44f, 145.37f}, {-14.85f, 145.20f}, {-14.50f, 144.58f}, {-14.24f, 144.49f}, {-14.41f, 144.05f}, {-14.33f, 143.70f}, {-13.71f, 143.44f}, {-12.83f, 143.44f}, {-12.22f, 143.09f}, {-11.87f, 143.09f}, {-11.78f, 142.82f}, {-11.07f, 142.73f}, {-10.63f, 142.47f}, {-10.63f, 142.12f}, {-11.34f, 142.12f}, {-12.22f, 141.68f}, {-12.74f, 141.77f}, {-13.54f, 141.50f}, {-15.21f, 141.59f}, {-15.47f, 141.42f}, {-16.08f, 141.42f}, {-17.40f, 140.80f}, {-17.58f, 140.54f}, {-17.67f, 139.92f}, {-17.31f, 139.22f}, {-16.88f, 138.96f}, {-16.70f, 138.16f}, {-16.17f, 137.72f}, {-16.08f, 137.29f}, {-15.47f, 136.85f}, {-15.47f, 136.23f}, {-14.85f, 135.35f}, {-14.59f, 135.35f}, {-13.89f, 135.88f}, {-13.45f, 135.79f}, {-13.01f, 136.49f}, {-12.13f, 136.76f}, {-11.95f, 136.23f}, {-12.13f, 136.23f}, {-12.22f, 135.97f}, {-11.95f, 135.79f}, {-12.22f, 135.00f}, {-11.95f, 134.74f}, {-11.69f, 133.15f}, {-11.16f, 132.54f}, {-11.16f, 131.92f}, {-11.34f, 131.92f}, {-11.43f, 132.54f}, {-11.95f, 132.63f}, {-12.22f, 132.10f}, {-12.13f, 131.04f}, {-12.39f, 130.61f}, {-12.92f, 130.17f}, {-13.27f, 130.17f}, {-13.45f, 129.81f}, {-13.89f, 129.73f}, {-14.15f, 129.38f}, {-14.50f, 129.55f}, {-14.85f, 129.46f}, {-14.77f, 128.23f}, {-13.89f, 127.35f}, {-13.80f, 126.83f}, {-14.06f, 126.65f}, {-13.89f, 126.04f}, {-14.41f, 125.95f}, {-14.50f, 125.16f}, {-14.94f, 125.24f}, {-15.29f, 124.45f}, {-16.08f, 124.45f}, {-16.26f, 124.28f}, {-16.17f, 123.57f}, {-16.88f, 123.75f}, {-17.14f, 123.49f}, {-17.05f, 123.22f}, {-16.52f, 122.96f}, {-17.05f, 122.26f}, {-17.84f, 122.17f}, {-18.11f, 122.34f}, {-18.37f, 121.82f}, {-19.42f, 121.20f}, {-19.86f, 120.32f}, {-19.95f, 119.00f}, {-20.30f, 118.74f}, {-20.30f, 118.12f}, {-20.65f, 117.69f}, {-20.57f, 116.72f}, {-21.53f, 115.31f}, {-21.80f, 114.61f}, {-22.32f, 114.35f}, {-22.15f, 113.82f}, {-23.47f, 113.73f}, {-24.08f, 113.38f}, {-24.96f, 113.64f}, {-25.75f, 114.26f}, {-26.02f, 114.26f}, {-26.19f, 113.82f}, {-26.63f, 113.64f}, {-27.51f, 114.17f}, {-28.04f, 114.17f}, {-29.27f, 114.96f}, {-30.15f, 114.96f}, {-31.64f, 115.75f}, {-33.22f, 115.66f}, {-33.66f, 115.31f}, {-33.66f, 114.96f}, {-34.19f, 115.05f}, {-34.19f, 115.40f}, {-34.72f, 116.02f}, {-34.98f, 117.60f}, {-34.80f, 118.30f}, {-34.37f, 118.74f}, {-34.37f, 119.27f}, {-33.84f, 119.79f}, {-33.75f, 123.57f}, {-32.87f, 124.19f}, {-32.78f, 124.72f}, {-32.17f, 125.86f}, {-32.17f, 127.18f}, {-31.55f, 128.85f}, {-31.38f, 131.22f}, {-31.90f, 132.10f}, {-31.82f, 132.71f}, {-32.08f, 133.15f}, {-31.99f, 133.59f}, {-32.34f, 133.86f}, {-32.34f, 134.12f}, {-32.87f, 134.12f}, {-33.31f, 134.82f}, {-34.80f, 135.62f}, {-34.80f, 135.88f}, {-34.45f, 135.88f}, {-33.75f, 136.58f}, {-33.57f, 137.11f}, {-32.87f, 137.55f}, {-32.78f, 137.90f}, {-33.49f, 137.90f}, {-34.10f, 137.46f}, {-34.98f, 137.46f}, {-34.98f, 137.64f}, {-34.37f, 137.81f}, {-34.19f, 138.16f}, {-34.63f, 138.52f}, {-35.51f, 138.34f}, {-35.42f, 138.96f}, {-35.86f, 139.48f}, {-36.47f, 139.83f}, {-37.18f, 139.75f}, {-37.88f, 140.45f}, {-37.97f, 141.06f}, {-38.23f, 141.42f}, {-38.23f, 142.38f}, {-38.50f, 142.73f}, {-38.67f, 143.61f}, {-37.79f, 144.93f}, {-38.41f, 145.02f}, {-38.41f, 145.37f}, {-38.76f, 145.90f}, {-38.50f, 146.87f}, {-37.79f, 147.66f}, {-37.71f, 149.33f}, {-37.44f, 149.85f}, {-35.86f, 150.03f}, {-35.16f, 150.38f}, {-34.98f, 150.73f}, {-34.28f, 150.82f}, {-32.87f, 151.61f}, {-32.34f, 152.40f}, {-31.11f, 152.93f}, {-30.41f, 152.93f}, {-28.83f, 153.46f}, {-27.42f, 153.37f}, {-27.25f, 153.02f}
};
static const vector<pair<F, F>> tasPoly = {
  {-40.69f, 144.67f}, {-41.13f, 144.67f}, {-41.92f, 145.20f}, {-42.36f, 145.20f}, {-42.71f, 145.37f}, {-43.42f, 146.07f}, {-43.33f, 147.22f}, {-42.71f, 147.39f}, {-42.71f, 147.57f}, {-43.07f, 147.66f}, {-43.07f, 147.83f}, {-42.19f, 147.92f}, {-42.10f, 148.18f}, {-40.78f, 148.10f}, {-40.78f, 147.57f}, {-40.96f, 147.48f}, {-41.13f, 146.07f}, {-40.78f, 145.37f}
};
  static const vector<pair<F, F>> saharaPoly = {
    {31.5, -9.5}, {33.5, 10.5}, {31.5, 25.0}, {29.5, 32.5}, {19.5, 37.0},
    {15.5, 30.0}, {15.0, 15.0}, {16.5, 0.0}, {18.5, -16.0}, {27.5, -13.0}
  };
  static const vector<pair<F, F>> arabiaPoly = {
    {30.5, 35.0}, {30.0, 48.0}, {25.0, 56.0}, {21.5, 59.5}, {13.0, 45.0},
    {16.5, 42.0}, {22.5, 39.0}, {28.5, 35.0}
  };
  static const vector<pair<F, F>> gabPoly = {
    {-12.5, 142.0}, {-18.0, 144.8}, {-24.0, 147.8}, {-29.5, 149.8}, {-31.8, 146.0},
    {-30.2, 138.5}, {-26.5, 134.5}, {-22.0, 136.0}, {-17.5, 139.0}
  };
  static const vector<pair<F, F>> gdrPoly = {
    {-14.5, 144.5}, {-18.5, 146.0}, {-24.5, 150.2}, {-28.5, 152.2}, {-33.5, 150.4},
    {-37.5, 147.5}, {-37.8, 144.2}, {-34.5, 148.0}, {-29.0, 150.2}, {-22.0, 147.2}, {-16.5, 144.0}
  };
  static const vector<pair<F, F>> eyrePoly = {
    {-20.5, 141.5}, {-23.0, 145.5}, {-27.5, 142.0}, {-30.2, 137.5}, {-27.5, 134.5}, {-22.5, 136.5}
  };

  F q = u;
  // PROPER AUSTRALIA CENTERING: lat = -26.5, lon = 133.5, alt = 1080 shows ALL of Australia + Tasmania!
  F lat = -26.5f, lon = 133.5f, alt = 1080.f;
  bool dark = beat == 4 || beat == 72 || beat == 82 || beat == 88 || beat == 89 || beat == 95;
  bool desertBand = (beat == 13);

  if (beat == 3) { F a = ease(q); lat = -26.2f; lon = 133.5f; alt = mix(1260.f, 1020.f, a); }
  if (beat == 4) { lat = -27.5f; lon = 134.0f; alt = 1140.f; }
  if (beat == 7) { lat = mix(-23.f, -27.5f, ease(q)); lon = mix(128.f, 138.f, ease(q)); alt = mix(1220.f, 1020.f, ease(q)); }
  if (beat == 8) { lat = mix(-27.5f, -14.0f, ease(q)); lon = mix(138.f, 132.f, ease(q)); alt = mix(1020.f, 1380.f, ease(q)); }
  if (beat == 13) {
    // Sweep cleanly from Sahara + Arabian Desert across to Inland Australia!
    F a = ease(q);
    lat = mix(16.f, -22.f, a);
    lon = mix(28.f, 132.f, a);
    alt = 2450.f;
  }
  if (beat >= 14 && beat <= 16) { lat = -26.5f; lon = 133.5f; alt = 1180.f; }
  if (beat == 18) { lat = -21.0f - q * 5.f; lon = 134.0f; alt = 1050.f; }
  if (beat == 19 || beat == 20) { lat = -27.0f; lon = 148.0f; alt = 820.f; }
  if (beat >= 34 && beat <= 38) { lat = -26.0f; lon = 138.5f; alt = 760.f; }
  if (beat == 45 || beat == 48) { lat = -25.5f; lon = 136.5f; alt = 980.f; }
  if (beat == 71 || beat == 72) { lat = -27.0f; lon = 122.0f; alt = 1020.f; }
  if (beat == 73 || beat == 78 || beat == 80) { lat = -30.0f; lon = 120.5f; alt = 680.f; }
  if (beat == 82) { lat = -29.0f; lon = mix(130.f, 140.f, ease(q)); alt = mix(1240.f, 1040.f, ease(q)); }
  if (beat == 88) { lat = mix(-33.5f, -36.5f, ease(q)); lon = mix(150.f, 146.f, ease(q)); alt = mix(760.f, 640.f, ease(q)); }
  if (beat == 89) { lat = -35.0f; lon = mix(145.f, 151.f, ease(q)); alt = mix(680.f, 820.f, ease(q)); }
  if (beat == 95) { lat = -27.5f; lon = mix(124.f, 136.f, ease(q)); alt = mix(1180.f, 1060.f, ease(q)); }

  globe(lat, lon + q * 1.5f, alt, dark, desertBand);

  if (beat == 3 || beat == 7 || beat == 8) {
    geoPoly(ausPoly, rgb(0xf4c45a), rgb(0xf4c45a), 0.12f, 2.2f);
    geoPoly(tasPoly, rgb(0xf4c45a), rgb(0xf4c45a), 0.12f, 1.8f);
    geoRegionName("AUSTRALIA", -24.8f, 133.5f, 52.f, rgb(0xfff6dc));
    if (beat == 3) title("7.69 Million km²", .5f, .09f, 44);
  }
  if (beat == 4) {
    geoPoly(ausPoly, rgb(0xf4b84a), rgb(0xf4b84a), 0.06f, 2.6f);
    geoPoly(tasPoly, rgb(0xf4b84a), rgb(0xf4b84a), 0.06f, 2.0f);
    geoRegionName("AUSTRALIA", -24.2f, 133.5f, 46.f, rgb(0xf8e2b2));
    // Clean non-overlapping coastal city pins with leader offsets
    geoLabel("Perth",     -31.95, 115.86, 28, -32.f,  12.f);
    geoLabel("Adelaide",  -34.93, 138.60, 28, -38.f,  26.f);
    geoLabel("Melbourne", -37.81, 144.96, 28, -10.f,  34.f);
    geoLabel("Sydney",    -33.87, 151.21, 28,  46.f,  10.f);
    geoLabel("Brisbane",  -27.47, 153.03, 28,  48.f,  -4.f);
    title("85% Within 50 km of the Coast", .5f, .09f, 44);
  }
  if (beat == 13) {
    geoPoly(saharaPoly, rgb(0xf4b458), rgb(0xe89c3a), 0.16f, 2.2f);
    geoPoly(arabiaPoly, rgb(0xf4b458), rgb(0xe89c3a), 0.16f, 2.2f);
    geoPoly(ausPoly, rgb(0xf4c45a), rgb(0xe89c3a), 0.14f, 2.2f);
    geoRegionName("SAHARA", 23.5f, 12.0f, 38.f, rgb(0xfff4d6));
    geoRegionName("ARABIAN DESERT", 23.0f, 45.5f, 30.f, rgb(0xfff4d6));
    geoRegionName("AUSTRALIA", -25.0f, 133.5f, 40.f, rgb(0xfff4d6));
    title("Subtropical Desert Latitudes  |  20°–32° N & S", .5f, .09f, 40);
  }
  if (beat >= 14 && beat <= 16) {
    geoPoly(ausPoly, rgb(0xe8d09a), rgb(0xe8d09a), 0.04f, 1.6f);
    geoPoly(tasPoly, rgb(0xe8d09a), rgb(0xe8d09a), 0.04f, 1.4f);
    F shift = 4.2f * sinf((t - cue[14]) * .45f);
    for (F x = 110; x <= 156; x += 5) geoLine(-28 + shift, x, -28 + shift, x + 3.5f, rgb(0xf4c668), 3.6f, false);
    if (beat == 15) {
      geoLine(-9, 133, -20, 133, rgb(0x6ad0ee), 4.2f, true);
      geoLine(-9, 142, -20, 142, rgb(0x6ad0ee), 4.2f, true);
      geoLine(-45, 126, -35, 134, rgb(0x6ad0ee), 4.2f, true);
      geoLine(-45, 138, -36, 144, rgb(0x6ad0ee), 4.2f, true);
    }
    geoRegionName("HIGH-PRESSURE BELT", -29.f + shift, 133.5f, 34.f, rgb(0xffe6a4));
  }
  if (beat == 19 || beat == 20) {
    geoPoly(ausPoly, rgb(0xdfd6c0), rgb(0xdfd6c0), 0.03f, 1.5f);
    geoPoly(tasPoly, rgb(0xdfd6c0), rgb(0xdfd6c0), 0.03f, 1.3f);
    geoPoly(gdrPoly, rgb(0xf2c268), rgb(0xe8a848), 0.34f, 2.6f);
    geoLabel("Great Dividing Range", -26.5, 150.5, 32, 66.f, 4.f);
  }
  if ((beat >= 34 && beat <= 38) || beat == 45) {
    static const vector<pair<F, F>> lakeEyrePoly = {
      {-27.95f, 137.05f}, {-28.10f, 137.65f}, {-28.65f, 137.85f}, {-29.25f, 137.60f},
      {-29.50f, 137.15f}, {-29.15f, 136.85f}, {-28.50f, 136.90f}
    };
    geoPoly(ausPoly, rgb(0xdfd6c0), rgb(0xdfd6c0), 0.03f, 1.4f);
    geoPoly(eyrePoly, rgb(0x88d4ec), rgb(0x4aa8cc), 0.14f, 1.8f);
    geoLine(-21.2f, 142.3f, -25.4f, 140.2f, rgb(0x5cd2f6), 2.8f, true);
    geoLine(-25.4f, 140.2f, -28.1f, 137.5f, rgb(0x5cd2f6), 3.2f, true);
    geoLine(-24.2f, 144.4f, -27.2f, 140.8f, rgb(0x5cd2f6), 2.6f, true);
    geoLine(-27.2f, 140.8f, -28.6f, 137.6f, rgb(0x5cd2f6), 3.0f, true);
    geoPoly(lakeEyrePoly, rgb(0xb4f0ff), rgb(0x2ca8dc), 0.82f, 2.2f);
    if (beat == 34 || beat == 35) {
      geoLabel("Channel Country", -24.2f, 141.5f, 28, 52.f, -14.f);
    }
    geoLabel("Kati Thanda–Lake Eyre", -28.75f, 137.35f, 28, 0.f, 24.f);
  }
  if (beat == 48) {
    geoPoly(ausPoly, rgb(0xdfd6c0), rgb(0xdfd6c0), 0.03f, 1.5f);
    geoPoly(tasPoly, rgb(0xdfd6c0), rgb(0xdfd6c0), 0.03f, 1.3f);
    geoPoly(gabPoly, rgb(0x5ad4f4), rgb(0x3ab4dc), 0.36f, 2.8f);
    geoRegionName("GREAT ARTESIAN BASIN", -23.8f, 142.2f, 34.f, rgb(0xe8faff));
    title("> 20% of Australia", .50f, .09f, 40);
  }
  if (beat == 71 || beat == 72) {
    geoPoly(ausPoly, rgb(0xe8c878), rgb(0xe8c878), 0.05f, 1.8f);
    geoLine(-31.95, 115.86, -22.0, 119.5, rgb(0xf6dc8c), 3.4f);
    geoLabel("Perth", -31.95, 115.86, 34);
    geoLabel("Pilbara Mines", -22.0, 119.5, 34);
  }
  if (beat == 73 || beat == 78 || beat == 80) {
    geoLine(-31.95, 116.18, -30.75, 121.47, rgb(0x6ad4f4), 4.0f);
    geoLabel("Perth", -31.95, 115.86, 30, -48.f, 16.f);
    geoLabel("Kalgoorlie", -30.75, 121.47, 30, 56.f, -8.f);
    if (beat == 78) title("1903  |  566 km Goldfields Pipeline", .5f, .09f, 42);
  }
  if (beat == 82 || beat == 88 || beat == 89 || beat == 95) {
    geoPoly(ausPoly, rgb(0xf4c258), rgb(0xf4c258), 0.06f, 2.2f);
    geoLabel("Sydney", -33.87, 151.21, 32);
    geoLabel("Melbourne", -37.81, 144.96, 32);
    geoLabel("Perth", -31.95, 115.86, 32);
    geoLabel("Brisbane", -27.47, 153.03, 32);
  }
}

// === SCENE 3: HADLEY CELL CIRCULATION (CURVED COASTLINE, ZERO TOP CLIPPING!) ===
F atmosH(F x, F z) {
  F coastX = -10.f + 22.f * sinf(z * .018f) + 10.f * sinf(z * .042f);
  F dunes = s(coastX, coastX - 70.f, x) * (3.0f + 5.0f * fbm(x * .028f, z * .028f));
  return -sq(x * .0025f) * 1.5f + dunes;
}
V atmosC(F x, F z) {
  F coastX = -10.f + 22.f * sinf(z * .018f) + 10.f * sinf(z * .042f);
  V ocean = mix(rgb(0x164c6e), rgb(0x286c8c), fbm(x * .035f, z * .035f));
  V beach = rgb(0xd8bc8e);
  V desert = mix(rgb(0xaa5a38), rgb(0xd69254), fbm(x * .042f, z * .042f));
  return mix(ocean, mix(beach, desert, s(coastX - 4.f, coastX - 28.f, x)), s(coastX + 6.f, coastX - 6.f, x));
}

void atmosphere() {
  F q = progress(9, 13);
  haze = rgb(0x8cb2c8);
  skyZenith = rgb(0x163864);
  fogDensity = 0.00075f;
  // Pulled back cleanly so the entire Hadley loop + clouds fit well inside the frame!
  cam({-25.f + q * 45.f, 72.f, -210.f + q * 22.f}, {0, 32.f, 0}, .84f);
  groundInf(atmosH, atmosC, 1, 4.0f);

  auto p = [&](F a, F dz) { return V{92.f - 184.f * a, 8.f + 64.f * powf(max(0.f, sinf(pi * a)), .72f), dz}; };
  for (int k = 0; k < 5; k++) {
    F dz = -22.f + k * 11.f;
    for (int j = 0; j < 44; j++) {
      F a0 = j / 44.f, a1 = (j + 1) / 44.f;
      V A = proj(p(a0, dz)), B = proj(p(a1, dz));
      if (min(A.z, B.z) < 1.f || !isfinite(A.x) || !isfinite(B.x)) continue;
      V c = mix(rgb(0xf49448), rgb(0x6ad6f4), s(.08f, .35f, a0) * s(.85f, .52f, a0));
      F pulse = 0.35f + 0.65f * powf(0.5f + 0.5f * sinf(a0 * 14.f - t * 3.0f + k), 2.f);
      cairo_set_source_rgba(cr, c.x / 255, c.y / 255, c.z / 255, 0.25f + 0.55f * pulse);
      cairo_set_line_width(cr, (4.2f + 2.2f * pulse) * W / 854.f);
      cairo_move_to(cr, A.x, A.y);
      cairo_line_to(cr, B.x, B.y);
      cairo_stroke(cr);
    }
  }
  for (int j = 0; j < 14; j++) {
    F x = 58.f + hsh(j, 1) * 44.f, z = -34.f + hsh(j, 2) * 68.f, y = 52.f + hsh(j, 4) * 14.f;
    cloud({x, y, z}, 10.f + 5.f * hsh(j, 8), 6.f, .86f);
  }
  if (beat == 10) rain(.80f, 120.f);
  title("Hadley Cell Circulation", .50f, .085f, 38);
  title("Equator  —  Rising Moist Air", .22f, .90f, 26);
  title("Subtropics  —  Dry Sinking Air", .78f, .90f, 26);
}

// === SCENE 4: GREAT DIVIDING RANGE & RAIN SHADOW ===
F ridgeH(F x, F z) {
  return 3.f + 42.f * expf(-sq((x - 8.f) / 40.f)) * (.72f + .48f * fbm(x * .028f, z * .028f)) + 8.f * fbm(x * .045f, z * .045f);
}
V ridgeC(F x, F z) { return mix(desertC(x, z), greenC(x, z), s(-30.f, 30.f, x)); }

void mountain() {
  F q = progress(19, 25);
  haze = rgb(0xc2ced6);
  skyZenith = rgb(0x28568a);
  cam({120.f - 165.f * q, 70.f + 16.f * sinf(q * pi), -145.f + 25.f * q}, {0, 18.f, 10.f}, .86f);
  groundInf(ridgeH, ridgeC, 1, 6.0f);
  for (int j = 0; j < 28; j++) {
    F x = 22.f + hsh(j, 44) * 85.f, z = (hsh(j, 46) - .5f) * 160.f;
    realTree(x, z, ridgeH(x, z), 6.f + 4.f * hsh(j, 2), j * .3f, false);
  }
  for (int j = 0; j < 14; j++) {
    F x = -28.f - hsh(j, 52) * 80.f, z = (hsh(j, 56) - .5f) * 150.f;
    realTree(x, z, ridgeH(x, z), 4.5f + 2.5f * hsh(j, 4), j * .5f, true);
  }
  for (int j = 0; j < 14; j++) {
    F x = 76.f - j * 7.f + 6.f * sinf(t * .3f + j), z = -28.f + hsh(j, 91) * 76.f, y = 48.f + ridgeH(x, z) * .42f;
    cloud({x, y, z}, 12.f, 4.8f, .78f);
  }
  // Smooth continuous curved airflow ribbons (NOT floating cylinder sticks!)
  for (int k = -1; k <= 1; k++) {
    F dz = k * 18.f;
    for (int j = 0; j < 36; j++) {
      F a0 = j / 36.f, a1 = (j + 1) / 36.f;
      auto pt = [&](F a) {
        F x = mix(125.f, -110.f, a);
        F y = max(ridgeH(x, dz) + 10.f, 32.f + 36.f * expf(-sq((x - 8.f) / 48.f)));
        return V{x, y, dz};
      };
      V A = proj(pt(a0)), B = proj(pt(a1));
      if (min(A.z, B.z) < 1.f) continue;
      V c = mix(rgb(0x6ad0f0), rgb(0xf09c48), s(0.45f, 0.65f, a0));
      F pulse = 0.35f + 0.65f * powf(0.5f + 0.5f * sinf(a0 * 14.f - t * 3.0f + k), 2.f);
      cairo_set_source_rgba(cr, c.x / 255, c.y / 255, c.z / 255, 0.30f + 0.55f * pulse);
      cairo_set_line_width(cr, (4.0f + 2.5f * pulse) * W / 854.f);
      cairo_move_to(cr, A.x, A.y);
      cairo_line_to(cr, B.x, B.y);
      cairo_stroke(cr);
    }
  }
  if (beat == 22) rain(.90f, 160.f);
  if (beat == 21 || beat == 22) title("Orographic Lift  |  Eastern Slopes", .50f, .085f, 38);
  if (beat == 23 || beat == 24) title("Rain Shadow  |  Dry Descending Air", .50f, .085f, 38);
}

// === SCENE 5: OUTBACK FARMING & 40C HEAT ===
F farmH(F x, F z) {
  F damD = sq((x - 36.f) / 14.f) + sq((z - 22.f) / 18.f);
  // Earthen embankment rim around farm dam + recessed water basin
  F rim = 1.4f * expf(-sq((sqrtf(damD) - 1.15f) / 0.25f));
  F dip = -2.4f * expf(-damD * 1.5f);
  return 1.6f + .35f * fbm(x * .08f, z * .08f) + rim + dip;
}
F farmWetness = 0.f;
V farmC(F x, F z) {
  return mix(desertC(x, z), rgb(0x5e4934), farmWetness * .50f);
}

void farm() {
  F q = progress(25, 32);
  // Smooth continuous soil wetness across Beats 25-31 (zero sudden dry/wet snaps!)
  F storm1 = s(cue[27], cue[27] + 1.5f, t) * (1.f - s(cue[28], cue[29], t));
  F storm2 = s(cue[30], cue[30] + 1.0f, t) * (1.f - s(cue[30] + 3.2f, cue[31], t));
  farmWetness = max(storm1, storm2);

  // Smooth continuous crop vitality g across Beats 25-31 (stays grounded until location changes!)
  F g = 0.36f;
  if (beat == 27) g = mix(0.36f, 0.56f, u);
  else if (beat == 28) g = mix(0.56f, 0.22f, u);
  else if (beat == 29) g = mix(0.22f, 0.16f, u);
  else if (beat == 30) g = mix(0.16f, 0.86f, s(0.f, 0.38f, u)) * (1.f - 0.82f * s(0.45f, 1.0f, u));
  else if (beat == 31) g = mix(0.15f, 0.06f, u);

  if (beat == 31) {
    haze = rgb(0xe0b688);
    skyZenith = rgb(0x4a769e);
    sunTint = rgb(0xffd28c);
    cam({6.f + u * 10.f, 12.f - u * 1.5f, -20.f + u * 10.f}, {28.f, 1.2f, 22.f}, .90f);
  } else if (beat == 29 || beat == 30) {
    cam({-16.f + u * 6.f, 4.4f, -14.f + u * 8.f}, {-4.f, 1.8f, 16.f}, .90f);
  } else {
    cam({-38.f + q * 28.f, 16.f + q * 5.f, -48.f + q * 12.f}, {4.f, 1.4f, 16.f}, .92f);
  }
  groundInf(farmH, farmC, 1, 3.2f);

  // Terrain-hugging 4m segmented plowed furrows (strictly clear of the dam rim at x=20, ZERO mid-strip clipping!)
  for (int j = 0; j < 11; j++) {
    F x = -28.f + j * 3.6f;
    for (F z0 = -14.f; z0 < 66.f; z0 += 4.f) {
      F z1 = min(66.f, z0 + 4.f);
      F y00 = farmH(x, z0) + 0.14f, y10 = farmH(x + 1.5f, z0) + 0.14f;
      F y11 = farmH(x + 1.5f, z1) + 0.14f, y01 = farmH(x, z1) + 0.14f;
      quad({x, y00, z0}, {x + 1.5f, y10, z0}, {x + 1.5f, y11, z1}, {x, y01, z1}, rgb(0x7c5032), 1);
    }
    for (int k = 0; k < 24; k++) {
      F z = -12.f + k * 3.2f;
      F yBase = farmH(x + 0.75f, z) + 0.14f;
      F h = .18f + g * .88f;
      V c = mix(rgb(0xb89a5e), rgb(0x467a3a), g);
      for (int a = -1; a <= 1; a++) {
        F sway = 0.06f * sinf(t * 2.2f + j + k * 0.7f);
        tri({x + .58f, yBase, z}, {x + .92f, yBase, z}, {x + .75f + a * .26f + sway, yBase + h, z + .14f}, c);
        tri({x + .75f, yBase, z - .16f}, {x + .75f, yBase, z + .16f}, {x + .75f + a * .20f + sway, yBase + h * 0.9f, z + a * .18f}, c * 0.92f);
      }
    }
  }

  // Continuous farm dam water across ALL beats 25-31 (fills in storm, holds, evaporates in 40C heat — NEVER vanishes!)
  F damW = -0.30f;
  if (beat == 27) damW = mix(-0.30f, 1.05f, u);
  else if (beat >= 28 && beat <= 30) damW = mix(1.05f, 0.96f, progress(28, 31));
  else if (beat == 31) damW = mix(0.96f, -0.45f, u);
  if (damW > -0.42f) {
    waterY = damW;
    land = true;
    speed = .15f;
    waterTint = rgb(0x4c6f78);
    water();
  }
  for (int j = 0; j < 10; j++) {
    F x = -46.f + hsh(j, 12) * 110.f, z = 75.f + hsh(j, 14) * 35.f;
    realTree(x, z, farmH(x, z), 5.5f + hsh(j, 3) * 3.f, j, true);
  }
  if (beat == 27 || (beat == 30 && u < .36f)) rain(.92f);
  if (beat == 25) title("Alice Springs  |  ~280 mm / year", .5f, .09f, 44);
  if (beat == 31) title("Summer Heat  |  40°C+", .5f, .09f, 46);
}

// === SCENE 6: CHANNEL COUNTRY (INFINITE HORIZON, ZERO SLAB EDGES!) ===
F braidH(F x, F z) {
  F r = 1e3;
  for (int j = -3; j <= 3; j++) {
    F a = 20.f * j + 22.f * sinf(z * .019f + j * .9f) + 8.f * sinf(z * .041f - j * 1.3f);
    r = min(r, fabsf(x - a));
  }
  return -1.8f + 3.6f * s(2.5f, 12.f, r) + 1.0f * fbm(x * .065f, z * .065f);
}
V braidC(F x, F z) { return mix(rgb(0xc69e68), rgb(0x6b7e46), s(-.4f, 2.f, braidH(x, z)) * .78f); }

void braid() {
  F q = progress(32, 37);
  F wet = beat == 17 ? 1.3f : (beat == 32 ? mix(-1.9f, 1.5f, u) : (beat == 36 ? mix(1.3f, -.9f, u) : 1.3f));
  cam({-60.f + q * 115.f, 72.f + 16.f * sinf(q * pi), -120.f + q * 54.f}, {0, 0, 25.f}, .84f);
  groundInf(braidH, braidC, 1, 5.5f);
  shrubs(braidH, 120, 180, .62f, 0);
  for (int j = 0; j < 12; j++) {
    F x = (hsh(j, 33) - .5f) * 140.f, z = (hsh(j, 39) - .5f) * 140.f;
    if (braidH(x, z) > 1.4f) realTree(x, z, braidH(x, z), 6.f + hsh(j, 4) * 3.f, j, false);
  }
  waterY = wet;
  land = true;
  speed = .85f;
  waterTint = rgb(0x5b7678);
  water();
  if (beat == 17 || beat == 32) rain(.82f, 200.f);
}

// === SCENE 7: KATI THANDA - LAKE EYRE (INFINITE HORIZON + PROPERLY FLOATING PELICANS) ===
F lakeH(F x, F z) {
  F d = sq(x / 95.f) + sq(z / 165.f) + .08f * sinf(x * .12f + z * .06f);
  return -6.f + 8.f * min(2.6f, d) + 1.0f * fbm(x * .07f, z * .05f);
}
V lakeC(F x, F z) {
  V crust = mix(rgb(0xf4efe4), rgb(0xdbd2c0), fbm(x * .18f, z * .18f));
  return mix(crust, ochre, s(-0.8f, 3.5f, lakeH(x, z)));
}

void lake() {
  F q = progress(37, 45);
  F w = beat <= 39 ? -7.5f : (beat == 40 ? mix(-6.1f, -.25f, u) : (beat <= 42 ? -.25f : (beat == 43 ? mix(-.25f, -4.5f, u) : mix(-4.5f, -7.5f, u))));
  if (beat == 41)
    cam({-22.f + u * 10.f, 7.5f, -38.f + u * 10.f}, {2.f, 0.4f, 4.f}, .90f);
  else
    cam({-100.f + q * 165.f, 92.f - 38.f * sinf(q * pi), -130.f + q * 45.f}, {0, -3.f, 15.f}, .82f);
  groundInf(lakeH, lakeC, 1, 2.5f);
  waterY = w;
  land = true;
  speed = .20f;
  waterTint = rgb(0x3c768c);
  if (w > -6.f) {
    // Pelicans stay continuously across flooded Beats 40-43 (no single-beat pop-in/out!)
    if (beat >= 40 && beat <= 43 && w > -2.8f) {
      F depart = (beat == 43) ? u : 0.f;
      if (beat == 41 || beat == 42) {
        for (int j = 0; j < 7; j++) {
          F px = -14.f + hsh(j, 3) * 30.f + sinf(t * .42f + j) * 2.2f;
          F pz = -6.f + hsh(j, 6) * 28.f + cosf(t * .36f + j) * 1.8f;
          wakes.push_back({px, pz, 0.7f, 0.7f, 2.4f, 1.1f, 0.4f, false});
          obj("pelican_stand", {px, w - 0.18f + 0.04f * sinf(t * 2.4f + j), pz}, 2.8f, hsh(j, 7) * 6.28f + 0.3f * sinf(t * .5f + j), 1.f, 0.02f * sinf(t * 2.f + j), 0.f);
        }
      }
      for (int j = 0; j < 5; j++) {
        F ang = t * 0.42f + j * 1.256f;
        F rx = 18.f + (j % 2) * 5.f + depart * 35.f, rz = 14.f + (j % 3) * 3.f + depart * 25.f;
        F alt = 7.0f + j * 0.8f + depart * 18.f + sinf(t * 1.8f + j) * 0.9f;
        obj("pelican_fly", {cosf(ang) * rx, alt, 6.f + sinf(ang) * rz}, 3.6f, -ang, 1.f, 0.16f * sinf(t * 2.2f + j), 0.08f * cosf(t * 2.2f + j));
      }
    }
    water();
  }
  if (beat == 38) title("15 m Below Sea Level", .5f, .09f, 44);
  if (beat == 37) title("Kati Thanda–Lake Eyre", .5f, .09f, 44);
}

// === SCENE 8: GREAT ARTESIAN BASIN & AMADEUS BASIN CUTAWAYS (ZERO VOID NOTCH!) ===
F basinApronH(F x, F z) {
  // Match the top surface of the cutaway block seamlessly along z = 44
  F topCut = -7.5f * expf(-sq(x / 44.f)) + 7.5f * s(18.f, 68.f, x);
  F farH = -1.2f + 2.4f * fbm(x * .02f, z * .02f);
  return mix(topCut, farH, s(42.f, 88.f, z) * s(68.f, 110.f, fabsf(x)) + s(58.f, 120.f, z) * (1.f - s(68.f, 110.f, fabsf(x))));
}
void basin() {
  bool amadeus = (beat >= 100);
  F q = amadeus ? progress(100, 103) : progress(47, 55);
  haze = rgb(0xc2ccd4);
  skyZenith = rgb(0x28568a);
  cam({-38.f + q * 58.f, 34.f - 8.f * sinf(q * pi), -104.f + q * 12.f}, {0, -10.f, 4.f}, .92f);

  // Seamless infinite desert horizon behind and beside the cutaway (zero -90m cliff tear!)
  skipCutawayBox = true;
  groundInf(basinApronH, desertC, 1, 8.0f);
  skipCutawayBox = false;

  const int n = 64;
  auto h = [&](F x, int layer) {
    if (amadeus) {
      return -layer * 5.0f - 6.0f * cosf(x * .045f) + .6f * sinf(x * .10f + layer);
    }
    return -layer * 5.2f - 7.5f * expf(-sq(x / 44.f)) + 7.5f * s(18.f, 68.f, x) + .55f * sinf(x * .08f + layer * .55f);
  };
  V layers[] = {rgb(0xb87448), rgb(0x8e5a40), rgb(0x9a9178), rgb(0x2e7ca0), rgb(0x6b4d3a), rgb(0x4d4640)};

  for (int i = 0; i < n; i++) {
    F x = -70.f + 140.f * i / n, x1 = -70.f + 140.f * (i + 1) / n;
    for (int k = 0; k < 6; k++) {
      F y0 = h(x, k), y1 = h(x1, k), b0 = h(x, k + 1), b1 = h(x1, k + 1);
      quad({x, y0, -14}, {x1, y1, -14}, {x1, b1, -14}, {x, b0, -14}, layers[k], k == 3 ? 3 : 1);
      quad({x, y0, 44}, {x1, y1, 44}, {x1, b1, 44}, {x, b0, 44}, layers[k], 1);
      if (k == 5) { b0 = -58.f; b1 = -58.f; }
      if (k == 0) quad({x, y0, -14}, {x1, y1, -14}, {x1, y1, 56}, {x, y0, 56}, mix(red, ochre, .45f), 1);
      if (i == 0) quad({x, y0, -14}, {x, y0, 44}, {x, b0, 44}, {x, b0, -14}, layers[k], 1);
      if (i == n - 1) quad({x1, y1, -14}, {x1, b1, -14}, {x1, b1, 44}, {x1, y1, 44}, layers[k], 1);
    }
  }
  for (int j = 0; j < 8; j++) {
    F x = -54.f + j * 15.f + (hsh(j, 9) - .5f) * 9.f;
    F zt = 4.f + hsh(j, 11) * 32.f;
    realTree(x, zt, h(x, 0), 5.5f + hsh(j, 3) * 2.5f, j, j % 2 == 0);
  }
  if (beat == 51 || beat == 52) title("Confined Sandstone Aquifer", .50f, .085f, 38);
  if (beat == 54) title("Groundwater Age  |  Up to 2 Million Years", .50f, .085f, 38);
  if (amadeus) title("Amadeus Basin  |  Ancient Underground Reserves", .50f, .085f, 38);
  // Glowing aquifer Darcy flow streamlines
  if (beat >= 51 || amadeus) {
    for (int j = 0; j < 20; j++) {
      F a = fmodf(j / 20.f + t * .035f, 1.f), x = 66.f - 132.f * a, y = h(x, 3) - 2.4f;
      oval({x, y, -14.6f}, {1.2f, .46f, .35f}, rgb(0x7ae2f8), 4, 7);
    }
  }
  // Real steel drill derrick + pressurized artesian bore fountain!
  if (beat >= 52 && !amadeus) {
    F x = -16.f, y = h(x, 0);
    // Steel lattice derrick
    for (int s1 : {-1, 1}) for (int s2 : {-1, 1})
      tube({x + s1 * 1.8f, y, -6.f + s2 * 1.8f}, {x + s1 * 0.4f, y + 10.f, -6.f + s2 * 0.4f}, .14f, steelC, 2, 5);
    tube({x, h(x, 4) + .6f, -6.f}, {x, y + 7.2f, -6.f}, .75f, steelC, 2, 10);
    tube({x, h(x, 4) + .8f, -5.95f}, {x, y + 7.3f, -5.95f}, .40f, rgb(0x6ad6f4), -1, 8);
    for (int j = 0; j < 12; j++) {
      F f = fmodf(j / 12.f + t * .90f, 1.f);
      F ang = j * 2.1f;
      oval({x + cosf(ang) * f * 2.8f, y + 7.3f + 5.2f * f - 4.6f * f * f, -6.f + sinf(ang) * f * 2.8f}, {.34f, .34f, .34f}, rgb(0x9ce8fa), 4, 6);
    }
  }
}

// === SCENE 9: POROUS SANDSTONE (DARK ROCK MATRIX CUTAWAY, NOT FLOATING BALLS!) ===
void pore() {
  darkBg = true;
  darkBgCol = rgb(0x14222c); // Deep saturated interstitial water backdrop
  cam({16.f - 8.f * u, 14.f, -26.f}, {0, 0, 0}, .96f);
  // Tightly packed interlocking rock-textured quartz grains filling the entire frame!
  quad({-32.f, -2.2f, -32.f}, {32.f, -2.2f, -32.f}, {32.f, -2.2f, 32.f}, {-32.f, -2.2f, 32.f}, rgb(0x4a3628), 3);
  for (int ix = -6; ix <= 6; ix++) {
    for (int iz = -6; iz <= 6; iz++) {
      int j = (ix + 6) * 13 + (iz + 6);
      F ox = (hsh(j, 4) - .5f) * 0.9f, oz = (hsh(j, 5) - .5f) * 0.9f;
      V p{ix * 2.85f + ox, (hsh(j, 8) - .5f) * 1.4f, iz * 2.85f + oz};
      oval(p, {1.35f + hsh(j, 2) * .35f, 1.15f + hsh(j, 3) * .3f, 1.35f + hsh(j, 6) * .35f},
           mix(rgb(0xa87648), rgb(0xd8b482), hsh(j, 9)), 6, 10, 3);
    }
  }
  // Continuous glowing cyan water filaments winding through narrow connected pore throats!
  for (int k = -4; k <= 4; k++) {
    for (int j = 0; j < 28; j++) {
      F f0 = j / 28.f, f1 = (j + 1) / 28.f;
      auto wp = [&](F f) {
        F x = -18.f + 36.f * f;
        F z = k * 2.85f + 1.42f + 0.55f * sinf(x * 1.1f + k * 1.7f);
        return V{x, 0.75f + 0.3f * cosf(x * 0.9f + k), z};
      };
      V A = proj(wp(f0)), B = proj(wp(f1));
      if (min(A.z, B.z) < 0.5f) continue;
      F pulse = 0.4f + 0.6f * powf(0.5f + 0.5f * sinf(f0 * 16.f - t * 3.5f + k), 2.f);
      cairo_set_source_rgba(cr, 0.42, 0.86, 0.98, 0.35f + 0.55f * pulse);
      cairo_set_line_width(cr, (3.2f + 2.2f * pulse) * W / 854.f);
      cairo_move_to(cr, A.x, A.y);
      cairo_line_to(cr, B.x, B.y);
      cairo_stroke(cr);
    }
  }
  title("Porous Sandstone  |  Microscopic Pore Channels", .50f, .085f, 38);
}

// === SCENE 10: FOUR DISTINCT ABORIGINAL WATER KNOWLEDGE SCENES (NO 30s DEAD RIVER!) ===
F moundSpringH(F x, F z) {
  F r = sqrtf(x * x + z * z);
  // Real RAISED travertine dome (+3.9m above desert) with a shallow brim-full crest pool!
  F dome = 3.9f * expf(-sq(r / 17.5f));
  F pool = -1.65f * expf(-sq(r / 6.2f));
  return 1.15f + dome + pool + 0.55f * fbm(x * .035f, z * .035f);
}
V moundSpringC(F x, F z) {
  F r = sqrtf(x * x + z * z);
  V travertine = mix(rgb(0xdccfb4), rgb(0x4a763c), s(5.5f, 11.f, r) * s(19.f, 11.f, r));
  return mix(travertine, desertC(x, z), s(15.f, 25.f, r));
}

F gorgeCX(F z) { return 16.f * sinf(z * 0.022f) + 6.f * cosf(z * 0.011f); }
F gorgeH(F x, F z) {
  F w = 10.f + 2.5f * sinf(z * .04f);
  F d = fabsf(x - gorgeCX(z));
  return -2.0f + 28.f * s(w, w + 15.f, d) + 2.2f * fbm(x * .05f, z * .05f);
}
V gorgeC(F x, F z) {
  F d = fabsf(x - gorgeCX(z));
  return mix(rgb(0xd4aa7c), rgb(0x9a4228), s(6.f, 18.f, d));
}

void aboriginalWater() {
  if (beat == 53) {
    // Raised Natural Artesian Mound Spring with glistening crest pool!
    cam({-26.f + u * 16.f, 11.5f, -32.f + u * 10.f}, {0, 3.6f, 0}, .92f);
    groundInf(moundSpringH, moundSpringC, 1, 1.4f);
    for (int j = 0; j < 10; j++) {
      F ang = j * 0.628f + 0.2f, rad = 13.f + hsh(j, 3) * 14.f;
      F x = cosf(ang) * rad, z = sinf(ang) * rad;
      if (x < -2.f && z < -2.f) continue;
      realTree(x, z, moundSpringH(x, z), 5.5f + hsh(j, 4) * 3.f, j, j % 2 == 0);
    }
    // Contained brim-full crest pool strictly inside the raised mound (waterMinX/MaxX keeps outer desert 100% dry!)
    waterY = 4.15f; land = false; waterMaxRad = 6.8f; speed = .06f; waterTint = rgb(0x288ca4); water();
  } else if (beat == 55) {
    // Curved MacDonnell Ranges Rockhole Gorge (trees strictly on dry ledges, zero V-pinch!)
    F gz = -30.f + u * 14.f;
    cam({gorgeCX(gz) - 2.f + u * 4.f, 7.0f, gz}, {gorgeCX(gz + 44.f), 1.5f, gz + 44.f}, .92f);
    groundInf(gorgeH, gorgeC, 3, 2.0f);
    for (int j = 0; j < 6; j++) {
      F z = 0.f + j * 16.f;
      F side = (j % 2 ? 1.f : -1.f);
      F x = gorgeCX(z) + side * (10.2f + hsh(j, 2) * 1.4f);
      realTree(x, z, gorgeH(x, z) - 0.55f, 6.2f, j, false);
    }
    waterY = -0.85f; land = true; speed = .04f; waterTint = rgb(0x226a7c); water();
  } else if (beat == 56) {
    // Traditional trade route travelers crossing red ridge country
    cam({-24.f + u * 16.f, 6.5f, -24.f + u * 14.f}, {4.f, 2.f, 10.f}, .94f);
    groundInf(plainH, desertC, 1, 5.0f);
    shrubs(plainH, 160, 180, .25f, 0);
    for (int j = 0; j < 10; j++) {
      F x = (hsh(j, 21) - .5f) * 110.f, z = 10.f + hsh(j, 22) * 90.f;
      realTree(x, z, plainH(x, z), 6.f + hsh(j, 23) * 3.f, j, true);
    }
    for (int j = 0; j < 5; j++) {
      F z = -4.f + u * 14.f + j * 2.8f, x = -2.f + sinf(z * .08f) * 3.f + (j % 2) * 1.4f;
      runner({x, plainH(x, z), z}, t * 4.5f + j * 1.2f, rgb(0x8a583c));
    }
  } else if (beat == 57 || beat == 58) {
    // Dry Riverbed Cutaway seamlessly embedded into surrounding desert!
    cam({-26.f + u * 22.f, 14.f, -46.f + u * 6.f}, {0, -3.f, 0}, .92f);
    skipCutawayBox = true;
    groundInf(plainH, desertC, 1, 6.0f);
    skipCutawayBox = false;
    // Dry sandy channel top + subsurface saturated blue alluvial lens spanning full cutaway width
    for (int i = 0; i < 48; i++) {
      F x = -70.f + 140.f * i / 48.f, x1 = -70.f + 140.f * (i + 1) / 48.f;
      F dip0 = 1.2f - 4.2f * expf(-sq(x / 20.f)), dip1 = 1.2f - 4.2f * expf(-sq(x1 / 20.f));
      quad({x, dip0, -10}, {x1, dip1, -10}, {x1, dip1 - 2.4f, -10}, {x, dip0 - 2.4f, -10}, rgb(0xdcb080), 1);
      F back0 = plainH(x, 56.f), back1 = plainH(x1, 56.f);
      quad({x, dip0, -10}, {x1, dip1, -10}, {x1, back1, 56}, {x, back0, 56}, mix(rgb(0xe0b688), desertC(x, 12.f), s(18.f, 34.f, fabsf(x))), 1);
      F wTop0 = dip0 - 2.4f, wTop1 = dip1 - 2.4f;
      F wBot0 = -10.f, wBot1 = -10.f;
      V subCol = (fabsf(x) < 22.f) ? rgb(0x287ea0) : rgb(0x885c42);
      quad({x, wTop0, -10}, {x1, wTop1, -10}, {x1, wBot1, -10}, {x, wBot0, -10}, subCol, 3);
      quad({x, wBot0, -10}, {x1, wBot1, -10}, {x1, -38.f, -10}, {x, -38.f, -10}, rgb(0x5a4638), 1);
    }
    for (int k = 0; k < 3; k++) {
      F yL = -6.0f - k * 1.3f;
      for (int j = 0; j < 20; j++) {
        F f0 = j / 20.f, f1 = (j + 1) / 20.f;
        V A = proj({-18.f + 36.f * f0, yL + 0.25f * sinf(f0 * 12.f + k), -10.4f});
        V B = proj({-18.f + 36.f * f1, yL + 0.25f * sinf(f1 * 12.f + k), -10.4f});
        if (min(A.z, B.z) < 0.5f) continue;
        F p = 0.35f + 0.65f * powf(0.5f + 0.5f * sinf(f0 * 14.f - t * 3.0f + k), 2.f);
        cairo_set_source_rgba(cr, 0.45, 0.88, 1.0, 0.35 + 0.55 * p);
        cairo_set_line_width(cr, 2.8f * W / 854.f);
        cairo_move_to(cr, A.x, A.y); cairo_line_to(cr, B.x, B.y); cairo_stroke(cr);
      }
    }
    realTree(-26.f, 8.f, 0.f, 8.f, 1, false);
    realTree(26.f, 10.f, 0.f, 7.5f, 2, true);
  } else {
    // Closing Todd River waterhole (beat 103-104a)
    F q = progress(103, 105);
    cam({-12.f + q * 8.f, 10.f, -44.f + q * 14.f}, {3.f, 0, 14.f}, .92f);
    groundInf(toddH, toddC, 1, 5.0f);
    for (int j = 0; j < 12; j++) {
      F z = -42.f + j * 11.f, x = riverX(z) + (j % 2 ? 1.f : -1.f) * (riverW(z) + 6.5f);
      realTree(x, z, toddH(x, z), 8.f + hsh(j, 1) * 4.f, j, j % 2 == 0);
    }
    waterY = -1.45f; land = true; speed = .12f; waterTint = rgb(0x3a7688); water();
  }
}

// === SCENE 11: CATTLE STATION & SPINNING WINDMILL + SHEEP WOOL ERA ===
F ranchGreen = 0.26f;
V ranchC(F x, F z) { return mix(desertC(x, z), greenC(x, z), ranchGreen); }

void ranch() {
  F q = beat < 10 ? u : progress(59, 67);
  // Smooth continuous grass transition across Beats 59-66 (ZERO mid-beat grass pop/vanish!)
  if (beat == 62) ranchGreen = mix(0.26f, 0.90f, ease(u));
  else if (beat == 63) ranchGreen = mix(0.90f, 0.22f, ease(u));
  else if (beat == 64) ranchGreen = 0.22f;
  else if (beat == 65) ranchGreen = mix(0.22f, 0.05f, ease(u));
  else if (beat == 66) ranchGreen = 0.05f;
  else ranchGreen = 0.26f;
  F g = ranchGreen;

  if (beat == 59)
    cam({-28.f + u * 8.f, 6.8f, -6.f + u * 8.f}, {-12.f, 5.8f, 15.f}, .92f);
  else if (beat == 62 || beat == 63 || beat == 65 || beat == 83)
    cam({-12.f + u * 7.f, 4.6f, -14.f + u * 6.f}, {5.f, 1.6f, 10.f}, .94f);
  else if (beat == 64 || beat == 60 || beat == 5)
    cam({-52.f + u * 18.f, 34.f, -54.f + u * 14.f}, {2.f, 1.f, 12.f}, .86f);
  else if (beat == 66)
    cam({8.f + u * 6.f, 8.5f, -10.f + u * 6.f}, {30.f, 3.f, 20.f}, .90f);
  else
    cam({-38.f + q * 30.f, 14.f, -54.f + q * 18.f}, {0, 2.f, 10.f}, .88f);

  groundInf(plainH, ranchC, 1, 4.5f);
  shrubs(plainH, 240, 210, g, 0);
  for (int j = 0; j < 12; j++) {
    F x = (hsh(j, 8) - .5f) * 140.f, z = 24.f + hsh(j, 13) * 95.f;
    realTree(x, z, plainH(x, z), 6.f + 4.f * hsh(j, 4), j, j % 2 == 0);
  }
  F px = -14.f, pz = 15.f;
  drawSpinningWindmill({px, plainH(px, pz) - 0.1f, pz}, 12.f, 0.35f);
  obj("tanks", {-5.f, plainH(-5.f, 18.f) - 0.08f, 18.f}, 9.5f, 0.2f);

  // Continuous livestock presence (zero sudden herd pop-in/out across beats!)
  int count = (beat == 83) ? 16 : 10;
  for (int j = 0; j < count; j++) {
    F x = -8.f + hsh(j, 31) * 28.f, z = -2.f + hsh(j, 22) * 26.f;
    F dx = 0.8f * sinf(t * .38f + j), dz = 0.5f * cosf(t * .30f + j);
    F gx = x + dx, gz = z + dz;
    F y = plainH(gx, gz);
    F graze = 0.08f * sinf(t * 2.2f + j * 1.9f);
    shadow(gx, gz, 1.5f, .38f);
    if (beat == 83) {
      obj("sheep", {gx, y, gz}, 1.9f, 1.2f + hsh(j, 21) * 4.f + 0.15f * sinf(t * .7f + j), 1.f, 0.03f * sinf(t * 3.f + j), graze);
    } else {
      obj("cow", {gx, y, gz}, 2.6f, 1.4f + hsh(j, 21) * 2.5f + 0.12f * sinf(t * .5f + j), 1.f, 0.02f * sinf(t * 2.4f + j), graze);
    }
  }
  for (int j = -6; j <= 6; j++) {
    F x = j * 12.f, z = 48.f;
    tube({x, plainH(x, z), z}, {x, plainH(x, z) + 1.5f, z}, .11f, iron, 1);
  }
  for (int i = 0; i < 3; i++)
    tube({-72.f, plainH(-72.f, 48.f) + .4f + i * .45f, 48.f}, {72.f, plainH(72.f, 48.f) + .4f + i * .45f, 48.f}, .035f, steelC, -1, 5);
  // Homestead continuously present across all ranch beats (never pops in only at beat 66!)
  if (beat != 83) {
    shadow(30.f, 20.f, 11.f, 0.45f);
    obj("farmhouse", {30.f, plainH(30.f, 20.f) - 0.08f, 20.f}, 16.5f, -2.10f);
    obj("barn", {48.f, plainH(48.f, 32.f) - 0.08f, 32.f}, 15.0f, -0.45f);
    car({20.f, plainH(20.f, 14.f), 14.f}, 0.5f, rgb(0xd4d6d0), true);
  }
}

F roadH(F x, F z) { return mix(2.9f, plainH(x, z), s(4.f, 14.f, fabsf(x))); }
void highway() {
  cam({8.f, 9.5f, -28.f + u * 14.f}, {0, 1.2f, 88.f}, .88f);
  groundInf(roadH, desertC, 1, 5.0f);
  road(0, 140.f, 620.f, 7.2f, roadH, false);
  car({-1.7f, 3.02f, -4.f + u * 48.f}, 0, rgb(0xd4d6d0), true);
  car({1.7f, 3.02f, 92.f - u * 54.f}, pi, rgb(0x5a6e7c), false);
  shrubs(plainH, 220, 280, .1f, 0);
  for (int i = 0; i < 14; i++) {
    F z = i * 24.f - 50.f, x = (i % 2 ? 1.f : -1.f) * (22.f + hsh(i, 7) * 26.f);
    realTree(x, z, plainH(x, z), 5.5f + hsh(i, 3) * 4.f, i, true);
  }
}

// === SCENE 12: OPEN-PIT IRON ORE MINE & REALISTIC FIFO CAMP ===
F mineH(F x, F z) {
  if (x > 58.f) return 2.0f + 0.18f * fbm(x * .03f, z * .03f); // Crisp flat plateau for FIFO camp & airstrip!
  F d = sqrtf(sq(x / 64.f) + sq(z / 76.f));
  F b = d * 7.f, f = floorf(b), r = b - f;
  return -28.f + min(1.f, (f + s(.84f, .96f, r)) / 7.f) * 30.f + 0.15f * fbm(x * .08f, z * .08f);
}
V mineC(F x, F z) {
  F d = sqrtf(sq(x / 64.f) + sq(z / 76.f));
  F band = 0.5f + 0.5f * sinf(d * 42.f);
  return mix(rgb(0x7c3422), rgb(0xc4723e), 0.35f * band + 0.65f * fbm(x * .06f, z * .06f));
}

void mine() {
  F q = progress(67, 71);
  if (beat == 68)
    cam({-54.f + u * 12.f, 14.f, -44.f + u * 10.f}, {-8.f, -10.f, 0.f}, .88f);
  else if (beat == 70)
    cam({60.f + u * 14.f, 24.f, -66.f + u * 10.f}, {114.f, 3.0f, 4.f}, .86f);
  else
    cam({-112.f + q * 92.f, 62.f - 22.f * q, -114.f + q * 38.f}, {0, -10.f, 6.f}, .84f);

  groundInf(mineH, mineC, 1, 3.5f);
  // Haul trucks driving cleanly on flat terraced iron-ore benches
  for (int j = 0; j < 4; j++) {
    F ang = 0.5f + j * 1.45f + t * 0.08f;
    F rad = 22.f + j * 11.f;
    F x = cosf(ang) * rad, z = sinf(ang) * rad;
    F y = mineH(x, z);
    shadow(x, z, 6.5f);
    obj("truck", {x, y + .10f, z}, 11.5f, -ang, 1.f, 0.01f * sinf(t * 7.f + j), 0.f);
    dustPuff({x - sinf(ang) * 5.f, y + 1.4f, z + cosf(ang) * 5.f}, 2.4f, 0.22f);
  }
  // Authentic industrial FIFO Mining Camp & Charter Airstrip (always present on plateau — ZERO farmhouses/barns!)
  road(106.f, 40.f, 520.f, 7.0f, mineH, true);
  // Industrial mine workshops, operations hangars, fuel/water tank farms & parked fleet vehicles
  obj("barn", {84.f, mineH(84.f, -14.f) - 0.1f, -14.f}, 16.5f, 0.f);
  obj("barn", {84.f, mineH(84.f, 12.f) - 0.1f, 12.f}, 16.5f, 0.f);
  obj("barn", {122.f, mineH(122.f, 22.f) - 0.1f, 22.f}, 18.0f, pi * 0.5f);
  obj("tanks", {86.f, mineH(86.f, 36.f) - 0.08f, 36.f}, 22.f, 0.2f);
  obj("chemtank", {122.f, mineH(122.f, -12.f) - 0.08f, -12.f}, 10.5f, 0.f);
  obj("truck", {76.f, mineH(76.f, -34.f) + 0.05f, -34.f}, 11.f, 0.45f);
  for (int c = 0; c < 4; c++) {
    F cx = 98.f + c * 4.8f, cz = 14.f;
    car({cx, mineH(cx, cz) + 0.08f, cz}, 0.f, rgb(0xededeb), (c % 2 == 0));
  }
  runway(156.f, 20.f, 460.f, 14.f, mineH, true);
  charterPlane({156.f, mineH(156.f, 4.f) + 0.14f, 4.f}, 0.f, false);
  charterPlane({140.f, mineH(140.f, -24.f) + 0.14f, -24.f}, -0.35f, true);
}

// === SCENE 13: 1890s WESTERN AUSTRALIAN GOLDFIELDS (RED DIRT STREET, TENTS & SHANTIES!) ===
void goldtown() {
  F q = progress(74, 78);
  cam({-38.f + q * 22.f, 12.f + q * 6.f, -54.f + q * 20.f}, {4.f, 2.5f, 16.f}, .90f);
  groundInf(plainH, desertC, 1, 5.0f);
  // Terrain-following 500m red-dirt frontier track (never cuts off!)
  road(0, 60.f, 520.f, 9.5f, plainH, true);
  // Organically staggered 1890s Explorer Tents & weathered frontier timber buildings (ZERO primitive boxes/houses!)
  for (int j = 0; j < 10; j++) {
    F side = (j % 2) ? 1.f : -1.f;
    F x = side * (11.5f + hsh(j, 1) * 9.5f), z = -22.f + (j / 2) * 18.f + (hsh(j, 4) - .5f) * 8.f;
    if (j % 3 != 1) {
      F sc = 6.2f + hsh(j, 8) * 2.4f;
      tent({x, plainH(x, z) - 0.05f, z}, sc, sc * 1.1f, 3.4f, side * 1.35f + (hsh(j, 7) - .5f) * 0.85f);
    } else {
      shadow(x, z, 7.2f, 0.44f);
      obj("barn", {x, plainH(x, z) - 0.08f, z}, 12.2f + hsh(j, 3) * 2.5f, side * 1.55f + (hsh(j, 9) - .5f) * 0.35f);
    }
  }
  // Wooden mine poppet headframe + weathered steam boiler barn (ZERO primitive box!)
  F mx = 30.f, mz = 18.f, my = plainH(mx, mz);
  for (int s1 : {-1, 1}) for (int s2 : {-1, 1})
    tube({mx + s1 * 2.5f, my, mz + s2 * 2.5f}, {mx + s1 * 0.6f, my + 14.f, mz + s2 * 0.6f}, .22f, rgb(0x6e4e38), 1, 5);
  obj("barn", {mx + 10.f, my - 0.08f, mz}, 13.5f, 0.2f);
  tube({mx + 10.f, my + 5.5f, mz}, {mx + 10.f, my + 19.f, mz}, 0.95f, rgb(0x684232), 1);
  for (int j = 0; j < 7; j++) {
    F y = my + 19.f + fmodf(t * 3.5f + j * 2.2f, 15.f);
    cloud({mx + 10.f + (y - my - 19.f) * .35f, y, mz}, 2.6f, 1.5f, .54f);
  }
  for (int j = 0; j < 7; j++) {
    F x = -4.5f + j * 1.6f, z = -2.f + j * 4.5f + u * 6.f;
    runner({x, plainH(x, z), z}, t * 4.5f + j, rgb(j % 2 ? 0x8e7c66 : 0x5c6872));
  }
}

// === SCENE 14: 1903 GOLDFIELDS PIPELINE vs MODERN DESALINATION PIPELINE ===
void pipeline() {
  bool modern = (beat == 94);
  F q = modern ? u : progress(77, 82);
  cam({-28.f + q * 18.f, 11.f + q * 8.f, -38.f + q * 40.f}, {2.f, 3.f, 32.f + q * 22.f}, .90f);
  groundInf(plainH, desertC, 1, 5.5f);
  for (int j = -6; j < 20; j++) {
    F z = j * 13.f, z2 = z + 13.f;
    F y = plainH(0, z) + 1.85f, y2 = plainH(0, z2) + 1.85f;
    V pipeC = modern ? rgb(0xa8b4bc) : rgb(0x747872);
    tube({0, y, z}, {0, y2, z2}, .72f, pipeC, 2, 12);
    if (modern) tube({2.2f, y, z}, {2.2f, y2, z2}, .72f, pipeC, 2, 12);
    tube({0, y - .03f, z + .04f}, {0, y + .03f, z + .24f}, .80f, rgb(0x525856), 2, 12);
    box({modern ? 1.1f : 0.f, plainH(0, z) + .55f, z}, {modern ? 4.2f : 1.8f, 1.1f, 1.2f}, rgb(0xa6a096), 0);
  }
  if (!modern) {
    shadow(18.f, 36.f, 12.f, 0.44f);
    obj("barn", {18.f, plainH(18.f, 36.f) - 0.08f, 36.f}, 21.f, 0.15f);
    tube({18.f, 6.f, 36.f}, {18.f, 20.f, 36.f}, 1.15f, rgb(0x764c38), 1);
    for (int j = 0; j < 6; j++) {
      F y = 20.f + fmodf(t * 3.f + j * 2.5f, 15.f);
      cloud({18.f + (y - 20.f) * .25f, y, 36.f}, 2.4f, 1.4f, .46f);
    }
  } else {
    // Modern electric booster station + real textured industrial storage tanks + solar array
    obj("tanks", {22.f, plainH(22.f, 36.f) - 0.05f, 36.f}, 24.f, 0.25f);
    obj("chemtank", {12.f, plainH(12.f, 22.f) - 0.05f, 22.f}, 9.5f, 0.f);
    for (int s0 = 0; s0 < 4; s0++)
      boxRot({20.f + (s0 - 1.5f) * 5.f, plainH(20.f, 12.f) + 1.4f, 12.f}, {4.2f, 0.18f, 6.f}, rgb(0x224066), 2, 0.42f);
  }
  for (int j = 0; j < 14; j++) {
    F x = (hsh(j, 2) - .5f) * 140.f, z = (hsh(j, 3) - .5f) * 180.f;
    if (fabsf(x) > 12.f) realTree(x, z, plainH(x, z), 5.5f + 2.5f * hsh(j, 6), j, j % 2 == 0);
  }
}

// === SCENE 15: STEAM LOCOMOTIVE + FLATBED RAILCARS WITH SPINNING WHEELS & WOOL BALES! ===
F railH(F x, F z) {
  if (beat == 99) {
    // Heavitree Gap canyon walls flanking the 1929 Alice Springs railway!
    F wall = 30.f * s(14.f, 42.f, fabsf(x)) * expf(-sq((z - 35.f) / 48.f));
    return mix(3.5f, plainH(x, z) + wall, s(2.4f, 8.5f, fabsf(x)));
  }
  return mix(3.5f, plainH(x, z), s(2.4f, 8.5f, fabsf(x)));
}

void trainScene() {
  F q = u;
  F z = -8.f + q * 38.f;
  cam({-28.f + q * 12.f, 8.8f + q * 2.0f, z - 26.f}, {0, 4.6f, z - 7.f}, .90f);
  groundInf(railH, desertC, 1, 5.0f);
  for (int j = -16; j < 84; j++) {
    F tz = j * 2.1f;
    box({0, 3.60f, tz}, {2.8f, .18f, .32f}, rgb(0x6e5a44), 1);
  }
  for (F x : {-.76f, .76f})
    for (F tz = -36; tz < 180; tz += 8)
      tube({x, 3.78f, tz}, {x, 3.78f, tz + 8.f}, .07f, steelC, 2, 6);

  F bounce = 0.04f * sinf(t * 16.f);
  F wheelSpin = z * 1.45f; // True kinematic wheel rotation locked to forward distance!
  shadow(0, z, 6.f);
  obj("train", {0, 3.80f + bounce, z}, 16.f, 0.f);

  // Real flatbed railcars with SPINNING wheels & bound cream-brown wool bales!
  F wheelZ[4] = {-0.3522f, -0.2646f, 0.2647f, 0.3522f};
  for (int j = 1; j <= 3; j++) {
    F a = z - j * 14.8f;
    F cb = 0.035f * sinf(t * 16.f + j * 1.4f);
    F rcScale = 13.5f;
    shadow(0, a, 5.f);
    obj("railcar_body", {0, 3.82f + cb, a}, rcScale, 0.f, 1.f, 0.01f * sinf(t * 14.f + j), 0.f);
    for (int w = 0; w < 4; w++) {
      // Spin each wheelset around X-axis (roll param in obj rotates Y-Z plane = exact axle spin!)
      obj("railcar_wheel", {0, 3.82f + cb + 0.0292f * rcScale, a + wheelZ[w] * rcScale}, rcScale, 0.f, 1.f, wheelSpin, 0.f);
    }
    // Tied cream-tan wool bales stacked in two rows with dark iron strapping
    for (int k = -2; k <= 2; k++) {
      for (int s0 : {-1, 1}) {
        V bp = {s0 * 0.62f, 5.25f + cb, a + k * 1.95f};
        box(bp, {1.05f, 1.15f, 1.65f}, mix(rgb(0xe2d4b8), rgb(0xcab692), hsh(j * 10 + k, s0 + 2)), 1);
        box(bp, {1.09f, 0.08f, 1.69f}, rgb(0x4a3d30), 1);
      }
    }
  }
  for (int j = 0; j < 10; j++) {
    F age = fmodf(t * .75f + j * .10f, 1.f);
    cloud({0.f, 8.0f + age * 7.5f, z - 4.5f - age * 16.f}, .9f + age * 2.4f, .8f + age * 1.2f, .58f);
  }
  for (int i = 0; i < 12; i++) {
    F x = 18.f + hsh(i, 7) * 45.f, z0 = -20.f + i * 14.f;
    realTree(x, z0, railH(x, z0), 6.5f, i, i % 2 == 0);
  }
  if (beat == 99) title("1929  |  Railway Reaches Alice Springs", .5f, .09f, 42);
}

// === SCENE 16: COASTAL CITIES, PORT & DEDICATED PERTH DESALINATION PLANT (INFINITE HORIZON!) ===
F coastH(F x, F z) { return -4.f + 6.f * s(-12.f, 8.f, x) + .45f * fbm(x * .09f, z * .09f); }
V coastC(F x, F z) { return mix(rgb(0x9a8c6d), rgb(0x5a7250), s(0, 18.f, x)); }

void city(bool historic = false, bool desal = false) {
  F q = u;
  haze = rgb(0xbfd0dc);
  skyZenith = rgb(0x26548a);
  if (desal) {
    cam({-48.f + q * 20.f, 22.f + q * 4.f, -44.f + q * 16.f}, {16.f, 4.f, 12.f}, .86f);
  } else if (beat == 87 || beat == 91) {
    // Elevated skyline sweep looking down the CBD towers toward the harbor!
    cam({122.f - q * 24.f, 52.f - q * 8.f, -96.f + q * 34.f}, {34.f, 14.f, 4.f}, .84f);
  } else if (beat == 92) {
    // Low harbor waterfront hero shot across the bulk carriers & skyline!
    cam({-64.f + q * 16.f, 18.f + q * 6.f, 68.f - q * 30.f}, {38.f, 16.f, -8.f}, .84f);
  } else {
    cam({-78.f + q * 32.f, 38.f + q * 18.f, -90.f + q * 26.f}, {30.f, 7.f, 6.f}, .80f);
  }
  groundInf(coastH, coastC, 1, 6.0f);
  waterY = -.5f;
  land = true;
  speed = .18f;
  waterTint = rgb(0x265c78);
  water();

  if (desal) {
    // Front-and-center Perth Seawater Desalination Facility right on the shoreline!
    box({18.f, 1.5f, 12.f}, {34.f, 2.6f, 86.f}, rgb(0xb4b2aa), 0); // concrete pad
    // Twin submerged seawater intake pipes reaching out into the Indian Ocean
    for (int i = 0; i < 3; i++)
      tube({-34.f, -1.6f, 2.f + i * 5.f}, {16.f, 3.6f, 2.f + i * 5.f}, .85f, rgb(0x3a82a4), 2, 12);
    // Real textured Reverse-Osmosis processing facility
    obj("modern_office", {28.f, 2.75f, 10.f}, 24.f, -pi * 0.5f);
    // Real UV-textured industrial potable water storage tanks + chemical treatment vessels!
    obj("tanks", {10.f, 2.75f, -12.f}, 28.f, 0.f);
    obj("tanks", {10.f, 2.75f, 24.f}, 26.f, pi * 0.5f);
    obj("chemtank", {24.f, 2.75f, -20.f}, 11.f, 0.3f);
    obj("chemtank", {24.f, 2.75f, 38.f}, 11.f, -0.2f);
    return;
  }

  // Port quay + cranes + bulk carriers
  box({6.f, 1.2f, 0}, {15.f, 2.4f, 190.f}, rgb(0xa3a097), 0);
  for (int j = 0; j < 3; j++) {
    F z = -51.f + j * 53.f;
    box({-6.f, .8f, z}, {28.f, 2.8f, 9.5f}, rgb(0x938b7e), 0);
    if (!historic) {
      wakes.push_back({-14.f, z + 11.f, 0.f, 1.f, 36.f, 8.f, 0.2f, false});
      obj("bulk", {-14.f, -1.1f + 0.08f * sinf(t * 1.1f + j), z + 11.f}, 45.f, pi / 2);
      F x = 2.f;
      V c = rgb(0xd88c32);
      for (int a : {-1, 1}) tube({x + a * 3.f, 2.5f, z}, {x + a * 3.f, 19.f, z}, .48f, c, 2, 6);
      tube({x - 3.f, 19.f, z}, {x + 3.f, 19.f, z}, .58f, c, 2);
      tube({x, 19.f, z}, {-16.f, 19.f, z}, .40f, c, 2);
      tube({-12.f, 19.f, z}, {-12.f, 7.5f, z}, .06f, steelC, -1, 4);
      V contCols[3] = {rgb(0xa43a32), rgb(0x2d5e82), rgb(0xc88a34)};
      for (int k = 0; k < 3; k++) box({10.f, 3.3f + (k == 2 ? 1.8f : 0.f), z + (k - 1) * 5.f}, {2.6f, 1.8f, 4.4f}, contCols[(j + k) % 3], 2);
    }
  }
  if (historic) {
    for (int i = 0; i < 6; i++)
      for (int j = 0; j < 7; j++) {
        F x = 26.f + i * 20.f + (hsh(i, j) - .5f) * 5.f;
        F z = -66.f + j * 21.f + (hsh(j, i) - .5f) * 5.f;
        if ((i + j) % 3 == 0) {
          obj("barn", {x, coastH(x, z) - 0.1f, z}, 12.f + 3.f * hsh(i, j), (hsh(i, j + 9) - .5f) * 0.4f);
        } else {
          obj("farmhouse", {x, coastH(x, z) - 0.1f, z}, 13.f + 3.f * hsh(i, j), -1.6f + (hsh(i, j + 9) - .5f) * 0.4f);
        }
      }
  } else {
    // Paved coastal CBD avenues & cross-streets so skyscrapers sit on a real city grid!
    for (int av = 0; av < 5; av++) road(42.f + av * 26.f, 0.f, 220.f, 6.2f, coastH, false);
    // Organic coastal CBD skyline built from full UV-textured 3D skyscrapers & modern office towers (zero pink roofs!)
    const char* bldgs[3] = {"skyscraper", "modern_office", "highrise"};
    for (int i = 0; i < 5; i++)
      for (int j = 0; j < 6; j++) {
        F x = 30.f + i * 26.f + (hsh(i, j) - .5f) * 9.f;
        F z = -66.f + j * 26.f + (hsh(j, i + 4) - .5f) * 9.f;
        int kind = (i * 2 + j) % 3;
        F sc = (kind == 0 ? 34.f : (kind == 1 ? 26.f : 22.f)) * (0.75f + 0.55f * hsh(i + 3, j + 7)) * (1.f - i * 0.08f);
        F yaw = (int(hsh(i, j + 12) * 4.f) % 4) * (pi * 0.5f);
        shadow(x, z, sc * 0.35f, 0.38f);
        obj(bldgs[kind], {x, coastH(x, z) - 0.15f, z}, sc, yaw);
      }
  }
}

// === SCENE 17: 1871 OVERLAND TELEGRAPH STATION (HIGH & DRY ON UPPER BANK!) ===
void telegraph() {
  F q = progress(96, 99);
  cam({-24.f + q * 14.f, 10.f, -40.f + q * 14.f}, {16.f, 2.2f, 14.f}, .94f);
  groundInf(toddH, toddC, 1, 5.0f);
  for (int i = 0; i < 10; i++) {
    F z = -42.f + i * 14.f, x = riverX(z) + (i % 2 ? 1.f : -1.f) * (riverW(z) + 10.f);
    if (x > 26.f && z > 2.f && z < 40.f) continue; // Keep telegraph station clear
    realTree(x, z, toddH(x, z), 9.f, i, i % 3 == 0);
  }
  // Stone telegraph station buildings perched HIGH & DRY on the upper bank (x = 38..62, well clear of river!)
  shadow(42.f, 18.f, 10.f, 0.44f);
  obj("barn", {42.f, toddH(42.f, 18.f) - 0.1f, 18.f}, 15.5f, -1.55f);
  obj("barn", {56.f, toddH(56.f, 28.f) - 0.1f, 28.f}, 13.5f, -1.65f);
  tent({44.f, toddH(44.f, 36.f) - 0.05f, 36.f}, 7.0f, 8.0f, 3.4f, -1.2f);
  // Overland Telegraph Line poles & wires along the high bank
  for (int j = -3; j < 8; j++) {
    F z = j * 20.f, x = 36.5f, y = toddH(x, z);
    tube({x, y, z}, {x, y + 7.5f, z}, .14f, iron, 1);
    tube({x - 1.1f, y + 6.8f, z}, {x + 1.1f, y + 6.8f, z}, .08f, iron, 1);
    if (j < 7) {
      F z2 = z + 20.f;
      for (F o : {-.85f, .85f})
        tube({x + o, y + 6.85f, z}, {x + o, toddH(x, z2) + 6.85f, z2}, .03f, steelC, -1, 4);
    }
  }
  waterY = -1.60f;
  land = true;
  waterTint = rgb(0x427486);
  water();
  if (beat == 97) title("1871  |  Overland Telegraph Station", .5f, .09f, 42);
}

void direct() {
  beat = clamp(int(upper_bound(cue, cue + 106, t) - cue) - 1, 0, 104);
  u = sat((t - cue[beat]) / max(0.001f, cue[beat + 1] - cue[beat]));

  if (beat == 0) { todd(true, false, false); return; }
  if (beat == 1) { todd(false, true, false); return; }
  if (beat == 2) { todd(false, false, true); return; }
  if (beat == 3 || beat == 4 || beat == 7 || beat == 8 || (beat >= 13 && beat <= 16) ||
      beat == 18 || beat == 19 || beat == 20 || beat == 34 || beat == 35 || beat == 37 ||
      beat == 45 || beat == 48 || beat == 71 || beat == 72 || beat == 73 || beat == 78 ||
      beat == 80 || beat == 82 || beat == 88 || beat == 89 || beat == 95) {
    mapScene();
    return;
  }
  if (beat == 5) { ranch(); return; }
  if (beat == 6) { highway(); return; }
  if (beat >= 9 && beat <= 12) { atmosphere(); return; }
  if (beat == 17 || (beat >= 32 && beat <= 36)) { braid(); return; }
  if (beat >= 21 && beat <= 24) { mountain(); return; }
  if (beat >= 25 && beat <= 31) { farm(); return; }
  if (beat >= 38 && beat <= 44) { lake(); return; }
  if (beat == 46) { todd(u < .35f, false, true); return; }
  if (beat == 47 || beat == 49 || beat == 51 || beat == 52 || beat == 54 || (beat >= 100 && beat <= 102)) { basin(); return; }
  if (beat == 50) { pore(); return; }
  if (beat == 104 && u > .64f) { todd(true, false, false); return; }
  if (beat == 53 || (beat >= 55 && beat <= 58) || beat >= 103) { aboriginalWater(); return; }
  if (beat >= 59 && beat <= 66) { ranch(); return; }
  if (beat >= 67 && beat <= 70) { mine(); return; }
  if (beat >= 74 && beat <= 76) { goldtown(); return; }
  if (beat == 77 || beat == 79 || beat == 81 || beat == 94) { pipeline(); return; }
  if (beat == 83) { ranch(); return; }
  if (beat == 84 || beat == 85 || beat == 99) { trainScene(); return; }
  if (beat == 86 || beat == 87 || beat == 90 || beat == 91 || beat == 92 || beat == 93) { city(beat == 86, beat == 93); return; }
  if (beat >= 96 && beat <= 98) { telegraph(); return; }
  mapScene();
}
