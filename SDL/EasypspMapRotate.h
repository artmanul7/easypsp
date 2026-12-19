// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <SDL3/SDL.h>
#include <cstdint>
#if defined(__aarch64__)
#include <arm_neon.h>
#endif

namespace easypsp_map {
#if defined(__aarch64__)
// Bilinear sampling in two passes. Drop the low byte after each pass,
// exactly as the original scalar renderer does, even for weight zero.
inline uint8x8_t Mix8(uint8x8_t a, uint8x8_t b, uint8x8_t weight) {
    auto sum = vmull_u8(a, vmvn_u8(weight));
    sum = vmlal_u8(sum, b, weight);
    return vshrn_n_u16(vaddw_u8(sum, a), 8);
}

inline uint8x16_t Mix4Pixels(uint8x16_t a, uint8x16_t b, int32x4_t coords) {
    // Broadcast the 8-bit fraction of each 16.16 coordinate to B,G,R,X.
    const uint8x16_t select = {1,1,1,1,5,5,5,5,9,9,9,9,13,13,13,13};
    auto weight = vqtbl1q_u8(vreinterpretq_u8_s32(coords), select);
    return vcombine_u8(Mix8(vget_low_u8(a), vget_low_u8(b), vget_low_u8(weight)),
                       Mix8(vget_high_u8(a), vget_high_u8(b), vget_high_u8(weight)));
}

inline uint8x16_t SampleLine(const uint32_t *a, const uint32_t *b, const uint32_t *c,
                            const uint32_t *d, int32x4_t xs) {
    const auto ab = vcombine_u32(vld1_u32(a), vld1_u32(b));
    const auto cd = vcombine_u32(vld1_u32(c), vld1_u32(d));
    return Mix4Pixels(vreinterpretq_u8_u32(vuzp1q_u32(ab, cd)),
                      vreinterpretq_u8_u32(vuzp2q_u32(ab, cd)), xs);
}
#endif

// The affine image of a scanline intersects the bitmap in a single span.
// Keep the sea already drawn outside it. Each sample needs a 2x2 neighbourhood.
inline void RotateRow(const SDL_Surface *bitmap, uint32_t *row, int width,
                      int sx, int sy, int dx, int dy) {
    const int stride = bitmap->pitch / 4;
    const auto *pixels = static_cast<const uint32_t *>(bitmap->pixels);
    const auto inside = [&](int x, int y) {
        return unsigned(x >> 16) < unsigned(bitmap->w-1) &&
               unsigned(y >> 16) < unsigned(bitmap->h-1);
    };
    while (width && !inside(sx,sy)) {
        ++row;
        --width;
        sx += dx;
        sy += dy;
    }
    while (width && !inside(sx+(width-1)*dx, sy+(width-1)*dy)) --width;
    const auto sample = [&](int offset) {
        return pixels + ((sy+offset*dy) >> 16)*stride + ((sx+offset*dx) >> 16);
    };
#if defined(__aarch64__)
    const int32x4_t index = {0,1,2,3};
    auto xs = vmlaq_n_s32(vdupq_n_s32(sx), index, dx);
    auto ys = vmlaq_n_s32(vdupq_n_s32(sy), index, dy);
    for (; width >= 4; width -= 4, row += 4, sx += dx*4, sy += dy*4) {
        const auto *a = sample(0), *b = sample(1), *c = sample(2), *d = sample(3);
        auto top = SampleLine(a,b,c,d,xs);
        auto bottom = SampleLine(a+stride,b+stride,c+stride,d+stride,xs);
        auto rgb = vreinterpretq_u32_u8(Mix4Pixels(top,bottom,ys));
        vst1q_u32(row, vandq_u32(rgb,vdupq_n_u32(0xffffff)));
        xs = vaddq_s32(xs, vdupq_n_s32(4*dx));
        ys = vaddq_s32(ys, vdupq_n_s32(4*dy));
    }
#endif
    // Unaligned tail and non-ARM64 builds.
    for (; width; --width, ++row, sx += dx, sy += dy) {
        const auto *src = sample(0);
        auto mix = [](uint32_t a, uint32_t b, unsigned k) {
            return ((((a&0xff00ff)*(256-k)+(b&0xff00ff)*k)>>8)&0xff00ff) |
                   ((((a&0xff00)*(256-k)+(b&0xff00)*k)>>8)&0xff00);
        };
        unsigned k = (sx>>8)&255;
        *row = mix(mix(src[0],src[1],k), mix(src[stride],src[stride+1],k), (sy>>8)&255);
    }
}
} // namespace easypsp_map
