static void drawSphere3D(V center, F rad, V col, F amb, F diff, F spec) {
  const int NT = 8, NP = 14;
  static Q grid[(NT + 1) * (NP + 1)];
  for (int it = 0; it <= NT; it++) {
    F th = pi * it / NT, st = sinf(th), ct = cosf(th);
    for (int ip = 0; ip <= NP; ip++) {
      F ph = 2.f * pi * ip / NP;
      V n = {st * cosf(ph), ct, st * sinf(ph)}, wp = center + n * rad, vd = (eye - wp).unit();
      F ndl = max(0.f, n.dot(sun)), sp = powf(max(0.f, n.dot((sun + vd).unit())), 22.f) * spec;
      F rm = powf(1.f - max(0.f, n.dot(vd)), 2.8f) * 0.28f;
      grid[it * (NP + 1) + ip] = {project(wp), {0, 0, 0}, amb + diff * ndl, sp, rm};
    }
  }
  for (int it = 0; it < NT; it++) {
    for (int ip = 0; ip < NP; ip++) {
      int k0 = it * (NP + 1) + ip, k1 = k0 + 1, k2 = k0 + (NP + 1), k3 = k2 + 1;
      triSmooth(grid[k0], grid[k1], grid[k3], col, {255, 235, 200}, {180, 110, 52});
      triSmooth(grid[k0], grid[k3], grid[k2], col, {255, 235, 200}, {180, 110, 52});
    }
  }
}

bool contextualShot() {
  auto q = [&](F a, F b) { return s(a, b, R); };
  auto air = [&]() {
    sun = V{-0.48f, 0.66f, -0.56f}.unit();
    skyTop = {54, 26, 10}; skyBot = {118, 58, 20}; hazeCol = {106, 50, 17};
    hazeDensity = 0.018f; hazeHeightScale = 0.06f;
  };
  auto canyon = [&](F z, F altitude, F w, F az, F angle) {
    air(); F x = canyonCenter(z);
    camera({x, 1.f, z}, w, az, angle, altitude);
    drawPbrTerrain(-90, 90, 0, 310, 180, 310, 2);
    drawMethaneLiquid(-145, 145, 0, 620, 24, 64, 0.08f);
  };
  auto globe = [&](F u, F w, F ang) {
    sun = V{-0.60f, 0.36f, 0.71f}.unit();
    camera({0, 0, 0}, w, ang, 0.18f, 5.6f);
    titanGlobe->draw(20, [&](V p) { return rotY(p, u); }, 0.075f, 0.88f, 0.008f, 0.24f, {95, 150, 192});
    haloActive = true; haloCenter = {0, 0, 0}; haloRadius = 1; haloThick = 0.065f;
  };

  if (R < 38.56f) {
    sun = V{-0.60f, 0.36f, 0.71f}.unit();
    if (R < 4.90f) {
      F u = q(0.0f, 4.90f); eye = {0, 0, 0};
      D = mix(sun, V{-0.35f, 0.20f, 0.91f}.unit(), s(2.8f, 4.9f, R)).unit();
      X = D.cross(crossY).unit(); Y = X.cross(D); aim = D; dist = 1;
      foc = W * (115.f - 48.f * u); span = W / foc;
      drawSunDisc = true; sunDiscDir = sun; sunDiscRadius = 0.00046f;
      return true;
    }
    V satPos = {0.f, 0.f, 0.f}, titanOrb = {68.0f, -2.2f, 52.0f};
    if (R < 13.20f) {
      F u = q(4.90f, 13.20f);
      eye = {mix(-42.f, 38.f, u), mix(26.f, 12.f, u), mix(132.f, 92.f, u)};
      aim = mix(satPos + V{4.f, 0.f, 0.f}, mix(satPos, titanOrb, 0.52f), s(8.5f, 13.2f, R));
      D = (aim - eye).unit(); X = D.cross(crossY).unit(); Y = X.cross(D);
      dist = len(aim - eye); foc = W * 1.48f; span = dist * W / foc;
      saturnGlobe->draw(1, [&](V p) { V qv = {p.x*23.40f, p.y*21.11f, p.z*23.40f}; return rotZ(rotX(rotY(qv, 0.35f + R*0.004f), 0.38f), -0.18f) + satPos; }, 0.055f, 0.94f, 0.018f, 0.06f, {222, 197, 155});
      drawSaturnRings(satPos, 28.9f, 53.15f, 0.38f, -0.18f, 23.4f);
      titanGlobe->draw(20, [&](V p) { return rotY(p, 0.3f + R*0.004f) + titanOrb; }, 0.075f, 0.88f, 0.008f, 0.28f, {105, 165, 215});
      haloActive = true; haloCenter = titanOrb; haloRadius = 1.0f; haloThick = 0.065f;
      return true;
    }
    if (R < 28.32f) {
      F u = q(13.20f, 28.32f); V tPos = {0, 0, 0}, sBg = {-155.f, 6.f, -448.4f};
      eye = {mix(3.6f, -1.6f, u), mix(0.85f, 0.36f, u), mix(6.8f, 3.1f, u)};
      aim = {mix(-0.25f, 0.04f, u), 0.02f, 0.0f};
      D = (aim - eye).unit(); X = D.cross(crossY).unit(); Y = X.cross(D);
      dist = len(aim - eye); foc = W * 1.15f; span = dist * W / foc;
      saturnGlobe->draw(1, [&](V p) { V qv = {p.x*23.40f, p.y*21.11f, p.z*23.40f}; return rotZ(rotX(rotY(qv, 0.42f + R*0.003f), 0.38f), -0.18f) + sBg; }, 0.055f, 0.94f, 0.018f, 0.05f, {222, 197, 155});
      drawSaturnRings(sBg, 28.9f, 53.15f, 0.38f, -0.18f, 23.4f);
      titanGlobe->draw(20, [&](V p) { return rotY(p, 0.45f + R*0.005f) + tPos; }, 0.08f, 0.90f, 0.01f, 0.30f, {102, 164, 218});
      haloActive = true; haloCenter = tPos; haloRadius = 1.0f; haloThick = 0.068f;
      return true;
    }
    F u = q(28.32f, 38.56f);
    eye = {mix(-1.6f, 0.6f, u), mix(0.36f, 0.88f, u), mix(3.1f, 1.95f, u)}; aim = {0.0f, 0.25f * u, 0.0f};
    D = (aim - eye).unit(); X = D.cross(crossY).unit(); Y = X.cross(D);
    dist = len(aim - eye); foc = W * 1.18f; span = dist * W / foc;
    titanGlobe->draw(20, [&](V p) { return rotY(p, 0.58f + R*0.006f); }, 0.08f, 0.90f, 0.01f, 0.38f, {118, 178, 236});
    haloActive = true; haloCenter = {0, 0, 0}; haloRadius = 1.0f; haloThick = 0.075f;
    return true;
  }

  if (R >= 89.20f && R < 125.34f) {
    if (R < 106.88f) {
      F frag = q(91.2f, 96.3f), poly = q(96.3f, 106.5f);
      sun = V{-0.52f, 0.62f, 0.58f}.unit();
      skyTop = mix(V{14, 18, 38}, V{62, 32, 14}, poly); skyBot = mix(V{48, 36, 52}, V{152, 80, 28}, poly);
      hazeCol = mix(V{42, 38, 62}, V{158, 84, 30}, poly); hazeDensity = mix(0.022f, 0.044f, poly); hazeHeightScale = 0.0f;
      camera({0, 0, 0}, mix(5.2f, 6.2f, poly), 0.22f + 0.36f * q(89.2f, 106.88f), 0.10f, mix(6.2f, 7.2f, poly));
      drawCloudLayer(1.f, R * 1.1f, R * 0.18f, mix(V{64, 78, 128}, V{168, 88, 36}, poly), 0.58f);
      for (int m = 0; m < 8; m++) {
        F baseA = hsh(m, 51) * 2.f * pi + R * 0.09f;
        F baseR = mix(1.35f + 1.15f * hsh(m, 53), 0.32f + 0.68f * hsh(m, 55), poly);
        F baseY = (hsh(m, 57) - 0.5f) * mix(2.2f, 1.0f, poly) + 0.12f * sinf(R * 0.7f + m);
        V ctr = {baseR * cosf(baseA), baseY, baseR * sinf(baseA)};
        F sep = frag * (1.f - poly * 0.78f) * 0.58f;
        if (poly < 0.85f) {
          F alphaMol = 1.f - s(0.55f, 0.85f, poly);
          if (m % 2 == 0) {
            drawSphere3D(ctr, 0.11f * alphaMol, {64, 72, 86}, 0.25f, 0.80f, 0.35f);
            static const V tet[4] = {{1,1,1},{1,-1,-1},{-1,1,-1},{-1,-1,1}};
            for (int h = 0; h < 4; h++) {
              V d = rotY(tet[h].unit(), R * 0.5f + m), hp = ctr + d * (0.20f + sep * 1.1f);
              if (sep < 0.18f) drawThinLine(ctr, hp, 0.018f, {165, 195, 228}, 0.85f);
              drawSphere3D(hp, 0.062f * alphaMol, {195, 218, 240}, 0.30f, 0.75f, 0.40f);
            }
          } else {
            V d = rotY(V{1, 0.3f, 0}.unit(), R * 0.6f + m);
            V n1 = ctr - d * (0.12f + sep * 0.9f), n2 = ctr + d * (0.12f + sep * 0.9f);
            if (sep < 0.18f) drawThinLine(n1, n2, 0.022f, {135, 178, 238}, 0.88f);
            drawSphere3D(n1, 0.095f * alphaMol, {105, 152, 224}, 0.28f, 0.78f, 0.40f);
            drawSphere3D(n2, 0.095f * alphaMol, {105, 152, 224}, 0.28f, 0.78f, 0.40f);
          }
        }
        if (poly > 0.15f) {
          F agSz = s(0.15f, 0.95f, poly) * (0.085f + 0.075f * hsh(m, 59));
          for (int k = 0; k < 3; k++) {
            V off = {0.11f * cosf(k * 2.1f + m), 0.08f * sinf(k * 1.7f + m), 0.11f * sinf(k * 2.1f + m)};
            pebbleMesh->draw(7, [&](V v) { return rotY(v, R*0.20f+m+k)*(agSz*(1.f-0.18f*k)) + ctr + off*s(0.2f,0.9f,poly); }, 0.22f, 0.84f, 0.12f, 0.22f, {202, 112, 48});
          }
        }
      }
      return true;
    }
    if (R < 116.40f) { globe(0.75f + 0.018f * R, mix(2.15f, 3.25f, q(106.88f, 116.40f)), 0.30f + 0.22f * q(106.88f, 116.40f)); return true; }
    air(); F u = q(116.40f, 125.34f); hazeDensity = mix(0.028f, 0.016f, u);
    camera({4.f*u, 2.2f, -10.f+6.f*u}, mix(28.f, 12.f, u), 0.38f+0.24f*u, 0.62f-0.30f*u, mix(34.f, 15.f, u));
    huygensShadowAmt = 0.0f; drawPbrTerrain(-74, 74, -74, 74, 96, 96, 0);
    drawCloudLayer(5.f, R * 1.1f, 0.f, {178, 98, 42}, 0.45f * (1.f - 0.55f * u));
    return true;
  }

  if (R >= 171.78f && R < 229.88f) {
    if (R < 186.64f) {
      air(); F u = q(171.78f, 186.64f); skyTop = {42, 22, 12}; skyBot = {104, 54, 22}; hazeCol = {98, 50, 20};
      camera({canyonCenter(174.f), 1.4f, 174.f}, mix(46.f, 22.f, u), 2.85f+0.22f*u, 0.28f-0.10f*u, mix(38.f, 22.f, u));
      drawPbrTerrain(-90, 90, 0, 310, 180, 310, 2); drawMethaneLiquid(-145, 145, 0, 620, 24, 64, 0.08f);
      return true;
    }
    if (R < 199.60f) {
      air(); F u = q(186.64f, 199.60f); skyTop = {36, 18, 9}; skyBot = {96, 48, 20}; hazeCol = {92, 46, 18}; hazeDensity = mix(0.018f, 0.028f, u);
      camera({canyonCenter(182.f), mix(0.35f, 3.8f, u), 182.f}, mix(22.f, 13.f, u), 3.12f, mix(0.14f, -0.18f, u), mix(18.f, 14.f, u));
      drawPbrTerrain(-90, 90, 0, 310, 160, 240, 2); drawMethaneLiquid(-145, 145, 0, 620, 24, 64, 0.08f);
      drawCloudLayer(3.5f, R * 1.5f, 0.f, {136, 72, 32}, 0.45f + 0.42f * u);
      return true;
    }
    if (R < 213.76f) {
      air(); F u = q(199.60f, 213.76f); skyTop = {38, 19, 9}; skyBot = {92, 46, 18}; hazeCol = {88, 44, 17}; hazeDensity = 0.022f;
      camera({mix(-4.f, 4.f, u), 2.8f, 14.f-4.f*u}, 9.5f, 0.24f+0.18f*u, 0.16f, 11.f);
      huygensShadowAmt = 0.0f; drawPbrTerrain(-54, 54, -54, 54, 80, 80, 0);
      drawCloudLayer(5.f, R * 0.45f, 0.f, {128, 66, 28}, 0.55f);
      return true;
    }
    if (R < 221.12f) { F u = q(213.76f, 221.12f); canyon(52.f+16.f*u, mix(26.f, 17.f, u), mix(30.f, 20.f, u), 2.95f+0.20f*u, 0.92f-0.28f*u); return true; }
    air(); F u = q(221.12f, 229.88f); hazeDensity = mix(0.032f, 0.020f, u);
    camera({0, mix(16.f, 8.5f, u), 0}, mix(13.f, 28.f, u), 0.35f+0.22f*u, 0.48f, mix(17.f, 30.f, u));
    huygensShadowAmt = 0.0f; drawPbrTerrain(-74, 74, -74, 74, 96, 96, 0);
    V h = {0, adiriHeight(0, 0) + 0.178f + mix(22.f, 14.27f, u), 0};
    drawHuygensScientificProbe(h, 0.86f, 0.4f + mix(22.f, 14.27f, u)*0.18f, 0.028f);
    drawDeformableParachute(h, 0.86f, 0.4f + mix(22.f, 14.27f, u)*0.18f, 0.028f, 0, 0.96f, 1.f, 0.03f, 0, 0.14f, true, false);
    return true;
  }

  if (R >= 229.88f && R < 260.61f) {
    air(); F u = q(229.88f, 260.61f); sun = V{-0.64f, 0.46f, -0.61f}.unit(); hazeDensity = 0.0085f; hazeHeightScale = 0.045f;
    camera({mix(10.f, 0.f, u), 2.2f, mix(-26.f, 0.f, u)}, mix(64.f, 26.f, u), 0.35f+0.45f*u, mix(0.86f, 0.34f, u), mix(72.f, 28.f, u));
    huygensShadowAmt = 0.0f; drawPbrTerrain(-74, 74, -74, 74, 112, 112, 0);
    if (R >= 251.18f) {
      V h = {0, adiriHeight(0, 0) + 0.178f + mix(8.f, 2.8f, q(251.18f, 260.61f)), 0};
      drawHuygensScientificProbe(h, 0.86f, 0.4f, 0.028f);
      drawDeformableParachute(h, 0.86f, 0.4f, 0.028f, 0, 0.96f, 1.f, 0.03f, 0, 0.14f, true, false);
    }
    return true;
  }

  if (R >= 282.09f && R < 306.29f) {
    if (R < 294.50f) {
      air(); hazeDensity = 0.006f; F u = q(282.09f, 294.50f);
      F x = mix(1.45f, 2.25f, u), z = mix(1.15f, 0.55f, u);
      camera({x, adiriHeight(x, z)+0.04f, z}, mix(1.15f, 1.85f, u), 0.48f+0.34f*u, 0.18f, 0.82f);
      drawPbrTerrain(-16, 16, -16, 16, 100, 100, 0);
      for (const auto& c : adiriCobbles) {
        if (len(V{c.x, 0, c.z} - eye) > 9.f) continue;
        F py = adiriHeight(c.x, c.z) - c.sy*0.14f;
        pebbleMesh->draw(7, [&](V p) { return rotY({p.x*c.sx, p.y*c.sy, p.z*c.sz}, c.yaw) + V{c.x, py, c.z}; }, 0.22f, 0.78f, 0.24f, 0.14f, {195, 120, 52});
      }
      F padY = adiriHeight(0, 0) + 0.143f;
      drawHuygensScientificProbe({0, padY, 0}, 0.86f, 0.4f, 0.028f, 0.012f);
      drawContinuousCollapseParachute({0, padY, 0}, 0.86f, 0.4f, 0.028f, 1.f);
      return true;
    }
    air(); hazeDensity = 0.012f; F u = q(294.50f, 306.29f); F zPos = 42.f + 4.5f*u, cx = canyonCenter(zPos);
    camera({cx, 0.26f, zPos}, 1.85f, 2.85f+0.25f*u, 0.28f, 2.4f);
    drawPbrTerrain(-22, 22, 26, 66, 80, 80, 2); drawMethaneLiquid(-24, 24, 24, 68, 20, 36, 0.08f);
    for (int i = 0; i < 18; i++) {
      F ph = fmodf(u*(0.45f+0.25f*hsh(i, 61)) + hsh(i, 63), 1.f);
      F px = cx + (hsh(i, 65)-0.5f)*2.2f, pz = zPos - 2.2f + ph*4.4f, roll = ph*10.f + i, sz = 0.045f + 0.045f*hsh(i, 67);
      pebbleMesh->draw(7, [&](V p) { return rotX(rotY(p, hsh(i, 69)*6.f), roll)*sz + V{px, 0.085f+0.012f*fabsf(sinf(roll)), pz}; }, 0.24f, 0.82f, 0.28f, 0.16f, {210, 148, 86});
    }
    return true;
  }

  if (R >= 341.38f && R < 353.48f) {
    F u = q(341.38f, 353.48f); globe(0.7f+u*0.3f, 3.65f, 0.38f);
    V c = {1.35f-2.65f*u, 0.32f+0.65f*u, 1.25f-0.75f*u};
    cassiniMesh->draw(8, [&](V p) { return rotZ(rotY(p, 0.4f+0.1f*u), -0.22f)*0.34f + c; }, 0.22f, 0.88f, 0.38f, 0.18f, {242, 214, 170});
    return true;
  }
  if (R >= 356.53f && R < 368.98f) {
    F u = q(356.53f, 368.98f); globe(0.65f+u*0.8f, 4.3f, 0.52f+0.22f*u);
    V c = {-1.3f+2.4f*u, 0.65f, 0.95f};
    cassiniMesh->draw(8, [&](V p) { return rotZ(rotY(p, 0.4f-0.34f*u), -0.22f)*0.34f + c; }, 0.22f, 0.88f, 0.38f, 0.18f, {242, 214, 170});
    return true;
  }
  if (R >= 398.79f && R < 416.69f) { F u = q(398.79f, 416.69f); canyon(mix(185.f, 100.f, u), mix(64.f, 34.f, u), mix(88.f, 42.f, u), 3.12f-0.18f*u, 0.82f-0.18f*u); return true; }
  if (R >= 503.87f && R < 534.64f) {
    F u = q(503.87f, 534.64f); F z = mix(68.f, 118.f, u);
    F el = 0.38f + 0.50f*s(503.87f, 515.0f, R) - 0.42f*s(524.0f, 534.64f, R);
    canyon(z, mix(16.f, 24.f, u), mix(21.f, 32.f, u), 2.86f+0.42f*u, el);
    return true;
  }
  return false;
}
