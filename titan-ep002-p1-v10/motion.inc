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

F adiriHeight(F x, F z) {
  F r = sqrtf(x * x + z * z);
  F plainMask = s(10.5f, 40.0f, r);
  F texH = pbrHighland ? pbrHighland->sampleHeight(x * 0.017f + 0.13f, z * 0.017f - 0.27f) : 0.5f;
  F gndH = pbrGround ? pbrGround->sampleHeight(x * 0.085f, z * 0.085f) : 0.5f;
  F wx = x * 0.036f + 0.72f * fbm(x * 0.022f, z * 0.022f);
  F wz = z * 0.036f - 0.72f * fbm(x * 0.022f + 5.1f, z * 0.022f - 3.2f);
  F ridge = (3.4f + 12.2f * ridged(wx + 2.4f, wz - 1.9f) + 3.8f * texH) * plainMask;
  F mainCh = expf(-sq((x - 9.5f * sinf(z * 0.052f) - 3.4f * sinf(z * 0.13f)) * 0.17f));
  F trib1  = expf(-sq((x - 13.5f - (z - 10.f) * 0.46f + 2.6f * sinf(z * 0.11f)) * 0.22f)) * s(4.f, 22.f, z);
  F trib2  = expf(-sq((x + 11.5f + (z + 7.f) * 0.44f - 2.3f * cosf(z * 0.10f)) * 0.22f)) * s(-4.f, -22.f, z);
  F trib3  = expf(-sq((z - 16.f - (x - 14.f) * 0.52f + 2.2f * sinf(x * 0.14f)) * 0.24f)) * s(12.f, 34.f, x);
  F trib4  = expf(-sq((z + 18.f + (x + 12.f) * 0.48f - 2.0f * cosf(x * 0.13f)) * 0.24f)) * s(-12.f, -34.f, x);
  F carve  = (mainCh * 4.4f + trib1 * 3.0f + trib2 * 2.8f + trib3 * 2.2f + trib4 * 2.1f) * plainMask;
  F micro = (gndH - 0.5f) * 0.17f + (noise(x * 0.52f, z * 0.52f) - 0.5f) * 0.08f;
  F padFlat = s(0.9f, 4.8f, r);
  F craterDip = -0.042f * (1.f - s(0.42f, 0.96f, r));
  F mudRim    =  0.022f * expf(-sq((r - 1.02f) * 3.5f));
  return max(-0.08f, (ridge - carve) + micro * (0.18f + 0.82f * padFlat) + craterDip + mudRim);
}

struct Cobble { F x, z, sx, sy, sz, yaw; };
vector<Cobble> adiriCobbles;
void initAdiriCobbles() {
  if (!adiriCobbles.empty()) return;
  for (int i = 0; i < 220; i++) {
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

inline F huygensShadowAmt = 1.0f;
F adiriContactAO(F x, F z) {
  F ao = 1.0f;
  F r2 = x * x + z * z;
  if (r2 < 2.8f) {
    F probeAO = 0.10f + 0.90f * s(0.62f, 1.34f, sqrtf(r2));
    ao *= mix(1.0f, probeAO, sat(huygensShadowAmt));
  }
  F cr2 = sq(x + 1.85f) + sq(z + 0.85f);
  if (cr2 < 2.2f && huygensShadowAmt > 0.95f) ao *= (0.58f + 0.42f * s(0.45f, 1.35f, sqrtf(cr2)));
  for (const auto& c : adiriCobbles) {
    F dx = x - c.x, dz = z - c.z, d2 = dx * dx + dz * dz, rad = max(c.sx, c.sz) * 1.45f;
    if (d2 < rad * rad) ao *= (0.32f + 0.68f * s(rad * 0.35f, rad, sqrtf(d2)));
  }
  return ao;
}

F duneHeight(F x, F z) {
  F warp1 = 14.0f * (fbm(x * 0.014f + 1.7f, z * 0.011f - 2.3f) - 0.5f);
  F warp2 = 5.5f * (fbm(x * 0.032f - 4.1f, z * 0.026f + 1.9f) - 0.5f);
  F spacingMod = 0.068f + 0.032f * fbm(x * 0.010f + 7.2f, z * 0.010f - 3.4f);
  F ph1 = (z + warp1 + warp2) * spacingMod;
  F f1 = ph1 - floorf(ph1);
  F asym1 = (f1 < 0.36f) ? s(0.06f, 0.36f, f1) : (1.f - s(0.36f, 0.62f, f1));
  F crest1 = powf(sat(asym1), 1.35f);
  F mask1 = s(0.24f, 0.58f, fbm(x * 0.015f - 1.2f, z * 0.018f + 3.1f));
  F ph2 = (z + warp1 * 0.85f + 4.8f * sinf(x * 0.024f + 1.2f)) * (spacingMod * 1.48f) + 0.37f;
  F f2 = ph2 - floorf(ph2);
  F asym2 = (f2 < 0.34f) ? s(0.08f, 0.34f, f2) : (1.f - s(0.34f, 0.58f, f2));
  F mask2 = s(0.52f, 0.78f, fbm(x * 0.020f + 8.4f, z * 0.017f - 5.2f));
  F crest2 = powf(sat(asym2), 1.45f) * mask2 * 0.72f;
  F amp = 0.55f + 1.35f * fbm(x * 0.028f + 2.1f, z * 0.024f - 0.8f);
  F dune = max(crest1 * mask1, crest2) * amp;
  F ripple = 0.038f * sinf(x * 0.85f + z * 0.32f + fbm(x * 0.15f, z * 0.15f) * 3.5f) * s(0.08f, 0.45f, dune);
  F interFloor = 0.045f * (fbm(x * 0.12f, z * 0.12f) - 0.5f);
  return max(0.0f, dune + ripple + interFloor);
}

inline F canyonCenter(F z) { return 8.8f * sinf(z * 0.027f) + 3.4f * sinf(z * 0.064f + 1.15f) + 1.1f * cosf(z * 0.12f); }
inline F canyonHalfWidth(F z) {
  F mouth = s(122.f, 168.f, z);
  return 2.55f + 0.44f * sinf(z * 0.082f) + 0.20f * cosf(z * 0.18f) + 64.0f * mouth * mouth;
}
F canyonHeight(F x, F z) {
  F cx = canyonCenter(z), hw = canyonHalfWidth(z), mouth = s(124.f, 166.f, z), dx = fabsf(x - cx);
  F tribA = expf(-sq((z - 46.f - (x - cx) * 0.54f) * 0.15f)) * s(2.0f, 8.5f, x - cx);
  F tribB = expf(-sq((z - 82.f + (x - cx) * 0.48f) * 0.14f)) * s(2.0f, 8.5f, cx - x);
  F tribC = expf(-sq((z - 112.f - (x - cx) * 0.42f) * 0.13f)) * s(2.4f, 9.0f, x - cx);
  F tribCut = max({tribA, tribB, tribC}) * (1.f - mouth);
  F shoreWarp = (fbm(x * 0.11f + 1.3f, z * 0.11f - 2.1f) - 0.5f) * (1.4f + 11.5f * mouth);
  F wall = s(hw * 0.44f, hw * 1.05f, dx + shoreWarp);
  F rimBase = (5.55f + 0.90f * fbm(x * 0.042f, z * 0.042f)) * (1.f - 0.78f * s(124.f, 164.f, z));
  F cliffTexH = pbrCliff ? pbrCliff->sampleHeight(x * 0.075f, z * 0.075f) : 0.5f;
  F terrace = (wall * 0.30f + 0.18f * sinf(wall * 15.f + fbm(x * 0.15f, z * 0.15f) * 2.2f)) * wall * (1.f - wall * 0.25f);
  F crag = (ridged(x * 0.16f + 3.1f, z * 0.14f - 1.4f) - 0.38f) * 0.75f * wall + (cliffTexH - 0.5f) * 0.55f * wall;
  F h = (rimBase * wall + terrace + crag) * (1.f - 0.74f * tribCut);
  if (z > 165.f) {
    F isl1 = expf(-(sq((x - (cx - 16.f)) * 0.095f) + sq((z - 208.f) * 0.11f))) * (2.6f + 1.4f * ridged(x * 0.14f, z * 0.14f));
    F isl2 = expf(-(sq((x - (cx + 21.f)) * 0.085f) + sq((z - 226.f) * 0.10f))) * (3.1f + 1.5f * ridged(x * 0.12f + 2.f, z * 0.12f));
    h = max(h, max(isl1, isl2) - 0.35f);
  }
  if (h < 0.02f && wall < 0.08f) return -0.15f;
  return max(-0.12f, h);
}
