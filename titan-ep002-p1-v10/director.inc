#include "landing.inc"
#include "extra.inc"
void direct() {
  F t = R;
  hazeDensity = 0.0f; hazeHeightScale = 0.0f; exposureGain = 1.0f;
  radarActive = 0.0f; sunGlowAmt = 0.0f; drawSunDisc = false; cloudActive = false; cloudAlpha = 0.f;
  skyTop = {2, 4, 8}; skyBot = {5, 6, 10}; hazeCol = {185, 102, 36}; haloActive = false;
  huygensShadowAmt = 1.0f;
  if(contextualShot()) return;

  // =========================================================================
  // SEQ 1: SUN -> SATURN & TITAN (TRUE SCALE) -> CASSINI CARRYING & RELEASING COMPLETE ENCLOSED HUYGENS AEROSHELL (DEC 25, 2004) -> APPROACH (00:00 - 00:28.40)
  // =========================================================================
  if (t < 49.40000f) {
    sun = V{-0.60f, 0.36f, 0.71f}.unit();
    // 1d (15.20 - 28.40s): Official NASA Cassini carrying & releasing COMPLETE ENCLOSED 3D Huygens Entry Aeroshell!
    // Zero thin golden disc swap — same enclosed 3D aeroshell from Cassini mount through coast into Jan 14, 2005 entry!
    F sepU   = s(44.29000f, 46.51000f, t);
    F coastU = s(46.00000f, 49.40000f, t);

    V tOrbPos = mix(V{14.5f, -3.5f, -38.f}, V{0.0f, -16.2f, -5.0f}, coastU);
    F tOrbRad = mix(5.2f, 14.5f, coastU);

    V cassPos = V{-0.60f - 4.6f * sepU - 14.f * coastU, 0.15f + 1.8f * sepU + 6.f * coastU, -0.10f - 2.4f * sepU};
    V mountOff = {0.92f, -0.10f, 0.44f};
    V huygPos = cassPos + mountOff + V{3.1f * sepU, -0.35f * sepU, -3.2f * sepU};
    huygPos = mix(huygPos, V{0.0f, 0.0f, 0.0f}, coastU);

    V camTgt = mix(cassPos + V{0.40f, -0.05f, 0.15f}, huygPos, s(44.29000f, 45.53627f, t));
    F camAz  = mix(0.70f-.15f*s(39.12f,44.29f,t), 0.32f, sepU);
    camAz    = mix(camAz, 0.44f, coastU);
    F camEl  = mix(0.14f, 0.11f, coastU);
    F camRad = mix(4.8f, 6.0f, coastU);
    camera(camTgt, mix(4.6f, 4.5f, coastU), camAz, camEl, camRad);

    titanGlobe->draw(20, [&](V p) { return rotY(p, 0.45f + t * 0.004f) * tOrbRad + tOrbPos; }, 0.08f, 0.90f, 0.01f, 0.36f, {108, 172, 236});
    haloActive = true; haloCenter = tOrbPos; haloRadius = tOrbRad; haloThick = tOrbRad * 0.048f;

    // Official NASA Cassini Orbiter (stays in orbit, drifts safely away after release, never enters Titan's atmosphere)
    if (coastU < 1.f) {
      cassiniMesh->draw(8, [&](V p) { return rotZ(rotY(p, 0.38f), -0.14f) * 1.05f + cassPos; }, 0.20f, 0.88f, 0.36f, 0.16f, {242, 214, 170});
      // Structural spin-ejector adapter strut connecting Cassini to Huygens before release
      if (sepU < 0.08f) {
        drawThinLine(cassPos + V{0.42f, -0.06f, 0.20f}, huygPos, 0.06f, {158, 150, 138}, 0.78f);
      }
    }

    // Complete Enclosed 3D Huygens Entry Vehicle (Charred 60-deg front shield + smooth ribbed back cover)
    F hSpin  = (t < 44.29000f) ? 0.f : (t - 44.29000f) * 0.72f;
    F hPitch = mix(-1.26f, -0.38f, s(45.36237f, 49.40000f, t));
    F hScale = mix(0.58f, 1.00f, coastU);
    drawEnclosedAeroshell(huygPos, hScale, hSpin, hPitch, 0.f);
    return;
  }

  // =========================================================================
  // SEQ 2: HUYGENS ATMOSPHERIC ENTRY (JAN 14, 2005) & THOLIN PHOTOCHEMISTRY (00:28.40 - 01:07.04)
  // =========================================================================
  if (t < 171.78f) {
    // Camera in the vehicle's moving frame. Integrate smooth speed changes.
    auto ramp=[&](F a,F b){F u=sat((t-a)/(b-a));return (b-a)*u*u*u*(1.f-.5f*u)+max(0.f,t-b);};
    F air=s(49.4f,62.f,t), level=s(65.f,79.f,t), wide=s(69.f,82.f,t);
    F heat=s(61.7f,65.f,t)*(1-s(67.9f,70.f,t));
    F spin=.72f*(t-44.29f)-.60f*ramp(66,80);
    F travel=4.6f*(t-49.4f)-3.6f*ramp(61,76)-.7f*ramp(82,84)+.44f*ramp(130,134);
    F wind=2.5f*(t-49.4f)+9.f*(ramp(138,144)-ramp(149,155));
    F pilotOpen = s(77.91000f, 79.00000f, t);
    F bcSep     = s(79.48000f, 81.44000f, t);
    F mainOpen  = s(82.20000f, 83.46000f, t);
    F shieldSep = s(85.83000f, 89.20000f, t);
    F mainJett  = s(130.18000f, 131.44000f, t);
    F stabOpen  = s(131.50000f, 133.76000f, t);

    F gale      = s(138.8f, 143.29f, R) * (1.f - s(149.36f, 154.48f, R));
    F lowAngle  = s(98.06453f, 102.42860f, t) * (1.f - s(106.79268f, 110.33849f, t));
    F tiltUp    = s(154.48f, 158.03f, R) * (1.f - s(164.87f, 171.78f, R));
    F dimFactor = s(154.48f, 171.78f, R);
    F turb      = s(131.00232f, 138.80000f, t) * (1.f - s(149.36000f, 159.28556f, t));
    F calmSink  = s(149.36000f, 171.78000f, t);

    sun=mix(V{-.60f,.36f,.71f},V{-.3f,.84f,-.44f},level).unit();
    skyTop=mix(V{2,4,8},mix(V{134,68,22},V{42,18,7},dimFactor),air);
    skyBot=mix(V{5,6,10},mix(V{188,104,38},V{78,34,12},dimFactor),air);
    hazeCol=mix(V{178,94,32},V{72,32,11},dimFactor);
    hazeDensity=.036f*air+.026f*dimFactor;
    exposureGain=1-.16f*dimFactor; sunGlowAmt=air*(.22f+.43f*tiltUp);
    sunScreenDir=V{-.20f,.62f,-.75f}.unit();
    F shakeX=0,shakeY=0;
    F swayX=gale*.19f+(.045f+.07f*turb)*sinf(t*1.1f)*wide;
    F swayZ=(.03f+.05f*turb)*cosf(t*1.25f)*wide;
    F highCanopy = s(134.5f, 137.5f, R) * (1.f - s(143.5f, 146.5f, R));
    F underProbe = s(144.5f, 147.0f, R) * (1.f - s(151.5f, 154.5f, R));
    F closeProbe = 0.f;
    F camAz  = mix(0.28f, -0.48f, s(86.80000f, 98.06453f, t)) + 0.65f * lowAngle + 0.55f * highCanopy - 0.45f * underProbe + 0.35f * s(130.84316f, 164.09111f, t);
    F camEl  = mix(0.08f, -0.06f, gale) - 0.30f * lowAngle + 0.48f * highCanopy - 0.38f * underProbe - 0.34f * tiltUp + 0.24f * calmSink;
    F camRad = mix(7.6f, 8.8f, gale) - 2.2f * closeProbe - 1.0f * underProbe + 1.4f * calmSink;
    V camTgt = V{shakeX, mix(1.45f, 0.35f, closeProbe) + 0.30f * highCanopy + 0.45f * underProbe + 0.32f * tiltUp - 0.20f * calmSink + shakeY, 0.f};
    V hPos={.3f*swayX+.065f*sinf(.63f*t)*air,-.24f*wide+.08f*air*sinf(.46f*t)-.16f*mainOpen+.10f*stabOpen,0};
    camTgt.y-=.44f;
    camera(mix(V{0,0,0},camTgt,wide),mix(4.5f-.68f*heat,9.f+1.4f*gale+1.6f*calmSink,wide),
      mix(.44f-.59f*s(49.4f,69.f,t),camAz,wide)+.085f*air*sinf((t-49.4f)*.34f),
      mix(.11f-.12f*air,camEl,wide),mix(6.f-.8f*heat,camRad,wide));
    if(t<69){
      V ctr={0,-16.2f-10.f*s(53,68,t),-5};
      titanGlobe->draw(20,[&](V p){return rotY(p,.45f+t*.004f)*14.5f+ctr;},.08f,.90f,.01f,.36f,{108,172,236});
      haloActive=true;haloCenter=ctr;haloRadius=14.5f;haloThick=.696f;
    }
    drawCloudLayer(0,wind,-travel*7,mix(V{208,124,52},V{104,48,18},dimFactor),air*.63f);
    F hSpin=spin,hTiltZ=-.38f*(1-level)+swayX*.55f,hTiltX=swayZ*.4f;
    if(t>=79.48f)drawHuygensScientificProbe(hPos,.94f,hSpin,hTiltZ,hTiltX);
    if (shieldSep < 0.99f) {
      V shPos = hPos + V{-1.2f * shieldSep, -7.2f * shieldSep * shieldSep, 0.5f * shieldSep};
      drawHeatShield(shPos, 1.00f, spin+shieldSep*2.f,hTiltZ+shieldSep*1.5f,heat,hTiltX);
    }

    // Rear cover and pilot follow one trajectory and leave the frame before the main chute opens.
    if (t < 82.20000f) {
      V bcPos = hPos + V{0.8f * bcSep, 7.6f * bcSep * bcSep, -0.4f * bcSep};
      F coverTilt = hTiltZ - bcSep * 0.6f;
      drawBackCover(bcPos, 1.f,spin,coverTilt,hTiltX);
      V mortar = bcPos + rotZ(V{0, 0.604f, 0}, coverTilt);
      drawPilotParachute(mortar, .52f*s(0,.18f,pilotOpen), pilotOpen, swayX * 0.4f);
    }

    // Main chute remains visible during release until it has traveled beyond the frame.
    if (mainOpen > 0.01f && t < 131.50000f) {
      bool isDetached = (t >= 130.18000f);
      V mainAnchor = hPos + V{-2.6f * mainJett, 9.5f * mainJett * mainJett, -0.8f * mainJett};
      drawDeformableParachute(mainAnchor, 0.94f, hSpin, hTiltZ, hTiltX, 1.65f*s(0,.35f,mainOpen), mainOpen, swayX * 0.58f, swayZ, gale + turb * 0.9f, false, isDetached);
    }

    // 3.0m Stabilizer Parachute (deploys ONLY AFTER main parachute has detached at 105.6s!)
    if (stabOpen > 0.01f) {
      drawDeformableParachute(hPos, 0.94f, hSpin, hTiltZ, hTiltX, s(0,.35f,stabOpen), stabOpen, swayX * 0.45f, swayZ * 0.8f, turb * 0.7f + 0.15f, true, false);
    }
    return;
  }

  // =========================================================================
  // SEQ 4: SLOW-MOTION LIQUID METHANE RAIN & EMERGING HIGHLAND RIDGES (01:57.60 - 02:47.14)
  // =========================================================================
  if (t < 368.98000f) {
    sun = V{-0.48f, 0.68f, -0.54f}.unit();
    skyTop = {54, 26, 10}; skyBot = {118, 58, 20}; hazeCol = {106, 50, 17};

    if (t < 282.09f) {
      F approach=s(221.12f,266.f,t), detail=s(232,245,t)*(1-s(251,265,t)), land=s(268,281,t);
      F dt=max(0.f,270.75f-t),hAlt=.32f*dt+.012f*dt*dt;
      F drift=.09f*dt+.002f*dt*dt;
      hazeDensity=.008f+.009f*approach; hazeHeightScale=.05f;
      F pad=adiriHeight(0,0)+.143f;
      V target={-drift,pad+hAlt+1.f,0};
      target.y-=detail*(hAlt*.25f);
      camera(mix(target,V{.95f,.22f,.60f},land),mix(13.f-6.9f*approach+detail*19.f,3.1f,land),
        -.42f+1.08f*s(221,282,t),.26f+.61f*detail-.15f*approach,mix(15.f-8.f*approach+detail*17.f,3.9f,land));
      huygensShadowAmt=1-s(0,3.2f,hAlt);
      drawPbrTerrain(-74,74,-74,74,90,90,0);
      F compress = 0.035f * s(270.75000f, 271.31152f, t);
      // Lower fore-dome (-0.19 * 0.86 = -0.163) embeds cleanly in soil while spin-vane collar rests just above ground!
      F padY = adiriHeight(0, 0) + 0.178f - compress;
      V hPos = {-drift, padY + hAlt, 0};
      F hSpin = 0.4f + hAlt * 0.18f;
      F hTilt = 0.028f + 0.03f * sinf(t * 1.5f) * s(0.f, 0.5f, hAlt);
      drawHuygensScientificProbe(hPos, 0.86f, hSpin, hTilt);
      if (t < 270.75000f) {
        drawDeformableParachute(hPos, 0.86f, hSpin, hTilt, 0.f, 0.96f, 1.0f, 0.05f * sinf(t * 2.f)*s(0,1,hAlt), 0.02f*s(0,1,hAlt), 0.14f*s(0,1,hAlt), true, false);
      } else {
        settleCanopy(hPos, 0.86f, hSpin, hTilt, s(270.75000f, 276.45000f, t));
      }
    } else {
      hazeDensity = 0.017f; hazeHeightScale = 0.05f;
      F cobbleSweep = s(272.48755f, 308.97000f, t);
      F warmClose   = s(308.97000f, 324.85333f, t) * (1.f - s(332.95214f, 336.73660f, t));
      F humanRise   = s(334.58000f, 341.38000f, t);
      F panHorizon  = s(341.38000f, 347.31833f, t);
      F lookCassini = s(346.78000f, 350.23702f, t) * (1.f - s(353.48000f, 355.96035f, t));
      F liftOff     = s(353.48000f, 368.98000f, t);

      V tgt = mix(V{0.95f, 0.22f, 0.60f}, V{0.0f, 0.24f, 0.0f}, warmClose);
      tgt = mix(tgt, V{-2.5f + 4.5f * panHorizon, 1.45f, -5.5f}, humanRise);
      tgt = mix(tgt, V{2.8f, 5.6f, -15.0f}, lookCassini);
      tgt = mix(tgt, V{0.0f, 3.2f, -12.0f}, liftOff);

      F camAz  = mix(0.66f, 0.12f, cobbleSweep) + 0.16f*s(316,337,t)+0.38f * panHorizon - 0.22f * liftOff;
      F camEl  = mix(0.11f, 0.08f, warmClose) + 0.06f * humanRise - 0.26f * lookCassini + 0.22f * liftOff;
      F camRad = mix(3.9f, 2.55f, warmClose) + 2.4f * humanRise + 3.2f * liftOff;
      camera(tgt, mix(3.1f, 2.30f, warmClose) + 1.55f * humanRise + 2.4f * liftOff, camAz, camEl, camRad);

      huygensShadowAmt = 1.0f;
      drawPbrTerrain(-74, 74, -74, 74, 90, 90, 0);

      F padY = adiriHeight(0, 0) + 0.143f;
      drawHuygensScientificProbe({0, padY, 0}, 0.86f, 0.4f, 0.028f, 0.012f);
      settleCanopy({0, padY, 0}, 0.86f, 0.4f, 0.028f, s(270.75000f, 276.45000f, t));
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
  if (t < 416.69000f) {
    F u = s(368.98000f, 398.79000f, t);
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
  if (t < 456.51000f) {
    F u = s(416.69000f, 428.96000f, t);
    F dive = s(428.96000f, 456.51000f, t);
    sun = V{-0.66f, 0.46f, 0.59f}.unit();
    skyTop = {3, 5, 10}; skyBot = {10, 9, 14};
    hazeDensity = 0.055f * powf(dive, 1.5f); hazeCol = {158, 80, 26};
    radarActive = s(419.88737f, 423.75128f, t) * (1.f - s(444.80000f, 451.13000f, t));
    radarScanX = mix(-0.56f, 0.56f, s(423.44000f, 428.93925f, t));
    camera(V{0, mix(1.25f, 2.35f, dive), 0}, mix(7.3f, 1.55f, dive), 0.34f - 0.30f * u - 0.14f * dive, 0.34f + 0.22f * dive, mix(7.6f, 2.95f, dive));
    titanGlobe->draw(21, [&](V p) {
      return rotX(rotY(p, 1.12f + 0.05f * u), 0.72f) * 2.85f + V{0, -0.5f, 0};
    }, 0.16f, 0.86f, 0.05f, 0.40f, {108, 174, 240});
    if (t < 445.85500f) {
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

    F zBase    = 14.f + 26.f * s(456.51000f, 468.58188f, t) + 1.4f * s(468.58188f, 487.20000f, t) + 133.f * s(487.20000f, 553.24000f, t);
    F lookUp   = s(459.48106f, 462.80000f, t) * (1.f - s(467.70323f, 468.88000f, t));
    F skyVis   = s(470.00000f, 472.95000f, t) * (1.f - s(486.81373f, 487.20000f, t));
    F stack2   = s(478.55f,479.85f, t);
    F stack3   = s(479.85f,481.15f, t);
    F lookDown = s(487.20000f, 493.04000f, t) * (1.f - s(503.87000f, 526.32000f, t));
    F openSea  = s(534.64f,553.24f,t)*s(346.7f,368.50f,366.f);

    F cx = canyonCenter(zBase);
    F camY = mix(mix(mix(2.15f, 2.75f, skyVis), 1.05f, lookDown), 1.25f, openSea);
    V camPos = {cx, camY, zBase};
    F aheadZ = zBase + 18.f;
    V tgt = {mix(canyonCenter(aheadZ), cx, openSea * 0.72f), camY + 3.1f * lookUp - 2.35f * lookDown - 0.16f * openSea, aheadZ};
    if (skyVis > 0.01f) tgt = mix(tgt, V{canyonCenter(53.f), 2.75f, 53.f}, skyVis);
    eye = camPos; aim = tgt; D = (aim - eye).unit(); X = D.cross(crossY).unit(); Y = X.cross(D);
    dist = len(aim - eye); span = mix(mix(11.0f, 11.4f, skyVis), 22.0f, openSea); foc = dist * W / span;

    drawPbrTerrain(-90.f, 90.f, 0.f, 310.f, 180, 310, 2);
    drawMethaneLiquid(-145.f, 145.f, 0.f, 620.f, 12, 40, 0.08f);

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
        F vis = (k == 0) ? s(470.00000f, 472.12968f, t) : (k == 1 ? stack2 : stack3);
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
