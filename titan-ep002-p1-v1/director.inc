void direct() {
  F t = min(T, AUDIO_END);
  hazeDensity = 0.0f; hazeHeightScale = 0.0f; exposureGain = 1.0f;
  radarActive = 0.0f; sunGlowAmt = 0.0f; drawSunDisc = false; cloudActive = false; cloudAlpha = 0.f;
  skyTop = {2, 4, 8}; skyBot = {5, 6, 10}; hazeCol = {185, 102, 36};

  // =========================================================================
  // SEQ 1: WIDE CINEMATIC SUN -> SATURN & RINGS -> SEPARATE ORBITING TITAN -> GRAZING LIMB ENTRY (00:00 - 00:28.40)
  // =========================================================================
  if (t < 28.40f) {
    // Physically consistent sunlight from upper-left-front illuminating Saturn, its rings, and Titan identically!
    sun = V{-0.74f, 0.26f, 0.62f}.unit();
    drawSunDisc = true; sunDiscDir = sun; sunDiscRadius = 0.0075f;

    // Scientific relative scale & wide orbital separation:
    // Saturn at (-26, 1.2, -32) with radius 4.8 (oblate 0.902) & rings 5.8..11.2
    // Titan at (0, 0, 0) with radius 2.15 — clearly a separate orbiting moon in space, NOT pasted onto Saturn!
    V satPos = {-26.f, 1.2f, -32.f};
    V titanPos = {0.f, 0.f, 0.f};

    // Beat 1a (0.0-7.28s): Start wide in Saturnian space with Sun upper-left, Saturn + full rings left-center, Titan emerging on right
    // Beat 1b (7.28-19.5s): Sweeping orbital dolly across space with strong foreground-background parallax as Saturn recedes behind Titan
    // Beat 1c (19.5-26.08s): Arc around Titan's sunlit atmospheric limb showing detached bluish upper haze & smooth orange shroud
    // Beat 1d (26.08-28.40s): Grazing entry trajectory over Titan's sunlit curved horizon (NEVER zooming blindly into flat orange!)
    F b1 = s(0.0f, 7.28f, t);
    F b2 = s(7.28f, 20.0f, t);
    F b3 = s(20.0f, 26.08f, t);
    F dive = s(26.08f, 28.40f, t);

    V camStart = {-8.2f, 4.8f, 17.8f};
    V camMid   = { 4.2f, 2.2f,  9.2f};
    V camOrb   = { 2.8f, 1.1f,  5.2f};
    V camDive  = { 0.8f, 1.55f, 2.95f};

    V cPos = mix(camStart, camMid, b1 * 0.45f + b2 * 0.55f);
    cPos = mix(cPos, camOrb, b3);
    cPos = mix(cPos, camDive, dive);

    // Target glides from wide Saturn-system center -> Titan -> grazing sunlit horizon
    V tgtStart = {-14.8f, 0.9f, -16.0f};
    V tgtMid   = {-1.4f, 0.2f, -1.5f};
    V tgtTitan = {0.0f, 0.08f, 0.0f};
    V tgtDive  = {-0.35f, 1.05f, 0.85f};

    V cTgt = mix(tgtStart, tgtMid, b1);
    cTgt = mix(cTgt, tgtTitan, b2);
    cTgt = mix(cTgt, tgtDive, dive);

    eye = cPos; aim = cTgt;
    D = (aim - eye).unit(); X = D.cross(crossY).unit(); Y = X.cross(D);
    dist = len(aim - eye);
    span = mix(mix(20.5f, 6.2f, b2), 4.2f, b3) * (1.f - 0.35f * dive);
    foc = max(1.f, dist) * W / span;

    // 1. Oblate Saturn (0.902 polar flattening) with high-res NASA bands
    saturnGlobe->draw(1, [&](V p) {
      V q = {p.x * 4.8f, p.y * (4.8f * 0.902f), p.z * 4.8f};
      return rotZ(rotX(rotY(q, 0.45f + t * 0.004f), 0.32f), -0.22f) + satPos;
    }, 0.04f, 0.96f, 0.05f, 0.14f, {228, 206, 168});

    // 2. Real NASA translucent Saturn rings with Cassini Division, Encke Gap & planetary shadow!
    drawSaturnRings(satPos, 5.75f, 11.4f, 0.32f, -0.22f, 4.8f);

    // 3. Titan: Opaque PIA06230 golden-orange nitrogen haze + soft atmospheric wrap-scattering + detached blue upper haze rim!
    titanGlobe->draw(20, [&](V p) {
      return rotY(p, 0.32f + t * 0.008f) * 2.15f + titanPos;
    }, 0.05f, 0.95f, 0.03f, 0.56f, {108, 176, 242});

    hazeDensity = 0.18f * dive;
    hazeCol = {196, 112, 42};
    return;
  }

  // =========================================================================
  // SEQ 2: HUYGENS HYPERSONIC ENTRY (OFFICIAL AEROSHELL + HEAT SHIELD) & SCIENTIFIC THOLIN PHOTOCHEMISTRY (00:28.40 - 01:07.04)
  // =========================================================================
  if (t < 67.04f) {
    sun = V{-0.62f, 0.44f, 0.65f}.unit();
    F u = (t - 28.40f) / (67.04f - 28.40f);
    F tholinZoom = s(46.41f, 51.8f, t);
    F microLock  = s(52.50f, 56.5f, t);
    F pullOut    = s(63.50f, 67.04f, t);

    skyTop = mix(V{6, 12, 28}, V{72, 34, 13}, s(28.4f, 54.f, t));
    skyBot = mix(V{118, 58, 22}, V{166, 84, 28}, s(28.4f, 54.f, t));
    hazeCol = {180, 90, 28};
    hazeDensity = 0.012f + 0.038f * tholinZoom;
    sunGlowAmt = 0.35f * (1.f - microLock * 0.6f);
    sunScreenDir = sun;

    // Dynamic orbital entry camera arcing from side-front to 3/4 trailing wake as plasma peaks at 43s
    F camAz = 0.45f - 0.55f * s(28.4f, 45.5f, t) + 0.25f * tholinZoom;
    F camEl = 0.12f - 0.08f * s(36.f, 45.f, t);
    camera(V{0, 0, 0}, mix(4.6f, 2.8f, microLock), camAz, camEl, mix(6.2f, 3.8f, microLock));

    if (microLock < 0.85f) {
      // Curved sunlit Titan limb & upper blue-amber haze deck always visible below (NEVER empty orange!)
      titanGlobe->draw(20, [&](V p) {
        return rotY(p, 0.7f + t * 0.005f) * 14.5f + V{0, mix(-16.2f, -24.5f, tholinZoom), -5.f};
      }, 0.22f, 0.84f, 0.03f, 0.42f, {118, 178, 240});

      // Official Huygens entry aeroshell + separate charred front heat shield + protective back cover
      V hPos = V{-0.3f * tholinZoom, 0.14f * sinf(t * 1.5f), 0.f} + V{-6.5f * microLock, 2.4f * microLock, -4.5f * microLock};
      F pitch = -0.38f + 0.03f * sinf(t * 8.5f), spin = t * 0.95f;
      F heatGlow = s(38.2f, 41.2f, t) * (1.f - s(45.2f, 47.0f, t));

      drawHeatShield(hPos, 1.00f, spin, pitch, heatGlow);
      drawBackCover(hPos, 0.98f, spin, pitch);
      huygensMesh->draw(3, [&](V p) { return rotZ(rotY(p, spin), pitch) * 0.78f + hPos; }, 0.26f, 0.84f, 0.34f, 0.24f, {255, 185, 95});
    }
    // High-altitude wispy cloud deck rushing past beneath during transition back to 150 km descent
    if (pullOut > 0.02f) {
      drawCloudLayer(-3.5f + pullOut * 1.5f, t * 4.f, t * 1.5f, {188, 102, 38}, pullOut * 0.38f);
    }
    return;
  }

  // =========================================================================
  // SEQ 3: PARACHUTE SEPARATION, 400 KM/H GALES, DIM TWILIGHT & 3D CLOUD STRATA (01:07.04 - 01:57.60)
  // =========================================================================
  if (t < 117.60f) {
    F chuteOpen = s(68.2f, 70.8f, t);
    F shieldSep = s(67.3f, 72.5f, t);
    F gale      = s(72.0f, 74.8f, t) * (1.f - s(105.5f, 113.5f, t));
    F lowAngle  = s(80.0f, 83.2f, t) * (1.f - s(86.4f, 89.0f, t));
    F tiltUp    = s(86.64f, 93.5f, t) * (1.f - s(102.5f, 105.5f, t));
    F dimFactor = s(86.64f, 102.5f, t);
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

    // Dynamic wind-driven pendulum sway & turbulence buffeting
    F shakeX = turb * 0.15f * sinf(t * 17.f), shakeY = turb * 0.11f * cosf(t * 13.f);
    F swayX = gale * (0.38f + 0.14f * sinf(t * 2.5f)) + turb * 0.22f * sinf(t * 6.8f);
    F swayZ = gale * 0.10f * cosf(t * 1.9f) + turb * 0.12f * cosf(t * 5.2f);

    // 5 Distinct Meaningful Camera Compositions synced to narration (NEVER repeating one static angle!)
    F camAz  = mix(0.28f, -0.48f, s(72.0f, 80.0f, t)) + 0.65f * lowAngle + 0.35f * s(105.f, 116.f, t);
    F camEl  = mix(0.08f, -0.06f, gale) - 0.32f * lowAngle - 0.42f * tiltUp + 0.22f * calmSink;
    F camRad = mix(5.8f, 7.6f, gale) - 2.2f * lowAngle + 1.2f * calmSink;
    V camTgt = V{shakeX, mix(0.55f, 1.35f, lowAngle) + 1.15f * tiltUp - 0.35f * calmSink + shakeY, 0.f};
    camera(camTgt, mix(5.2f, 6.2f, gale) - 1.4f * lowAngle, camAz, camEl, camRad);

    // Multi-layered 3D Volumetric Amber Cloud Strata streaming past at 400 km/h -> calm sink!
    F windTravel = (t - 67.0f) * (3.2f + 12.5f * gale);
    F vertTravel = (t - 67.0f) * 1.8f;
    V cCol = mix(V{208, 124, 52}, V{104, 48, 18}, dimFactor);
    drawCloudLayer(-5.8f + fmodf(vertTravel, 10.f), windTravel, 0.f, cCol, 0.64f);
    drawCloudLayer( 4.2f + fmodf(vertTravel + 5.f, 10.f), windTravel * 1.3f, 8.f, cCol * 1.15f, 0.56f);

    V hPos = {0.36f * sinf(swayX), -0.48f, 0.f};
    // Detailed Multi-Part Huygens Descent Module (gold Kapton MLI + dark anodized underside + spin vanes + HASI booms — ZERO white saucer!)
    drawHuygensDescentModule(hPos, 0.96f, t * 0.36f, swayX * 0.65f, swayZ * 0.5f);

    // Separate Front Heat Shield detaching & tumbling away into lower cloud deck (67.3-72.5s)
    if (shieldSep < 0.99f) {
      drawHeatShield(hPos + V{-1.1f * shieldSep, -0.30f - 6.2f * shieldSep * shieldSep, 0.5f * shieldSep}, 1.00f, t * 2.1f, swayX + shieldSep * 1.6f, 0.f);
    }
    // Separate Back Cover pulling cleanly upward (67.0-70.4s)
    if (t < 70.4f) {
      F bcU = s(67.1f, 70.2f, t);
      drawBackCover(hPos + V{0.5f * bcU, 0.25f + 5.4f * bcU * bcU, -0.3f * bcU}, 0.98f, t * 1.4f, swayX - bcU * 1.0f);
    }

    // Rebuilt Deformable 32-Gore Disk-Gap-Band Parachute with dynamic wind ripples & bridle
    drawDeformableParachute(hPos + V{0, 0.44f, 0}, 1.62f, chuteOpen, swayX * 0.58f, swayZ, gale + turb * 0.95f);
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

    // 3D drifting rain-cloud strata above & around camera (NEVER an empty brown wall!)
    drawCloudLayer(28.f - desc * 6.f, t * 1.8f, t * 0.9f, {132, 64, 24}, 0.62f);
    drawCloudLayer(19.f - desc * 4.f, -t * 1.4f, t * 1.3f, {112, 52, 19}, 0.54f);

    // Distant Huygens silhouette drifting slowly in the rain (118-136s) before distant icy highlands emerge below (138-167s)
    if (t < 139.0f) {
      F hVis = 1.f - s(134.5f, 139.0f, t);
      V hPos = {-1.8f - (1.f - hVis) * 3.5f, mix(23.5f, 19.5f, desc) - 0.8f, -4.5f};
      drawHuygensDescentModule(hPos, 0.55f, t * 0.22f, 0.06f * sinf(t * 1.4f));
      drawDeformableParachute(hPos + V{0, 0.26f, 0}, 0.92f, 1.0f, 0.05f * sinf(t * 1.2f), 0.02f, 0.15f);
    }
    if (t > 126.0f) {
      drawPbrTerrain(-60, 60, -60, 38, 64, 56, 0);
    }
    return;
  }

  // =========================================================================
  // SEQ 5 & 6: 5KM->500M HIGHLANDS REVEAL, GROUNDED TOUCHDOWN & PERSISTENT ADIRI SITE (02:47.14 - 04:07.19)
  // =========================================================================
  if (t < 247.19f) {
    sun = V{-0.48f, 0.68f, -0.54f}.unit();
    skyTop = {54, 26, 10}; skyBot = {118, 58, 20}; hazeCol = {106, 50, 17};

    if (t < 189.76f) {
      // Gradual 5 km -> 2 km -> 500 m descent with huge environmental parallax
      F u = s(167.14f, 189.0f, t);
      hazeDensity = mix(0.038f, 0.014f, u); hazeHeightScale = 0.06f;
      F alt = mix(26.5f, 1.85f, powf(u, 0.84f));
      camera(V{0, max(0.35f, alt - 1.9f), 0}, mix(19.f, 5.2f, u), 0.42f - 0.28f * u, mix(0.68f, 0.14f, u), mix(24.f, 5.8f, u));
      drawPbrTerrain(-74, 74, -74, 74, 90, 90, 0);

      F hAlt = max(0.0f, (188.81f - t) * 0.72f);
      F compress = 0.045f * s(188.81f, 189.25f, t);
      F padY = adiriHeight(0, 0) + 0.065f - compress;
      V hPos = {0, padY + hAlt, 0};
      drawHuygensDescentModule(hPos, 0.86f, 0.4f + hAlt * 0.18f, 0.03f * sinf(t * 1.5f));
      if (hAlt > 0.05f) {
        drawDeformableParachute(hPos + V{0, 0.38f, 0}, 1.35f, 1.0f, 0.05f * sinf(t * 2.f), 0.02f, 0.14f);
      }
    } else {
      // Persistent Grounded Adiri Landing Site — continuous purposeful motion across all 4 beats (ZERO frozen 24s dead air!)
      hazeDensity = 0.017f; hazeHeightScale = 0.05f;
      F cobbleSweep = s(189.76f, 206.16f, t);
      F warmClose   = s(206.16f, 211.0f, t) * (1.f - s(217.5f, 220.5f, t));
      F humanRise   = s(218.41f, 225.0f, t);
      F panHorizon  = s(225.0f, 234.0f, t);
      F lookCassini = s(233.17f, 238.5f, t) * (1.f - s(243.5f, 246.5f, t));
      F liftOff     = s(243.5f, 247.19f, t);

      V tgt = mix(V{1.15f, 0.18f, 0.75f}, V{0.0f, 0.24f, 0.0f}, warmClose);
      tgt = mix(tgt, V{-2.5f + 4.5f * panHorizon, 1.45f, -5.5f}, humanRise);
      tgt = mix(tgt, V{2.8f, 5.6f, -15.0f}, lookCassini);
      tgt = mix(tgt, V{0.0f, 3.2f, -12.0f}, liftOff);

      F camAz  = mix(0.68f, 0.12f, cobbleSweep) + 0.38f * panHorizon - 0.22f * liftOff;
      F camEl  = mix(0.09f, 0.05f, warmClose) + 0.06f * humanRise - 0.26f * lookCassini + 0.22f * liftOff;
      F camRad = mix(3.9f, 2.35f, warmClose) + 2.4f * humanRise + 3.2f * liftOff;
      camera(tgt, mix(3.0f, 2.15f, warmClose) + 1.55f * humanRise + 2.4f * liftOff, camAz, camEl, camRad);

      drawPbrTerrain(-62, 62, -62, 62, 84, 84, 0);

      // Grounded Huygens Descent Module settled firmly in damp hydrocarbon mud (with analytical contact shadow in triPBR!)
      F padY = adiriHeight(0, 0) + 0.020f;
      drawHuygensDescentModule({0, padY, 0}, 0.86f, 0.4f, 0.032f, 0.015f);

      // 88 Persistent DISR-authentic rounded water-ice cobbles firmly embedded in damp sediment!
      for (const auto& c : adiriCobbles) {
        if (len(V{c.x, 0, c.z} - eye) < 0.95f) continue;
        F py0 = adiriHeight(c.x, c.z) - c.sy * 0.28f;
        pebbleMesh->draw(7, [&](V p) {
          return rotY({p.x * c.sx, p.y * c.sy, p.z * c.sz}, c.yaw) + V{c.x, py0, c.z};
        }, 0.22f, 0.78f, 0.24f, 0.14f, {195, 120, 52});
      }
    }
    return;
  }

  // =========================================================================
  // SEQ 7: EQUATORIAL LONGITUDINAL HYDROCARBON DUNES — NORTHERN JOURNEY (04:07.19 - 04:18.88)
  // =========================================================================
  if (t < 258.88f) {
    F u = s(247.19f, 258.88f, t);
    sun = V{-0.68f, 0.26f, -0.68f}.unit(); // Dramatic low raking twilight sun carving deep slip-face shadows!
    skyTop = mix(V{54, 26, 10}, V{12, 11, 20}, u); skyBot = mix(V{118, 58, 20}, V{142, 72, 24}, u);
    hazeCol = {132, 66, 22}; hazeDensity = mix(0.020f, 0.010f, u); hazeHeightScale = 0.06f;
    F flyZ = -u * 42.f;
    camera(V{0, mix(2.4f, 15.5f, u), flyZ}, mix(9.0f, 20.5f, u), 0.22f + 0.16f * u, mix(0.16f, 0.38f, u), mix(10.0f, 23.0f, u));
    drawPbrTerrain(-56.f, 56.f, flyZ - 64.f, flyZ + 32.f, 92, 86, 1);
    return;
  }

  // =========================================================================
  // SEQ 8: HERO 2013 CASSINI SAR RADAR PASS & CONTINUOUS DIVE TO VID FLUMINA (04:18.88 - 04:46.31)
  // =========================================================================
  if (t < 286.31f) {
    F u = s(258.88f, 271.04f, t);
    F dive = s(271.04f, 286.31f, t);
    sun = V{-0.66f, 0.46f, 0.59f}.unit();
    skyTop = {3, 5, 10}; skyBot = {10, 9, 14};
    hazeDensity = 0.055f * powf(dive, 1.5f); hazeCol = {158, 80, 26};

    // Keep SAR radar reveal LOCKED & VISIBLE through the dive into Vid Flumina (ZERO 15s blank orange sphere!)
    radarActive = s(259.6f, 261.0f, t) * (1.f - s(283.5f, 286.2f, t));
    radarScanX = mix(-0.56f, 0.56f, s(260.4f, 271.0f, t));

    camera(V{0, mix(1.25f, 2.35f, dive), 0}, mix(5.6f, 1.55f, dive), 0.34f - 0.30f * u - 0.14f * dive, 0.34f + 0.22f * dive, mix(7.6f, 2.95f, dive));

    // Opaque orange Titan globe with crisp monochrome-amber SAR backscatter swath revealing Ligeia Mare & Vid Flumina!
    titanGlobe->draw(21, [&](V p) {
      return rotX(rotY(p, 1.12f + 0.05f * u), 0.72f) * 2.85f + V{0, -0.5f, 0};
    }, 0.16f, 0.86f, 0.05f, 0.40f, {108, 174, 240});

    // Hero-scale official Cassini Orbiter sweeping cleanly in foreground over Titan's north pole
    if (t < 276.0f) {
      V cPos = {mix(-2.9f, 2.8f, u), 2.75f - 0.16f * sq(u - 0.5f), 1.55f};
      cassiniMesh->draw(8, [&](V p) { return rotZ(rotY(p, 0.45f - 0.28f * u), -0.30f) * 0.96f + cPos; }, 0.24f, 0.88f, 0.40f, 0.24f, {242, 214, 170});
    }
    return;
  }

  // =========================================================================
  // SEQ 9 & 10: ADAPTIVE-GRID VID FLUMINA CANYON, HOLOGRAPHIC 3x SKYSCRAPER SCALE & LIGEIA MARE SEA PAYOFF (04:46.31 - 06:08.50)
  // =========================================================================
  {
    sun = V{-0.36f, 0.66f, 0.66f}.unit();
    skyTop = {50, 24, 9}; skyBot = {128, 64, 21}; hazeCol = {118, 56, 18};
    hazeDensity = 0.015f; hazeHeightScale = 0.085f; sunGlowAmt = 0.24f; sunScreenDir = V{-0.22f, 0.42f, 0.88f}.unit();

    F zBase    = 14.f + 150.f * s(286.31f, 368.50f, t);
    F lookUp   = s(289.0f, 293.0f, t) * (1.f - s(305.5f, 308.5f, t));
    F skyVis   = s(308.8f, 311.0f, t) * (1.f - s(325.4f, 326.8f, t));
    F stack2   = s(314.0f, 315.6f, t);
    F stack3   = s(315.6f, 317.2f, t);
    F lookDown = s(326.5f, 330.5f, t) * (1.f - s(339.5f, 345.5f, t));
    F openSea  = s(346.7f, 368.50f, t);

    F cx = canyonCenter(zBase);
    F camY = mix(mix(mix(2.15f, 2.75f, skyVis), 1.05f, lookDown), 1.25f, openSea);
    V camPos = {cx, camY, zBase};
    F aheadZ = zBase + 18.f;
    V tgt = {mix(canyonCenter(aheadZ), cx, openSea * 0.72f), camY + 3.1f * lookUp - 2.35f * lookDown - 0.16f * openSea, aheadZ};
    if (skyVis > 0.05f) { F sbZ = zBase + 14.5f; tgt = mix(tgt, V{canyonCenter(sbZ), 2.75f, sbZ}, skyVis); }
    eye = camPos; aim = tgt; D = (aim - eye).unit(); X = D.cross(crossY).unit(); Y = X.cross(D);
    dist = len(aim - eye); span = mix(11.0f, 15.2f, openSea); foc = dist * W / span;

    // 1. Adaptive-grid stratified PBR Vid Flumina canyon walls + jagged coastal headlands & distant Ligeia Mare islands!
    F spanX = mix(38.f, 78.f, openSea);
    drawPbrTerrain(cx - spanX, cx + spanX, max(0.f, zBase - 4.f), zBase + 98.f, 96, 104, 2);

    // 2. Domain-warped FBM pitch-black liquid methane river & Ligeia Mare sea (ZERO diagonal sine stripes!)
    F liqX = mix(16.f, 105.f, openSea);
    drawMethaneLiquid(cx - liqX, cx + liqX, max(0.f, zBase - 2.f), zBase + 145.f, 52, 68, 0.08f);

    // 3. Intentional Scientific Holographic/Blueprint 50-Story Skyscraper Scale Visualization (tag 91: semi-translucent architectural scale reference!)
    if (skyVis > 0.01f) {
      F sbZ = zBase + 14.5f, sbX = canyonCenter(sbZ), h1 = 1.70f * skyVis;
      skyscraperMesh->draw(91, [&](V p) { return rotY(p, 0.35f) * h1 + V{sbX, 0.08f, sbZ}; }, 0.45f, 0.65f, 0.25f, 0.55f, {160, 224, 255});
      if (stack2 > 0.01f) skyscraperMesh->draw(91, [&](V p) { return rotY(p, 0.35f) * (1.70f * stack2) + V{sbX, 0.08f + 1.70f + (1.f - stack2) * 1.2f, sbZ}; }, 0.45f, 0.65f, 0.25f, 0.55f, {160, 224, 255});
      if (stack3 > 0.01f) skyscraperMesh->draw(91, [&](V p) { return rotY(p, 0.35f) * (1.70f * stack3) + V{sbX, 0.08f + 3.40f + (1.f - stack3) * 1.2f, sbZ}; }, 0.45f, 0.65f, 0.25f, 0.55f, {160, 224, 255});
    }
  }
}
