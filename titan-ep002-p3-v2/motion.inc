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
  F craterDip = -0.042f * (1.f - s(0.42f, 0.96f, r));
  F mudRim    =  0.022f * expf(-sq((r - 1.02f) * 3.5f));
  return max(-0.08f, (ridge - carve) + micro * (0.18f + 0.82f * padFlat) + craterDip + mudRim);
}

// Persistent Adiri Cobble Field (shared by renderer & analytical contact-shadow AO so ZERO pebbles hover!)
struct Cobble { F x, z, sx, sy, sz, yaw; };
vector<Cobble> adiriCobbles;
void initAdiriCobbles() {
  if (!adiriCobbles.empty()) return;
  for (int i = 0; i < 220; i++) {
    // Natural clustered river-cobble scatter matching DISR surface photo
    F ang = hsh(i, 11) * 2.f * pi;
    F distR = 0.95f + powf(hsh(i, 17), 1.25f) * 6.5f;
    F clus = (hsh(i, 19) > 0.65f) ? 0.42f : 1.0f;
    F px0 = cosf(ang) * distR + (hsh(i, 21) - 0.5f) * 0.9f * clus;
    F pz0 = sinf(ang) * distR + (hsh(i, 27) - 0.5f) * 0.9f * clus;
    F scBase = 0.025f + powf(hsh(i, 23), 1.35f) * 0.028f;
    F sx = scBase * (0.88f + 0.44f * hsh(i, 29));
    F sy = scBase * (0.52f + 0.32f * hsh(i, 37));
    F sz = scBase * (0.88f + 0.44f * hsh(i, 41));
    F yaw = hsh(i, 31) * 2.f * pi;
    adiriCobbles.push_back({px0, pz0, sx, sy, sz, yaw});
  }
}

// Analytical Contact Shadow AO for Huygens + Cobbles on Adiri Floodplain (eliminates hovering!)
inline F huygensShadowAmt = 1.0f;
F adiriContactAO(F x, F z) {
  F ao = 1.0f;
  // Grounded Huygens probe hull & perimeter contact shadow (scales smoothly as probe descends to soil — zero detached shadow!)
  F r2 = x * x + z * z;
  if (r2 < 2.8f) {
    F probeAO = 0.10f + 0.90f * s(0.62f, 1.34f, sqrtf(r2));
    ao *= mix(1.0f, probeAO, sat(huygensShadowAmt));
  }
  // Soft contact shadow under collapsed stabilizer parachute downwind at (-1.85, -0.85)
  F cr2 = sq(x + 1.85f) + sq(z + 0.85f);
  if (cr2 < 2.2f && huygensShadowAmt > 0.95f) {
    ao *= (0.58f + 0.42f * s(0.45f, 1.35f, sqrtf(cr2)));
  }
  for (const auto& c : adiriCobbles) {
      F dx = x - c.x, dz = z - c.z;
      F d2 = dx * dx + dz * dz;
      F rad = max(c.sx, c.sz) * 1.45f;
      if (d2 < rad * rad) {
        ao *= (0.32f + 0.68f * s(rad * 0.35f, rad, sqrtf(d2)));
      }
    }
  return ao;
}

// Equatorial Longitudinal Hydrocarbon Dunes (Shangri-La / Belet — long parallel sinuous linear ridges, flat interdune corridors, ZERO waffle grid!)
F duneHeight(F x,F z) {
 F bend=9.0f*sinf(.026f*x)+4.8f*fbm(x*.025f,z*.014f);
 F ph=(z+bend)*.064f, f=ph-floorf(ph);
 F ridge=s(.07f,.64f,f)*(1.f-s(.64f,.95f,f));
 F tall=2.0f+2.0f*fbm(x*.032f,z*.025f);
 F tail=.72f+.28f*noise(x*.019f,z*.018f);
 F rip=.055f*sinf(4.3f*(z+bend)+1.1f*sinf(x*.35f));
 return ridge*tall*tail+0.23f*fbm(x*.045f,z*.035f)+rip*ridge;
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
  F cliffTexH = pbrCliff ? (T<31.26f?approach:pbrCliff)->sampleHeight(x * 0.075f, z * 0.075f) : 0.5f;
  // Natural stepped horizontal ice strata (terraces, NOT sharp sawtooth spikes!)
  F terrace = (wall * 0.30f + 0.18f * sinf(wall * 15.f + fbm(x * 0.15f, z * 0.15f) * 2.2f)) * wall * (1.f - wall * 0.25f);
  F crag = (ridged(x * 0.16f + 3.1f, z * 0.14f - 1.4f) - 0.38f) * 0.75f * wall + (cliffTexH - 0.5f) * 0.55f * wall;

  F h = (rimBase * wall + terrace + crag) * (1.f - 0.74f * tribCut);

  // Add two distant foggy hydrocarbon-sea islands framing Ligeia Mare horizon (z ~ 188..230) so ending has real geographic depth!
  if (z > 165.f) {
    F isl1 = expf(-(sq((x - (cx - 16.f)) * 0.095f) + sq((z - 208.f) * 0.11f))) * (2.6f + 1.4f * ridged(x * 0.14f, z * 0.14f));
    F isl2 = expf(-(sq((x - (cx + 21.f)) * 0.085f) + sq((z - 226.f) * 0.10f))) * (3.1f + 1.5f * ridged(x * 0.12f + 2.f, z * 0.12f));
    h = max(h, max(isl1, isl2) - 0.35f);
  }

  if (h < 0.02f && wall < 0.08f) return -0.15f;
  return max(-0.12f, h);
}

// =========================================================================
// PART 2 TERRAIN HEIGHTFIELDS (1 unit = 100 meters, sea surface y = 0.08)
// =========================================================================
F krakenBasinHeight(F x, F z) {
  F channelWeb = sinf(x * 0.085f + 2.2f * fbm(x * 0.03f, z * 0.03f)) * cosf(z * 0.048f - 1.6f * fbm(x * 0.025f, z * 0.025f));
  F landBridge = s(22.f, 52.f, z) * (1.f - s(92.f, 132.f, z));
  F openKraken = s(108.f, 155.f, z);
  F coastRim   = s(52.f, 108.f, fabsf(x - 14.f * sinf(z * 0.018f)));
  F islands    = s(0.56f, 0.78f, fbm(x * 0.024f + 4.1f, z * 0.024f - 2.7f)) * (1.f - 0.65f * openKraken);
  F h = -0.35f;
  h = max(h, (-0.25f + 2.8f * s(0.08f, 0.52f, channelWeb) + 1.6f * ridged(x * 0.04f, z * 0.04f)) * landBridge);
  h = max(h, (-0.20f + 5.2f * coastRim * (0.45f + 0.55f * ridged(x * 0.035f, z * 0.035f))));
  h = max(h, (-0.18f + 2.4f * islands));
  return h;
}
F seldonCenter(F z) { return 4.5f * sinf(z * 0.038f + 0.6f) + 1.8f * cosf(z * 0.085f); }
F seldonHeight(F x, F z) {
  F cx = seldonCenter(z), dx = fabsf(x - cx);
  F pinch = s(14.f, 44.f, z) * (1.f - s(78.f, 118.f, z));
  F halfW = mix(22.0f, 3.1f, pinch) + 0.9f * sinf(z * 0.14f);
  F bank = s(halfW - 0.8f, halfW + 5.5f, dx);
  F scour = ridged(x * 0.11f, z * 0.09f);
  return max(-0.22f, (2.6f + 2.2f * scour) * bank - 0.15f * (1.f - bank));
}
F seabedDepthBase = -1.70f;
F seabedSlopeMode = 0.0f;
F seabedHeight(F x, F z) {
  F macro = 0.22f * (fbm(x * 0.065f + 1.1f, z * 0.055f - 2.4f) - 0.45f);
  F gully = -0.14f * expf(-sq((x - 2.6f * sinf(z * 0.16f)) * 0.34f));
  F undul = 0.14f * fbm(x * 0.19f + 2.1f, z * 0.19f - 1.3f) + 0.08f * ridged(x * 0.38f, z * 0.38f);
  if (seabedSlopeMode > 0.5f) {
    F drop = s(18.f, 68.f, z);
    F shelfY = mix(-0.85f, -3.12f, drop);
    F ridge = 0.28f * ridged(x * 0.09f + 1.4f, z * 0.09f) * (0.35f + 0.65f * drop);
    return shelfY + macro * 0.6f + undul + ridge;
  }
  return seabedDepthBase + macro + gully + undul + .68f*s(.48f,.82f,ridged(x*.41f,z*.32f))*s(1.1f,3.6f,fabsf(x)) + .018f*noise(x*3,z*3);
}
int erosionMech = 2;
F erosionProg = 0.0f;
F erosionShoreHeight(F x, F z) {
  F initShore = 18.0f + 5.2f * sinf(x * 0.19f + 0.4f) + 2.8f * cosf(x * 0.41f - 0.9f) + 1.4f * sinf(x * 0.78f);
  F targetShore = (erosionMech == 0) ? (initShore + 4.8f)
                : ((erosionMech == 1) ? (18.8f + 4.2f * sinf(x * 0.19f + 0.85f) + 1.4f * cosf(x * 0.41f - 0.5f))
                                      : (initShore + 0.4f + 7.f*s(25.f,11.f,initShore)));
  F shoreZ = mix(initShore, targetShore, sat(erosionProg));
  F land = s(shoreZ - 1.8f, shoreZ + 4.2f, z);
  F crag = ridged(x * 0.14f + 2.2f, z * 0.14f - 1.1f);
  return max(-0.18f, (3.4f + 1.6f * crag) * land - 0.16f * (1.f - land));
}
F craterHeight(F x,F z) {
 F r=sqrtf(x*x+(z-26)*(z-26)),a=atan2f(z-26,x);
 F d=r-(23.f+1.8f*sinf(3*a)+1.4f*sinf(7*a+.9f));
 F rim=(4.5f+2.3f*ridged(x*.11f,z*.11f))*expf(-sq(d/5.f));
 F terr=1.4f*expf(-sq((r-15)/3.1f))*(.45f+.55f*ridged(x*.17f,z*.17f));
 F floor=-2.4f*(1-s(11,22,r));
 F hills=1.3f*ridged(x*.06f,z*.06f)+.7f*fbm(x*.22f,z*.22f);
 return rim+terr+floor+hills;
}
