// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <SDL3/SDL.h>
#include <algorithm>
#include <cstdint>
#if defined(__aarch64__)
#include <arm_neon.h>
#endif

namespace easypsp_map {
// SDL3 scales a clipped blit in full before cropping. Keep its original
// fixed-point pixel centres and 7-bit weights, but visit only visible pixels.
inline bool DrawVisible(SDL_Surface *src, SDL_Surface *dst, const SDL_Rect &rect) {
#if defined(__aarch64__)
    if (!src || !dst || src->format != SDL_PIXELFORMAT_XRGB8888 || dst->format != src->format ||
        src->w != 1024 || src->h != 1024 || rect.w <= 0 || rect.h <= 0 ||
        rect.w > 65535 || rect.h > 65535 || SDL_MUSTLOCK(src) || SDL_MUSTLOCK(dst))
        return false;
    SDL_Rect clip{}, area{};
    if (!SDL_GetSurfaceClipRect(dst, &clip)) return false;
    if (!SDL_GetRectIntersection(&rect, &clip, &area)) return true;
    const int dx = (src->w << 16) / rect.w, dy = (src->h << 16) / rect.h;
    const int x0 = (dx+1)/2 - 32768 + (area.x - rect.x)*dx;
    int sy = (dy+1)/2 - 32768 + (area.y - rect.y)*dy;
    const int xmax = (src->w-1) << 16, ymax = (src->h-1) << 16;
    for (int y=0; y<area.h; ++y, sy+=dy) {
        const int v = std::clamp(sy,0,ymax);
        const auto *top = static_cast<const uint8_t *>(src->pixels) + (v>>16)*src->pitch;
        const auto *bottom = v==ymax ? top : top + src->pitch;
        const int fy = (v>>9)&127;
        const auto wy0 = vdup_n_u8(128-fy), wy1 = vdup_n_u8(fy);
        auto *out = reinterpret_cast<uint32_t *>(static_cast<uint8_t *>(dst->pixels) +
            (area.y+y)*dst->pitch) + area.x;
        int sx = x0;
        for (int x=0; x<area.w; ++x, sx+=dx) {
            const int u = std::clamp(sx,0,xmax);
            // At the right edge use the final pair with full weight on its right pixel.
            const int off = std::min(u>>16,src->w-2)*4;
            const int fx = u==xmax ? 128 : ((u>>9)&127);
            const auto pair = vmlal_u8(vmull_u8(vld1_u8(top+off),wy0),vld1_u8(bottom+off),wy1);
            const auto color = vmlal_n_u16(vmull_n_u16(vget_low_u16(pair),128-fx),vget_high_u16(pair),fx);
            const auto bytes = vmovn_u16(vcombine_u16(vshrn_n_u32(color,14),vdup_n_u16(0)));
            out[x] = vget_lane_u32(vreinterpret_u32_u8(bytes),0);
        }
    }
    return true;
#else
    return false;
#endif
}
}
