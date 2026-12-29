void flume() {
  F f = (t < 371.72f) ? s(364.88f, 371.72f, t) : s(390.83f, 403.2f, t);
  cam({16.f - 22.f * f, 18.f, 88.f}, {0, -2.f, -4.f}, 0.96f);
  auto bed = [&](F x, F z) {
    F bend = sinf(z * 0.085f) * 2.2f;
    F dMiss = fabsf(x + 20.f - bend), dAtch = fabsf(x - 20.f + bend);
    F missCut = 12.5f * s(15.5f, 6.5f, dMiss);
    F atchW = 7.5f + 8.5f * f, atchCut = (4.8f + 8.2f * f) * s(atchW, atchW * 0.38f, dAtch);
    return 3.4f + fbm(x * 0.22f, z * 0.22f) * 0.85f - missCut - atchCut;
  };
  for (int i = -110; i < 110; i++) {
    F x = i * 0.55f, x1 = (i + 1) * 0.55f;
    for (int j = -85; j < 10; j++) {
      F z = (F)j, z1 = (F)(j + 1);
      V a{x, bed(x, z), z}, b{x1, bed(x1, z), z}, c{x1, bed(x1, z1), z1}, d{x, bed(x, z1), z1};
      quad(a, b, c, d, (a.y < 1.6f) ? rgb(0x7c5f42) : rgb(0x566936), (a.y < 1.6f) ? 1 : 4, 0.0f);
      if (j == 9) {
        quad(d, c, {x1, -36.f, 10.f}, {x, -36.f, 10.f}, rgb(0x634932), 1);
        if (d.y < 0.f && c.y < 0.f) quad({x, 0.f, 10.08f}, {x1, 0.f, 10.08f}, {x1, c.y, 10.08f}, {x, d.y, 10.08f}, rgb(0x284e54), -1);
      }
      if (a.y < 0.2f || b.y < 0.2f) {
        F spd = (x < 0.f) ? 4.8f : (1.8f + 4.2f * f);
        V wc = mix(rgb(0x4c3d2a), rgb(0x7a8f8c), fbm(x * 0.42f, (z - t * spd) * 0.30f) * 0.72f);
        quad({x, 0.f, z}, {x1, 0.f, z}, {x1, 0.f, z1}, {x, 0.f, z1}, wc);
      }
    }
  }
  if (t >= 378.4f && t < 384.5f) {
    line({11.f, 1.2f, 10.6f}, {29.f, 1.2f, 10.6f});
    if (t >= 379.0f) line({20.f, 0.f, 10.6f}, {20.f, -(4.8f + 8.2f * f) + 3.4f, 10.6f});
  }
}
