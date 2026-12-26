inline F fbm(F x, F y) {
  F a = 0.f, amp = 0.5f;
  for (int i = 0; i < 4; i++) { a += amp * noise(x, y); x = x * 2.04f + 1.3f; y = y * 2.01f - 0.9f; amp *= 0.5f; }
  return a;
}
inline F ridged(F x, F y) {
  F a = 0.f, amp = 0.52f;
  for (int i = 0; i < 4; i++) { F n = 1.f - fabsf(noise(x, y) * 2.f - 1.f); a += amp * n * n; x = x * 2.09f - 0.7f; y = y * 2.05f + 1.1f; amp *= 0.48f; }
  return a;
}
inline V rotX(V p, F a) { F c = cosf(a), si = sinf(a); return {p.x, p.y * c - p.z * si, p.y * si + p.z * c}; }
inline V rotY(V p, F a) { F c = cosf(a), si = sinf(a); return {p.x * c + p.z * si, p.y, -p.x * si + p.z * c}; }
inline V rotZ(V p, F a) { F c = cosf(a), si = sinf(a); return {p.x * c - p.y * si, p.x * si + p.y * c, p.z}; }

// Adiri Highlands + Dendritic Drainage Channels + Huygens Damp Floodplain (PIA07235 inspired)
F adiriHeight(F x, F z) {
  F r = sqrtf(x * x + z * z);
  F plainMask = s(11.5f, 46.0f, r);
  F texH = pbrHighland ? pbrHighland->sampleHeight(x * 0.017f + 0.13f, z * 0.017f - 0.27f) : 0.5f;
  F gndH = pbrGround ? pbrGround->sampleHeight(x * 0.085f, z * 0.085f) : 0.5f;
  // Irregular eroded highland massifs (non-repetitive domain-warped ridges)
  F wx = x * 0.035f + 0.65f * fbm(x * 0.02f, z * 0.02f);
  F wz = z * 0.035f - 0.65f * fbm(x * 0.02f + 5.1f, z * 0.02f - 3.2f);
  F ridge = (2.6f + 9.4f * ridged(wx + 2.4f, wz - 1.9f) + 3.4f * texH) * plainMask;
  // Branching dendritic drainage channels carving into the dark floodplain
  F mainCh = expf(-sq((x - 9.5f * sinf(z * 0.052f) - 3.4f * sinf(z * 0.13f)) * 0.16f));
  F trib1  = expf(-sq((x - 13.5f - (z - 10.f) * 0.46f + 2.6f * sinf(z * 0.11f)) * 0.22f)) * s(4.f, 24.f, z);
  F trib2  = expf(-sq((x + 11.5f + (z + 7.f) * 0.44f - 2.3f * cosf(z * 0.10f)) * 0.22f)) * s(-4.f, -24.f, z);
  F carve = (mainCh * 3.1f + trib1 * 2.1f + trib2 * 1.9f) * plainMask;
  F micro = (gndH - 0.5f) * 0.16f + (noise(x * 0.52f, z * 0.52f) - 0.5f) * 0.08f;
  F padFlat = s(0.9f, 4.8f, r);
  // Real ~12 cm Huygens touchdown depression + displaced damp hydrocarbon mud rim around (0,0)
  F craterDip = -0.075f * (1.f - s(0.45f, 0.92f, r));
  F mudRim    =  0.048f * expf(-sq((r - 0.96f) * 3.8f));
  return max(-0.08f, (ridge - carve) + micro * (0.18f + 0.82f * padFlat) + craterDip + mudRim);
}

// Persistent Adiri Cobble Field (shared by renderer & analytical contact-shadow AO so ZERO pebbles hover!)
struct Cobble { F x, z, sx, sy, sz, yaw; };
vector<Cobble> adiriCobbles;
void initAdiriCobbles() {
  if (!adiriCobbles.empty()) return;
  for (int i = 0; i < 88; i++) {
    // Natural clustered river-cobble scatter matching DISR surface photo
    F ang = hsh(i, 11) * 2.f * pi;
    F distR = 1.25f + powf(hsh(i, 17), 0.72f) * 11.5f;
    F clus = (hsh(i, 19) > 0.65f) ? 0.42f : 1.0f;
    F px0 = cosf(ang) * distR + (hsh(i, 21) - 0.5f) * 0.9f * clus;
    F pz0 = sinf(ang) * distR + (hsh(i, 27) - 0.5f) * 0.9f * clus;
    F scBase = 0.075f + powf(hsh(i, 23), 1.35f) * 0.175f;
    F sx = scBase * (0.88f + 0.44f * hsh(i, 29));
    F sy = scBase * (0.52f + 0.32f * hsh(i, 37));
    F sz = scBase * (0.88f + 0.44f * hsh(i, 41));
    F yaw = hsh(i, 31) * 2.f * pi;
    adiriCobbles.push_back({px0, pz0, sx, sy, sz, yaw});
  }
}

// Analytical Contact Shadow AO for Huygens + Cobbles on Adiri Floodplain (eliminates hovering!)
inline F adiriContactAO(F x, F z) {
  F ao = 1.0f;
  // Grounded shadow directly beneath Huygens probe at (0, 0)
  F r2 = x * x + z * z;
  if (r2 < 2.6f) ao *= (0.08f + 0.92f * s(0.58f, 1.32f, sqrtf(r2)));
  // Contact shadow & basal erosion darkening beneath nearby water-ice cobbles
  if (r2 < 165.f) {
    for (const auto& c : adiriCobbles) {
      F dx = x - c.x, dz = z - c.z;
      F d2 = dx * dx + dz * dz;
      F rad = max(c.sx, c.sz) * 1.45f;
      if (d2 < rad * rad) {
        ao *= (0.32f + 0.68f * s(rad * 0.35f, rad, sqrtf(d2)));
      }
    }
  }
  return ao;
}

// Equatorial Longitudinal Hydrocarbon Dunes (Shangri-La / Belet — long parallel sinuous linear ridges, flat interdune corridors, ZERO waffle grid!)
F duneHeight(F x, F z) {
  // Long sweeping east-west longitudinal dunes with slow domain warp & Y-junctions
  F warp = 6.8f * fbm(x * 0.022f + 1.4f, z * 0.018f - 0.7f) + 2.2f * sinf(x * 0.019f);
  F freq = 0.24f; // Wide realistic ~400m interdune spacing
  F phase = (z + warp) * freq;
  F f = phase - floorf(phase);
  // Sharp asymmetric slip-face ridge sitting between flat interdune corridors (0.0..0.32 = flat corridor, 0.32..1.0 = dune ridge)
  F ridge = 0.f;
  if (f > 0.30f) {
    F u = (f - 0.30f) / 0.70f;
    F tri = (u < 0.72f) ? (u / 0.72f) : ((1.0f - u) / 0.28f); // gentle windward, steep leeward slip face
    ridge = powf(sat(tri), 1.15f);
  }
  // Irregular longitudinal crest height + secondary bifurcating ridge
  F crestVar = 0.45f + 0.85f * fbm(x * 0.032f + 4.1f, z * 0.028f - 2.3f);
  F secPhase = (z + warp * 1.35f + 3.1f) * (freq * 1.85f);
  F sf = secPhase - floorf(secPhase);
  F sec = (sf > 0.55f) ? powf(sinf((sf - 0.55f) / 0.45f * pi), 1.6f) * 0.28f * s(0.55f, 0.85f, fbm(x * 0.04f, z * 0.04f)) : 0.f;
  F windRipple = 0.04f * sinf((z + warp * 0.5f) * 2.9f + x * 0.22f) * ridge;
  return max(0.f, ridge * 1.85f * crestVar + sec + windRipple);
}

// Vid Flumina Canyon System (240-570 m deep, <600 m wide) opening into Ligeia Mare with coastal headlands & islands
inline F canyonCenter(F z) { return 8.8f * sinf(z * 0.027f) + 3.4f * sinf(z * 0.064f + 1.15f) + 1.1f * cosf(z * 0.12f); }
inline F canyonHalfWidth(F z) {
  F mouth = s(122.f, 168.f, z);
  return 2.55f + 0.44f * sinf(z * 0.082f) + 0.20f * cosf(z * 0.18f) + 64.0f * mouth * mouth;
}
F canyonHeight(F x, F z) {
  F cx = canyonCenter(z), hw = canyonHalfWidth(z), mouth = s(124.f, 166.f, z), dx = fabsf(x - cx);

  // Branching tributary side-gorges carving into the main walls
  F tribA = expf(-sq((z - 46.f - (x - cx) * 0.54f) * 0.15f)) * s(2.0f, 8.5f, x - cx);
  F tribB = expf(-sq((z - 82.f + (x - cx) * 0.48f) * 0.14f)) * s(2.0f, 8.5f, cx - x);
  F tribC = expf(-sq((z - 112.f - (x - cx) * 0.42f) * 0.13f)) * s(2.4f, 9.0f, x - cx);
  F tribCut = max({tribA, tribB, tribC}) * (1.f - mouth);

  // Natural jagged coastal headlands & rocky promontories as the canyon opens into Ligeia Mare
  F shoreWarp = (fbm(x * 0.11f + 1.3f, z * 0.11f - 2.1f) - 0.5f) * (1.4f + 11.5f * mouth);
  F wall = s(hw * 0.44f, hw * 1.05f, dx + shoreWarp);

  // Terraced water-ice bedrock ledges & fractured overhangs (550-610 m deep in gorge, tapering to rocky headlands at sea)
  F rimBase = (5.55f + 0.90f * fbm(x * 0.042f, z * 0.042f)) * (1.f - 0.78f * s(124.f, 164.f, z));
  F cliffTexH = pbrCliff ? pbrCliff->sampleHeight(x * 0.075f, z * 0.075f) : 0.5f;
  // Natural stepped horizontal ice strata (terraces, NOT sharp sawtooth spikes!)
  F terrace = (floorf(wall * 5.f) * 0.06f + 0.18f * sinf(wall * 15.f + fbm(x * 0.15f, z * 0.15f) * 2.2f)) * wall * (1.f - wall * 0.25f);
  F crag = (ridged(x * 0.16f + 3.1f, z * 0.14f - 1.4f) - 0.38f) * 1.15f * wall + (cliffTexH - 0.5f) * 0.55f * wall;

  F h = (rimBase * wall + terrace + crag) * (1.f - 0.74f * tribCut);

  // Add two distant foggy hydrocarbon-sea islands framing Ligeia Mare horizon (z ~ 188..230) so ending has real geographic depth!
  if (z > 165.f) {
    F isl1 = expf(-(sq((x - (cx - 26.f)) * 0.095f) + sq((z - 208.f) * 0.11f))) * (2.6f + 1.4f * ridged(x * 0.14f, z * 0.14f));
    F isl2 = expf(-(sq((x - (cx + 32.f)) * 0.085f) + sq((z - 226.f) * 0.10f))) * (3.1f + 1.5f * ridged(x * 0.12f + 2.f, z * 0.12f));
    h = max(h, max(isl1, isl2) - 0.35f);
  }

  if (h < 0.02f && wall < 0.08f) return -0.15f;
  return max(-0.12f, h);
}
