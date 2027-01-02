// WHITE HOLE EP003 V7 — Final Scientifically Credible Cinematic Director
// Targeted refinement of V6: every visual, scientific, causal & synchronization detail verified.

void background(bool rich = false, F boost = 1.f) {
  const int st = 3, gw = (W + st - 1) / st + 1, gh = (H + st - 1) / st + 1;
  static vector<V> bg; bg.resize(gw * gh);
  F gain = (rich ? .76f : .44f) * boost;
  for (int j = 0; j < gh; j++) for (int i = 0; i < gw; i++) {
    V d = (D + X * ((i * st - W * .5f) / foc) + Y * ((H * .5f - j * st) / foc)).unit();
    V v = sky->dir(d);
    bg[j * gw + i] = v * gain + V{.35f, .45f, .78f};
  }
  for (int j = 0; j < H; j++) for (int i = 0; i < W; i++) {
    int x = i / st, y = j / st;
    F u = (i % st) / F(st), v = (j % st) / F(st);
    pixels[j * W + i] = mix(mix(bg[y * gw + x], bg[y * gw + x + 1], u),
                            mix(bg[(y + 1) * gw + x], bg[(y + 1) * gw + x + 1], u), v);
  }
  // Restrained, natural world-locked pinpoint stars (no artificial blurry foreground blobs)
  F starGain = (rich ? 0.85f : 0.56f) * boost;
  for (const auto& st0 : stars) {
    F z = st0.d.dot(D);
    if (z < 0.12f) continue;
    F sx = 0.5f * W + foc * st0.d.dot(X) / z;
    F sy = 0.5f * H - foc * st0.d.dot(Y) / z;
    if (sx < 1 || sx >= W - 1 || sy < 1 || sy >= H - 1) continue;
    F r = min(1.05f, st0.size * (W / 1400.f));
    if (r < 0.72f) {
      int k = int(sy) * W + int(sx);
      pixels[k] = pixels[k] + st0.col * (starGain * 0.70f);
    } else {
      dot(sx, sy, r, st0.col * (starGain * 0.82f));
    }
  }
}

// Procedural Late Cretaceous (~66 Ma) illustrative paleogeography:
// Flooded Western Interior Seaway splitting North America, wide Tethys Sea,
// separated South America & Africa, island-continent India drifting north,
// lush greenhouse tropics, ZERO polar ice caps, ZERO artificial night lights.
V cretaceousAlbedo(V n, F rot) {
  F lon = atan2f(n.z, n.x) - rot;
  while (lon < -pi) lon += 2 * pi;
  while (lon > pi) lon -= 2 * pi;
  F lat = asinf(clamp(n.y, -1.f, 1.f));
  auto blob = [&](F lo, F la, F slo, F sla) {
    F dl = lon - lo;
    if (dl > pi) dl -= 2 * pi;
    if (dl < -pi) dl += 2 * pi;
    return expf(-(sq(dl / slo) + sq((lat - la) / sla)));
  };
  // Landmass field (simplified Late Cretaceous Maastrichtian continental arrangement)
  F land = 0.f;
  // Laramidia (Western N. America) & Appalachia (Eastern N. America), split by Western Interior Seaway
  land += 0.95f * blob(-2.05f,  0.65f, 0.24f, 0.36f);
  land += 0.88f * blob(-1.32f,  0.62f, 0.22f, 0.32f);
  // South America (shifted slightly east, separated from Africa by narrower South Atlantic)
  land += 1.05f * blob(-0.88f, -0.34f, 0.26f, 0.44f);
  // Africa (separated from Eurasia by wide Tethys Ocean)
  land += 1.12f * blob( 0.22f, -0.08f, 0.38f, 0.44f);
  // Eurasia (fragmented European archipelago + broad Asian landmass)
  land += 0.72f * blob( 0.28f,  0.80f, 0.34f, 0.16f);
  land += 1.15f * blob( 1.48f,  0.78f, 0.68f, 0.34f);
  // Island-continent India drifting north in the Indian Ocean (~15S-20S)
  land += 0.96f * blob( 1.12f, -0.32f, 0.16f, 0.22f);
  // Australia + Antarctica still near southern high latitudes (green/temperate, no ice sheet)
  land += 0.92f * blob( 2.15f, -0.92f, 0.36f, 0.22f);
  land += 0.88f * blob( 0.40f, -1.28f, 1.35f, 0.24f);
  // Coastline fractal roughness
  F f1 = noise(n.x * 5.2f + 1.3f, n.z * 5.2f + n.y * 4.1f);
  F f2 = noise(n.x * 13.f + 7.1f, n.z * 13.f - n.y * 11.f);
  land += (f1 - 0.5f) * 0.42f + (f2 - 0.5f) * 0.18f;
  if (land < 0.52f) {
    // Deep & shallow Cretaceous seas (bright turquoise shallow Tethys/seaway shelves)
    F shelf = s(0.32f, 0.52f, land);
    return mix(V{14, 46, 98}, V{32, 108, 148}, shelf);
  }
  // Lush greenhouse forests + warm interior highlands (zero polar ice caps)
  F elev = sat((land - 0.52f) / 0.65f);
  F arid = expf(-sq((fabsf(lat) - 0.42f) / 0.22f)) * f1;
  V veg = mix(V{36, 92, 44}, V{82, 118, 52}, f2);
  V dry = V{152, 128, 78};
  return mix(veg, dry, sat(arid * 0.65f + elev * 0.35f));
}

V surface(V n, V view, const Tex& map, F rot, int kind, bool ancient = false) {
  V al = (kind == 5) ? cretaceousAlbedo(n, rot) : map.dir(n, rot);
  F dl = n.dot(sun), l = max(0.f, dl), mu = max(0.f, n.dot(view));
  V out;
  if (kind == 2) {
    F g = sat((al.x * 0.55f + al.y * 0.45f) / 255.f);
    F ld = 0.38f + 0.62f * powf(mu, 0.62f);
    V hot = mix(V{215, 78, 12}, V{255, 198, 62}, powf(g, 0.85f));
    hot = mix(hot, V{255, 248, 210}, powf(sat(g * mu), 2.1f) * 0.75f);
    return hot * (0.62f + 0.68f * ld);
  }
  if (kind == 3) {
    F g = sat((al.x * 0.65f + al.y * 0.35f) / 255.f);
    F ld = 0.30f + 0.70f * powf(mu, 0.72f);
    V rd = mix(V{135, 18, 6}, V{245, 72, 18}, powf(g, 0.9f));
    rd = mix(rd, V{255, 182, 88}, powf(sat(g * mu), 2.4f) * 0.70f);
    return rd * (0.58f + 0.72f * ld);
  }
  if (kind == 1 || kind == 5) {
    F cv = cloud->dir(n, rot + .02f + (kind == 5 ? 0.37f : 0.f)).x / 255.f;
    cv = s(.035f, .78f, cv);
    F shadow = cloud->dir((n + sun * .013f).unit(), rot + .02f + (kind == 5 ? 0.37f : 0.f)).x / 255.f;
    // On Early Pleistocene Ancient Earth (2.5 Ma), slightly broaden polar ice & keep night side 100% dark
    if (kind == 1 && ancient && fabsf(n.y) > 0.82f) {
      al = mix(al, V{228, 234, 242}, s(0.82f, 0.91f, fabsf(n.y)) * 0.75f);
    }
    V c = mix(al * (1.f - .24f * shadow), V{240, 243, 248}, cv * .88f);
    F diffuse = .026f + .99f * powf(l, .57f);
    out = c * diffuse;
    F ocean = sat((al.z - al.x) / 60.f) * (1.f - cv);
    F spec = powf(max(0.f, n.dot((sun + view).unit())), 44.f) * ocean * l;
    out = out + V{255, 246, 221} * (spec * .22f);
    F atm = powf(1.f - mu, 2.5f) * s(-.16f, .22f, dl);
    out = out + V{48, 108, 205} * (atm * .58f);
    if (kind == 1 && !ancient && dl < .04f) {
      V lights = night->dir(n, rot);
      out = out + lights * (.80f * (1.f - s(-.18f, .04f, dl)));
    }
  } else {
    F diffuse = .022f + .98f * powf(l, .68f);
    out = al * diffuse;
    if (kind == 4) out = out + V{22, 48, 86} * (powf(1.f - mu, 2.2f) * l * 1.1f);
  }
  return out;
}

void globe(V c, F r, const Tex& map, F rot = 0, int kind = 0, bool ancient = false) {
  V q = project(c); F dz = (c - eye).dot(D); if (dz < .05f) return;
  F dc = len(c - eye); if (dc <= r * 1.002f) return;
  F rp = foc * r / sqrtf(max(.0001f, dc * dc - r * r));
  if (rp < .48f) {
    if (kind == 2 || kind == 3)
      starFlare(q.x, q.y, max(.9f, W / 900.f), kind == 2 ? V{252, 240, 210} : V{252, 128, 76}, dz);
    return;
  }
  F ex = rp * ((kind == 2 || kind == 3) ? 1.85f : 1.22f) + 12;
  int x0 = max(0, int(q.x - ex)), x1 = min(W - 1, int(q.x + ex));
  int y0 = max(0, int(q.y - ex)), y1 = min(H - 1, int(q.y + ex));
  if (rp > W * .21f || fabsf(q.x - W * .5f) > W * .25f) { x0 = 0; x1 = W - 1; y0 = 0; y1 = H - 1; }
  V o = eye - c; F oo = o.dot(o), r2 = r * r;
  for (int j = y0; j <= y1; j++) for (int i = x0; i <= x1; i++) {
    V ray = (D + X * ((i + .5f - W * .5f) / foc) + Y * ((H * .5f - j - .5f) / foc)).unit();
    F b = o.dot(ray), disc = b * b - oo + r2; if (b >= 0) continue;
    int k = j * W + i;
    if (disc < 0) {
      if (kind == 1 || kind == 5) {
        F shell = sqrtf(max(0.f, oo - b * b)) / r - 1.f;
        if (shell > 0 && shell < .09f && depth[k] > -b * ray.dot(D)) {
          V n = (o - ray * b).unit();
          F a = expf(-shell * 78.f) * s(-.28f, .3f, n.dot(sun));
          pixels[k] = pixels[k] + V{52, 124, 232} * (a * .90f);
        }
      } else if (kind == 2 || kind == 3) {
        F shell = sqrtf(max(0.f, oo - b * b)) / r - 1.f;
        if (shell > 0 && shell < .72f && depth[k] > -b * ray.dot(D)) {
          F edgeFade = s(0.72f, 0.12f, shell);
          F inner = expf(-shell * 14.f) * 0.78f;
          F outer = expf(-shell * 4.8f) * 0.28f * edgeFade;
          V gc = kind == 2 ? V{255, 152, 42} : V{255, 58, 18};
          V core = kind == 2 ? V{255, 228, 145} : V{255, 130, 52};
          pixels[k] = pixels[k] + core * inner + gc * outer;
        }
      }
      continue;
    }
    F t = -b - sqrtf(disc), z = t * ray.dot(D);
    if (t <= 0 || z >= depth[k]) continue;
    V n = (o + ray * t) * (1.f / r);
    pixels[k] = surface(n, ray * -1.f, map, rot, kind, ancient);
    depth[k] = z;
  }
}

void rect3(V center, V a, V b, V col) {
  V p = center - a - b, q = center + a - b, r = center + a + b, s0 = center - a + b;
  triFlat({project(p), {}}, {project(q), {}}, {project(r), {}}, col, 0);
  triFlat({project(p), {}}, {project(r), {}}, {project(s0), {}}, col, 0);
}

void box3(V c, V d, V col) {
  V e[3] = {{d.x, 0, 0}, {0, d.y, 0}, {0, 0, d.z}};
  for (int ax = 0; ax < 3; ax++) for (int sg : {-1, 1}) {
    V n = e[ax].unit() * F(sg);
    F l = .24f + .76f * max(0.f, n.dot(sun));
    rect3(c + e[ax] * F(sg), e[(ax + 1) % 3], e[(ax + 2) % 3], col * l);
  }
}

void craft(V c, F sz, F az, F pitch = 0.f, F amb = 0.22f, V rimCol = {225, 165, 95}) {
  F ca = cosf(az), sa = sinf(az), cp = cosf(pitch), sp = sinf(pitch);
  voyager->draw(2, [&](V p) {
    V q{p.x * ca + p.z * sa, p.y, -p.x * sa + p.z * ca};
    V r{q.x, q.y * cp - q.z * sp, q.y * sp + q.z * cp};
    return c + r * sz;
  }, amb, 0.90f, 0.26f, 0.24f, rimCol);
}

void drawProbe(V c, F sz, F yaw, F pitch, V rimCol = {140, 205, 255}) {
  F cy = cosf(yaw), sy = sinf(yaw), cx = cosf(pitch), sx = sinf(pitch);
  probeMesh->draw(8, [&](V p) {
    V q{p.x * cy + p.z * sy, p.y, -p.x * sy + p.z * cy};
    V r{q.x, q.y * cx - q.z * sx, q.y * sx + q.z * cx};
    return c + r * sz;
  }, 0.20f, 0.92f, 0.34f, 0.24f, rimCol, false);
}

void drawComet(V c, F sz, F rotY, F rotX) {
  F cy = cosf(rotY), sy = sinf(rotY), cx = cosf(rotX), sx = sinf(rotX);
  cometMesh->draw(7, [&](V p) {
    V q{p.x * cy + p.z * sy, p.y, -p.x * sy + p.z * cy};
    V r{q.x, q.y * cx - q.z * sx, q.y * sx + q.z * cx};
    return c + r * sz;
  }, 0.09f, 0.92f, 0.06f, 0.18f, {155, 190, 225}, false);
}

// Translucent 3D spherical light wavefront shell (ray-traced Fresnel shell — NOT a flat planetary ring!)
void lightSphere(V c, F r, V col, F alpha) {
  if (alpha < 0.008f || r < 0.05f) return;
  V q = project(c); F dz = (c - eye).dot(D); if (dz < 0.1f) return;
  F dc = len(c - eye); if (dc <= r * 1.01f) return;
  F rp = foc * r / sqrtf(max(.0001f, dc * dc - r * r));
  int x0 = max(0, int(q.x - rp - 3)), x1 = min(W - 1, int(q.x + rp + 3));
  int y0 = max(0, int(q.y - rp - 3)), y1 = min(H - 1, int(q.y + rp + 3));
  V o = eye - c; F oo = o.dot(o), r2 = r * r;
  for (int j = y0; j <= y1; j++) for (int i = x0; i <= x1; i++) {
    V ray = (D + X * ((i + .5f - W * .5f) / foc) + Y * ((H * .5f - j - .5f) / foc)).unit();
    F b = o.dot(ray), disc = b * b - oo + r2;
    if (b >= 0 || disc <= 0) continue;
    F sd = sqrtf(disc);
    F tFront = -b - sd;
    if (tFront <= 0) continue;
    F zFront = tFront * ray.dot(D);
    int k = j * W + i;
    if (zFront >= depth[k]) continue;
    V n = (o + ray * tFront) * (1.f / r);
    F ndv = sat(-n.dot(ray));
    // Crisp luminous Fresnel shell edge + subtle translucent volumetric interior
    F fres = powf(1.f - ndv, 3.2f) * 0.85f + 0.07f;
    pixels[k] = pixels[k] + col * (fres * alpha);
  }
}

// Coherent expanding 3D wavefront arc traveling from A -> B (replaces horizontal glowing beads!)
void wavePacket(V a, V b, F p, V col, F maxR = 0.65f) {
  p = sat(p);
  V dir = (b - a).unit();
  V pos = mix(a, b, p);
  V up = fabsf(dir.y) > 0.9f ? V{1, 0, 0} : V{0, 1, 0};
  V uAxis = dir.cross(up).unit(), vAxis = dir.cross(uAxis).unit();
  // Subtle trajectory line
  line(a, b, col * 0.22f, 0.8f, 0.24f);
  // 3 nested curved wavefront arcs propagating from A toward B
  for (int w = 0; w < 3; w++) {
    F pw = p - w * 0.045f;
    if (pw < 0.f || pw > 1.f) continue;
    V cp = mix(a, b, pw);
    F r = (0.14f + maxR * sinf(pw * pi * 0.85f + 0.15f)) * (1.f - w * 0.18f);
    F al = (1.f - w * 0.28f) * s(0.f, 0.08f, pw) * s(1.f, 0.90f, pw) * 0.88f;
    const int nSeg = 20;
    for (int i = 0; i < nSeg; i++) {
      F a0 = -0.95f + 1.90f * (i / F(nSeg));
      F a1 = -0.95f + 1.90f * ((i + 1) / F(nSeg));
      V p0 = cp + dir * (cosf(a0) * r * 0.35f) + uAxis * (sinf(a0) * r);
      V p1 = cp + dir * (cosf(a1) * r * 0.35f) + uAxis * (sinf(a1) * r);
      V q0 = cp + dir * (cosf(a0) * r * 0.35f) + vAxis * (sinf(a0) * r);
      V q1 = cp + dir * (cosf(a1) * r * 0.35f) + vAxis * (sinf(a1) * r);
      line(p0, p1, col, 2.0f - w * 0.4f, al);
      line(q0, q1, col * 0.85f, 1.5f - w * 0.3f, al * 0.72f);
    }
  }
  V qh = project(pos);
  if (qh.z > 0) dot(qh.x, qh.y, W * .0065f, col * 1.15f, qh.z);
}

void ringSat(V c, F r) {
  V o = eye - c;
  for (int j = 0; j < H; j++) for (int i = 0; i < W; i++) {
    V d = (D + X * ((i + .5f - W * .5f) / foc) + Y * ((H * .5f - j - .5f) / foc)).unit();
    if (fabsf(d.y) < .0002f) continue;
    F t = -o.y / d.y; if (t <= 0) continue;
    V p = o + d * t; F rr = sqrtf(p.x * p.x + p.z * p.z) / r;
    if (rr < 1.24f || rr > 2.34f) continue;
    int k = j * W + i; F z = t * d.dot(D);
    if (z >= depth[k]) continue;
    F band = .42f + .58f * sat(.5f + .5f * sinf(rr * 39.f)) * (fabsf(rr - 1.98f) < .05f ? .08f : 1.f);
    F sh = 1.f;
    V l = p - sun * (p.dot(sun));
    if (p.dot(sun) < 0 && l.dot(l) < r * r) sh = .12f;
    F al = band * .78f;
    pixels[k] = mix(pixels[k], V{216, 194, 152} * sh, al);
    if (al > .55f) depth[k] = z;
  }
}

F ptime(F a, F b) { return sat((T - a) / max(0.001f, b - a)); }

void dip(F boundary, F halfDur = 0.20f) {
  F d = fabsf(T - boundary);
  if (d < halfDur) frameFade = min(frameFade, s(0.f, halfDur, d));
}

void earthShot(F a, F b, F z0, F z1, bool ancient = false, F az0 = .15f, F az1 = .58f, F el0 = .18f, F el1 = .09f) {
  F u = ptime(a, b);
  F eu = s(0.f, 1.f, u);
  camera({mix(.18f, -.18f, eu), mix(.03f, -.02f, eu), 0}, mix(z0, z1, eu), mix(az0, az1, u), mix(el0, el1, eu), 6.5f);
  background();
  globe({0, 0, 0}, 1.f, *earth, .22f + T * .0095f, 1, ancient);
}

// Solid polished optical mirror surface (silvered glass disk + subtle Fresnel specular + crisp reflected Earth)
// mode: 0 = modern Earth, 1 = 100 yrs ago (dimmer/sparser), 2 = Late Cretaceous (66 Ma paleogeography!)
void drawOpticalMirror(V c, V n, F rad, int mode, F distScale = 1.f, F timeShift = 0.f) {
  V r = V{0, 1, 0}.cross(n).unit(), up = n.cross(r);
  V savedSun = sun;
  for (int j = 0; j < H; j++) for (int i = 0; i < W; i++) {
    V ray = (D + X * ((i + .5f - W * .5f) / foc) + Y * ((H * .5f - j - .5f) / foc)).unit();
    F den = ray.dot(n); if (fabsf(den) < .0001f) continue;
    F t = (c - eye).dot(n) / den; if (t <= 0) continue;
    V hit = eye + ray * t;
    F aa = (hit - c).dot(r), bb = (hit - c).dot(up), rr = sqrtf(aa * aa + bb * bb) / rad;
    if (rr > 1.06f) continue;
    int k = j * W + i; F z = t * ray.dot(D);
    if (z >= depth[k]) continue;
    V refl = ray - n * (2.f * den);
    // Solid silvered optical glass base (subtle blue-silver optical substrate so it reads as a solid mirror, never a hollow ring)
    F fres = powf(1.f - sat(fabsf(den)), 2.2f);
    F diagSheen = expf(-sq((aa * 0.65f + bb * 0.75f) / (rad * 0.52f))) * 0.16f;
    V col = sky->dir(refl) * .48f + V{14, 20, 30} + V{120, 155, 198} * (fres * 0.34f + diagSheen);
    if (rr > .93f) {
      // Precision chamfered titanium mirror bezel
      F ang = atan2f(bb, aa);
      F spec = powf(max(0.f, sinf(ang + .65f)), 10.f);
      F bevel = 1.f - fabsf((rr - .99f) / .06f);
      col = V{62, 70, 82} * (.72f + .35f * sat(bevel)) + V{195, 205, 220} * (spec * .82f);
      if (rr > 1.02f) col = col * .48f;
    } else {
      V centerRay = (c - eye).unit();
      V centerRef = centerRay - n * (2.f * centerRay.dot(n));
      V actual = c + centerRef * (5.2f * distScale);
      V o = hit - actual;
      F earthR = 0.90f;
      F b2 = o.dot(refl), dd = b2 * b2 - o.dot(o) + earthR * earthR;
      if (dd > 0 && b2 < 0) {
        V N = (o + refl * (-b2 - sqrtf(dd))).unit();
        sun = ((c - actual).unit() * 0.80f + r * (-0.42f) + up * 0.40f).unit();
        int surfKind = (mode == 2) ? 5 : 1;
        bool isAnc = (mode >= 1);
        V eCol = surface(N, refl * -1.f, *earth, .24f + T * .011f - timeShift, surfKind, isAnc);
        sun = savedSun;
        // Blend subtle optical glass sheen over the reflection so it unmistakably sits INSIDE the mirror
        col = eCol * 0.92f + V{130, 165, 215} * (fres * 0.16f + diagSheen * 0.5f);
      }
    }
    pixels[k] = col; depth[k] = z;
  }
  for (int k = 0; k < 6; k++) {
    F ang = k * pi / 3.f;
    V p = c + r * (cosf(ang) * rad * 1.02f) + up * (sinf(ang) * rad * 1.02f) - n * .06f;
    box3(p, {.055f * rad, .055f * rad, .055f * rad}, {88, 96, 108});
  }
}

void reflector(F a, F b, int mode = 0, F az0 = .34f, F az1 = .72f, F dist0 = 3.85f, F dist1 = 3.20f, F imgScale = 1.f) {
  F u = ptime(a, b);
  F eu = s(0.f, 1.f, u);
  camera({0, 0, 0}, mix(dist0, dist1, eu), mix(az0, az1, u), mix(.20f, .12f, eu), 8.f);
  background(true);
  V n = V{.28f, .09f, 1.f}.unit();
  drawOpticalMirror({0, 0, 0}, n, 1.38f, mode, imgScale, mode == 2 ? 0.55f : 0.15f);
}

// NEW V7: Spatial Separation Opening Shot (16.0 - 23.06s)
// Earth on the left, solid optical mirror on the right, visually distinct outgoing (warm gold) & returning (cool cyan) light wavefronts!
void mirrorSeparation(F a, F b) {
  F u = ptime(a, b);
  F eu = s(0.f, 1.f, u);
  camera({mix(-0.25f, 0.25f, eu), 0, 0}, mix(8.8f, 9.6f, eu), mix(.22f, .44f, u), mix(.20f, .13f, eu), 16.f);
  background(true);
  V ePos{-3.05f, -0.08f, 0.35f};
  V mPos{ 3.05f,  0.08f, -0.45f};
  globe(ePos, 0.92f, *earth, .24f + T * .010f, 1, false);
  V mNorm = ((ePos - mPos).unit() * 0.74f + V{0, 0.06f, 0.67f}).unit();
  drawOpticalMirror(mPos, mNorm, 1.15f, 0, 1.35f, 0.18f);
  // Outgoing journey (16.20 - 20.80s): warm golden wavefront leaving Earth -> hitting mirror
  if (T < 20.80f) {
    F p = ptime(16.20f, 20.80f);
    wavePacket(ePos + V{0.98f, 0, -0.10f}, mPos - mNorm * 0.08f, p, {255, 208, 118}, 0.52f);
  } else {
    // Returning journey (20.80 - 23.00s): cool cyan-white reflected wavefront bouncing mirror -> Earth
    F p = ptime(20.80f, 22.90f);
    wavePacket(mPos - mNorm * 0.08f, ePos + V{0.98f, 0, -0.10f}, p, {128, 222, 255}, 0.52f);
  }
}

void moonSystem(F a, F b, bool showPulse = false) {
  F u = ptime(a, b);
  F eu = s(0.f, 1.f, u);
  camera({mix(-0.4f, 0.65f, eu), 0, 0}, mix(8.6f, 10.0f, eu), mix(.36f, .62f, u), mix(.22f, .14f, eu), 17.f);
  background(true);
  F rec = showPulse ? s(69.2f, 75.5f, T) : 0.f;
  V ePos{-2.35f, 0, 0}, mPos{3.15f + rec * 0.80f, .15f, -1.25f - rec * 0.18f};
  globe(ePos, 1.28f, *earth, .24f + T * .006f, 1);
  globe(mPos, .347f, *moon, .13f + T * .0004f);
  if (showPulse) {
    V eEdge = ePos + V{1.28f, 0.02f, -0.10f};
    V mEdge = mPos - V{.36f, 0, -0.05f};
    // Primary 2.5s round-trip laser pulse (52.10 - 54.85s) with crisp lunar strike flash
    if (T >= 52.10f && T <= 55.10f) {
      F p = ptime(52.10f, 54.85f);
      if (p < 0.5f) {
        pulse(eEdge, mEdge, p * 2.f, {95, 255, 160});
      } else {
        pulse(mEdge, eEdge, (p - 0.5f) * 2.f, {135, 255, 200});
        F flash = expf(-(p - 0.5f) * 14.f);
        V qm = project(mEdge);
        if (qm.z > 0 && flash > 0.05f) starFlare(qm.x, qm.y, W * .008f * flash, {110, 255, 170}, qm.z);
      }
    }
    // Continuous precision laser-ranging cycle during 57.5 - 68.5s (eliminates static dead line)
    if (T >= 57.5f && T <= 68.5f) {
      F cyc = fmodf(T - 57.5f, 3.2f) / 3.2f;
      if (cyc < 0.5f) pulse(eEdge, mEdge, cyc * 2.f, {95, 245, 165});
      else pulse(mEdge, eEdge, (cyc - 0.5f) * 2.f, {135, 255, 205});
      F vis = s(57.5f, 58.5f, T) * (1.f - s(67.5f, 68.5f, T));
      V b0{ePos.x, -1.55f, 0}, b1{mPos.x, -1.55f, mPos.z};
      line(b0, b1, {115, 215, 180}, 1.2f, 0.55f * vis);
      line(b0, b0 + V{0, 0.22f, 0}, {115, 215, 180}, 1.2f, 0.65f * vis);
      line(b1, b1 + V{0, 0.22f, 0}, {115, 215, 180}, 1.2f, 0.65f * vis);
    }
    // Subtle outward lunar recession indicator (69.2 - 75.8s)
    if (rec > 0.02f) {
      V mOrig{3.15f, .15f, -1.25f};
      line(mOrig, mPos, {120, 210, 255}, 1.8f, 0.75f * s(0.f, 0.25f, rec));
      line(mPos + V{0.38f, 0, -0.08f}, mPos + V{0.78f, 0, -0.16f}, {150, 228, 255}, 2.2f, 0.88f * s(0.f, 0.25f, rec));
    }
  }
}

void arrayShot(F a, F b) {
  F u = ptime(a, b);
  F eu = s(0.f, 1.f, u);
  camera({0, -.04f, 0}, mix(3.15f, 2.55f, eu), mix(.42f, .82f, u), mix(.30f, .22f, eu), 5.2f);
  background(true);
  sun = V{-.72f, .36f, .59f}.unit();
  globe({0, -5.55f, 0}, 5.15f, *moon, .13f + u * .005f);
  box3({0, -.40f, 0}, {.55f, .07f, .40f}, {42, 46, 52});
  box3({0, -.31f, 0}, {.74f, .045f, .54f}, {74, 80, 88});
  box3({0, -.265f, -.52f}, {.74f, .022f, .025f}, {122, 130, 140});
  box3({0, -.265f, .52f}, {.74f, .022f, .025f}, {122, 130, 140});
  box3({-.72f, -.265f, 0}, {.025f, .022f, .52f}, {110, 118, 128});
  box3({.72f, -.265f, 0}, {.025f, .022f, .52f}, {110, 118, 128});
  for (int y = 0; y < 10; y++) for (int x = 0; x < 10; x++) {
    V c = {-.60f + x * .133f, -.255f + y * .006f, -.43f + y * .095f};
    box3(c, {.056f, .016f, .041f}, {26, 30, 36});
    F glint = 0.72f + 0.28f * sinf(x * 0.4f + y * 0.3f + u * 4.f);
    rect3(c + V{0, .018f, 0}, {.041f, 0, 0}, {0, 0, .029f}, V{145, 168, 196} * glint);
    rect3(c + V{0, .019f, 0}, {.018f, 0, 0}, {0, 0, .013f}, V{218, 232, 248} * glint);
  }
  // Causal laser sequence: incoming emerald pulse (47.0 - 49.4s) -> mirror strike -> returning beam (49.4 - 51.8s)
  if (T >= 47.00f && T <= 51.80f) {
    V hit{0.02f, -.22f, 0.02f};
    V skySrc{-1.35f, 2.35f, -0.65f};
    if (T < 49.40f) {
      F p = ptime(47.00f, 49.40f);
      pulse(skySrc, hit, p, {75, 255, 145});
    } else {
      F p = ptime(49.40f, 51.80f);
      pulse(hit, skySrc, p, {130, 255, 195});
      F flash = expf(-p * 6.f);
      V qh = project(hit);
      if (qh.z > 0 && flash > 0.05f) starFlare(qh.x, qh.y, W * .011f * flash, {105, 255, 165}, qh.z);
    }
  }
}

void planetShot(int id, F a, F b) {
  F u = ptime(a, b);
  F eu = s(0.f, 1.f, u);
  camera({mix(.28f, -.22f, eu), 0, 0}, mix(3.8f, 4.7f, eu), mix(.18f, .86f, u), mix(.22f, .12f, eu), 7.5f);
  background(true);
  Tex* m = id == 0 ? sol.get() : id == 1 ? jupiter.get() : id == 2 ? saturn.get() : neptune.get();
  F r = id == 2 ? .83f : 1.15f;
  globe({0, 0, 0}, r, *m, .12f + T * .004f, id == 0 ? 2 : id == 3 ? 4 : 0);
  if (id == 2) ringSat({0, 0, 0}, r);
  if (id == 0 && T >= 79.3f && T <= 84.8f) {
    F p = ptime(79.3f, 84.8f);
    wavePacket({-3.4f, 0.25f, 1.6f}, {-1.25f, 0.f, 0.2f}, p < 0.5f ? p * 2.f : 1.f - (p - 0.5f) * 2.f, {255, 222, 130}, 0.35f);
  }
  if (id == 3 && T >= 86.2f && T <= 93.5f) {
    F p = ptime(86.2f, 93.5f);
    wavePacket({-3.6f, 0.15f, 1.8f}, {-1.25f, 0.f, 0.2f}, p < 0.5f ? p * 2.f : 1.f - (p - 0.5f) * 2.f, {125, 215, 255}, 0.35f);
  }
}

void orbitTrace(F r, F complete = 1.f, V col = {120, 175, 235}, F lw = 1.55f) {
  int n = 72;
  for (int i = 0; i < n; i++) {
    if (i / F(n) > complete) break;
    F a = i * 2 * pi / n, b = (i + 1) * 2 * pi / n;
    line({cosf(a) * r, .02f, sinf(a) * r}, {cosf(b) * r, .02f, sinf(b) * r}, col, lw, 0.85f);
  }
}

void drawSmallCarScale(F x0, F x1, F alpha, F S) {
  if (alpha < 0.02f) return;
  F X0 = x0 * S, X1 = x1 * S, L = X1 - X0;
  F yBase = 0.04f * S;
  F zOff = 0.55f * S;
  V col = V{135, 205, 255} * alpha;
  V bodyCol = V{92, 142, 198} * alpha;
  box3({X0 + L * 0.50f, yBase + 0.18f * S, zOff}, {L * 0.48f, 0.14f * S, 0.38f * S}, bodyCol);
  box3({X0 + L * 0.46f, yBase + 0.44f * S, zOff}, {L * 0.26f, 0.13f * S, 0.33f * S}, col);
  for (F wx : {X0 + L * 0.20f, X0 + L * 0.80f}) for (F wz : {zOff - 0.36f * S, zOff + 0.36f * S}) {
    box3({wx, yBase + 0.08f * S, wz}, {0.15f * S, 0.11f * S, 0.06f * S}, V{48, 56, 68} * alpha);
  }
  line({X0, 0.01f * S, -0.35f * S}, {X1, 0.01f * S, -0.35f * S}, {255, 225, 135}, 2.2f, 0.90f * alpha);
  line({X0, 0.01f * S, -0.52f * S}, {X0, 0.01f * S, -0.18f * S}, {255, 225, 135}, 2.0f, 0.90f * alpha);
  line({X1, 0.01f * S, -0.52f * S}, {X1, 0.01f * S, -0.18f * S}, {255, 225, 135}, 2.0f, 0.90f * alpha);
}

// Upgraded smartphone-readable 1 km Scale Model (world scale S=100 prevents near-plane clipping at 01:40!)
void scaleStage(F t) {
  const F S = 100.f; // 100 world units = 1 model meter (100% mathematically exact, zero near-clipping!)
  F logZ = -2.2f, center = 0.008f;
  if (t < 118.f) {
    F u = smoother(100.f, 118.f, t);
    logZ = mix(-1.85f, -1.42f, u);
    center = mix(0.008f, 0.025f, u);
  } else if (t < 138.f) {
    F u = smoother(118.f, 138.f, t);
    logZ = mix(-1.42f, -0.02f, u);
    center = mix(0.025f, 0.25f, u);
  } else if (t < 147.5f) {
    F u = smoother(138.f, 147.5f, t);
    logZ = mix(-0.02f, 2.78f, u);
    center = mix(0.25f, 420.f, u);
  } else if (t < 154.f) {
    F u = smoother(147.5f, 154.f, t);
    logZ = mix(2.78f, 0.65f, u);
    center = mix(420.f, 2.2f, u);
  } else if (t < 189.f) {
    F u = smoother(171.f, 189.f, t);
    logZ = mix(0.56f, 0.72f, u);
    center = mix(1.35f, 1.42f, u);
  } else if (t < 301.5f) {
    F u = smoother(294.15f, 301.5f, t);
    logZ = mix(2.65f, 3.05f, u);
    center = mix(650.f, 920.f, u);
  } else {
    F u = smoother(301.5f, 335.f, t);
    logZ = mix(3.05f, 3.68f, u);
    center = mix(920.f, 2125.f, u);
  }
  F z = powf(10.f, logZ);
  F Z = z * S, C = center * S;
  F alt = mix(.78f, .52f, s(132.f, 145.f, t));
  camera({C, 0, 0}, Z * 1.15f, .06f + sinf(t * .05f) * .04f, alt, Z * 4.5f);
  background(true, 0.78f);

  F maxX = (t >= 301.5f) ? 4250.f : 1000.f;
  F step = powf(10.f, floorf(log10f(max(0.001f, z * 0.25f))));
  int k0 = (int)floorf((center - z * 0.90f) / step), k1 = (int)ceilf((center + z * 0.90f) / step);
  for (int k = k0; k <= k1; k++) {
    F x = k * step;
    if (x < -z * .15f || x > maxX + step) continue;
    bool major = (k % 5 == 0);
    line({x * S, 0, -Z * .20f}, {x * S, 0, Z * .20f}, major ? V{82, 118, 165} : V{52, 76, 112}, major ? 1.25f : 0.85f, major ? 0.68f : 0.45f);
  }
  for (int j = -4; j <= 4; j++) {
    F zz = j * step * .5f * S;
    if (fabsf(zz) > Z * .24f) continue;
    line({max(0.f, C - Z * .90f), 0, zz}, {min(maxX * S, C + Z * .90f), 0, zz}, {48, 70, 102}, .75f, 0.42f);
  }

  F seg1End = min(1000.f * S, C + Z * .85f);
  if (seg1End > max(0.f, C - Z * .85f)) {
    line({max(0.f, C - Z * .85f), .0008f * Z, 0}, {seg1End, .0008f * Z, 0}, {135, 192, 250}, 2.1f, 0.92f);
  }
  if (t >= 301.5f) {
    F prog = smoother(301.5f, 305.5f, t);
    F extEnd = mix(1000.f, 4250.f, prog) * S;
    F a0 = max(1000.f * S, C - Z * .85f), a1 = min(extEnd, C + Z * .85f);
    if (a1 > a0) {
      line({a0, .0010f * Z, 0}, {a1, .0010f * Z, 0}, {255, 152, 82}, 2.4f, 0.92f);
    }
  }

  if (z < 2.8f && t >= 112.0f) {
    orbitTrace(.01581f * S, s(112.0f, 115.2f, t), {115, 200, 255}, 1.7f);
    if (t >= 119.8f) orbitTrace(.0823f * S, s(119.8f, 122.0f, t), {232, 186, 138}, 1.6f);
    if (t >= 122.8f) orbitTrace(.151f * S, s(122.8f, 125.0f, t), {242, 214, 152}, 1.6f);
    if (t >= 125.9f) orbitTrace(.475f * S, s(125.9f, 129.5f, t), {110, 165, 255}, 1.7f);
  }

  auto pin = [&](F x, V col, F scaleMul = 1.f) {
    if (x < center - z * .85f || x > center + z * .85f) return;
    F X0 = x * S, q = Z * .014f * scaleMul;
    box3({X0, q * .25f, 0}, {q * .40f, q * .25f, q * .40f}, col);
    line({X0, 0, 0}, {X0, q * 1.4f, 0}, col, 1.8f, 0.92f);
    V qp = project({X0, q * 1.45f, 0});
    if (qp.z > 0) dot(qp.x, qp.y, W * .0065f * scaleMul, col * 1.2f, qp.z);
  };
  pin(0, {255, 224, 138}, 1.15f);
  if (t >= 108.6f) pin(.01581f, {105, 195, 255});
  if (t >= 119.8f) pin(.0823f, {232, 182, 132});
  if (t >= 122.8f) pin(.151f, {245, 216, 148});
  if (t >= 125.9f) pin(.475f, {108, 162, 255});
  if (t >= 138.0f && t < 154.0f) {
    for (F mx : {10.f, 100.f, 250.f, 500.f, 750.f, 1000.f}) {
      if (mx >= center - z * .85f && mx <= center + z * .85f) {
        line({mx * S, 0, -Z * .06f}, {mx * S, 0, Z * .06f}, {160, 208, 255}, 1.8f, 0.85f);
      }
    }
  }
  if ((t >= 148.5f && t < 154.0f) || (t >= 171.0f && t < 189.0f)) {
    pin(2.74f, {255, 238, 175}, 1.15f);
  }
  if (t >= 180.5f && t < 189.0f) {
    drawSmallCarScale(0.f, 2.74f, s(180.5f, 182.0f, t), S);
  }
  if (t >= 294.0f) pin(1000.f, {165, 205, 245}, 1.2f);
  if (t >= 301.8f) pin(4250.f, {255, 118, 76}, 1.25f);
}

void voyagerShot(int m, F a, F b, F az0 = .42f, F az1 = 1.12f, F distScale = 1.f) {
  F u = ptime(a, b);
  F eu = s(0.f, 1.f, u);
  camera({0, 0, 0}, mix(3.4f, 4.9f, eu) * distScale, mix(az0, az1, u), mix(.20f, .07f, eu), 8.5f);
  background(true);
  if (m == 1) globe({-1.95f, -.32f, -3.5f}, 1.45f, *jupiter, .32f + T * .005f);
  if (m == 2) { globe({-1.75f, -.25f, -3.6f}, 1.0f, *saturn, .16f + T * .005f); ringSat({-1.75f, -.25f, -3.6f}, 1.0f); }
  craft({mix(.25f, -.30f, eu), mix(-.08f, .08f, eu), 0}, 1.0f, .32f + u * .45f, -.04f + sinf(u * 2.f) * .05f);
}

// NEW V7: Egyptian Pyramid / 17,600-year Journey Progress Visualization (201.05 - 211.00s)
// Shows a lightweight 3D Great Pyramid at t=0, Voyager at 26% (~4,600 yrs elapsed), and 74% (~13,000 yrs) remaining to 1 ly
void voyagerPyramidTimeline(F a, F b) {
  F u = ptime(a, b);
  F eu = s(0.f, 1.f, u);
  camera({mix(-0.6f, 0.9f, eu), 0.1f, 0}, mix(6.8f, 8.2f, eu), mix(.22f, .46f, u), mix(.26f, .18f, eu), 15.f);
  background(true, 0.92f);
  sun = V{-.55f, .62f, .56f}.unit();
  // Timeline baseline from x = -3.2 (Pyramids, ~4,600 yrs ago) to x = +3.6 (1 light-year, 17,600 yrs total)
  F xStart = -3.2f, xEnd = 3.6f;
  F xNow = mix(xStart, xEnd, 4600.f / 17600.f); // ~26.1% progress
  line({xStart, -0.55f, 0}, {xNow, -0.55f, 0}, {245, 205, 118}, 2.6f, 0.92f);
  line({xNow, -0.55f, 0}, {xEnd, -0.55f, 0}, {105, 150, 205}, 1.6f, 0.62f);
  // Stepped lightweight 3D Great Pyramid at xStart
  for (int lvl = 0; lvl < 7; lvl++) {
    F hw = 0.58f * (1.f - lvl / 7.2f);
    box3({xStart, -0.50f + lvl * 0.105f, 0}, {hw, 0.055f, hw}, {208, 174, 112});
  }
  // 1 light-year endpoint marker at xEnd
  line({xEnd, -0.55f, 0}, {xEnd, 0.15f, 0}, {150, 205, 255}, 1.8f, 0.85f);
  V qe = project({xEnd, 0.20f, 0});
  if (qe.z > 0) dot(qe.x, qe.y, W * .007f, {165, 215, 255}, qe.z);
  // Voyager gliding at the 26% mark with 74% (13,000 years) stretching ahead
  craft({xNow + u * 0.25f, 0.22f, 0}, 0.72f, 1.45f + u * .15f, -.05f);
}

void voyagerLookBack(F a, F b) {
  F u = ptime(a, b);
  F eu = s(0.f, 1.f, u);
  camera({0, 0, 0}, mix(3.6f, 5.2f, eu), mix(.12f, .24f, u), mix(.12f, .08f, eu), 12.f);
  background(true, 1.0f);
  V sunPos{-.35f, .18f, mix(-3.5f, -14.5f, eu)};
  F sunR = mix(0.68f, 0.22f, eu);
  globe(sunPos, sunR, *sol, .12f + T * .003f, 2);
  sun = (sunPos - V{0, 0, 0}).unit();
  craft({mix(.85f, .42f, eu), mix(-.30f, -.18f, eu), mix(0.35f, 1.85f, eu)}, 0.88f, 2.55f + u * .25f, -.10f, 0.24f, {225, 185, 125});
}

void sunView(int m, F a, F b) {
  F u = ptime(a, b);
  F eu = s(0.f, 1.f, u);
  if (m == 0) {
    camera({0, 0, 0}, 6.8f, .03f + u * .06f, .05f, 12.f);
    background(true);
    globe({0, 0, -1.f}, 1.12f, *sol, .12f + T * .002f, 2);
    F ep = smoother(a + 0.5f, b - 1.0f, T);
    V mp{mix(-2.55f, 0.0f, ep), 0, 2.0f};
    sun = V{0, 0, -1};
    globe(mp, .88f, *moon, .2f);
    F tot = s(0.62f, 1.0f, ep);
    if (tot > 0.01f) {
      V sc = project({0, 0, -1.f});
      F sunRp = foc * 1.12f / max(0.5f, (V{0, 0, -1.f} - eye).dot(D));
      int x0 = max(0, int(sc.x - sunRp * 2.4f)), x1 = min(W - 1, int(sc.x + sunRp * 2.4f));
      int y0 = max(0, int(sc.y - sunRp * 2.4f)), y1 = min(H - 1, int(sc.y + sunRp * 2.4f));
      for (int j = y0; j <= y1; j++) for (int i = x0; i <= x1; i++) {
        int k = j * W + i;
        if (depth[k] < (mp - eye).dot(D) + 1.0f) continue;
        F dx = (i + .5f - sc.x) / sunRp, dy = (j + .5f - sc.y) / sunRp;
        F rr = sqrtf(dx * dx + dy * dy);
        if (rr < 0.96f || rr > 2.35f) continue;
        F ang = atan2f(dy, dx);
        F streamer = 0.78f + 0.22f * sinf(ang * 2.f + 0.35f) + 0.14f * cosf(ang * 6.f - 0.5f);
        F sh = (rr - 0.96f) / streamer;
        F g = (expf(-sh * 4.2f) * 0.75f + expf(-sh * 1.9f) * 0.22f) * s(2.35f, 1.35f, rr) * tot;
        pixels[k] = pixels[k] + V{255, 224, 168} * g;
      }
    }
  } else if (m == 1) {
    camera({0, 0, 0}, 6.8f, .04f + u * .10f, .07f, 12.f);
    background(true);
    V sp{-.25f + .12f * u, .24f, -2.f};
    globe(sp, .042f, *sol, .13f, 2);
    V qp = project(sp);
    if (qp.z > 0) starFlare(qp.x, qp.y, W * .0045f, {255, 240, 210}, qp.z);
    sun = (sp - V{1.8f, -1.4f, 2.8f}).unit();
    globe({2.1f, -1.55f, 3.2f}, 1.35f, *neptune, .2f + u * .02f, 4);
  } else {
    // 03:59 - 04:12: Physically diminishing Sun (never artificially brightened), while Voyager stays clearly legible
    // via subtle starlight rim-lighting & clean framing against the dark sky
    camera({0, 0, 0}, mix(5.2f, 6.8f, eu), .08f + u * .22f, .08f, 15.f);
    background(true, mix(0.92f, 1.15f, eu));
    V sp{-.42f + .10f * u, .22f, -3.5f};
    V qp = project(sp);
    F dim = mix(0.95f, 0.22f, eu);
    if (qp.z > 0) starFlare(qp.x, qp.y, W * mix(.0046f, .0014f, eu), V{255, 240, 210} * dim, qp.z);
    sun = (sp - V{0.8f, -.25f, 1.8f}).unit();
    craft({mix(1.15f, .55f, eu), mix(-.35f, -.18f, eu), mix(2.5f, 1.3f, eu)}, mix(0.84f, 0.60f, eu), 2.35f + .25f * u, -0.14f, 0.26f, {145, 182, 225});
  }
}

// V9 Oort Cloud (Beat 1: 256.5-265.0s, Beat 2 Outer Boundary: 272.8-284.5s)
// Beat 1: Starts inside a field of real 3D frozen rocky-icy chunks drifting past camera, then pulls back
//         to reveal the vast, faint, natural 3D spherical shell surrounding the tiny Solar System (no wire ellipse, no glowing saucer!).
// Beat 2: Distinct deep pullback to the sparse, fading outer boundary dissolving into black interstellar space (> 1 light-year).
void oortCloudSwarm(F a, F b, bool outerView = false) {
  F u = ptime(a, b);
  F eu = s(0.f, 1.f, u);
  F camDist = outerView ? mix(16.0f, 27.5f, eu) : mix(5.8f, 18.5f, eu);
  camera({0, 0, 0}, camDist, mix(outerView ? .55f : .18f, outerView ? 1.15f : .85f, u), mix(.24f, .16f, eu), 38.f);
  background(true, 0.72f);

  // 1. Subtle, natural, edge-dissolving 3D spherical distribution (NO hard circle, NO glowing saucer, NO wire orbit)
  F R_out = outerView ? 10.5f : 8.2f;
  F R_in  = 2.8f;
  V o = eye; F oo = o.dot(o);
  for (int j = 0; j < H; j++) for (int i = 0; i < W; i++) {
    V ray = (D + X * ((i + .5f - W * .5f) / foc) + Y * ((H * .5f - j - .5f) / foc)).unit();
    F b0 = o.dot(ray);
    if (b0 >= 0) continue;
    F dOut = b0 * b0 - oo + R_out * R_out;
    if (dOut <= 0) continue;
    F sdOut = sqrtf(dOut);
    F pathOut = 2.f * sdOut;
    F dIn = b0 * b0 - oo + R_in * R_in;
    F pathIn = (dIn > 0) ? 2.f * sqrtf(dIn) : 0.f;
    F shellFrac = (pathOut - pathIn) / (2.f * R_out);
    F rClosest = sqrtf(max(0.f, oo - b0 * b0)) / R_out;
    // Ultra-soft Gaussian-like outer fade so the boundary genuinely dissolves into interstellar darkness
    F softEdge = expf(-powf(rClosest * 1.18f, 3.2f)) * s(1.0f, 0.55f, rClosest);
    F g1 = hsh(i + j * 131, 19);
    F g2 = hsh((i >> 1) + (j >> 1) * 97, 43);
    F grain = 0.70f + 0.30f * (0.65f * g1 + 0.35f * g2);
    F dens = powf(sat(shellFrac * 1.05f), 1.05f) * softEdge * grain;
    F baseGain = outerView ? 0.30f : mix(0.18f, 0.38f, eu);
    V cloudCol = mix(V{55, 76, 128}, V{145, 172, 218}, sat(dens * 1.3f));
    int k = j * W + i;
    pixels[k] = pixels[k] + cloudCol * (dens * baseGain);
  }

  // 2. Properly tiny inner Solar System speck at the center (NOT a huge glowing saucer)
  V sc = project({0, 0, 0});
  if (sc.z > 0) starFlare(sc.x, sc.y, W * (outerView ? .0026f : mix(.0052f, .0034f, eu)), {255, 238, 192}, sc.z);
  F orbAlpha = outerView ? 0.18f : mix(0.45f, 0.24f, eu);
  ring({0, 0, 0}, 0.42f, {125, 168, 222}, 0.75f, 0.f, orbAlpha);
  ring({0, 0, 0}, 0.78f, {95, 132, 185}, 0.65f, 0.f, orbAlpha * 0.75f);

  // 3. 2,200 crisp 3D icy bodies distributed in a huge sparse spherical shell (dissolving smoothly into space)
  for (int i = 0; i < 2200; i++) {
    F u0 = hsh(i, 101) * 2.f - 1.f;
    F phi = hsh(i, 203) * 2.f * pi + T * (0.0035f + 0.0025f * hsh(i, 307));
    // Radial distribution with fuzzy, uncertain outer tail
    F rad = R_in + powf(hsh(i, 409), 0.78f) * (R_out * 1.18f - R_in);
    F rr = sqrtf(max(0.f, 1.f - u0 * u0));
    V pos{rad * rr * cosf(phi), rad * u0, rad * rr * sinf(phi)};
    V q = project(pos);
    if (q.z <= 0.3f || q.x < 2 || q.x >= W - 2 || q.y < 2 || q.y >= H - 2) continue;
    F sz = (0.55f + 1.05f * powf(hsh(i, 503), 2.6f)) * (W / 1280.f) * (15.f / max(5.f, q.z));
    F outerFade = s(R_out * 1.22f, R_out * 0.58f, rad);
    F br = (0.42f + 0.58f * hsh(i, 607)) * outerFade;
    V col = mix(V{155, 180, 218}, V{235, 244, 255}, hsh(i, 701)) * br;
    dot(q.x, q.y, max(0.55f, sz), col, q.z);
  }

  // 4. Beat 1 close-up reveal (first half of 256.5-265.0s): real 3D frozen icy-rock bodies drifting past camera
  //    so viewers immediately see what the Oort Cloud is actually made of before we pull back!
  if (!outerView && u < 0.72f) {
    sun = V{-.45f, .38f, .81f}.unit();
    F bodyVis = 1.f - s(0.45f, 0.72f, u);
    if (bodyVis > 0.02f) {
      drawComet({mix(-1.8f, -3.2f, u), mix(0.45f, 0.85f, u), mix(3.2f, 4.6f, u)}, 0.42f * bodyVis, 0.4f + u * 1.2f, 0.2f);
      drawComet({mix(2.1f, 3.6f, u), mix(-0.55f, -0.95f, u), mix(2.6f, 4.0f, u)}, 0.34f * bodyVis, 1.8f - u * 0.9f, -0.3f);
      drawComet({mix(0.6f, 1.4f, u), mix(1.15f, 1.85f, u), mix(1.8f, 3.1f, u)}, 0.26f * bodyVis, 2.5f + u * 1.1f, 0.5f);
    }
  }
}

// V9 FIXED Active Comet (265.0 - 272.8s):
// 3/4 side-lit Rosetta 67P nucleus so the rocky-icy body is clearly visible (NO black silhouette!),
// wrapped in a soft sunlit coma with straight blue ion tail away from Sun + broader curved warm dust tail!
void cometInfall(F a, F b) {
  F u = ptime(a, b);
  F eu = s(0.f, 1.f, u);
  camera({mix(-0.2f, 0.2f, eu), 0, 0}, mix(5.4f, 4.6f, eu), mix(.15f, .42f, u), mix(.14f, .09f, eu), 12.f);
  background(true, 0.88f);
  // Place Sun in upper-left mid-plane (z = -1.6 instead of -5.8) so the comet gets crisp 3/4 FRONT-SIDE lighting!
  V sunPos{-4.8f, 1.55f, -1.6f};
  globe(sunPos, 0.58f, *sol, .12f + T * .003f, 2);
  // Smooth curved orbital sweep
  F ang = mix(-0.40f, 0.40f, eu);
  V cPos{mix(1.15f, -0.55f, eu), sinf(ang) * 0.38f, mix(0.55f, -0.15f, eu)};
  V vel = V{-1.8f, cosf(ang) * 0.38f, -0.7f}.unit();
  V toSun = (sunPos - cPos).unit();
  // Mix true sun direction with subtle front-camera coma-scatter fill so the icy-rock surface detail is unmistakable
  sun = (toSun * 0.78f + (eye - cPos).unit() * 0.22f).unit();
  F rotY = .45f + u * 1.15f, rotX = .22f + u * .35f;
  F cy = cosf(rotY), sy = sinf(rotY), cx = cosf(rotX), sx = sinf(rotX);
  cometMesh->draw(7, [&](V p) {
    V q{p.x * cy + p.z * sy, p.y, -p.x * sy + p.z * cy};
    V r{q.x, q.y * cx - q.z * sx, q.y * sx + q.z * cx};
    return cPos + r * 0.58f;
  }, 0.22f, 1.18f, 0.14f, 0.35f, {195, 225, 255}, false);

  V away = (cPos - sunPos).unit();
  V lagDir = (away * 0.70f - vel * 0.70f).unit();
  // Soft luminous coma enveloping the nucleus + sunward outgassing glow
  V qc = project(cPos);
  if (qc.z > 0) {
    dot(qc.x, qc.y, W * .048f, V{155, 208, 250} * 0.24f, qc.z + 0.45f);
    dot(qc.x, qc.y, W * .025f, V{215, 238, 255} * 0.32f, qc.z + 0.45f);
  }
  // Smooth diffuse tails emerging naturally from the coma
  for (int k = 1; k < 36; k++) {
    F fk = k / 35.f;
    F taper = powf(1.f - fk, 1.40f) * s(0.f, 0.12f, fk);
    V pIon = cPos + away * (0.18f + fk * 4.8f);
    V q1 = project(pIon);
    if (q1.z > 0) dot(q1.x, q1.y, W * (.016f + fk * .030f), V{85, 168, 255} * (taper * 0.15f), q1.z + 0.5f);
    V pDust = cPos + away * (0.15f + fk * 2.6f) + lagDir * (fk * fk * 2.3f);
    V q2 = project(pDust);
    if (q2.z > 0) dot(q2.x, q2.y, W * (.022f + fk * .056f), V{240, 228, 200} * (taper * 0.12f), q2.z + 0.5f);
  }
}

// FIXED V7: Hypothetical distant Oort Cloud icy object pass —
// ZERO collision/overlap with Voyager! Clean spatial separation, realistic smaller apparent size, ZERO tail!
void voyagerOortPass(F a, F b, bool farSun = false) {
  F u = ptime(a, b);
  F eu = s(0.f, 1.f, u);
  camera({0, 0, 0}, mix(4.8f, 4.3f, eu), mix(.22f, .62f, u), mix(.16f, .09f, eu), 12.f);
  background(true, 0.95f);
  sun = V{-.72f, .30f, .62f}.unit();
  if (farSun) {
    V qs = project({-6.5f, 1.8f, -12.f});
    if (qs.z > 0) starFlare(qs.x, qs.y, W * .0032f, {255, 238, 198}, qs.z);
  }
  // Distant dormant icy body well-separated in the upper-right background (z = -4.2, NO overlap with Voyager!)
  V cPos{mix(2.65f, 1.55f, eu), mix(1.05f, 0.72f, eu), mix(-4.8f, -3.4f, eu)};
  drawComet(cPos, 0.42f, .35f + u * 0.9f, .20f + u * .25f);
  // Sparse distant Oort pinpoints
  for (int i = 0; i < 28; i++) {
    V p{(hsh(i, 17) - .5f) * 16.f, (hsh(i, 29) - .5f) * 8.f, -5.f - hsh(i, 41) * 10.f};
    V q = project(p);
    if (q.z > 0) dot(q.x, q.y, max(0.75f, W * .0013f), {165, 185, 210}, q.z);
  }
  // Voyager cleanly separated in lower-left foreground (z = +1.35)
  craft({mix(-1.15f, -0.75f, eu), mix(-0.42f, -0.25f, eu), 1.35f}, 0.68f, .55f + u * .35f, -.06f, 0.24f, {155, 188, 225});
}

// 0.1c Probe fast transit shots (mode 0 = Earth->Moon 13s, mode 1 = Earth->Sun <1.5h)
void probeTransit(int mode, F a, F b) {
  F u = ptime(a, b);
  F eu = s(0.f, 1.f, u);
  if (mode == 0) {
    camera({0, 0, 0}, mix(8.2f, 7.6f, eu), mix(.32f, .48f, u), .18f, 16.f);
    background(true, 0.95f);
    V ePos{-2.55f, 0, 0}, mPos{2.85f, .12f, -.65f};
    globe(ePos, 1.15f, *earth, .22f + T * .008f, 1);
    globe(mPos, .32f, *moon, .14f);
    F p = smoother(a + 0.15f, b - 0.15f, T);
    V start = ePos + V{1.22f, 0.05f, 0}, end = mPos - V{0.38f, 0, 0};
    line(start, end, {115, 185, 240}, 1.0f, 0.35f);
    V cur = mix(start, end, p);
    drawProbe(cur, 0.36f, 1.45f, 0.05f);
  } else {
    camera({0, 0, 0}, mix(9.4f, 8.6f, eu), mix(.24f, .42f, u), .16f, 18.f);
    background(true, 0.95f);
    V sPos{2.95f, .15f, -.95f}, ePos{-2.85f, -.10f, .45f};
    globe(sPos, 1.25f, *sol, .14f + T * .004f, 2);
    sun = (sPos - ePos).unit();
    globe(ePos, .58f, *earth, .22f + T * .008f, 1);
    F p = smoother(a + 0.2f, b - 0.2f, T);
    V start = ePos + V{0.68f, 0.04f, -0.10f}, end = sPos - V{1.35f, 0.05f, -0.25f};
    line(start, end, {140, 200, 245}, 1.0f, 0.35f);
    V cur = mix(start, end, p);
    drawProbe(cur, 0.38f, 1.35f, 0.04f, {255, 200, 120});
  }
}

// Hypothetical 0.1c Probe (NO unsupported propulsion glow; Parker model used strictly as visual stand-in)
// mode 0 = cruise, mode 1 = approach/arrival at Proxima (age 60), mode 2 = CAUSAL turnaround AFTER command arrives!
void hypothetical(F a, F b, int mode) {
  F u = ptime(a, b);
  F eu = s(0.f, 1.f, u);
  F camD = (mode == 0) ? mix(4.2f, 3.2f, eu) : (mode == 1) ? mix(4.4f, 3.5f, eu) : mix(3.6f, 3.2f, eu);
  F az0 = (mode == 0) ? .35f : (mode == 1) ? .85f : .65f;
  F az1 = (mode == 0) ? .92f : (mode == 1) ? 1.45f : 1.15f;
  camera({0, 0, 0}, camD, mix(az0, az1, u), mix(.22f, .10f, eu), 10.f);
  background(true, 0.95f);
  if (mode == 0) {
    V proxDir = (D * 0.94f + X * 0.24f + Y * 0.16f).unit();
    V proxPos = eye + proxDir * mix(16.f, 9.5f, eu);
    globe(proxPos, mix(0.24f, 0.55f, eu), *sol, .14f + T * .004f, 3);
    sun = V{-.72f, .38f, .58f}.unit();
  } else {
    V proxDir = (D * 0.93f + X * 0.26f + Y * 0.18f).unit();
    V proxPos = eye + proxDir * 6.8f;
    globe(proxPos, 1.18f, *sol, .14f + T * .004f, 3);
    sun = proxDir;
  }
  F yaw = (mode == 2) ? mix(.95f, .95f + pi, eu) : (.55f + u * .35f);
  F pitch = -.10f + sinf(u * 2.f) * .05f;
  V rimCol = (mode == 0) ? V{145, 195, 240} : V{255, 105, 48};
  drawProbe({0, 0, 0}, 1.32f, yaw, pitch, rimCol);
}

// CAUSAL Interstellar Communication (Earth <-> Proxima Centauri)
// phase 0 (380.0 - 384.8s): First photographs travel Proxima -> Earth (age 65)
// phase 1 (391.0 - 397.4s): Instructions travel Earth -> Proxima (+4.25 years)
// phase 2 (398.9 - 404.2s): New photographs travel Proxima -> Earth (+4.25 years back, age 73)
void interstellarSignal(F a, F b, int phase) {
  F u = ptime(a, b);
  F eu = s(0.f, 1.f, u);
  camera({0, 0, 0}, mix(9.5f, 8.9f, eu), mix(.16f, .34f, u), mix(.20f, .14f, eu), 18.f);
  background(true, 0.98f);
  V ePos{-3.15f, -.12f, .35f}, pPos{3.25f, .22f, -.55f};
  sun = V{-.55f, .38f, .74f}.unit();
  globe(ePos, .78f, *earth, .22f + T * .009f, 1);
  globe(pPos, .62f, *sol, .14f + T * .004f, 3);
  if (phase == 0) {
    wavePacket(pPos - V{.72f, 0, 0}, ePos + V{.85f, 0, 0}, u, {255, 205, 128}, 0.58f);
  } else if (phase == 1) {
    wavePacket(ePos + V{.85f, 0, 0}, pPos - V{.72f, 0, 0}, u, {118, 222, 255}, 0.58f);
  } else {
    wavePacket(pPos - V{.72f, 0, 0}, ePos + V{.85f, 0, 0}, u, {255, 198, 118}, 0.58f);
  }
}

// Upgraded Stellar Size Comparisons (311.0 - 327.0s):
// type 0 (311-316.5s): Sun with true-scale tiny Earth (1/109 dia) for "more than a million Earths"
// type 2 (316.5-323.06s): Sun shrinking down to 0.15 mm scale pin next to hairline caliper ticks
// type 1 (323.06-327.0s): Side-by-side true physical size ratio — Sun (1.0x) vs Proxima Centauri (~0.154x)!
void starHero(int type, F a, F b) {
  F u = ptime(a, b);
  F eu = s(0.f, 1.f, u);
  if (type == 0) {
    camera({0, 0, 0}, mix(5.2f, 4.6f, eu), mix(.16f, .42f, u), .12f, 10.f);
    background(true, 0.90f);
    globe({-.15f, 0, 0}, 1.15f, *sol, .10f + T * .0035f, 2);
    // Tiny true-scale Earth (~1/109 Sun diameter, slightly boosted to ~1/45 so it's visible on phone while clearly tiny)
    V eP{1.38f, -.05f, .25f};
    sun = (V{-.15f, 0, 0} - eP).unit();
    globe(eP, 0.032f, *earth, .2f, 1);
    V qe = project(eP);
    if (qe.z > 0) ring(eP, 0.12f, {120, 195, 255}, 1.1f, 0.f, 0.65f);
  } else if (type == 2) {
    camera({0, 0, 0}, mix(4.6f, 5.8f, eu), mix(.42f, .62f, u), .12f, 10.f);
    background(true, 0.85f);
    F rShrink = mix(1.05f, 0.045f, smoother(a, b - 1.2f, T));
    globe({0, 0, 0}, rShrink, *sol, .10f + T * .0035f, 2);
    // Caliper measurement hairline closing in to 0.15 mm
    F tick = max(rShrink + 0.08f, 0.14f);
    F vis = s(a + 0.8f, a + 2.0f, T);
    line({-tick, -0.35f, 0}, {-tick, 0.35f, 0}, {165, 205, 245}, 1.3f, 0.75f * vis);
    line({ tick, -0.35f, 0}, { tick, 0.35f, 0}, {165, 205, 245}, 1.3f, 0.75f * vis);
  } else {
    // Side-by-side true physical size ratio: Sun (1.00) vs Proxima Centauri (0.154)
    camera({0, 0, 0}, mix(5.8f, 5.0f, eu), mix(.12f, .35f, u), .10f, 10.f);
    background(true, 0.90f);
    globe({-0.85f, 0, 0}, 1.05f, *sol, .10f + T * .0035f, 2);
    globe({ 1.15f, 0, 0}, 0.165f, *sol, .15f + T * .0035f, 3);
  }
}

// Upgraded Deep-Sky Starlight Sequence (418.06 - 449.50s):
// Distinct Sirius, Vega (Lyra), and glowing Milky Way Core — restrained natural stars
void deepSkyPan(F a, F b) {
  if (T < 432.0f) {
    F u0 = ptime(418.06f, 432.0f);
    camera({0, 0, 0}, 6.2f, mix(.55f, 1.15f, s(0.f, 1.f, u0)), mix(.22f, .34f, u0), 10.f);
    background(true, 1.25f);
  } else if (T < 438.5f) {
    // Sirius — brilliant blue-white A-type hero star with subtle companion field
    F u1 = ptime(432.0f, 438.5f);
    camera({0, 0, 0}, mix(7.2f, 5.0f, s(0.f, 1.f, u1)), mix(1.15f, 1.30f, u1), .28f, 10.f);
    background(true, 1.25f);
    V sDir = (D * 0.96f + X * 0.08f + Y * 0.05f).unit();
    V q = project(eye + sDir * 12.f);
    if (q.z > 0) starFlare(q.x, q.y, W * mix(.0068f, .0105f, s(0.f, 1.f, u1)), {185, 224, 255}, q.z);
  } else if (T < 443.0f) {
    // Vega — crisp sapphire-white star framed by Lyra parallelogram stars
    F u2 = ptime(438.5f, 443.0f);
    camera({0, 0, 0}, mix(6.8f, 5.2f, u2), mix(1.88f, 2.02f, u2), .24f, 10.f);
    background(true, 1.25f);
    V vDir = (D * 0.96f - X * 0.06f + Y * 0.06f).unit();
    V q = project(eye + vDir * 12.f);
    if (q.z > 0) starFlare(q.x, q.y, W * mix(.0058f, .0088f, s(0.f, 1.f, u2)), {210, 236, 255}, q.z);
    // Faint Lyra companion stars to visually distinguish Vega's starfield from Sirius
    for (int i = 0; i < 4; i++) {
      F ox[4] = {0.14f, 0.22f, 0.16f, 0.08f}, oy[4] = {-0.08f, -0.15f, -0.22f, -0.15f};
      V cDir = (D * 0.96f + X * ox[i] + Y * oy[i]).unit();
      V qc = project(eye + cDir * 12.f);
      if (qc.z > 0) dot(qc.x, qc.y, W * .0022f, {195, 215, 245}, qc.z);
    }
  } else {
    // Milky Way Galactic Center (26,000 ly) — rich warm golden dust-laned core bulge
    F u3 = ptime(443.0f, 449.50f);
    camera({0, 0, 0}, mix(6.5f, 5.1f, u3), mix(0.05f, 0.42f, s(0.f, 1.f, u3)), mix(.02f, .09f, u3), 10.f);
    background(true, 1.95f);
    V coreDir = (D * 0.96f + X * mix(0.08f, -0.05f, u3) + Y * 0.02f).unit();
    V qc = project(eye + coreDir * 10.f);
    if (qc.z > 0) {
      dot(qc.x, qc.y, W * .13f, V{255, 210, 152} * 0.24f, qc.z);
      dot(qc.x, qc.y, W * .050f, V{255, 232, 188} * 0.36f, qc.z);
    }
  }
}

// Volumetric Galaxy Renderer (Andromeda vs Milky Way with deeper elevation sweep, natural dust lanes & Sun marker on MW)
void galaxyV2(bool andromeda, F a, F b) {
  F u = ptime(a, b);
  F eu = s(0.f, 1.f, u);
  F camD = andromeda ? mix(12.2f, 8.8f, eu) : mix(11.4f, 7.8f, eu);
  F el = andromeda ? mix(.34f, .64f, eu) : mix(.58f, .36f, eu);
  camera({0, 0, 0}, camD, mix(.20f, 1.05f, u), el, 16.f);
  background(true, 1.05f);
  const int kstep = 2; static vector<V> buf;
  int gw = (W + kstep - 1) / kstep, gh = (H + kstep - 1) / kstep;
  buf.resize(gw * gh);
  for (int j = 0; j < gh; j++) for (int i = 0; i < gw; i++) {
    V ray = (D + X * ((i * kstep + .5f - W * .5f) / foc) + Y * ((H * .5f - j * kstep - .5f) / foc)).unit();
    V O = eye; F near = -O.dot(ray); V col{}; F fade = 1.f;
    F mid = -O.y / ray.y;
    if (mid > 0 && fabsf(ray.y) > .012f) {
      for (int k = 0; k < 11; k++) {
        F yy = .50f - k * .10f; F t = (yy - O.y) / ray.y; if (t <= 0) continue;
        V p = O + ray * t;
        F r = sqrtf(p.x * p.x + p.z * p.z), ang = atan2f(p.z, p.x);
        if (r > 5.6f) continue;
        F x = p.x / 5.6f, z = p.z / 5.6f; F mask = s(1.0f, .70f, sqrtf(x * x + z * z));
        F au = .47f + .40f * x + .115f * z, av = .50f + .40f * x - .12f * z;
        V tex = gal->at(au, av);
        F weight = expf(-fabsf(yy) * 6.5f) * .21f;
        F n = noise(p.x * 16.f + 4.f, p.z * 16.f + 9.f);
        F n2 = noise(p.x * 45.f, p.z * 45.f);
        // Natural barred-spiral asymmetry for Milky Way vs inclined M31 photometry for Andromeda
        F bar = (!andromeda && r < 1.6f) ? expf(-sq((p.z * 1.8f) / max(0.35f, r))) * 0.45f : 0.f;
        F arm = powf(.5f + .5f * cosf((andromeda ? 2.f : 4.f) * ang - 3.8f * logf(.55f + r) + .65f * n), 2.3f);
        F den = expf(-r * .44f) * (.32f + arm * .62f + bar);
        F dust = powf(max(0.f, arm - .32f), 2.1f) * (.65f + .35f * n2);
        V base = andromeda ? V{max(0.f, tex.x - 20.f), max(0.f, tex.y - 19.f), max(0.f, tex.z - 18.f)} : V{135, 162, 218} * den;
        F amp = andromeda ? 1.15f : 1.62f;
        V emission = (base * (amp * (.75f + .45f * n2)) + V{82, 100, 134} * (den * .58f)) * mask * weight;
        col = col + emission * fade;
        fade *= 1.f - sat(dust * weight * .68f);
      }
    }
    F bt = max(0.f, near); V bp = O + ray * bt;
    F rr = sqrtf(bp.x * bp.x + bp.z * bp.z + sq(bp.y * 2.5f));
    F bul = expf(-rr * 2.1f);
    col = col + (andromeda ? V{248, 224, 180} : V{255, 228, 185}) * (bul * 1.05f);
    buf[j * gw + i] = col;
  }
  for (int j = 0; j < H; j++) for (int i = 0; i < W; i++) {
    int x = i / kstep, y = j / kstep;
    F u0 = (i % kstep) / F(kstep), v0 = (j % kstep) / F(kstep);
    V c = mix(mix(buf[y * gw + x], buf[y * gw + min(x + 1, gw - 1)], u0),
              mix(buf[min(y + 1, gh - 1) * gw + x], buf[min(y + 1, gh - 1) * gw + min(x + 1, gw - 1)], u0), v0);
    pixels[j * W + i] = pixels[j * W + i] + c;
  }
  // On Milky Way reverse viewpoint, subtly highlight our Sun's outer-arm position when narration says "identify our Sun" (482.5-487.8s)
  if (!andromeda && T >= 482.5f) {
    F sv = s(482.5f, 484.0f, T);
    V sunArm{2.35f, 0.05f, 0.95f};
    V qs = project(sunArm);
    if (qs.z > 0) starFlare(qs.x, qs.y, W * .0048f * sv, {255, 234, 175}, qs.z);
  }
}

// Upgraded Finale (543.06 - 564.846s):
// True 3D translucent spherical expanding light wavefront shells (NOT flat planetary rings!)
// + final pullback revealing the distant nearest star (Proxima Centauri) with wavefront < 1/4 of the way there!
void finaleShot(F a, F b) {
  F u = ptime(a, b);
  F eu = s(0.f, 1.f, u);
  camera({mix(.15f, .85f, eu), 0, 0}, mix(3.15f, 9.8f, eu), mix(.42f, .92f, u), mix(.16f, .07f, eu), 16.f);
  background(true, 0.95f);
  globe({0, 0, 0}, 1.f, *earth, .22f + T * .009f, 1, false);
  // Distant Proxima Centauri pinprick revealed as narration compares 1 ly to nearest star (556.0 - 564.85s)
  if (T >= 555.5f) {
    F pv = s(555.5f, 559.5f, T);
    V pStar{6.8f, 0.25f, -1.8f};
    V qp = project(pStar);
    if (qp.z > 0) starFlare(qp.x, qp.y, W * .0048f * pv, {255, 138, 86}, qp.z);
  }
  // True 3D expanding spherical light wavefront shells timed to REAL audio beats!
  auto wave3D = [&](F t0, F speed, V col) {
    if (T < t0) return;
    F age = T - t0;
    F r = 1.05f + age * speed;
    F al = expf(-age * 0.12f) * s(0.f, 0.45f, age) * 0.54f;
    if (al > 0.01f && r < 5.8f) lightSphere({0, 0, 0}, r, col, al);
  };
  wave3D(545.20f, 0.25f, {135, 205, 255}); // "spreading outward"
  wave3D(549.50f, 0.27f, {155, 218, 255}); // "before you were born"
  wave3D(552.00f, 0.25f, {175, 228, 255}); // "left yesterday"
  wave3D(554.50f, 0.22f, {210, 240, 255}); // "leaving right now" 
}

void scene() {
  texts.clear(); lines.clear();
  sun = V{-.62f, .42f, .86f}.unit();
  F t = T;

  // =========================================================================
  // V7 FINAL CINEMATIC SCHEDULE — CAUSAL, SCIENTIFICALLY CREDIBLE, ZERO DEAD FRAMES
  // =========================================================================
  if      (t < 5.50f)   earthShot(0.00f, 5.50f, 2.75f, 3.65f, false, .18f, .42f);            // 01: Opening Earth glide
  else if (t < 16.00f)  reflector(5.50f, 16.00f, 0, .32f, .64f, 3.85f, 3.25f, 1.0f);         // 02a: Solid optical mirror reflection
  else if (t < 23.06f)  mirrorSeparation(16.00f, 23.06f);                                    // 02b: Spatial separation + distinct gold out / cyan back wavefronts
  else if (t < 36.00f)  earthShot(23.06f, 36.00f, 3.45f, 6.20f, false, .52f, .92f);          // 03: Pullback -> 1 light-year
  else if (t < 42.50f)  moonSystem(36.00f, 42.50f, false);                                   // 04: Earth-Moon reveal
  else if (t < 52.00f)  arrayShot(42.50f, 52.00f);                                           // 05: Lunar Retroreflector + causal emerald laser pulse
  else if (t < 75.80f)  moonSystem(52.00f, 75.80f, true);                                    // 06: Earth-Moon laser + measured bracket + 4cm/yr recession
  else if (t < 85.00f)  planetShot(0, 75.80f, 85.00f);                                       // 07: Fiery Sun + ~17 min wavefront
  else if (t < 100.00f) planetShot(3, 85.00f, 100.00f);                                      // 08: Neptune + >8h wavefront
  else if (t < 154.00f) scaleStage(t);                                                       // 09: Smartphone-readable 1 km Scale Model (no black start!)
  else if (t < 160.50f) voyagerShot(1, 154.00f, 160.50f, .38f, .72f);                        // 10a: Voyager + Jupiter flyby
  else if (t < 165.50f) voyagerShot(2, 160.50f, 165.50f, .44f, .82f);                        // 10b: Voyager + Saturn flyby
  else if (t < 171.00f) voyagerShot(0, 165.50f, 171.00f, .52f, .88f);                        // 10c: Voyager deep space (~1 light-day)
  else if (t < 189.00f) scaleStage(t);                                                       // 11: 2.74 m Scale Model + recognizable 3D small car reference
  else if (t < 201.05f) voyagerShot(0, 189.00f, 201.05f, .25f, 1.15f, 0.95f);                // 12a: Voyager 17 km/s -> 17,600 yrs
  else if (t < 211.00f) voyagerPyramidTimeline(201.05f, 211.00f);                            // 12b: Egyptian Pyramid -> 13,000 yrs remaining progress visual
  else if (t < 222.06f) voyagerLookBack(211.00f, 222.06f);                                   // 12c: Looking behind Voyager -> Sun shrinks
  else if (t < 232.00f) sunView(0, 222.06f, 232.00f);                                        // 13a: Smooth Total Solar Eclipse + clean depth-masked corona
  else if (t < 237.15f) sunView(1, 232.00f, 237.15f);                                        // 13b: Sun from Neptune (30x smaller)
  else if (t < 253.00f) sunView(2, 237.15f, 253.00f);                                        // 14: Leaving the Sun behind (legible rim-lit Voyager)
  else if (t < 256.50f) voyagerOortPass(253.00f, 256.50f, false);                            // 15a: Distant icy body in Voyager's neighborhood
  else if (t < 265.00f) oortCloudSwarm(256.50f, 265.00f, false);                             // 15b: Sparse 3D spherical Oort Cloud (no blue nebula/ring!)
  else if (t < 272.80f) cometInfall(265.00f, 272.80f);                                       // 15c: Active 3/4-lit comet w/ diffuse coma, ion & dust tails
  else if (t < 284.50f) oortCloudSwarm(272.80f, 284.50f, true);                              // 15d: Fading uncertain outer Oort Cloud (>1 ly) on "outer boundary"!
  else if (t < 294.15f) voyagerOortPass(284.50f, 294.15f, true);                             // 15e: Separated hypothetical distant icy object pass (no collision!)
  else if (t < 311.00f) scaleStage(t);                                                       // 16: 1 km endpoint + amber +3.25 km stretch to 4.25 km Proxima
  else if (t < 316.50f) starHero(0, 311.00f, 316.50f);                                       // 17a: Sun + true-scale tiny Earth (1M Earths volume)
  else if (t < 323.06f) starHero(2, 316.50f, 323.06f);                                       // 17b: Sun shrinking to 0.15 mm caliper scale
  else if (t < 327.00f) starHero(1, 323.06f, 327.00f);                                       // 17c: Side-by-side Sun vs Proxima Centauri true size ratio
  else if (t < 337.00f) scaleStage(t);                                                       // 17d: 4.25 km empty interstellar scale
  else if (t < 346.06f) voyagerShot(0, 337.00f, 346.06f, .60f, 1.10f, 1.35f);                // 18: Interstellar emptiness
  else if (t < 353.00f) hypothetical(346.06f, 353.00f, 0);                                   // 19a: Hypothetical 0.1c spacecraft
  else if (t < 356.20f) probeTransit(0, 353.00f, 356.20f);                                   // 19b: Earth -> Moon in 13 seconds
  else if (t < 360.80f) probeTransit(1, 356.20f, 360.80f);                                   // 19c: Earth -> Sun in < 1.5 hours
  else if (t < 371.00f) hypothetical(360.80f, 371.00f, 0);                                   // 19d: 42-yr cruise toward Proxima
  else if (t < 375.50f) hypothetical(371.00f, 375.50f, 1);                                   // 20a: Arrival at Proxima (real audio: ~06:11 "around 60")
  else if (t < 380.50f) interstellarSignal(375.50f, 380.50f, 0);                             // 20b: First photos travel Proxima -> Earth (real audio: ~06:16 "65")
  else if (t < 389.80f) earthShot(380.50f, 389.80f, 3.10f, 2.65f, false, .35f, .72f);        // 20c: Scientists on Earth examine discovery & decide to turn back
  else if (t < 395.20f) interstellarSignal(389.80f, 395.20f, 1);                             // 20d: Instructions travel Earth -> Proxima (+4.25 yrs)
  else if (t < 396.60f) hypothetical(395.20f, 396.60f, 2);                                   // 20e: CAUSAL turnaround executed ONLY AFTER instructions arrive!
  else if (t < 401.20f) interstellarSignal(396.60f, 401.20f, 2);                             // 20f: New photos travel Proxima -> Earth (+4.25 yrs, Age 73)
  else if (t < 418.06f) earthShot(401.20f, 418.06f, 3.40f, 2.55f, false, .30f, .88f);        // 20g: Earth night limb transition
  else if (t < 449.50f) deepSkyPan(418.06f, 449.50f);                                        // 21: Sirius -> Vega (Lyra) -> Milky Way Core
  else if (t < 471.61f) galaxyV2(true, 449.50f, 471.61f);                                    // 22a: Volumetric Andromeda Galaxy (2.5M ly)
  else if (t < 487.83f) galaxyV2(false, 471.61f, 487.83f);                                   // 22b: Reverse viewpoint -> Milky Way + Sun position
  else if (t < 507.00f) earthShot(487.83f, 507.00f, 2.65f, 3.55f, true, .55f, 1.38f, .14f, .06f); // 23: Ancient Earth rotating into dark unlit night hemisphere!
  else if (t < 516.34f) reflector(507.00f, 516.34f, 0, .35f, .62f, 3.40f, 3.15f, 1.0f);      // 24a: Mirror callback 1 ly (2nd birthday)
  else if (t < 522.20f) reflector(516.34f, 522.20f, 1, .62f, .88f, 3.45f, 4.10f, 1.25f);     // 24b: Mirror callback 50 ly (receding, 100 yrs ago)
  else if (t < 543.06f) reflector(522.20f, 543.06f, 2, .88f, 1.25f, 3.95f, 3.35f, 1.15f);    // 24c: Mirror callback 33M ly (Late Cretaceous paleogeography!)
  else                  finaleShot(543.06f, 564.846f);                                       // 25: 3D spherical light wavefronts + nearest star conclusion

  // Clean transitions (NO dark dip at 100.0s so kilometer model is immediately visible!)
  for (F b : {36.0f, 154.0f, 253.0f, 346.06f, 449.50f, 507.00f, 543.06f}) dip(b, 0.20f);
  if (t > 563.4f) frameFade = min(frameFade, 1.f - s(563.4f, 564.846f, t));

  // =========================================================================
  // REAL-AUDIO-VERIFIED CALLOUTS (CORRUPTED WHISPER ZONES CORRECTED!)
  // =========================================================================
  callout(  8.65f,  12.00f, "2 years younger", "1 ly out + 1 ly back");
  callout( 27.15f,  29.00f, "1 light-year");
  callout( 29.10f,  33.10f, "5.88 trillion miles");
  callout( 54.25f,  57.50f, "~2.5 seconds", "round trip");
  callout( 72.60f,  75.60f, "~4 cm / year", "lunar recession");
  callout( 81.55f,  84.70f, "~17 minutes", "round trip");
  callout( 89.25f,  92.70f, "> 8 hours", "round trip");

  callout(103.85f, 106.70f, "1 light-year = 1 km");
  callout(108.65f, 112.20f, "15.8 mm", "Earth orbit radius");
  callout(121.35f, 123.20f, "8 cm", "Jupiter");
  callout(124.00f, 126.00f, "15 cm", "Saturn");
  callout(129.55f, 132.60f, "47.5 cm", "Neptune");
  callout(144.75f, 148.10f, "> 999 m remaining");

  callout(168.85f, 171.00f, "~1 light-day");
  callout(176.10f, 179.90f, "2.74 m", "on the 1 km model");
  callout(191.55f, 194.90f, "17 km/s");
  callout(199.05f, 202.20f, "17,600 years", "to travel 1 light-year");
  callout(208.10f, 211.00f, "13,000 years remaining");

  callout(234.60f, 237.05f, "30x smaller");

  callout(263.80f, 266.20f, "Oort Cloud", "spherical shell of frozen bodies");
  callout(279.10f, 283.60f, "> 1 light-year", "uncertain outer boundary");

  callout(303.85f, 307.80f, "+3.25 km beyond 1 km", "4.25 km total to Proxima");
  callout(317.55f, 321.40f, "0.15 mm", "Sun diameter at scale");

  callout(349.60f, 352.80f, "0.1c", "10% the speed of light");
  callout(354.85f, 356.80f, "13 seconds", "Earth to Moon");
  callout(358.55f, 360.75f, "< 1.5 hours", "Earth to Sun");
  callout(363.65f, 367.20f, "> 42 years", "one-way transit");
  callout(371.20f, 375.30f, "Age 18 -> 60", "at arrival");
  callout(375.65f, 379.80f, "Age 65", "first photos arrive");
  callout(392.10f, 395.10f, "+4.25 years", "instructions out");
  callout(397.10f, 400.30f, "+4.25 years", "new photos back");
  callout(401.85f, 405.30f, "Age 73", "for a second look");

  callout(436.65f, 438.45f, "8.5 light-years", "Sirius");
  callout(441.55f, 443.00f, "25 light-years", "Vega");
  callout(446.85f, 449.40f, "26,000 light-years", "Galactic Center");
  callout(463.05f, 466.60f, "2.5 million light-years", "Andromeda");

  callout(517.15f, 520.00f, "50 light-years");
  callout(520.10f, 522.10f, "100 years in the past", "50 light-years away");
  callout(522.25f, 529.20f, "33 million light-years");
  callout(529.85f, 534.00f, "66 million years ago", "Late Cretaceous Earth");
}
