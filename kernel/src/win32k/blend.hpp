// Rows of pixels with alpha on top of others: B8G8R8A8, colours multiplied by alpha.
#pragma once
#include <arm_neon.h>

#include <algorithm>
#include "../nt.hpp"

namespace pn::win32k {

// Exact for 0 <= v <= 255 * 255: equals v / 255.
inline u8 div255_trunc(u32 v) { return static_cast<u8>((v + 1 + (v >> 8)) >> 8); }
// Exact for 0 <= v <= 255 * 255: equals (v + 127) / 255.
inline u8 div255_round(u32 v) {
    v += 128;
    return static_cast<u8>((v + (v >> 8)) >> 8);
}

inline u32 over_one(u32 s, u32 d) {
    u32 k = 256 - (s >> 24) - (s >> 31);
    return s + (((d & 0xFF00FF) * k >> 8 & 0xFF00FF) | ((d >> 8 & 0xFF00FF) * k & 0xFF00FF00));
}

// d = (s | solid) over d, for n pixels. The same to the bit as over_one for each.
inline void over_row(u32* d, const u32* s, i32 n, u32 solid = 0) {
    i32 x = 0;
    if (solid == 0xFF000000) {
        for (; x < n; ++x) d[x] = s[x] | solid;
        return;
    }
    for (; x + 4 <= n; x += 4) {
        uint32x4_t p = vld1q_u32(s + x), a = vshrq_n_u32(p, 24);
        if (vminvq_u32(a) == 255) {
            vst1q_u32(d + x, p);
            continue;
        }
        if (vmaxvq_u32(p) == 0) continue;
        // 256 - a - a / 128, for each of the four channels
        uint32x4_t k = vsubq_u32(vsubq_u32(vdupq_n_u32(256), a), vshrq_n_u32(a, 7));
        k = vorrq_u32(k, vshlq_n_u32(k, 16));
        uint32x4_t q = vld1q_u32(d + x), low = vdupq_n_u32(0xFF00FF);
        uint16x8_t rb = vmulq_u16(vreinterpretq_u16_u32(vandq_u32(q, low)), vreinterpretq_u16_u32(k));
        uint16x8_t ag = vmulq_u16(vreinterpretq_u16_u32(vandq_u32(vshrq_n_u32(q, 8), low)), vreinterpretq_u16_u32(k));
        uint32x4_t r = vorrq_u32(vreinterpretq_u32_u16(vshrq_n_u16(rb, 8)), vandq_u32(vreinterpretq_u32_u16(ag), vdupq_n_u32(0xFF00FF00)));
        vst1q_u32(d + x, vaddq_u32(p, r));
    }
    for (; x < n; ++x) d[x] = over_one(s[x], d[x]);
}

// Bit-exact GDI AlphaBlend row: p * sca / 255 + (q * (255 - a) + 127) / 255, clamped to 255.
inline void alpha_blend_row(u32* d, const u32* s, i32 n, u8 sca, bool per_pixel) {
    i32 x = 0;
#if defined(__ARM_NEON)
    const uint8x8_t v_sca = vdup_n_u8(sca);
    const uint8x8_t v_255 = vdup_n_u8(255);
    const uint16x8_t v_1 = vdupq_n_u16(1);
    const uint16x8_t v_128 = vdupq_n_u16(128);
    if (!per_pixel) {
        const uint8x8_t v_inv = vdup_n_u8(uint8_t(255 - sca));
        for (; x + 8 <= n; x += 8) {
            uint8x8x4_t p = vld4_u8(reinterpret_cast<const uint8_t*>(s + x));
            uint8x8x4_t q = vld4_u8(reinterpret_cast<const uint8_t*>(d + x));
            for (int c = 0; c < 4; ++c) {
                uint16x8_t ps = vmull_u8(p.val[c], v_sca);
                uint16x8_t qs = vmull_u8(q.val[c], v_inv);
                ps = vaddq_u16(ps, v_1);
                ps = vshrq_n_u16(vaddq_u16(ps, vshrq_n_u16(ps, 8)), 8);
                qs = vaddq_u16(qs, v_128);
                qs = vshrq_n_u16(vaddq_u16(qs, vshrq_n_u16(qs, 8)), 8);
                q.val[c] = vqmovn_u16(vaddq_u16(ps, qs));
            }
            vst4_u8(reinterpret_cast<uint8_t*>(d + x), q);
        }
    } else {
        for (; x + 8 <= n; x += 8) {
            uint8x8x4_t p = vld4_u8(reinterpret_cast<const uint8_t*>(s + x));
            uint8x8x4_t q = vld4_u8(reinterpret_cast<const uint8_t*>(d + x));
            uint16x8_t a16 = vmull_u8(p.val[3], v_sca);
            a16 = vaddq_u16(a16, v_1);
            a16 = vaddq_u16(a16, vshrq_n_u16(a16, 8));
            uint8x8_t inv = vsub_u8(v_255, vshrn_n_u16(a16, 8));
            for (int c = 0; c < 4; ++c) {
                uint16x8_t ps = vmull_u8(p.val[c], v_sca);
                uint16x8_t qs = vmull_u8(q.val[c], inv);
                ps = vaddq_u16(ps, v_1);
                ps = vshrq_n_u16(vaddq_u16(ps, vshrq_n_u16(ps, 8)), 8);
                qs = vaddq_u16(qs, v_128);
                qs = vshrq_n_u16(vaddq_u16(qs, vshrq_n_u16(qs, 8)), 8);
                q.val[c] = vqmovn_u16(vaddq_u16(ps, qs));
            }
            vst4_u8(reinterpret_cast<uint8_t*>(d + x), q);
        }
    }
#endif
    for (; x < n; ++x) {
        u32 p = s[x], q = d[x];
        u32 a = per_pixel ? div255_trunc((p >> 24) * sca) : sca;
        u32 inv = 255 - a;
        u32 out = 0;
        for (int sh = 0; sh < 32; sh += 8) {
            u32 v = div255_trunc((p >> sh & 255) * sca) + div255_round((q >> sh & 255) * inv);
            out |= std::min(v, 255u) << sh;
        }
        d[x] = out;
    }
}

// Copies every pixel from s to d whose low 24 bits do not match key.
inline void transparent_blit_row(u32* d, const u32* s, i32 n, u32 key) {
    i32 x = 0;
#if defined(__ARM_NEON)
    const uint32x4_t v_key = vdupq_n_u32(key);
    const uint32x4_t v_mask = vdupq_n_u32(0xFFFFFF);
    for (; x + 4 <= n; x += 4) {
        uint32x4_t p = vld1q_u32(s + x);
        uint32x4_t q = vld1q_u32(d + x);
        uint32x4_t eq = vceqq_u32(vandq_u32(p, v_mask), v_key);
        vst1q_u32(d + x, vbslq_u32(eq, q, p));
    }
#endif
    for (; x < n; ++x) {
        u32 p = s[x];
        if ((p & 0xFFFFFF) != key) d[x] = p;
    }
}

}  // namespace pn::win32k
