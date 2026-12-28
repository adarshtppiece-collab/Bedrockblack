#include "extra.inc"
void direct() {
  F t = min(T, 366.f);
  hazeDensity = 0.0f; hazeHeightScale = 0.0f; exposureGain = 1.0f;
  radarActive = 0.0f; sunGlowAmt = 0.0f; drawSunDisc = false; cloudActive = false; cloudAlpha = 0.f;
  skyTop = {2, 4, 8}; skyBot = {5, 6, 10}; hazeCol = {185, 102, 36}; haloActive = false;
  huygensShadowAmt = 1.0f;
  if(contextualShot()) return;

  // =========================================================================
  // SEQ 1: SUN -> SATURN & TITAN (TRUE SCALE) -> CASSINI CARRYING & RELEASING COMPLETE ENCLOSED HUYGENS AEROSHELL (DEC 25, 2004) -> APPROACH (00:00 - 00:28.40)
  // =========================================================================
  if (t < 28.40f) {
    sun = V{-0.60f, 0.36f, 0.71f}.unit();
    if (t < 2.58f) {
      eye = {0, 0, 0}; D = sun; X = D.cross(crossY).unit(); Y = X.cross(D); aim = D; dist = 1;
      foc = W * (115.f - 35.f * s(0.f, 2.58f, t)); span = W / foc;
      drawSunDisc = true; sunDiscDir = sun; sunDiscRadius = 0.00046f;
      return;
    }

    V titanPos = {0, 0, 0}, satPos = {-155.f, 0, -448.4f};
    if (t < 7.28f) {
      F u = s(2.58f, 7.28f, t);
      eye = {mix(4.f, 13.f, u), mix(13.f, 20.f, u), mix(134.f, 100.f, u)};
      V toTitan = (titanPos - eye).unit(), toSat = (satPos - eye).unit();
      D = mix(toTitan, toSat, 0.50f).unit(); X = D.cross(crossY).unit(); Y = X.cross(D);
      aim = eye + D; dist = 1; foc = W * 1.64f; span = W / foc;
      saturnGlobe->draw(1, [&](V p) { V q = {p.x * 23.40f, p.y * 21.11f, p.z * 23.40f}; return rotZ(rotX(rotY(q, 0.4f + t * 0.004f), 0.38f), -0.18f) + satPos; }, 0.055f, 0.94f, 0.018f, 0.05f, {222, 197, 155});
      drawSaturnRings(satPos, 28.9f, 53.15f, 0.38f, -0.18f, 23.4f);
      titanGlobe->draw(20, [&](V p) { return rotY(p, 0.3f + t * 0.003f) + titanPos; }, 0.075f, 0.88f, 0.008f, 0.24f, {95, 150, 192});
      haloActive = true; haloCenter = titanPos; haloRadius = 1.f; haloThick = 0.065f;
      return;
    }

    if (t < 15.20f) {
      F u = s(7.28f, 15.20f, t);
      eye = {mix(-2.4f, -0.9f, u), mix(0.65f, 0.42f, u), mix(5.8f, 3.2f, u)};
      aim = {0, 0.04f, 0};
      D = (aim - eye).unit(); X = D.cross(crossY).unit(); Y = X.cross(D); dist = len(aim - eye);
      foc = W * 1.06f; span = dist * W / foc;
      saturnGlobe->draw(1, [&](V p) { V q = {p.x * 23.40f, p.y * 21.11f, p.z * 23.40f}; return rotZ(rotX(rotY(q, 0.4f + t * 0.004f), 0.38f), -0.18f) + satPos; }, 0.055f, 0.94f, 0.018f, 0.05f, {222, 197, 155});
      drawSaturnRings(satPos, 28.9f, 53.15f, 0.38f, -0.18f, 23.4f);
      titanGlobe->draw(20, [&](V p) { return rotY(p, 0.3f + t * 0.003f) + titanPos; }, 0.075f, 0.88f, 0.008f, 0.24f, {95, 150, 192});
      haloActive = true; haloCenter = titanPos; haloRadius = 1.f; haloThick = 0.065f;
      return;
    }

    // 1d (15.20 - 28.40s): Official NASA Cassini carrying & releasing COMPLETE ENCLOSED 3D Huygens Entry Aeroshell!
    // Zero thin golden disc swap — same enclosed 3D aeroshell from Cassini mount through coast into Jan 14, 2005 entry!
    F sepU   = s(18.50f, 25.00f, t);
    F coastU = s(24.40f, 28.40f, t);

    V tOrbPos = mix(V{14.5f, -3.5f, -38.f}, V{0.0f, -16.2f, -5.0f}, coastU);
    F tOrbRad = mix(5.2f, 14.5f, coastU);

    V cassPos = V{-0.60f - 4.6f * sepU - 14.f * coastU, 0.15f + 1.8f * sepU + 6.f * coastU, -0.10f - 2.4f * sepU};
    V mountOff = {0.92f, -0.10f, 0.44f};
    V huygPos = cassPos + mountOff + V{3.1f * sepU, -0.35f * sepU, -3.2f * sepU};
    huygPos = mix(huygPos, V{0.0f, 0.0f, 0.0f}, coastU);

    V camTgt = mix(cassPos + V{0.40f, -0.05f, 0.15f}, huygPos, s(18.50f, 22.80f, t));
    F camAz  = mix(0.55f, 0.32f, sepU);
    camAz    = mix(camAz, 0.44f, coastU);
    F camEl  = mix(0.14f, 0.11f, coastU);
    F camRad = mix(4.8f, 6.0f, coastU);
    camera(camTgt, mix(4.6f, 4.5f, coastU), camAz, camEl, camRad);

    titanGlobe->draw(20, [&](V p) { return rotY(p, 0.45f + t * 0.004f) * tOrbRad + tOrbPos; }, 0.08f, 0.90f, 0.01f, 0.36f, {108, 172, 236});
    haloActive = true; haloCenter = tOrbPos; haloRadius = tOrbRad; haloThick = tOrbRad * 0.048f;

    // Official NASA Cassini Orbiter (stays in orbit, drifts safely away after release, never enters Titan's atmosphere)
    if (coastU < 0.72f) {
      cassiniMesh->draw(8, [&](V p) { return rotZ(rotY(p, 0.38f), -0.14f) * 1.05f + cassPos; }, 0.20f, 0.88f, 0.36f, 0.16f, {242, 214, 170});
      // Structural spin-ejector adapter strut connecting Cassini to Huygens before release
      if (sepU < 0.08f) {
        drawThinLine(cassPos + V{0.42f, -0.06f, 0.20f}, huygPos, 0.06f, {158, 150, 138}, 0.78f);
      }
    }

    // Complete Enclosed 3D Huygens Entry Vehicle (Charred 60-deg front shield + smooth ribbed back cover)
    F hSpin  = (t < 18.50f) ? 0.f : (t - 18.50f) * 0.72f;
    F hPitch = mix(-1.26f, -0.38f, s(22.2f, 28.40f, t));
    F hScale = mix(0.58f, 1.00f, coastU);
    drawEnclosedAeroshell(huygPos, hScale, hSpin, hPitch, 0.f);
    return;
  }

  // =========================================================================
  // SEQ 2: HUYGENS ATMOSPHERIC ENTRY (JAN 14, 2005) & THOLIN PHOTOCHEMISTRY (00:28.40 - 01:07.04)
  // =========================================================================
  if (t < 67.04f) {
    sun = V{-0.62f, 0.44f, 0.65f}.unit();
    F tholinZoom = 0.f;
    F microLock = 0.f;
    F pullOut    = s(63.50f, 67.04f, t);

    skyTop = mix(V{2, 3, 9}, V{72, 34, 13}, s(33.2f, 52.f, t));
    skyBot = mix(V{5, 7, 12}, V{166, 84, 28}, s(33.8f, 52.f, t));
    hazeCol = {180, 90, 28};
    hazeDensity = 0.036f * s(34.5f, 46.41f, t) + 0.026f * tholinZoom;
    sunGlowAmt = 0.32f * (1.f - microLock * 0.6f);
    sunScreenDir = sun;

    F heatInt = s(38.5f, 41.5f, t) * (1.f - s(45.5f, 48.0f, t));
    F entryVibX = heatInt * 0.055f * sinf(R * 31.f), entryVibY = heatInt * 0.045f * cosf(R * 27.f);
    F camAz = 0.44f - 0.58f * s(28.4f, 46.5f, t) + 0.24f * tholinZoom;
    F camEl = 0.11f - 0.10f * s(36.f, 46.f, t);
    camera(V{entryVibX, entryVibY, 0}, mix(4.4f, 3.7f, heatInt), camAz, camEl, mix(6.0f, 5.2f, heatInt));

    if (true) {
      F limbY = mix(-16.2f, -24.5f, tholinZoom);
      titanGlobe->draw(20, [&](V p) {
        return rotY(p, 0.7f + t * 0.005f) * 14.5f + V{0, limbY, -5.f};
      }, 0.22f, 0.84f, 0.03f, 0.42f, {118, 178, 240});
      haloActive = true; haloCenter = {0, limbY, -5.f}; haloRadius = 14.5f; haloThick = 0.65f;

      V hPos = V{-0.3f * tholinZoom, 0.10f * sinf(t * 1.4f), 0.f} + V{-6.5f * microLock, 2.4f * microLock, -4.5f * microLock};
      F pitch = -0.38f + 0.022f * sinf(t * 7.2f);
      F spin  = (t - 18.50f) * 0.72f;
      F heatGlow = s(38.2f, 41.4f, t) * (1.f - s(45.6f, 48.2f, t)) * 0.96f;
      drawEnclosedAeroshell(hPos, 1.00f, spin, pitch, heatGlow);
      if (heatGlow > 0.08f) {
        V bowCtr = hPos + V{0.0f, -0.22f, 0.32f};
        for (int sIdx = 0; sIdx < 16; sIdx++) {
          F a0 = -1.15f + 2.30f * sIdx / 16.f, a1 = -1.15f + 2.30f * (sIdx + 1) / 16.f;
          drawThinLine(bowCtr + V{1.16f*sinf(a0), -0.35f*cosf(a0), 0.42f*cosf(a0)}, bowCtr + V{1.16f*sinf(a1), -0.35f*cosf(a1), 0.42f*cosf(a1)}, 0.042f*heatGlow, {255, 194, 118}, 0.88f*heatGlow);
        }
      }
    }
    if (pullOut > 0.02f) {
      drawCloudLayer(-3.5f + pullOut * 1.5f, t * 4.f, t * 1.5f, {188, 102, 38}, pullOut * 0.42f);
    }
    return;
  }

  // =========================================================================
  // SEQ 3: STRICT SEQUENTIAL PARACHUTE & AEROSHELL STAGING (NEVER 2 ACTIVE CHUTES ATTACHED!) (01:07.04 - 01:57.60)
  // =========================================================================
  if (t < 117.60f) {
    // Strictly sequential physical staging:
    //  67.10 - 68.65s : Pilot chute pulls rear cover out of frame before main deploys
    //  68.80 - 70.30s : Main 8.3m Disk-Gap-Band chute deploys cleanly AFTER back cover clears
    //  69.60 - 73.50s : Front heat shield detaches & tumbles away downward
    //  73.50 - 104.50s: ONLY 8.3m main chute attached
    // 104.50 - 105.45s: Main chute detaches and clears frame before stabilizer deploys
    // 105.60 - 106.95s: 3.0m stabilizer chute deploys cleanly AFTER main chute has separated!
    F pilotOpen = s(67.10f, 67.75f, t);
    F bcSep     = s(67.50f, 68.65f, t);
    F mainOpen  = s(68.80f, 70.30f, t);
    F shieldSep = s(70.40f, 73.50f, t);
    F mainJett  = s(104.50f, 105.45f, t);
    F stabOpen  = s(105.60f, 106.95f, t);

    F gale      = s(138.8f, 143.29f, R) * (1.f - s(149.36f, 154.48f, R));
    F lowAngle  = s(80.0f, 83.2f, t) * (1.f - s(86.4f, 89.0f, t));
    F tiltUp    = s(154.48f, 158.03f, R) * (1.f - s(164.87f, 171.78f, R));
    F dimFactor = s(154.48f, 171.78f, R);
    F turb      = s(105.12f, 108.5f, t) * (1.f - s(112.5f, 115.0f, t));
    F calmSink  = s(112.5f, 117.6f, t);

    sun = V{-0.30f, 0.84f, -0.44f}.unit();
    skyTop = mix(V{134, 68, 22}, V{42, 18, 7}, dimFactor);
    skyBot = mix(V{188, 104, 38}, V{78, 34, 12}, dimFactor);
    hazeCol = mix(V{178, 94, 32}, V{72, 32, 11}, dimFactor);
    hazeDensity = 0.036f + 0.026f * dimFactor;
    exposureGain = 1.0f - 0.16f * dimFactor;
    sunGlowAmt = 0.68f * (0.30f + 0.70f * tiltUp);
    sunScreenDir = V{-0.20f, 0.62f, -0.75f}.unit();

    F shakeX = turb * 0.13f * sinf(t * 17.f), shakeY = turb * 0.09f * cosf(t * 13.f);
    F swayX  = gale * (0.35f + 0.12f * sinf(t * 2.5f)) + turb * 0.18f * sinf(t * 6.8f);
    F swayZ  = gale * 0.09f * cosf(t * 1.9f) + turb * 0.09f * cosf(t * 5.2f);

    F highCanopy = s(134.5f, 137.5f, R) * (1.f - s(143.5f, 146.5f, R));
    F underProbe = s(144.5f, 147.0f, R) * (1.f - s(151.5f, 154.5f, R));
    F closeProbe = s(126.0f, 129.0f, R) * (1.f - s(133.5f, 136.0f, R));
    F camAz  = mix(0.28f, -0.48f, s(72.0f, 80.0f, t)) + 0.65f * lowAngle + 0.55f * highCanopy - 0.45f * underProbe + 0.35f * s(105.f, 116.f, t);
    F camEl  = mix(0.08f, -0.06f, gale) - 0.30f * lowAngle + 0.48f * highCanopy - 0.38f * underProbe - 0.34f * tiltUp + 0.24f * calmSink;
    F camRad = mix(7.6f, 8.8f, gale) - 2.2f * closeProbe - 1.0f * underProbe + 1.4f * calmSink;
    V camTgt = V{shakeX, mix(1.45f, 0.35f, closeProbe) + 0.95f * highCanopy + 0.45f * underProbe + 0.32f * tiltUp - 0.20f * calmSink + shakeY, 0.f};
    camera(camTgt, mix(9.0f, 5.4f, closeProbe) + 1.4f * gale + 1.6f * calmSink, camAz, camEl, camRad);

    F windTravel = (t - 67.0f) * (3.2f + 12.5f * gale);
    F vertTravel = (t - 67.0f) * 1.8f;
    V cCol = mix(V{208, 124, 52}, V{104, 48, 18}, dimFactor);
    drawCloudLayer(-5.8f + vertTravel * 0.07f, windTravel, 0.f, cCol, 0.62f);
    drawCloudLayer( 4.2f + vertTravel * 0.09f, windTravel * 1.3f, 8.f, cCol * 1.15f, 0.54f);

    V hPos = {0.34f * sinf(swayX), -0.48f, 0.f};
    F hSpin = t * 0.34f;
    F hTiltZ = swayX * 0.60f, hTiltX = swayZ * 0.46f;

    // Exposed Scientific Descent Probe revealed as back cover lifts
    if (t >= 67.55f) {
      drawHuygensScientificProbe(hPos, 0.94f, hSpin, hTiltZ, hTiltX);
    }

    // Separate Front Heat Shield detaching & tumbling away downward (69.6 - 73.5s)
    if (shieldSep < 0.99f) {
      V shPos = hPos + V{-1.2f * shieldSep, -0.06f - 7.2f * shieldSep * shieldSep, 0.5f * shieldSep};
      drawHeatShield(shPos, 1.00f, t * 1.8f, hTiltZ + shieldSep * 1.5f, 0.f);
    }

    // Rear cover and pilot follow one trajectory and leave the frame before the main chute opens.
    if (t < 68.80f) {
      V bcPos = hPos + V{0.8f * bcSep, 7.6f * bcSep * bcSep, -0.4f * bcSep};
      F coverTilt = hTiltZ - bcSep * 0.6f;
      drawBackCover(bcPos, 0.98f, t * 1.1f, coverTilt);
      V mortar = bcPos + rotZ(V{0, 0.604f, 0}, coverTilt);
      drawPilotParachute(mortar, 0.52f, pilotOpen, swayX * 0.4f);
    }

    // Main chute remains visible during release until it has traveled beyond the frame.
    if (mainOpen > 0.01f && t < 105.60f) {
      bool isDetached = (t >= 104.50f);
      V mainAnchor = hPos + V{-2.6f * mainJett, 9.5f * mainJett * mainJett, -0.8f * mainJett};
      drawDeformableParachute(mainAnchor, 0.94f, hSpin, hTiltZ, hTiltX, 1.65f, mainOpen, swayX * 0.58f, swayZ, gale + turb * 0.9f, false, isDetached);
    }

    // 3.0m Stabilizer Parachute (deploys ONLY AFTER main parachute has detached at 105.6s!)
    if (stabOpen > 0.01f) {
      drawDeformableParachute(hPos, 0.94f, hSpin, hTiltZ, hTiltX, 1.00f, stabOpen, swayX * 0.45f, swayZ * 0.8f, turb * 0.7f + 0.15f, true, false);
    }
    return;
  }

  // =========================================================================
  // SEQ 4: SLOW-MOTION LIQUID METHANE RAIN & EMERGING HIGHLAND RIDGES (01:57.60 - 02:47.14)
  // =========================================================================
  if (t < 167.14f) {
    sun = V{-0.34f, 0.82f, -0.46f}.unit();
    skyTop = {44, 20, 8}; skyBot = {88, 40, 14}; hazeCol = {84, 38, 13};
    hazeDensity = 0.044f; hazeHeightScale = 0.045f; exposureGain = 0.94f;
    sunGlowAmt = 0.28f; sunScreenDir = V{-0.22f, 0.66f, -0.70f}.unit();

    F desc = s(117.6f, 167.14f, t);
    F lookDown = s(138.0f, 167.14f, t);
    camera(V{0, mix(24.f, 13.f, desc), 0}, 4.8f, 0.16f * sinf(t * 0.16f), 0.14f + 0.24f * lookDown, 5.8f);

    drawCloudLayer(28.f - desc * 6.f, t * 1.8f, t * 0.9f, {132, 64, 24}, 0.60f);
    drawCloudLayer(19.f - desc * 4.f, -t * 1.4f, t * 1.3f, {112, 52, 19}, 0.52f);

    if (t < 139.0f) {
      F hVis = 1.f - s(134.5f, 139.0f, t);
      V hPos = {-1.8f - (1.f - hVis) * 3.5f, mix(23.5f, 19.5f, desc) - 0.8f, -4.5f};
      F hTilt = 0.06f * sinf(t * 1.4f);
      drawHuygensScientificProbe(hPos, 0.56f, t * 0.22f, hTilt);
      drawDeformableParachute(hPos, 0.56f, t * 0.22f, hTilt, 0.f, 0.60f, 1.0f, 0.05f * sinf(t * 1.2f), 0.02f, 0.14f, true, false);
    }
    if (t > 126.0f) {
      huygensShadowAmt = 0.0f; // Probe is still 10+ km up — no ground shadow yet!
      drawPbrTerrain(-60, 60, -60, 38, 64, 56, 0);
    }
    return;
  }

  // =========================================================================
  // SEQ 5 & 6: 5KM->500M HIGHLANDS REVEAL, GROUNDED TOUCHDOWN & CONTINUOUS PARACHUTE COLLAPSE (02:47.14 - 04:07.19)
  // =========================================================================
  if (t < 247.19f) {
    sun = V{-0.48f, 0.68f, -0.54f}.unit();
    skyTop = {54, 26, 10}; skyBot = {118, 58, 20}; hazeCol = {106, 50, 17};

    if (t < 189.76f) {
      F u = s(167.14f, 189.0f, t);
      hazeDensity = mix(0.038f, 0.014f, u); hazeHeightScale = 0.06f;
      camera(V{0, mix(9.0f, 0.42f, u), 0}, mix(34.f, 5.2f, u), 0.42f - 0.28f * u, mix(0.84f, 0.14f, u), mix(34.f, 5.8f, u));

      F hAlt = max(0.0f, (188.12f - t) * 0.68f);
      // Ground contact shadow intensifies smoothly as probe approaches the damp soil (never detached!)
      huygensShadowAmt = s(3.2f, 0.0f, hAlt);
      drawPbrTerrain(-74, 74, -74, 74, 90, 90, 0);

      F compress = 0.035f * s(188.12f, 188.65f, t);
      // Lower fore-dome (-0.19 * 0.86 = -0.163) embeds cleanly in soil while spin-vane collar rests just above ground!
      F padY = adiriHeight(0, 0) + 0.178f - compress;
      V hPos = {0, padY + hAlt, 0};
      F hSpin = 0.4f + hAlt * 0.18f;
      F hTilt = 0.028f + 0.03f * sinf(t * 1.5f) * s(0.f, 0.5f, hAlt);
      drawHuygensScientificProbe(hPos, 0.86f, hSpin, hTilt);
      if (t < 188.12f) {
        drawDeformableParachute(hPos, 0.86f, hSpin, hTilt, 0.f, 0.96f, 1.0f, 0.05f * sinf(t * 2.f), 0.02f, 0.14f, true, false);
      } else {
        drawContinuousCollapseParachute(hPos, 0.86f, hSpin, hTilt, s(188.12f, 193.5f, t));
      }
    } else {
      hazeDensity = 0.017f; hazeHeightScale = 0.05f;
      F cobbleSweep = s(189.76f, 206.16f, t);
      F warmClose   = s(206.16f, 211.0f, t) * (1.f - s(217.5f, 220.5f, t));
      F humanRise   = s(218.41f, 225.0f, t);
      F panHorizon  = s(225.0f, 234.0f, t);
      F lookCassini = s(233.17f, 238.5f, t) * (1.f - s(243.5f, 246.5f, t));
      F liftOff     = s(243.5f, 247.19f, t);

      V tgt = mix(V{0.95f, 0.22f, 0.60f}, V{0.0f, 0.24f, 0.0f}, warmClose);
      tgt = mix(tgt, V{-2.5f + 4.5f * panHorizon, 1.45f, -5.5f}, humanRise);
      tgt = mix(tgt, V{2.8f, 5.6f, -15.0f}, lookCassini);
      tgt = mix(tgt, V{0.0f, 3.2f, -12.0f}, liftOff);

      F camAz  = mix(0.66f, 0.12f, cobbleSweep) + 0.38f * panHorizon - 0.22f * liftOff;
      F camEl  = mix(0.11f, 0.08f, warmClose) + 0.06f * humanRise - 0.26f * lookCassini + 0.22f * liftOff;
      F camRad = mix(3.9f, 2.55f, warmClose) + 2.4f * humanRise + 3.2f * liftOff;
      camera(tgt, mix(3.1f, 2.30f, warmClose) + 1.55f * humanRise + 2.4f * liftOff, camAz, camEl, camRad);

      huygensShadowAmt = 1.0f;
      drawPbrTerrain(-74, 74, -74, 74, 90, 90, 0);

      F padY = adiriHeight(0, 0) + 0.143f;
      drawHuygensScientificProbe({0, padY, 0}, 0.86f, 0.4f, 0.028f, 0.012f);
      drawContinuousCollapseParachute({0, padY, 0}, 0.86f, 0.4f, 0.028f, s(188.12f, 193.5f, t));
    }
    for (const auto& c : adiriCobbles) {
      if (len(V{c.x, 0, c.z} - eye) > 22.f) continue;
      F py0 = adiriHeight(c.x, c.z) - c.sy * 0.14f;
      pebbleMesh->draw(7, [&](V p) {
        return rotY({p.x * c.sx, p.y * c.sy, p.z * c.sz}, c.yaw) + V{c.x, py0, c.z};
      }, 0.22f, 0.78f, 0.24f, 0.14f, {195, 120, 52});
    }
    return;
  }

  // =========================================================================
  // SEQ 7: EQUATORIAL LONGITUDINAL HYDROCARBON DUNES (04:07.19 - 04:18.88)
  // =========================================================================
  if (t < 258.88f) {
    F u = s(247.19f, 258.88f, t);
    sun = V{-0.68f, 0.26f, -0.68f}.unit();
    skyTop = mix(V{54, 26, 10}, V{12, 11, 20}, u); skyBot = mix(V{118, 58, 20}, V{142, 72, 24}, u);
    hazeCol = {132, 66, 22}; hazeDensity = mix(0.020f, 0.010f, u); hazeHeightScale = 0.06f;
    F flyZ = -u * 54.f, flyX = 6.5f * sinf(u * 2.4f);
    camera(V{flyX, mix(1.35f, 11.5f, powf(u, 1.35f)), flyZ}, mix(11.5f, 38.f, u), 0.46f + 0.44f * u, mix(0.14f, 0.46f, powf(u, 1.2f)), mix(9.5f, 30.f, u));
    drawPbrTerrain(-84.f, 84.f, -162.f, 72.f, 168, 290, 1);
    return;
  }

  // =========================================================================
  // SEQ 8: 2013 CASSINI SAR RADAR PASS & DIVE INTO VID FLUMINA (04:18.88 - 04:46.31)
  // =========================================================================
  if (t < 286.31f) {
    F u = s(258.88f, 271.04f, t);
    F dive = s(271.04f, 286.31f, t);
    sun = V{-0.66f, 0.46f, 0.59f}.unit();
    skyTop = {3, 5, 10}; skyBot = {10, 9, 14};
    hazeDensity = 0.055f * powf(dive, 1.5f); hazeCol = {158, 80, 26};
    radarActive = s(259.6f, 261.0f, t) * (1.f - s(275.0f, 281.0f, t));
    radarScanX = mix(-0.56f, 0.56f, s(260.4f, 271.0f, t));
    camera(V{0, mix(1.25f, 2.35f, dive), 0}, mix(7.3f, 1.55f, dive), 0.34f - 0.30f * u - 0.14f * dive, 0.34f + 0.22f * dive, mix(7.6f, 2.95f, dive));
    titanGlobe->draw(21, [&](V p) {
      return rotX(rotY(p, 1.12f + 0.05f * u), 0.72f) * 2.85f + V{0, -0.5f, 0};
    }, 0.16f, 0.86f, 0.05f, 0.40f, {108, 174, 240});
    if (t < 276.0f) {
      V cPos = {mix(-2.9f, 2.8f, u), 2.40f - 0.16f * sq(u - 0.5f), 1.2f};
      cassiniMesh->draw(8, [&](V p) { return rotZ(rotY(p, 0.45f - 0.28f * u), -0.30f) * 0.96f + cPos; }, 0.24f, 0.88f, 0.40f, 0.24f, {242, 214, 170});
    }
    return;
  }

  // =========================================================================
  // SEQ 9 & 10: VID FLUMINA CANYON, GAPLESS 3x 170M SKYSCRAPER SCALE & LIGEIA MARE SEA PAYOFF (04:46.31 - 06:08.50)
  // =========================================================================
  {
    sun = V{-0.36f, 0.66f, 0.66f}.unit();
    skyTop = {50, 24, 9}; skyBot = {128, 64, 21}; hazeCol = {118, 56, 18};
    hazeDensity = 0.015f; hazeHeightScale = 0.085f; sunGlowAmt = 0.24f; sunScreenDir = V{-0.22f, 0.42f, 0.88f}.unit();

    F zBase    = 14.f + 26.f * s(286.31f, 307.74f, t) + 1.4f * s(307.74f, 326.5f, t) + 133.f * s(326.5f, 366.f, t);
    F lookUp   = s(289.47f, 293.0f, t) * (1.f - s(305.5f, 308.5f, t));
    F skyVis   = s(309.53f, 311.4f, t) * (1.f - s(325.54f, 326.5f, t));
    F stack2   = s(314.44f, 315.23f, t);
    F stack3   = s(315.23f, 316.36f, t);
    F lookDown = s(326.5f, 330.5f, t) * (1.f - s(339.5f, 345.5f, t));
    F openSea  = s(346.7f, 368.50f, t);

    F cx = canyonCenter(zBase);
    F camY = mix(mix(mix(2.15f, 2.75f, skyVis), 1.05f, lookDown), 1.25f, openSea);
    V camPos = {cx, camY, zBase};
    F aheadZ = zBase + 18.f;
    V tgt = {mix(canyonCenter(aheadZ), cx, openSea * 0.72f), camY + 3.1f * lookUp - 2.35f * lookDown - 0.16f * openSea, aheadZ};
    if (skyVis > 0.01f) tgt = mix(tgt, V{canyonCenter(53.f), 2.75f, 53.f}, skyVis);
    eye = camPos; aim = tgt; D = (aim - eye).unit(); X = D.cross(crossY).unit(); Y = X.cross(D);
    dist = len(aim - eye); span = mix(mix(11.0f, 11.4f, skyVis), 22.0f, openSea); foc = dist * W / span;

    drawPbrTerrain(-90.f, 90.f, 0.f, 310.f, 180, 310, 2);
    drawMethaneLiquid(-145.f, 145.f, 0.f, 620.f, (R < 534.64f ? 24 : 12), (R < 534.64f ? 64 : 40), 0.08f);

    // 100% Continuous Gapless 3 x 170m (510m total) Skyscraper Scale Reference anchored on Vid Flumina canyon floor!
    // Main tower shaft spans y=[0..0.70] in skyscraper.bin -> clamping k=0,1 at 0.70 stacks them flush roof-to-base with ZERO gaps!
    if (skyVis > 0.01f) {
      F sbZ = 53.f, sbX = canyonCenter(sbZ), h = 1.70f;
      // Grounded canyon-floor datum ring at y = 0.08
      for (int j = 0; j < 24; j++) {
        F a0 = 2.f * pi * j / 24.f, a1 = 2.f * pi * (j + 1) / 24.f;
        drawThinLine({sbX + 0.36f * cosf(a0), 0.09f, sbZ + 0.36f * sinf(a0)},
                     {sbX + 0.36f * cosf(a1), 0.09f, sbZ + 0.36f * sinf(a1)}, 0.008f, {178, 224, 250}, 0.92f);
      }
      for (int k = 0; k < 3; k++) {
        F vis = (k == 0) ? s(309.53f, 310.88f, t) : (k == 1 ? stack2 : stack3);
        if (vis < 0.01f) continue;
        F yBase = 0.08f + h * k;
        F yCap  = (k < 2) ? 0.695f : 0.78f; // Exact full-width roof deck for k=0,1; crown roof for top k=2
        skyscraperMesh->draw(91, [&](V p) {
          F py = min(p.y, yCap) / yCap;
          return rotY(V{p.x, py * vis, p.z}, 0.35f) * h + V{sbX, yBase, sbZ};
        }, 0.60f, 0.42f, 0.06f, 0.24f, {170, 214, 242});
        // Crisp horizontal architectural deck separator plate at 170m and 340m joints
        if (k > 0 && vis > 0.1f) {
          F d = 0.26f;
          V a = {sbX - d, yBase, sbZ - d}, b = {sbX + d, yBase, sbZ - d}, c = {sbX + d, yBase, sbZ + d}, dd = {sbX - d, yBase, sbZ + d};
          triFlat(px(pos(a), 0.92f), px(pos(b), 0.92f), px(pos(c), 0.92f), {214, 232, 246}, 0);
          triFlat(px(pos(a), 0.92f), px(pos(c), 0.92f), px(pos(dd), 0.92f), {214, 232, 246}, 0);
        }
      }
    }
  }
}
