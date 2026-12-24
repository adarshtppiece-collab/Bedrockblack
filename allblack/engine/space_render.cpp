
#include <cmath>
#include <cstdint>
#include <algorithm>
#include <vector>
#include <cstring>
#include <omp.h>

static constexpr float PI = 3.14159265358979323846f;
static constexpr float INV_PI = 1.0f / PI;
static constexpr float INF_Z = 1e20f;

struct Vec3 {
    float x, y, z;
    inline Vec3() : x(0), y(0), z(0) {}
    inline Vec3(float a, float b, float c) : x(a), y(b), z(c) {}
    inline Vec3 operator+(const Vec3& o) const { return {x+o.x, y+o.y, z+o.z}; }
    inline Vec3 operator-(const Vec3& o) const { return {x-o.x, y-o.y, z-o.z}; }
    inline Vec3 operator*(float s) const { return {x*s, y*s, z*s}; }
    inline Vec3 operator*(const Vec3& o) const { return {x*o.x, y*o.y, z*o.z}; }
};

inline float dot3(const Vec3& a, const Vec3& b) { return a.x*b.x + a.y*b.y + a.z*b.z; }
inline Vec3 cross3(const Vec3& a, const Vec3& b) {
    return {a.y*b.z - a.z*b.y, a.z*b.x - a.x*b.z, a.x*b.y - a.y*b.x};
}
inline float len3(const Vec3& a) { return std::sqrt(dot3(a, a)); }
inline Vec3 norm3(const Vec3& a) {
    float l = len3(a);
    return (l > 1e-12f) ? a * (1.0f / l) : Vec3(0, 1, 0);
}
inline float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
inline float smoothstepf(float e0, float e1, float x) {
    float t = clampf((x - e0) / (e1 - e0), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

inline float hash21(float x, float y) {
    float h = std::sin(x * 127.1f + y * 311.7f) * 43758.5453123f;
    return h - std::floor(h);
}

inline float vnoise2(float x, float y) {
    float ix = std::floor(x), iy = std::floor(y);
    float fx = x - ix, fy = y - iy;
    float ux = fx * fx * (3.0f - 2.0f * fx);
    float uy = fy * fy * (3.0f - 2.0f * fy);
    float a = hash21(ix, iy);
    float b = hash21(ix + 1.0f, iy);
    float c = hash21(ix, iy + 1.0f);
    float d = hash21(ix + 1.0f, iy + 1.0f);
    return (a * (1.0f - ux) + b * ux) * (1.0f - uy) + (c * (1.0f - ux) + d * ux) * uy;
}

inline void sample_rgb_bilinear(const uint8_t* tex, int tw, int th, float u, float v, float& r, float& g, float& b) {
    u = u - std::floor(u);
    v = clampf(v, 0.0f, 0.9999f);
    float fx = u * (tw - 1);
    float fy = v * (th - 1);
    int x0 = (int)fx, y0 = (int)fy;
    int x1 = (x0 + 1) % tw;
    int y1 = std::min(y0 + 1, th - 1);
    float wx = fx - x0, wy = fy - y0;
    const uint8_t* p00 = tex + 3 * (y0 * tw + x0);
    const uint8_t* p10 = tex + 3 * (y0 * tw + x1);
    const uint8_t* p01 = tex + 3 * (y1 * tw + x0);
    const uint8_t* p11 = tex + 3 * (y1 * tw + x1);
    float w00 = (1-wx)*(1-wy), w10 = wx*(1-wy), w01 = (1-wx)*wy, w11 = wx*wy;
    r = (p00[0]*w00 + p10[0]*w10 + p01[0]*w01 + p11[0]*w11) * (1.0f/255.0f);
    g = (p00[1]*w00 + p10[1]*w10 + p01[1]*w01 + p11[1]*w11) * (1.0f/255.0f);
    b = (p00[2]*w00 + p10[2]*w10 + p01[2]*w01 + p11[2]*w11) * (1.0f/255.0f);
}

inline void sample_ring_1d(const uint8_t* rtex, int rw, float u, float& r, float& g, float& b, float& a) {
    if (u < 0.0f || u > 1.0f) { r=g=b=a=0.0f; return; }
    float fx = u * (rw - 1);
    int x0 = (int)fx;
    int x1 = std::min(x0 + 1, rw - 1);
    float w = fx - x0;
    const uint8_t* p0 = rtex + 4 * x0;
    const uint8_t* p1 = rtex + 4 * x1;
    r = (p0[0]*(1-w) + p1[0]*w) * (1.0f/255.0f);
    g = (p0[1]*(1-w) + p1[1]*w) * (1.0f/255.0f);
    b = (p0[2]*(1-w) + p1[2]*w) * (1.0f/255.0f);
    a = (p0[3]*(1-w) + p1[3]*w) * (1.0f/255.0f);
}

extern "C" void render_sky_and_saturn(
    float* img, float* zbuf, int w, int h,
    const float* cam_pos, const float* cam_right, const float* cam_up, const float* cam_fwd,
    float tan_half_fov,
    const uint8_t* sky_tex, int sky_w, int sky_h, float sky_gain,
    int draw_saturn,
    const float* sat_center, float sat_radius, float sat_rot,
    const float* sun_dir_in,
    const uint8_t* sat_tex, int sat_tw, int sat_th,
    int draw_rings,
    const uint8_t* ring_tex, int ring_tw,
    float ring_r_in, float ring_r_out, float ring_half_thick,
    float ring_alpha_scale,
    int keeler_detail, float keeler_r, float keeler_half_w, float daphnis_phi, float wave_amp, float wave_k
) {
    Vec3 C(cam_pos[0], cam_pos[1], cam_pos[2]);
    Vec3 R(cam_right[0], cam_right[1], cam_right[2]);
    Vec3 U(cam_up[0], cam_up[1], cam_up[2]);
    Vec3 F(cam_fwd[0], cam_fwd[1], cam_fwd[2]);
    Vec3 S(sat_center[0], sat_center[1], sat_center[2]);
    Vec3 L = norm3(Vec3(sun_dir_in[0], sun_dir_in[1], sun_dir_in[2]));

    float aspect = (float)w / (float)h;
    float oblate_inv = 1.0f / 0.902f;
    float inv_rs = (sat_radius > 1e-6f) ? (1.0f / sat_radius) : 1.0f;

    #pragma omp parallel for schedule(dynamic, 8)
    for (int py = 0; py < h; ++py) {
        float ndc_y = (1.0f - 2.0f * (py + 0.5f) / (float)h) * tan_half_fov;
        for (int px = 0; px < w; ++px) {
            float ndc_x = (2.0f * (px + 0.5f) / (float)w - 1.0f) * aspect * tan_half_fov;
            Vec3 rd = norm3(F + R * ndc_x + U * ndc_y);
            float cos_fwd = dot3(rd, F);

            float su = std::atan2(rd.z, rd.x) * (0.5f * INV_PI) + 0.5f;
            float sv = std::acos(clampf(rd.y, -1.0f, 1.0f)) * INV_PI;
            float sr, sg, sb;
            sample_rgb_bilinear(sky_tex, sky_w, sky_h, su, sv, sr, sg, sb);
            float bg_r = std::pow(clampf(sr, 0.0f, 1.0f), 2.55f) * sky_gain;
            float bg_g = std::pow(clampf(sg, 0.0f, 1.0f), 2.55f) * sky_gain;
            float bg_b = std::pow(clampf(sb, 0.0f, 1.0f), 2.55f) * sky_gain;
            float peak_raw = std::max({sr, sg, sb});
            if (peak_raw > 0.36f) {
                float sp = std::pow((peak_raw - 0.36f) / 0.64f, 1.8f) * 1.15f;
                bg_r += sp * 0.96f; bg_g += sp * 0.98f; bg_b += sp * 1.04f;
            }
            float cell_u = std::floor(su * 680.0f);
            float cell_v = std::floor(sv * 340.0f);
            float h_star = hash21(cell_u, cell_v);
            if (h_star > 0.9965f) {
                float fu = (su * 680.0f - cell_u) - 0.5f;
                float fv = (sv * 340.0f - cell_v) - 0.5f;
                float d2 = fu*fu + fv*fv;
                if (d2 < 0.08f) {
                    float br = std::exp(-d2 * 48.0f) * (0.28f + 0.85f * ((h_star - 0.9965f) / 0.0035f));
                    float tint_s = hash21(cell_u + 13.7f, cell_v + 5.1f);
                    bg_r += br * (tint_s < 0.3f ? 0.85f : 1.02f);
                    bg_g += br * 0.96f;
                    bg_b += br * (tint_s < 0.3f ? 1.12f : 0.90f);
                }
            }

            float out_r = bg_r, out_g = bg_g, out_b = bg_b;
            float out_z = INF_Z;

            bool hit_sat = false;
            float t_sat = INF_Z;
            float sat_r = 0, sat_g = 0, sat_b = 0;
            if (draw_saturn && sat_radius > 0.0f) {
                Vec3 oc = (C - S) * inv_rs;
                Vec3 ocs(oc.x, oc.y * oblate_inv, oc.z);
                Vec3 rds(rd.x, rd.y * oblate_inv, rd.z);
                float A = dot3(rds, rds);
                float B = 2.0f * dot3(ocs, rds);
                float CC = dot3(ocs, ocs) - 1.0f;
                float disc = B*B - 4.0f*A*CC;
                if (disc > 0.0f) {
                    float sq = std::sqrt(disc);
                    float t0 = (-B - sq) / (2.0f * A);
                    if (t0 > 0.001f) {
                        hit_sat = true;
                        t_sat = t0 * sat_radius;
                        Vec3 hp = oc + rd * t0;
                        Vec3 n = norm3(Vec3(hp.x, hp.y * oblate_inv * oblate_inv, hp.z));
                        float lon = std::atan2(hp.z, hp.x) + sat_rot;
                        float lat = std::asin(clampf(hp.y * oblate_inv, -1.0f, 1.0f));
                        float tu = lon * (0.5f * INV_PI) + 0.5f;
                        float tv = 0.5f - lat * INV_PI;
                        float ar, ag, ab;
                        sample_rgb_bilinear(sat_tex, sat_tw, sat_th, tu, tv, ar, ag, ab);
                        ar = std::pow(ar, 1.95f);
                        ag = std::pow(ag, 1.95f);
                        ab = std::pow(ab, 1.95f);

                        float ndl = dot3(n, L);
                        float diff = smoothstepf(-0.08f, 0.92f, ndl);
                        diff = std::pow(diff, 0.82f);

                        float ring_sh = 1.0f;
                        if (draw_rings && std::fabs(L.y) > 1e-4f) {
                            float tr = -hp.y / L.y;
                            if (tr > 0.0f) {
                                Vec3 rp = hp + L * tr;
                                float rr = std::sqrt(rp.x*rp.x + rp.z*rp.z);
                                if (rr >= ring_r_in && rr <= ring_r_out) {
                                    float ru = (rr - ring_r_in) / (ring_r_out - ring_r_in);
                                    float rr0, rg0, rb0, ra0;
                                    sample_ring_1d(ring_tex, ring_tw, ru, rr0, rg0, rb0, ra0);
                                    ring_sh = 1.0f - 0.86f * ra0;
                                }
                            }
                        }

                        float ndv = clampf(dot3(n, rd * -1.0f), 0.0f, 1.0f);
                        float fres = std::pow(1.0f - ndv, 3.6f);
                        float sun_limb = smoothstepf(-0.15f, 0.45f, ndl);
                        float limb_r = 0.38f * fres * sun_limb;
                        float limb_g = 0.33f * fres * sun_limb;
                        float limb_b = 0.25f * fres * sun_limb;

                        float night = 0.014f + 0.012f * std::fabs(hp.y);
                        float lit = diff * ring_sh * 0.95f + night;
                        sat_r = ar * lit + limb_r;
                        sat_g = ag * lit + limb_g;
                        sat_b = ab * lit + limb_b;
                    }
                } else if (disc > -0.15f * A) {
                    float closest_t = -B / (2.0f * A);
                    if (closest_t > 0.0f) {
                        Vec3 cp = ocs + rds * closest_t;
                        float d_limb = len3(cp) - 1.0f;
                        if (d_limb > 0.0f && d_limb < 0.032f) {
                            float glow = std::exp(-d_limb * 115.0f);
                            float sun_side = smoothstepf(-0.1f, 0.5f, dot3(norm3(cp), L));
                            float g_amt = glow * sun_side * 0.20f;
                            out_r += g_amt * 0.92f;
                            out_g += g_amt * 0.80f;
                            out_b += g_amt * 0.62f;
                        }
                    }
                }
            }

            bool hit_ring = false;
            float t_ring = INF_Z;
            float rg_r = 0, rg_g = 0, rg_b = 0, rg_a = 0;
            if (draw_rings && ring_alpha_scale > 0.001f && sat_radius > 0.0f) {
                Vec3 oc = (C - S) * inv_rs;
                float ht = std::max(ring_half_thick, 1e-7f);
                if (std::fabs(rd.y) > 1e-7f) {
                    float tp = -oc.y / rd.y;
                    if (tp > 0.0005f) {
                        Vec3 rp = oc + rd * tp;
                        float rr = std::sqrt(rp.x*rp.x + rp.z*rp.z);
                        if (rr >= ring_r_in && rr <= ring_r_out) {
                            float pixel_world_h = (2.0f * tp * tan_half_fov) / (float)h;
                            float vertical_coverage = clampf((2.0f * ht + std::fabs(rd.y) * pixel_world_h * 0.85f) / std::max(pixel_world_h, 1e-7f), 0.0f, 1.0f);
                            float ru = (rr - ring_r_in) / (ring_r_out - ring_r_in);
                            sample_ring_1d(ring_tex, ring_tw, ru, rg_r, rg_g, rg_b, rg_a);

                            float phi = std::atan2(rp.z, rp.x);

                            float micro_ringlets = 0.86f
                                + 0.09f * std::sin(rr * 920.0f + 0.4f)
                                + 0.06f * std::cos(rr * 2450.0f + phi * 2.0f)
                                + 0.04f * std::sin(rr * 5800.0f);
                            float wake_coord_u = (rr - ring_r_in) * 620.0f - phi * 190.0f;
                            float wake_coord_v = phi * 52.0f + rr * 14.0f;
                            float wake_n = vnoise2(wake_coord_u, wake_coord_v);
                            float prox = clampf(1.8f / std::max(0.15f, tp), 0.25f, 1.0f);
                            float fine_grain = vnoise2(rr * 4200.0f, phi * 4800.0f);
                            float sparkle = (fine_grain > 0.72f) ? ((fine_grain - 0.72f) * 1.15f * prox) : 0.0f;
                            float grain_mod = (0.76f + 0.34f * wake_n) * (0.86f + 0.28f * fine_grain) * micro_ringlets;

                            rg_a *= clampf(0.74f + 0.36f * wake_n + 0.14f * (fine_grain - 0.5f), 0.12f, 1.0f);
                            rg_r = clampf(rg_r * grain_mod + sparkle * 0.32f, 0.0f, 1.15f);
                            rg_g = clampf(rg_g * grain_mod + sparkle * 0.34f, 0.0f, 1.15f);
                            rg_b = clampf(rg_b * grain_mod + sparkle * 0.38f, 0.0f, 1.15f);

                            if (keeler_detail && std::fabs(rr - keeler_r) < keeler_half_w * 5.2f) {
                                float dphi = phi - daphnis_phi;
                                while (dphi > PI) dphi -= 2.0f * PI;
                                while (dphi < -PI) dphi += 2.0f * PI;

                                float edge_jit_in = (vnoise2(dphi * 1800.0f + 3.1f, rr * 1200.0f) - 0.5f) * keeler_half_w * 0.24f;
                                float edge_jit_out = (vnoise2(dphi * 1800.0f + 9.7f, rr * 1200.0f) - 0.5f) * keeler_half_w * 0.24f;

                                float inner_edge = keeler_r - keeler_half_w + edge_jit_in;
                                float outer_edge = keeler_r + keeler_half_w + edge_jit_out;

                                if (dphi > -0.0004f) {
                                    float ad = std::max(0.0f, dphi);
                                    float env = smoothstepf(0.0f, 0.0012f, ad) * std::exp(-ad * 16.0f);
                                    float ph = ad * wave_k;
                                    float wv = wave_amp * env * (0.78f * std::sin(ph) + 0.22f * std::sin(2.0f * ph - 0.6f) + 0.08f * std::cos(3.0f * ph));
                                    inner_edge += wv;
                                }
                                if (dphi < 0.0004f) {
                                    float ad = std::max(0.0f, -dphi);
                                    float env = smoothstepf(0.0f, 0.0012f, ad) * std::exp(-ad * 16.0f);
                                    float ph = ad * wave_k;
                                    float wv = wave_amp * env * (0.78f * std::sin(ph) + 0.22f * std::sin(2.0f * ph - 0.6f) + 0.08f * std::cos(3.0f * ph));
                                    outer_edge -= wv;
                                }

                                float feather = keeler_half_w * 0.28f;
                                float mask_in = smoothstepf(inner_edge + feather * 0.55f, inner_edge - feather, rr);
                                float mask_out = smoothstepf(outer_edge - feather * 0.55f, outer_edge + feather, rr);
                                float wall_mask = clampf(mask_in + mask_out, 0.0f, 1.0f);

                                float wisp_noise = vnoise2(dphi * 3600.0f, (rr - keeler_r) * 14000.0f);
                                float wisp_mod = (wall_mask < 0.85f) ? clampf(wisp_noise * 1.35f - 0.22f, 0.0f, 1.0f) : 1.0f;
                                // Engine v2.0.0 Multiscale Ring LOD: dissolve flat Keeler ring sheet near camera!
                                float dist_world = tp * sat_radius;
                                float lod_near = smoothstepf(68.0f, 270.0f, dist_world);
                                rg_a *= wall_mask * wisp_mod * lod_near;

                                float d_in = inner_edge - rr;
                                float d_out = rr - outer_edge;
                                float crest = 0.0f;
                                if (d_in > -feather * 0.3f && d_in < keeler_half_w * 0.85f)
                                    crest = std::exp(-std::fabs(d_in) / (keeler_half_w * 0.28f)) * 0.22f * (0.65f + 0.55f * wisp_noise);
                                if (d_out > -feather * 0.3f && d_out < keeler_half_w * 0.85f)
                                    crest = std::exp(-std::fabs(d_out) / (keeler_half_w * 0.28f)) * 0.22f * (0.65f + 0.55f * wisp_noise);
                                rg_r = clampf(rg_r + crest * 0.92f, 0.0f, 1.15f);
                                rg_g = clampf(rg_g + crest * 0.96f, 0.0f, 1.15f);
                                rg_b = clampf(rg_b + crest * 1.02f, 0.0f, 1.15f);
                            }

                            if (rg_a > 0.002f) {
                                Vec3 rps(rp.x, rp.y * oblate_inv, rp.z);
                                Vec3 ls(L.x, L.y * oblate_inv, L.z);
                                float sA = dot3(ls, ls);
                                float sB = 2.0f * dot3(rps, ls);
                                float sC = dot3(rps, rps) - 1.0f;
                                float sDisc = sB*sB - 4.0f*sA*sC;
                                float in_shadow = 1.0f;
                                if (sDisc > 0.0f) {
                                    float st0 = (-sB - std::sqrt(sDisc)) / (2.0f * sA);
                                    if (st0 > 0.0f) {
                                        float pen = smoothstepf(0.0f, 0.025f, std::sqrt(sDisc) / sA);
                                        in_shadow = 1.0f - 0.94f * pen;
                                    }
                                }
                                float sun_elev = 0.44f + 0.54f * clampf(std::fabs(L.y) * 2.4f, 0.0f, 1.0f);
                                bool same_side = (oc.y * L.y >= 0.0f);
                                float side_gain = same_side ? 1.05f : 0.72f;
                                float lit_r = (sun_elev * side_gain * in_shadow + 0.020f);
                                rg_r = std::pow(clampf(rg_r, 0.0f, 1.15f), 1.42f) * lit_r;
                                rg_g = std::pow(clampf(rg_g, 0.0f, 1.15f), 1.42f) * lit_r;
                                rg_b = std::pow(clampf(rg_b, 0.0f, 1.15f), 1.42f) * lit_r;
                                rg_a = clampf(rg_a * ring_alpha_scale * vertical_coverage, 0.0f, 0.93f);
                                if (rg_a > 0.002f) {
                                    hit_ring = true;
                                    t_ring = tp * sat_radius;
                                }
                            }
                        }
                    }
                }
            }

            if (hit_sat && hit_ring) {
                if (t_ring < t_sat) {
                    out_r = rg_r * rg_a + sat_r * (1.0f - rg_a);
                    out_g = rg_g * rg_a + sat_g * (1.0f - rg_a);
                    out_b = rg_b * rg_a + sat_b * (1.0f - rg_a);
                    out_z = t_ring * cos_fwd;
                } else {
                    out_r = sat_r; out_g = sat_g; out_b = sat_b;
                    out_z = t_sat * cos_fwd;
                }
            } else if (hit_sat) {
                out_r = sat_r; out_g = sat_g; out_b = sat_b;
                out_z = t_sat * cos_fwd;
            } else if (hit_ring) {
                out_r = rg_r * rg_a + out_r * (1.0f - rg_a);
                out_g = rg_g * rg_a + out_g * (1.0f - rg_a);
                out_b = rg_b * rg_a + out_b * (1.0f - rg_a);
                if (rg_a > 0.35f) out_z = t_ring * cos_fwd;
            }

            int idx = py * w + px;
            img[3*idx + 0] = out_r;
            img[3*idx + 1] = out_g;
            img[3*idx + 2] = out_b;
            zbuf[idx] = out_z;
        }
    }
}

extern "C" void render_mesh(
    float* img, float* zbuf, int w, int h,
    const float* cam_pos, const float* cam_right, const float* cam_up, const float* cam_fwd,
    float tan_half_fov,
    const float* sun_dir_in, const float* sat_dir_in, float sat_bounce_strength,
    const float* verts, const float* norms, const int32_t* faces, int n_verts, int n_faces,
    const float* uvs, const uint8_t* tex, int tw, int th,
    const float* vcols, const float* vmr,
    const float* model_mat4,
    float tint_r, float tint_g, float tint_b,
    float default_metal, float default_rough,
    int double_sided, float ambient_level
) {
    Vec3 C(cam_pos[0], cam_pos[1], cam_pos[2]);
    Vec3 R(cam_right[0], cam_right[1], cam_right[2]);
    Vec3 U(cam_up[0], cam_up[1], cam_up[2]);
    Vec3 F(cam_fwd[0], cam_fwd[1], cam_fwd[2]);
    Vec3 L = norm3(Vec3(sun_dir_in[0], sun_dir_in[1], sun_dir_in[2]));
    Vec3 SB = norm3(Vec3(sat_dir_in[0], sat_dir_in[1], sat_dir_in[2]));

    float fy = (0.5f * h) / tan_half_fov;
    float fx = fy;
    float cx_px = 0.5f * w;
    float cy_px = 0.5f * h;

    std::vector<float> sx(n_verts), sy(n_verts), cz(n_verts);
    std::vector<Vec3> wpos(n_verts), wnrm(n_verts);
    const float* M = model_mat4;

    #pragma omp parallel for schedule(static) if(n_verts > 1500)
    for (int i = 0; i < n_verts; ++i) {
        float vx = verts[3*i], vy = verts[3*i+1], vz = verts[3*i+2];
        float wx = M[0]*vx + M[1]*vy + M[2]*vz + M[3];
        float wy = M[4]*vx + M[5]*vy + M[6]*vz + M[7];
        float wz = M[8]*vx + M[9]*vy + M[10]*vz + M[11];
        wpos[i] = {wx, wy, wz};

        float nx = norms[3*i], ny = norms[3*i+1], nz = norms[3*i+2];
        float wnx = M[0]*nx + M[1]*ny + M[2]*nz;
        float wny = M[4]*nx + M[5]*ny + M[6]*nz;
        float wnz = M[8]*nx + M[9]*ny + M[10]*nz;
        wnrm[i] = norm3({wnx, wny, wnz});

        Vec3 rel = wpos[i] - C;
        float cam_x = dot3(rel, R);
        float cam_y = dot3(rel, U);
        float cam_z = dot3(rel, F);
        cz[i] = cam_z;
        if (cam_z > 0.02f) {
            float inv_z = 1.0f / cam_z;
            sx[i] = cx_px + cam_x * fx * inv_z;
            sy[i] = cy_px - cam_y * fy * inv_z;
        } else {
            sx[i] = -1e9f; sy[i] = -1e9f;
        }
    }

    bool use_tex = (uvs != nullptr && tex != nullptr && tw > 0 && th > 0);
    bool use_vcol = (vcols != nullptr);
    bool use_vmr = (vmr != nullptr);
    bool is_water_ice = (use_tex && default_metal < 0.15f && default_rough < 0.72f);

    for (int fi = 0; fi < n_faces; ++fi) {
        int i0 = faces[3*fi], i1 = faces[3*fi+1], i2 = faces[3*fi+2];
        float z0 = cz[i0], z1 = cz[i1], z2 = cz[i2];
        if (z0 <= 0.05f || z1 <= 0.05f || z2 <= 0.05f) continue;

        float x0 = sx[i0], y0 = sy[i0];
        float x1 = sx[i1], y1 = sy[i1];
        float x2 = sx[i2], y2 = sy[i2];

        float area = (x1 - x0)*(y2 - y0) - (y1 - y0)*(x2 - x0);
        if (!double_sided && area > 0.0f) continue;
        if (std::fabs(area) < 0.05f) continue;
        float inv_area = 1.0f / area;

        int minx = std::max(0, (int)std::floor(std::min({x0, x1, x2})));
        int maxx = std::min(w - 1, (int)std::ceil(std::max({x0, x1, x2})));
        int miny = std::max(0, (int)std::floor(std::min({y0, y1, y2})));
        int maxy = std::min(h - 1, (int)std::ceil(std::max({y0, y1, y2})));
        if (minx > maxx || miny > maxy) continue;

        float iz0 = 1.0f / z0, iz1 = 1.0f / z1, iz2 = 1.0f / z2;
        const Vec3& n0 = wnrm[i0]; const Vec3& n1 = wnrm[i1]; const Vec3& n2 = wnrm[i2];
        const Vec3& p0 = wpos[i0]; const Vec3& p1 = wpos[i1]; const Vec3& p2 = wpos[i2];

        for (int py = miny; py <= maxy; ++py) {
            float fy_p = py + 0.5f;
            for (int px = minx; px <= maxx; ++px) {
                float fx_p = px + 0.5f;
                float w0 = ((x1 - fx_p)*(y2 - fy_p) - (y1 - fy_p)*(x2 - fx_p)) * inv_area;
                float w1 = ((x2 - fx_p)*(y0 - fy_p) - (y2 - fy_p)*(x0 - fx_p)) * inv_area;
                float w2 = 1.0f - w0 - w1;
                if (w0 < -1e-4f || w1 < -1e-4f || w2 < -1e-4f) continue;

                float inv_z = w0 * iz0 + w1 * iz1 + w2 * iz2;
                float z = 1.0f / inv_z;
                int pidx = py * w + px;
                if (z >= zbuf[pidx]) continue;
                zbuf[pidx] = z;

                float pw0 = w0 * iz0 * z;
                float pw1 = w1 * iz1 * z;
                float pw2 = w2 * iz2 * z;

                Vec3 N = norm3(n0 * pw0 + n1 * pw1 + n2 * pw2);
                Vec3 P = p0 * pw0 + p1 * pw1 + p2 * pw2;
                Vec3 V = norm3(C - P);
                if (double_sided && dot3(N, V) < 0.0f) N = N * -1.0f;

                float ar = tint_r, ag = tint_g, ab = tint_b;
                float ice_crack = 1.0f;
                if (use_tex) {
                    float u = uvs[2*i0]*pw0 + uvs[2*i1]*pw1 + uvs[2*i2]*pw2;
                    float v = uvs[2*i0+1]*pw0 + uvs[2*i1+1]*pw1 + uvs[2*i2+1]*pw2;
                    float tr, tg, tb;
                    sample_rgb_bilinear(tex, tw, th, u, v, tr, tg, tb);
                    ice_crack = clampf((tr + tg + tb) * 0.333f, 0.25f, 1.0f);
                    if (is_water_ice) {
                        float frost = std::pow(ice_crack, 1.25f);
                        ar *= (0.36f + 0.72f * frost) * 0.96f;
                        ag *= (0.40f + 0.68f * frost) * 0.99f;
                        ab *= (0.46f + 0.64f * frost) * 1.04f;
                    } else {
                        ar *= std::pow(tr, 1.4f);
                        ag *= std::pow(tg, 1.4f);
                        ab *= std::pow(tb, 1.4f);
                    }
                } else if (use_vcol) {
                    float cr = vcols[3*i0]*pw0 + vcols[3*i1]*pw1 + vcols[3*i2]*pw2;
                    float cg = vcols[3*i0+1]*pw0 + vcols[3*i1+1]*pw1 + vcols[3*i2+1]*pw2;
                    float cb = vcols[3*i0+2]*pw0 + vcols[3*i1+2]*pw1 + vcols[3*i2+2]*pw2;
                    ar *= std::pow(clampf(cr, 0.0f, 1.0f), 1.45f);
                    ag *= std::pow(clampf(cg, 0.0f, 1.0f), 1.45f);
                    ab *= std::pow(clampf(cb, 0.0f, 1.0f), 1.45f);
                }

                float metal = default_metal, rough = default_rough;
                if (use_vmr) {
                    metal = vmr[2*i0]*pw0 + vmr[2*i1]*pw1 + vmr[2*i2]*pw2;
                    rough = vmr[2*i0+1]*pw0 + vmr[2*i1+1]*pw1 + vmr[2*i2+1]*pw2;
                }

                float ndl_raw = dot3(N, L);
                float ndl = clampf(ndl_raw, 0.0f, 1.0f);
                Vec3 H = norm3(L + V);
                float ndh = clampf(dot3(N, H), 0.0f, 1.0f);
                float ndv = clampf(dot3(N, V), 0.0f, 1.0f);
                float fresnel = 0.04f + 0.96f * std::pow(1.0f - ndv, 4.2f);

                float nd_sb = clampf(dot3(N, SB) * 0.65f + 0.35f, 0.0f, 1.0f);
                float b_r = sat_bounce_strength * nd_sb * 0.20f;
                float b_g = sat_bounce_strength * nd_sb * 0.17f;
                float b_b = sat_bounce_strength * nd_sb * 0.14f;

                if (is_water_ice) {
                    float spec_frost = std::pow(ndh, 16.0f) * 0.24f * (ndl > 0.0f ? 1.0f : 0.0f);
                    float spec_glint = std::pow(ndh, 115.0f) * 0.78f * ice_crack * (ndl > 0.0f ? 1.0f : 0.0f);
                    float sss_wrap = clampf((ndl_raw + 0.38f) / 1.38f, 0.0f, 1.0f);
                    float sss_band = sss_wrap * (1.0f - ndl) * 0.30f;
                    float ice_rim = std::pow(1.0f - ndv, 2.8f) * (0.20f + 0.42f * clampf(dot3(V * -1.0f, L) * 0.5f + 0.5f, 0.0f, 1.0f));

                    float diff = ndl * 1.34f + ambient_level;
                    float s_tot = (spec_frost + spec_glint) * (0.55f + 0.55f * fresnel);

                    img[3*pidx + 0] = ar * (diff + b_r) + s_tot * 0.96f + (sss_band + ice_rim) * 0.76f * ar;
                    img[3*pidx + 1] = ag * (diff + b_g) + s_tot * 0.99f + (sss_band + ice_rim) * 0.89f * ag;
                    img[3*pidx + 2] = ab * (diff + b_b) + s_tot * 1.06f + (sss_band + ice_rim) * 1.05f * ab;
                } else {
                    float shininess = std::max(4.0f, 140.0f * (1.0f - rough) * (1.0f - rough));
                    float spec_pow = std::pow(ndh, shininess) * (ndl > 0.0f ? 1.0f : 0.0f);
                    float spec_k = (0.18f + 0.85f * metal) * (1.15f - 0.75f * rough) * (0.45f + 0.55f * fresnel);
                    float rim = std::pow(1.0f - ndv, 3.2f) * (0.10f + 0.24f * clampf(dot3(V * -1.0f, L) * 0.5f + 0.5f, 0.0f, 1.0f));

                    float diff_scale = (1.0f - 0.55f * metal) * (ndl * 1.32f + ambient_level);
                    float spec_r = spec_pow * spec_k * (metal * ar + (1.0f - metal) * 1.0f);
                    float spec_g = spec_pow * spec_k * (metal * ag + (1.0f - metal) * 0.97f);
                    float spec_b = spec_pow * spec_k * (metal * ab + (1.0f - metal) * 0.93f);

                    img[3*pidx + 0] = ar * (diff_scale + b_r) + spec_r + rim * 0.14f * ar;
                    img[3*pidx + 1] = ag * (diff_scale + b_g) + spec_g + rim * 0.14f * ag;
                    img[3*pidx + 2] = ab * (diff_scale + b_b) + spec_b + rim * 0.16f * ab;
                }
            }
        }
    }
}

extern "C" void render_rock_instances(
    float* img, float* zbuf, int w, int h,
    const float* cam_pos, const float* cam_right, const float* cam_up, const float* cam_fwd,
    float tan_half_fov,
    const float* sun_dir_in, const float* sat_dir_in, float sat_bounce_strength,
    const float* all_verts, const float* all_norms, const int32_t* all_faces,
    const int32_t* v_offs, const int32_t* f_offs, int n_archetypes,
    const float* inst_pos,
    const float* inst_rot,
    const float* inst_scale,
    const float* inst_col,
    const int32_t* inst_arch,
    int n_inst
) {
    Vec3 C(cam_pos[0], cam_pos[1], cam_pos[2]);
    Vec3 R(cam_right[0], cam_right[1], cam_right[2]);
    Vec3 U(cam_up[0], cam_up[1], cam_up[2]);
    Vec3 F(cam_fwd[0], cam_fwd[1], cam_fwd[2]);
    Vec3 L = norm3(Vec3(sun_dir_in[0], sun_dir_in[1], sun_dir_in[2]));
    Vec3 SB = norm3(Vec3(sat_dir_in[0], sat_dir_in[1], sat_dir_in[2]));

    float fy = (0.5f * h) / tan_half_fov;
    float fx = fy;
    float cx_px = 0.5f * w;
    float cy_px = 0.5f * h;
    float aspect = (float)w / (float)h;

    std::vector<float> sx, sy, cz;
    std::vector<Vec3> wnrm;
    sx.reserve(512); sy.reserve(512); cz.reserve(512); wnrm.reserve(512);

    for (int k = 0; k < n_inst; ++k) {
        Vec3 pos(inst_pos[3*k], inst_pos[3*k+1], inst_pos[3*k+2]);
        float scx = inst_scale[3*k], scy = inst_scale[3*k+1], scz = inst_scale[3*k+2];
        float max_r = std::max({scx, scy, scz});

        Vec3 rel = pos - C;
        float cam_z = dot3(rel, F);
        if (cam_z + max_r < 0.08f) continue;
        float cam_x = dot3(rel, R);
        float cam_y = dot3(rel, U);
        float pad = max_r * 1.35f;
        if (std::fabs(cam_x) > cam_z * tan_half_fov * aspect + pad) continue;
        if (std::fabs(cam_y) > cam_z * tan_half_fov + pad) continue;

        float px_rad = (max_r * fy) / std::max(0.1f, cam_z);
        float cr = inst_col[3*k], cg = inst_col[3*k+1], cb = inst_col[3*k+2];

        if (px_rad < 2.1f) {
            float px_c = cx_px + cam_x * fx / cam_z;
            float py_c = cy_px - cam_y * fy / cam_z;
            int ix = (int)std::floor(px_c);
            int iy = (int)std::floor(py_c);
            int rad = std::max(1, (int)std::ceil(px_rad));
            float ndl_approx = clampf(0.58f + 0.38f * dot3(norm3(C - pos), L), 0.18f, 1.05f);
            float lr = cr * (ndl_approx * 1.18f + 0.07f) * 0.98f;
            float lg = cg * (ndl_approx * 1.18f + 0.08f) * 1.00f;
            float lb = cb * (ndl_approx * 1.20f + 0.10f) * 1.05f;
            float cov = clampf(px_rad * px_rad * 1.45f, 0.05f, 1.0f);
            for (int dy = -rad; dy <= rad; ++dy) {
                int y = iy + dy;
                if (y < 0 || y >= h) continue;
                for (int dx = -rad; dx <= rad; ++dx) {
                    int x = ix + dx;
                    if (x < 0 || x >= w) continue;
                    float dist = std::sqrt((x + 0.5f - px_c)*(x + 0.5f - px_c) + (y + 0.5f - py_c)*(y + 0.5f - py_c));
                    float alpha = clampf(1.0f - dist / std::max(0.85f, px_rad), 0.0f, 1.0f) * cov;
                    if (alpha <= 0.01f) continue;
                    int pidx = y * w + x;
                    if (cam_z >= zbuf[pidx]) continue;
                    if (alpha > 0.55f) zbuf[pidx] = cam_z;
                    img[3*pidx + 0] = lr * alpha + img[3*pidx + 0] * (1.0f - alpha);
                    img[3*pidx + 1] = lg * alpha + img[3*pidx + 1] * (1.0f - alpha);
                    img[3*pidx + 2] = lb * alpha + img[3*pidx + 2] * (1.0f - alpha);
                }
            }
            continue;
        }

        int aid = inst_arch[k] % n_archetypes;
        int v0_off = v_offs[aid], v1_off = v_offs[aid + 1];
        int f0_off = f_offs[aid], f1_off = f_offs[aid + 1];
        int nv = v1_off - v0_off;
        int nf = f1_off - f0_off;

        float rx = inst_rot[3*k], ry = inst_rot[3*k+1], rz = inst_rot[3*k+2];
        float cxr = std::cos(rx), sxr = std::sin(rx);
        float cyr = std::cos(ry), syr = std::sin(ry);
        float czr = std::cos(rz), szr = std::sin(rz);
        float r00 = czr*cyr, r01 = czr*syr*sxr - szr*cxr, r02 = czr*syr*cxr + szr*sxr;
        float r10 = szr*cyr, r11 = szr*syr*sxr + czr*cxr, r12 = szr*syr*cxr - czr*sxr;
        float r20 = -syr,    r21 = cyr*sxr,               r22 = cyr*cxr;

        sx.resize(nv); sy.resize(nv); cz.resize(nv); wnrm.resize(nv);
        const float* av = all_verts + 3 * v0_off;
        const float* an = all_norms + 3 * v0_off;

        for (int i = 0; i < nv; ++i) {
            float lx = av[3*i]*scx, ly = av[3*i+1]*scy, lz = av[3*i+2]*scz;
            float wx = r00*lx + r01*ly + r02*lz + pos.x;
            float wy = r10*lx + r11*ly + r12*lz + pos.y;
            float wz = r20*lx + r21*ly + r22*lz + pos.z;

            float nx = an[3*i], ny = an[3*i+1], nz = an[3*i+2];
            wnrm[i] = norm3({r00*nx + r01*ny + r02*nz, r10*nx + r11*ny + r12*nz, r20*nx + r21*ny + r22*nz});

            Vec3 d = Vec3(wx, wy, wz) - C;
            float vz = dot3(d, F);
            cz[i] = vz;
            if (vz > 0.03f) {
                float iz = 1.0f / vz;
                sx[i] = cx_px + dot3(d, R) * fx * iz;
                sy[i] = cy_px - dot3(d, U) * fy * iz;
            } else {
                sx[i] = -1e9f; sy[i] = -1e9f;
            }
        }

        const int32_t* af = all_faces + 3 * f0_off;
        Vec3 V_inst = norm3(C - pos);
        Vec3 H_inst = norm3(L + V_inst);
        float back_scatter = clampf(dot3(V_inst * -1.0f, L) * 0.5f + 0.5f, 0.0f, 1.0f);

        for (int fi = 0; fi < nf; ++fi) {
            int i0 = af[3*fi], i1 = af[3*fi+1], i2 = af[3*fi+2];
            float z0 = cz[i0], z1 = cz[i1], z2 = cz[i2];
            if (z0 <= 0.05f || z1 <= 0.05f || z2 <= 0.05f) continue;

            float x0 = sx[i0], y0 = sy[i0];
            float x1 = sx[i1], y1 = sy[i1];
            float x2 = sx[i2], y2 = sy[i2];
            float area = (x1 - x0)*(y2 - y0) - (y1 - y0)*(x2 - x0);
            if (area >= -0.02f) continue;
            float inv_area = 1.0f / area;

            int minx = std::max(0, (int)std::floor(std::min({x0, x1, x2})));
            int maxx = std::min(w - 1, (int)std::ceil(std::max({x0, x1, x2})));
            int miny = std::max(0, (int)std::floor(std::min({y0, y1, y2})));
            int maxy = std::min(h - 1, (int)std::ceil(std::max({y0, y1, y2})));
            if (minx > maxx || miny > maxy) continue;

            const Vec3& n0 = wnrm[i0]; const Vec3& n1 = wnrm[i1]; const Vec3& n2 = wnrm[i2];
            for (int py = miny; py <= maxy; ++py) {
                float fy_p = py + 0.5f;
                for (int px = minx; px <= maxx; ++px) {
                    float fx_p = px + 0.5f;
                    float w0 = ((x1 - fx_p)*(y2 - fy_p) - (y1 - fy_p)*(x2 - fx_p)) * inv_area;
                    float w1 = ((x2 - fx_p)*(y0 - fy_p) - (y2 - fy_p)*(x0 - fx_p)) * inv_area;
                    float w2 = 1.0f - w0 - w1;
                    if (w0 < -1e-4f || w1 < -1e-4f || w2 < -1e-4f) continue;

                    float z = w0 * z0 + w1 * z1 + w2 * z2;
                    int pidx = py * w + px;
                    if (z >= zbuf[pidx]) continue;
                    zbuf[pidx] = z;

                    Vec3 N = norm3(n0 * w0 + n1 * w1 + n2 * w2);
                    float ndl_raw = dot3(N, L);
                    float ndl = clampf(ndl_raw, 0.0f, 1.0f);
                    float ndh = clampf(dot3(N, H_inst), 0.0f, 1.0f);
                    float ndv = clampf(dot3(N, V_inst), 0.0f, 1.0f);

                    float spec_frost = std::pow(ndh, 18.0f) * 0.22f * (ndl > 0.0f ? 1.0f : 0.0f);
                    float spec_glint = std::pow(ndh, 96.0f) * 0.62f * (ndl > 0.0f ? 1.0f : 0.0f);
                    float sss = clampf((ndl_raw + 0.34f) / 1.34f, 0.0f, 1.0f) * (1.0f - ndl) * 0.24f;
                    float ice_rim = std::pow(1.0f - ndv, 2.9f) * (0.16f + 0.34f * back_scatter);
                    float sb = clampf(dot3(N, SB) * 0.6f + 0.4f, 0.0f, 1.0f) * sat_bounce_strength;
                    float diff = ndl * 1.30f + 0.042f;
                    float sp = spec_frost + spec_glint;

                    img[3*pidx + 0] = cr * (diff + sb * 0.18f) + sp * 0.96f + (sss + ice_rim) * 0.74f * cr;
                    img[3*pidx + 1] = cg * (diff + sb * 0.16f) + sp * 1.00f + (sss + ice_rim) * 0.88f * cg;
                    img[3*pidx + 2] = cb * (diff + sb * 0.15f) + sp * 1.08f + (sss + ice_rim) * 1.06f * cb;
                }
            }
        }
    }
}

extern "C" float render_occulted_star(
    float* img, const float* zbuf, int w, int h,
    const float* cam_right, const float* cam_up, const float* cam_fwd,
    float tan_half_fov,
    const float* star_dir_in,
    float star_r, float star_g, float star_b,
    float intensity, float radius_px,
    float* out_screen_xy
) {
    Vec3 R(cam_right[0], cam_right[1], cam_right[2]);
    Vec3 U(cam_up[0], cam_up[1], cam_up[2]);
    Vec3 F(cam_fwd[0], cam_fwd[1], cam_fwd[2]);
    Vec3 SD = norm3(Vec3(star_dir_in[0], star_dir_in[1], star_dir_in[2]));

    float vz = dot3(SD, F);
    if (vz <= 0.05f) {
        if (out_screen_xy) { out_screen_xy[0] = -1000.0f; out_screen_xy[1] = -1000.0f; }
        return 0.0f;
    }
    float fy = (0.5f * h) / tan_half_fov;
    float cx_px = 0.5f * w + dot3(SD, R) * fy / vz;
    float cy_px = 0.5f * h - dot3(SD, U) * fy / vz;
    if (out_screen_xy) { out_screen_xy[0] = cx_px; out_screen_xy[1] = cy_px; }

    int ix = (int)std::round(cx_px);
    int iy = (int)std::round(cy_px);
    int clear_cnt = 0, total_cnt = 0;
    for (int dy = -2; dy <= 2; ++dy) {
        int y = iy + dy;
        if (y < 0 || y >= h) continue;
        for (int dx = -2; dx <= 2; ++dx) {
            int x = ix + dx;
            if (x < 0 || x >= w) continue;
            total_cnt++;
            if (zbuf[y * w + x] > 1e15f) clear_cnt++;
        }
    }
    float vis = (total_cnt > 0) ? ((float)clear_cnt / (float)total_cnt) : 0.0f;
    if (vis <= 0.001f || intensity <= 0.001f) return vis;

    float max_rad = radius_px * 7.5f;
    int rad = (int)std::ceil(max_rad);
    int x0 = std::max(0, ix - rad), x1 = std::min(w - 1, ix + rad);
    int y0 = std::max(0, iy - rad), y1 = std::min(h - 1, iy + rad);
    float gain = intensity * vis;

    for (int py = y0; py <= y1; ++py) {
        float dy = (py + 0.5f) - cy_px;
        for (int px = x0; px <= x1; ++px) {
            float dx = (px + 0.5f) - cx_px;
            float d2 = dx*dx + dy*dy;
            float d = std::sqrt(d2);
            if (d >= max_rad) continue;
            // Smooth circular window guarantees ZERO hard square bounding-box artifact!
            float win = smoothstepf(max_rad, max_rad * 0.45f, d);
            float core = std::exp(-d2 / (0.32f * radius_px * radius_px));
            float halo = 0.24f * std::exp(-d / (radius_px * 1.35f));
            float sp_h = 0.26f * std::exp(-std::fabs(dy) * 1.35f) * std::exp(-std::fabs(dx) / (radius_px * 2.6f));
            float sp_v = 0.26f * std::exp(-std::fabs(dx) * 1.35f) * std::exp(-std::fabs(dy) / (radius_px * 2.6f));
            float val = (core + halo + sp_h + sp_v) * win * gain;
            if (d < radius_px * 1.2f && zbuf[py * w + px] < 1e15f) val *= 0.15f;
            int pidx = py * w + px;
            img[3*pidx + 0] += val * star_r;
            img[3*pidx + 1] += val * star_g;
            img[3*pidx + 2] += val * star_b;
        }
    }
    return vis;
}

extern "C" void tonemap_and_grade(
    const float* hdr, uint8_t* out_rgb, int w, int h,
    float exposure, float vignette_strength
) {
    #pragma omp parallel for schedule(static)
    for (int py = 0; py < h; ++py) {
        float ny = (2.0f * (py + 0.5f) / (float)h) - 1.0f;
        for (int px = 0; px < w; ++px) {
            float nx = (2.0f * (px + 0.5f) / (float)w) - 1.0f;
            float vig = 1.0f - vignette_strength * (nx*nx * 0.45f + ny*ny * 0.55f);
            vig = clampf(vig, 0.55f, 1.0f);
            int idx = py * w + px;
            for (int c = 0; c < 3; ++c) {
                float x = std::max(0.0f, hdr[3*idx + c] * exposure * vig);
                float y = (x * (2.51f * x + 0.03f)) / (x * (2.43f * x + 0.59f) + 0.14f);
                y = clampf(y, 0.0f, 1.0f);
                float s = std::pow(y, 1.0f / 2.2f);
                out_rgb[3*idx + c] = (uint8_t)clampf(s * 255.0f + 0.5f, 0.0f, 255.0f);
            }
        }
    }
}


// ==============================================================================
// ENGINE v1.0.2 ADDITIONS (Part 2: Blériot Propeller, Equinox Shadows, Backlit Streak)
// ==============================================================================

extern "C" void render_propeller_sheet(
    float* img, float* zbuf, int w, int h,
    const float* cam_pos, const float* cam_right, const float* cam_up, const float* cam_fwd,
    float tan_half_fov,
    const float* sun_dir_in,
    float plane_y,
    float blade_len, float blade_off_x, float blade_w,
    float drift_t, float alpha_scale
) {
    Vec3 C(cam_pos[0], cam_pos[1], cam_pos[2]);
    Vec3 R(cam_right[0], cam_right[1], cam_right[2]);
    Vec3 U(cam_up[0], cam_up[1], cam_up[2]);
    Vec3 F(cam_fwd[0], cam_fwd[1], cam_fwd[2]);
    Vec3 L = norm3(Vec3(sun_dir_in[0], sun_dir_in[1], sun_dir_in[2]));
    float aspect = (float)w / (float)h;
    float sun_lit = 0.48f + 0.50f * clampf(std::fabs(L.y) * 2.2f, 0.0f, 1.0f);

    #pragma omp parallel for schedule(dynamic, 8)
    for (int py = 0; py < h; ++py) {
        float ndc_y = (1.0f - 2.0f * (py + 0.5f) / (float)h) * tan_half_fov;
        for (int px = 0; px < w; ++px) {
            float ndc_x = (2.0f * (px + 0.5f) / (float)w - 1.0f) * aspect * tan_half_fov;
            Vec3 rd = norm3(F + R * ndc_x + U * ndc_y);
            if (std::fabs(rd.y) < 1e-5f) continue;
            float tp = (plane_y - C.y) / rd.y;
            if (tp <= 0.1f || tp > 2200.0f) continue;
            float cz = tp * dot3(rd, F);
            int idx = py * w + px;
            if (cz >= zbuf[idx]) continue;

            Vec3 hp = C + rd * tp;
            float x = hp.x;
            float z = hp.z;
            // Shear-drifting granular A-ring base
            float zs = z + 0.14f * x * drift_t;
            float n_coarse = vnoise2(x * 0.22f, zs * 0.06f);
            float n_fine = vnoise2(x * 1.45f, zs * 0.85f);
            float n_micro = vnoise2(x * 5.2f, zs * 4.1f);
            float ringlets = 0.88f + 0.10f * std::sin(x * 0.42f) + 0.05f * std::cos(x * 1.35f);

            float dens = (0.58f + 0.24f * n_coarse) * (0.82f + 0.28f * n_fine) * ringlets;
            float bright = (0.44f + 0.20f * n_coarse + 0.14f * n_micro) * ringlets;

            // V2 Blériot Propeller: luminous pale compressed-ice ridges flanking a realistic thinned-out strip (never pitch-black cuts!)
            float prop_d = 0.0f;
            float prop_b = 0.0f;
            float wisp = 0.72f + 0.42f * n_fine;

            if (z > -3.0f && z < blade_len * 1.35f) {
                float u_z = clampf(z / blade_len, 0.0f, 1.35f);
                float env_z = smoothstepf(0.0f, 0.07f, u_z) * (1.0f - smoothstepf(0.50f, 1.22f, u_z));
                float cx1 = -blade_off_x - 0.14f * u_z * blade_w;
                float dx1 = (x - cx1) / std::max(0.5f, blade_w * (0.80f + 0.55f * u_z));
                float trough = std::exp(-dx1 * dx1 * 2.5f);
                float ridge = std::exp(-(std::fabs(dx1) - 1.28f) * (std::fabs(dx1) - 1.28f) * 2.6f);
                prop_d -= 0.42f * trough * env_z;
                prop_b += (0.58f * ridge * wisp - 0.16f * trough) * env_z;
            }
            if (z < 3.0f && z > -blade_len * 1.35f) {
                float u_z = clampf(-z / blade_len, 0.0f, 1.35f);
                float env_z = smoothstepf(0.0f, 0.07f, u_z) * (1.0f - smoothstepf(0.50f, 1.22f, u_z));
                float cx2 = +blade_off_x + 0.14f * u_z * blade_w;
                float dx2 = (x - cx2) / std::max(0.5f, blade_w * (0.80f + 0.55f * u_z));
                float trough = std::exp(-dx2 * dx2 * 2.5f);
                float ridge = std::exp(-(std::fabs(dx2) - 1.28f) * (std::fabs(dx2) - 1.28f) * 2.6f);
                prop_d -= 0.42f * trough * env_z;
                prop_b += (0.58f * ridge * wisp - 0.16f * trough) * env_z;
            }

            // Engine v2.0.0 Multiscale Ring LOD: dissolve flat propeller plane near camera into 3D particle sea!
            float near_dissolve = smoothstepf(14.0f, 58.0f, tp);
            float dist_fade = (1.0f - smoothstepf(380.0f, 1450.0f, tp)) * near_dissolve;
            float a = clampf((dens + prop_d) * alpha_scale * dist_fade, 0.0f, 0.88f);
            float col_v = clampf((bright + prop_b) * sun_lit, 0.06f, 1.18f);
            float rr = col_v * 0.88f;
            float gg = col_v * 0.86f;
            float bb = col_v * 0.84f;

            img[3*idx + 0] = rr * a + img[3*idx + 0] * (1.0f - a);
            img[3*idx + 1] = gg * a + img[3*idx + 1] * (1.0f - a);
            img[3*idx + 2] = bb * a + img[3*idx + 2] * (1.0f - a);
            if (a > 0.35f) zbuf[idx] = cz;
        }
    }
}

// July 2009 Equinox grazing-sunlight B-ring plane with real miles-long shadows!
// mode=0: B-ring outer edge towering peaks casting long parallel shadows across the dim ring
// mode=1: Single 25-mile razor-thin shadow cast by the 660-foot embedded moonlet (S/2009 S 1)
// mode=2: Backlit darkened silhouette ring plane (Sun occluded behind foreground ice)
extern "C" void render_equinox_ring(
    float* img, float* zbuf, int w, int h,
    const float* cam_pos, const float* cam_right, const float* cam_up, const float* cam_fwd,
    float tan_half_fov,
    float plane_y,
    int mode,
    float sun_angle_scale,
    float shadow_len,
    float dark_factor
) {
    Vec3 C(cam_pos[0], cam_pos[1], cam_pos[2]);
    Vec3 R(cam_right[0], cam_right[1], cam_right[2]);
    Vec3 U(cam_up[0], cam_up[1], cam_up[2]);
    Vec3 F(cam_fwd[0], cam_fwd[1], cam_fwd[2]);
    float aspect = (float)w / (float)h;

    #pragma omp parallel for schedule(dynamic, 8)
    for (int py = 0; py < h; ++py) {
        float ndc_y = (1.0f - 2.0f * (py + 0.5f) / (float)h) * tan_half_fov;
        for (int px = 0; px < w; ++px) {
            float ndc_x = (2.0f * (px + 0.5f) / (float)w - 1.0f) * aspect * tan_half_fov;
            Vec3 rd = norm3(F + R * ndc_x + U * ndc_y);
            if (std::fabs(rd.y) < 1e-5f) continue;
            float tp = (plane_y - C.y) / rd.y;
            if (tp <= 0.1f || tp > 2400.0f) continue;
            float cz = tp * dot3(rd, F);
            int idx = py * w + px;
            if (cz >= zbuf[idx]) continue;

            Vec3 hp = C + rd * tp;
            float x = hp.x;
            float z = hp.z;

            // In mode 0 (B-ring outer edge), ring exists for z <= 12.0 (beyond z=12 is dark Cassini Division)
            if (mode == 0 && z > 12.0f) continue;

            float n1 = vnoise2(x * 0.16f, z * 0.16f);
            float n2 = vnoise2(x * 1.15f, z * 1.15f);
            float ringlets = 0.86f + 0.11f * std::sin(z * 0.55f) + 0.05f * std::cos(z * 1.85f);
            float base_v = (0.34f + 0.18f * n1 + 0.12f * n2) * ringlets * sun_angle_scale;

            float sh = 1.0f;
            if (mode == 0) {
                // Multiple jagged peaks along z ~ 8.0 casting long pitch-black shadows toward -z (away from Sun at +z)!
                float d_from_edge = 8.0f - z;
                if (d_from_edge > 0.0f && d_from_edge < shadow_len) {
                    // 9 asymmetric jagged B-ring peak ridges matching the organic 3D mountain range in director.py
                    const float px_arr[9] = {-68.0f, -49.0f, -34.0f, -19.5f, -5.0f, 3.5f, 21.0f, 38.0f, 59.0f};
                    const float pw_arr[9] = {11.0f,   7.0f,   9.5f,   7.2f,  6.5f, 10.5f, 8.2f, 11.5f,  8.0f};
                    const float pl_arr[9] = {0.58f,  0.76f,  0.64f,  0.90f, 0.78f, 1.00f,0.84f, 0.62f, 0.70f};
                    for (int k = 0; k < 9; ++k) {
                        float max_l = shadow_len * pl_arr[k];
                        if (d_from_edge < max_l) {
                            float u_l = d_from_edge / max_l;
                            float hw = pw_arr[k] * (1.0f - 0.62f * u_l);
                            float dx = std::fabs(x - px_arr[k]);
                            float pen = 1.6f + 2.2f * u_l;
                            float m = smoothstepf(hw + pen, hw - pen * 0.5f, dx);
                            float tip_fade = 1.0f - smoothstepf(0.84f, 1.0f, u_l);
                            sh = std::min(sh, 1.0f - 0.94f * m * tip_fade);
                        }
                    }
                }
                // Bright sunlit rim right along the edge z in [4..12]
                if (z > 3.0f) {
                    base_v += 0.32f * smoothstepf(3.0f, 10.5f, z);
                }
            } else if (mode == 1) {
                // Single razor-thin 25-mile needle shadow from moonlet at (0, 0, 120) extending toward -z!
                float d_m = 120.0f - z;
                if (d_m > 0.0f && d_m < shadow_len) {
                    float u_l = d_m / shadow_len;
                    float hw = 1.15f * (1.0f - 0.50f * u_l);
                    float dx = std::fabs(x);
                    float m = smoothstepf(hw + 0.55f, hw * 0.4f, dx);
                    float tip = 1.0f - smoothstepf(0.90f, 1.0f, u_l);
                    sh = 1.0f - 0.95f * m * tip;
                }
            } else if (mode == 2) {
                // Backlit darkened ring plane (Sun slips behind foreground ice -> silhouette!)
                base_v *= dark_factor;
            }

            // Engine v2.0.0 Multiscale Ring LOD: dissolve flat equinox floor near camera into 3D particle sea!
            float near_dissolve = smoothstepf(16.0f, 145.0f, tp);
            float dist_fade = (1.0f - smoothstepf(420.0f, 1650.0f, tp)) * near_dissolve;
            float a = clampf(0.90f * dist_fade, 0.0f, 0.92f);
            float v = clampf(base_v * sh, 0.008f, 1.15f);
            float rr = v * 1.04f;
            float gg = v * 0.95f;
            float bb = v * 0.84f;

            img[3*idx + 0] = rr * a + img[3*idx + 0] * (1.0f - a);
            img[3*idx + 1] = gg * a + img[3*idx + 1] * (1.0f - a);
            img[3*idx + 2] = bb * a + img[3*idx + 2] * (1.0f - a);
            if (a > 0.35f) zbuf[idx] = cz;
        }
    }
}

// Backlit forward-scattered luminous dust streak hanging just above the darkened ring (Part 2 finale -> Part 3 hook!)
extern "C" void render_backlit_streak(
    float* img, const float* zbuf, int w, int h,
    const float* cam_pos, const float* cam_right, const float* cam_up, const float* cam_fwd,
    float tan_half_fov,
    float streak_y, float streak_z, float streak_len, float intensity
) {
    if (intensity <= 0.001f) return;
    Vec3 C(cam_pos[0], cam_pos[1], cam_pos[2]);
    Vec3 R(cam_right[0], cam_right[1], cam_right[2]);
    Vec3 U(cam_up[0], cam_up[1], cam_up[2]);
    Vec3 F(cam_fwd[0], cam_fwd[1], cam_fwd[2]);
    float aspect = (float)w / (float)h;

    #pragma omp parallel for schedule(dynamic, 8)
    for (int py = 0; py < h; ++py) {
        float ndc_y = (1.0f - 2.0f * (py + 0.5f) / (float)h) * tan_half_fov;
        for (int px = 0; px < w; ++px) {
            float ndc_x = (2.0f * (px + 0.5f) / (float)w - 1.0f) * aspect * tan_half_fov;
            Vec3 rd = norm3(F + R * ndc_x + U * ndc_y);
            if (std::fabs(rd.z) < 1e-4f) continue;
            float tp = (streak_z - C.z) / rd.z;
            if (tp <= 0.5f) continue;
            float cz = tp * dot3(rd, F);
            int idx = py * w + px;
            if (cz > zbuf[idx]) continue;

            Vec3 hp = C + rd * tp;
            // Subtle canted diagonal dusty plume hanging right above the darkened ring plane
            float dy = (hp.y - streak_y) - 0.055f * hp.x;
            float dx = hp.x / streak_len;
            if (std::fabs(dx) > 2.30f || std::fabs(dy) > 10.5f) continue;

            float env_x = std::exp(-dx * dx * 2.2f);
            float core_y = std::exp(-(dy * dy) / 0.85f);
            float halo_y = 0.34f * std::exp(-(dy * dy) / 8.5f);
            float wisp = 0.72f + 0.38f * vnoise2(hp.x * 0.25f + 4.1f, dy * 1.4f + 1.3f);
            float glow = (core_y + halo_y) * env_x * wisp * intensity;
            if (glow > 0.002f) {
                img[3*idx + 0] += glow * 1.06f;
                img[3*idx + 1] += glow * 0.97f;
                img[3*idx + 2] += glow * 0.86f;
            }
        }
    }
}


// ==============================================================================
// ENGINE v1.0.4 ADDITIONS (Part 3: Translucent C-Ring Seismology & Diffuse 60% Core)
// ==============================================================================

extern "C" void render_c_ring_ripples(
    float* img, float* zbuf, int w, int h,
    const float* cam_pos, const float* cam_right, const float* cam_up, const float* cam_fwd,
    float tan_half_fov,
    const float* sat_center, float sat_radius,
    const float* sun_dir_in,
    float phase_t, float alpha_scale
) {
    if (alpha_scale <= 0.001f) return;
    Vec3 C(cam_pos[0], cam_pos[1], cam_pos[2]);
    Vec3 R(cam_right[0], cam_right[1], cam_right[2]);
    Vec3 U(cam_up[0], cam_up[1], cam_up[2]);
    Vec3 F(cam_fwd[0], cam_fwd[1], cam_fwd[2]);
    Vec3 S(sat_center[0], sat_center[1], sat_center[2]);
    Vec3 L = norm3(Vec3(sun_dir_in[0], sun_dir_in[1], sun_dir_in[2]));
    float aspect = (float)w / (float)h;
    float inv_rs = 1.0f / std::max(1.0f, sat_radius);

    #pragma omp parallel for schedule(dynamic, 8)
    for (int py = 0; py < h; ++py) {
        float ndc_y = (1.0f - 2.0f * (py + 0.5f) / (float)h) * tan_half_fov;
        for (int px = 0; px < w; ++px) {
            float ndc_x = (2.0f * (px + 0.5f) / (float)w - 1.0f) * aspect * tan_half_fov;
            Vec3 rd = norm3(F + R * ndc_x + U * ndc_y);
            if (std::fabs(rd.y) < 1e-6f) continue;
            Vec3 oc = (C - S) * inv_rs;
            float tp = -oc.y / rd.y;
            if (tp <= 0.0005f) continue;
            float cz = tp * sat_radius * dot3(rd, F);
            int idx = py * w + px;
            if (cz >= zbuf[idx]) continue;

            Vec3 rp = oc + rd * tp;
            float rr = std::sqrt(rp.x*rp.x + rp.z*rp.z);
            // C-ring lies between 1.235 and 1.525 Saturn radii (translucent gossamer ring with fine seismology spiral waves!)
            if (rr < 1.22f || rr > 1.54f) continue;
            float phi = std::atan2(rp.z, rp.x);

            // Multi-harmonic spiral density waves excited by Saturn's internal oscillations (m=2, m=3 modes)
            float w1 = 0.5f + 0.5f * std::sin(rr * 240.0f - 2.0f * phi + phase_t * 2.2f);
            float w2 = 0.5f + 0.5f * std::sin(rr * 510.0f - 3.0f * phi + phase_t * 3.1f);
            float grain = 0.80f + 0.30f * vnoise2(rr * 2600.0f, phi * 2200.0f);
            float edge = smoothstepf(1.22f, 1.25f, rr) * smoothstepf(1.54f, 1.51f, rr);

            // Low optical depth (translucent!) so Saturn's cloud bands remain clearly visible THROUGH the C ring!
            float wave_boost = 0.38f + 0.62f * (0.65f * w1 + 0.35f * w2);
            float a = clampf(edge * alpha_scale * (0.14f + 0.28f * wave_boost) * grain, 0.0f, 0.55f);
            float lit = 0.52f + 0.45f * clampf(std::fabs(L.y) * 2.5f + 0.3f, 0.0f, 1.0f);
            float v = (0.58f + 0.48f * wave_boost) * grain * lit;
            float rr_c = v * 0.90f;
            float gg_c = v * 0.94f;
            float bb_c = v * 1.02f;

            img[3*idx + 0] = rr_c * a + img[3*idx + 0] * (1.0f - a);
            img[3*idx + 1] = gg_c * a + img[3*idx + 1] * (1.0f - a);
            img[3*idx + 2] = bb_c * a + img[3*idx + 2] * (1.0f - a);
        }
    }
}

// Saturn Deep Interior Cutaway: shifting deep gravity-mode oscillations + diffuse 60%-diameter fuzzy core (NO sharp core boundary!)
extern "C" void render_saturn_cutaway(
    float* img, float* zbuf, int w, int h,
    const float* cam_pos, const float* cam_right, const float* cam_up, const float* cam_fwd,
    float tan_half_fov,
    const float* sat_center, float sat_radius,
    float phase_t, float reveal_u, float core_u
) {
    if (reveal_u <= 0.005f) return;
    Vec3 C(cam_pos[0], cam_pos[1], cam_pos[2]);
    Vec3 R(cam_right[0], cam_right[1], cam_right[2]);
    Vec3 U(cam_up[0], cam_up[1], cam_up[2]);
    Vec3 F(cam_fwd[0], cam_fwd[1], cam_fwd[2]);
    Vec3 S(sat_center[0], sat_center[1], sat_center[2]);
    float aspect = (float)w / (float)h;
    float inv_rs = 1.0f / std::max(1.0f, sat_radius);
    float oblate_inv = 1.0f / 0.902f;

    #pragma omp parallel for schedule(dynamic, 8)
    for (int py = 0; py < h; ++py) {
        float ndc_y = (1.0f - 2.0f * (py + 0.5f) / (float)h) * tan_half_fov;
        for (int px = 0; px < w; ++px) {
            float ndc_x = (2.0f * (px + 0.5f) / (float)w - 1.0f) * aspect * tan_half_fov;
            Vec3 rd = norm3(F + R * ndc_x + U * ndc_y);
            Vec3 oc = (C - S) * inv_rs;
            Vec3 ocs(oc.x, oc.y * oblate_inv, oc.z);
            Vec3 rds(rd.x, rd.y * oblate_inv, rd.z);
            float A = dot3(rds, rds);
            float B = 2.0f * dot3(ocs, rds);
            float CC = dot3(ocs, ocs) - 1.0f;
            float disc = B*B - 4.0f*A*CC;
            if (disc <= 0.0f) continue;

            float sq = std::sqrt(disc);
            float t0 = (-B - sq) / (2.0f * A);
            float t1 = (-B + sq) / (2.0f * A);
            if (t1 <= 0.001f) continue;
            float t_mid = 0.5f * (std::max(0.0f, t0) + t1);
            Vec3 mp = ocs + rds * t_mid;
            float r_min = len3(mp); // Closest approach distance to Saturn's center (0..1)
            float ang = std::atan2(mp.y, mp.x);

            // Smooth diffuse 60%-diameter fuzzy core gradient (gradually blends rock/ice into metallic hydrogen fluid — ZERO sharp shell!)
            float diffuse_core = std::exp(-(r_min * r_min) / (0.34f * 0.34f)); // Smooth Gaussian spread out to ~0.60 Rs!
            float mid_fluid = std::exp(-(r_min * r_min) / (0.72f * 0.72f));

            // Shifting internal mass oscillation waves (g-modes & f-modes sloshing gently back and forth!)
            float slosh = 0.5f + 0.5f * std::sin(r_min * 16.0f - phase_t * 2.4f + 2.0f * ang);
            float slosh2 = 0.5f + 0.5f * std::cos(r_min * 9.5f + phase_t * 1.6f - 3.0f * ang);
            float wave_vis = (0.55f * slosh + 0.45f * slosh2) * smoothstepf(0.98f, 0.25f, r_min);

            // Color palette: deep warm amber-gold fluid -> glowing diffuse cool-white/copper rock-ice core gradient
            float cr = (0.28f * mid_fluid + 0.38f * wave_vis * (1.0f - 0.3f * core_u)) * 1.10f + diffuse_core * core_u * 0.82f;
            float cg = (0.20f * mid_fluid + 0.28f * wave_vis * (1.0f - 0.3f * core_u)) * 0.95f + diffuse_core * core_u * 0.68f;
            float cb = (0.14f * mid_fluid + 0.22f * wave_vis) * 0.90f + diffuse_core * core_u * 0.56f;

            // Soft spherical limb veil
            float blend = reveal_u * smoothstepf(0.99f, 0.78f, r_min) * 0.88f;
            int idx = py * w + px;
            img[3*idx + 0] = cr * blend + img[3*idx + 0] * (1.0f - blend);
            img[3*idx + 1] = cg * blend + img[3*idx + 1] * (1.0f - blend);
            img[3*idx + 2] = cb * blend + img[3*idx + 2] * (1.0f - blend);
        }
    }
}
