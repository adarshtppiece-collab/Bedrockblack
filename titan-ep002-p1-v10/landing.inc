// Same stabilizer topology, material and vent from contact through collapse.
void settleCanopy(V probeCenter,F probeScale,F probeSpin,F probeTiltZ,F c) {
  const F probeTiltX=0,radius=.96f,openFrac=1,swayX=0,swayZ=0,gustAmp=0;
  const bool detached=false,isStabilizer=true;
  const F tilt=s(0,.75f,c),flat=s(.35f,1,c);
  const F clock=min(T,276.45f);
  auto deckPt = [&](V p) { return rotZ(rotX(rotY(p * probeScale, probeSpin), probeTiltX), probeTiltZ) + probeCenter; };
  V deckCenter = deckPt({0, 0.34f, 0});
  F r = radius * (0.16f + 0.84f * openFrac), h = radius * 0.62f * openFrac;
  F riserLen = radius * (isStabilizer ? 2.10f : 1.78f) * (0.45f + 0.55f * openFrac);
  V swivel = deckCenter + rotZ(rotX(V{0, radius * 0.44f, 0}, swayZ * 0.75f), swayX * 0.75f);
  V apex   = deckCenter + rotZ(rotX(V{0, riserLen, 0}, swayZ), swayX);

  F x=probeCenter.x,z=probeCenter.z;
  swivel=mix(swivel,V{x-.82f,adiriHeight(x-.82f,z-.38f)+.035f,z-.38f},tilt);
  apex=mix(apex,V{x-1.85f,adiriHeight(x-1.85f,z-.85f)+.14f,z-.85f},tilt);
  const int NS = 48, NR = 14;
  auto cPt = [&](int ir, int j) {
    F u = F(ir) / NR, phi = u * (pi * 0.52f), th = 2.f * pi * j / NS;
    F goreBillow = 1.f + 0.068f * fabsf(sinf(th * 8.f)) * sinf(u * pi);
    F wave = 1.f + gustAmp * (0.13f * sinf(th * 2.f - clock * 5.0f + u * 3.f) + 0.07f * cosf(th * 3.f + clock * 7.4f)) * u;
    F breathe = 1.f + 0.038f * sinf(clock * 2.8f + u * 2.0f) * (0.35f + gustAmp);
    F rr = r * sinf(phi) * goreBillow * wave * breathe;
    F yy = -h * (1.f - cosf(phi)) * (1.f + 0.06f * gustAmp * sinf(clock * 4.8f + th));
    V p=apex+rotZ({rr*cosf(th),yy,rr*sinf(th)},1.25f*tilt);
    F rG=(.04f+.90f*u)*(.86f+.22f*sinf(th*3+1.1f));
    F gx=x-1.85f+rG*cosf(th)*1.12f,gz=z-.85f+rG*sinf(th)*.74f;
    p=mix(p,V{gx,adiriHeight(gx,gz)+max(.015f,.11f*(1-u*.72f)+.035f*sinf(th*6+u*4)),gz},flat);
    p.y=max(p.y,adiriHeight(p.x,p.z)+.012f);return p;
  };

  for (int ir = 0; ir < NR; ir++) {
    if (ir == 9) continue; // Authentic Huygens Disk-Gap-Band vent gap
    for (int j = 0; j < NS; j++) {
      V col = isStabilizer
        ? (((j % 4 < 2) ? V{224, 212, 194} : V{186, 118, 56}) * (ir == 0 ? 0.80f : 1.0f))
        : (((j % 4 < 2) ? V{230, 216, 194} : V{204, 102, 36}) * (ir == 0 ? 0.78f : 1.0f));
      V p00 = cPt(ir, j), p01 = cPt(ir, j + 1), p10 = cPt(ir + 1, j), p11 = cPt(ir + 1, j + 1);
      auto shade = [&](int rr, int kk, V p) {
        int j0 = (kk + NS - 1) % NS, j1 = (kk + 1) % NS;
        V N = (cPt(rr, j1) - cPt(rr, j0)).cross(cPt(min(NR, rr + 1), kk) - cPt(max(0, rr - 1), kk)).unit();
        if (rr == 0) N = V{0, 1, 0};
        if (N.dot(eye - p) < 0) N = N * -1.f;
        F nd = N.dot(sun);
        return px(pos(p), 0.36f + 0.62f * max(0.f, nd) + 0.22f * max(0.f, -nd));
      };
      triFlat(shade(ir, j, p00), shade(ir, j + 1, p01), shade(ir + 1, j + 1, p11), col, 3);
      triFlat(shade(ir, j, p00), shade(ir + 1, j + 1, p11), shade(ir + 1, j, p10), col, 3);
    }
  }

  // Only draw 3-point bridle risers to probe deck lugs while actively attached!
  if (!detached) {
    for (int k = 0; k < 3; k++) {
      F a = 2.f * pi * k / 3.f;
      V lug = deckPt({0.46f * cosf(a), 0.32f, 0.46f * sinf(a)});
      drawThinLine(lug, swivel, 0.0028f, {172, 158, 140}, 0.78f);
    }
  }
  for (int j = 0; j < NS; j += 3) {
    V rim = cPt(NR, j);
    F bow = (0.022f + 0.09f * gustAmp) * sinf(clock * 5.4f + j * 0.7f);
    V mid = (swivel + rim) * 0.5f + V{bow, 0.f, bow * 0.4f};
    mid.y=mix(mid.y,adiriHeight(mid.x,mid.z)+.015f,flat);
    drawThinLine(swivel, mid, 0.0020f, {176, 160, 140}, 0.74f);
    drawThinLine(mid, rim, 0.0020f, {176, 160, 140}, 0.74f);
  }
}

