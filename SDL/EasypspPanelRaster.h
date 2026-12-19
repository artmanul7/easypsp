// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <algorithm>
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

// Single renderer thread. Cache only immutable rasters, never the destination
// or game values. SDL still blends over the current background on every draw.
class EasypspPanelRaster {
    using Image = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>;
    struct Entry {
        const void *owner;
        SDL_Rect src;
        std::string text;
        Image pixels;
        uint64_t use;
        size_t bytes() const { return size_t(pixels->pitch) * pixels->h; }
    };
    static constexpr size_t budget = 2 * 1024 * 1024;
    std::vector<Entry> entries;
    uint64_t serial = 0;
    size_t bytes = 0;
    std::string car, track;
    bool gt = false;

    SDL_Surface *remember(const void *owner, SDL_Rect src, std::string_view text, Image &image) {
        const size_t cost = size_t(image->pitch) * image->h;
        if (cost > budget) return image.get();
        while (entries.size() >= 160 || bytes + cost > budget) {
            auto oldest = std::min_element(entries.begin(), entries.end(),
                [](const Entry &a, const Entry &b) { return a.use < b.use; });
            bytes -= oldest->bytes();
            entries.erase(oldest);
        }
        bytes += cost;
        entries.push_back({owner, src, std::string(text), std::move(image), ++serial});
        return entries.back().pixels.get();
    }

public:
    void clear() {
        entries.clear();
        bytes = 0;
        gt = false;
        car.clear();
        track.clear();
    }

    // GT replaces surfaces when car or course changes. Invalidate even if
    // the allocator reused the exact same SDL_Surface address.
    void granTurismo(const std::string &model, const std::string &course) {
        if (car != model || track != course) {
            clear();
            car = model;
            track = course;
        }
        gt = true;
    }

    SDL_Surface *label(TTF_Font *font, std::string_view text, SDL_Color color, Image &temporary) {
        const SDL_Rect rgb{color.r, color.g, color.b, 0};
        for (auto &item : entries) {
            if (item.owner == font && item.text == text && SDL_RectsEqual(&item.src, &rgb)) {
                item.use = ++serial;
                return item.pixels.get();
            }
        }
        temporary.reset(TTF_RenderText_Blended(font, text.data(), text.size(), color));
        if (!temporary || text.size() > 256) return temporary.get();
        return remember(font, rgb, text, temporary);
    }

    bool sprite(SDL_Surface *atlas, const SDL_Rect &src, SDL_Surface *screen,
                const SDL_Rect &dst, bool glyph = false) {
        if ((!gt && !glyph) || !atlas || atlas->format != SDL_PIXELFORMAT_ARGB8888 ||
            dst.w <= 0 || dst.h <= 0 || (src.w == dst.w && src.h == dst.h) ||
            dst.w > 1024 || dst.h > 768 || src.w <= 0 || src.h <= 0 ||
            src.x < 0 || src.y < 0 || src.x > atlas->w-src.w || src.y > atlas->h-src.h)
            return false;
        SDL_Rect clip;
        if (!SDL_GetSurfaceClipRect(screen, &clip) || dst.x < clip.x || dst.y < clip.y ||
            dst.x > clip.x+clip.w-dst.w || dst.y > clip.y+clip.h-dst.h) return false;
        SDL_Surface *scaled = nullptr;
        for (auto &item : entries) {
            if (item.owner == atlas && SDL_RectsEqual(&item.src, &src) &&
                item.pixels->w == dst.w && item.pixels->h == dst.h) {
                item.use = ++serial;
                scaled = item.pixels.get();
                break;
            }
        }
        Image temp(nullptr, SDL_DestroySurface);
        if (!scaled) {
            temp.reset(SDL_CreateSurface(dst.w, dst.h, atlas->format));
            if (!temp || !SDL_StretchSurface(atlas, &src, temp.get(), nullptr, SDL_SCALEMODE_LINEAR))
                return false;
            scaled = remember(atlas, src, {}, temp);
        }
        Uint8 r, g, b, a;
        SDL_BlendMode blend;
        return SDL_GetSurfaceColorMod(atlas, &r, &g, &b) && SDL_GetSurfaceAlphaMod(atlas, &a) &&
            SDL_GetSurfaceBlendMode(atlas, &blend) && SDL_SetSurfaceColorMod(scaled, r, g, b) &&
            SDL_SetSurfaceAlphaMod(scaled, a) && SDL_SetSurfaceBlendMode(scaled, blend) &&
            SDL_BlitSurface(scaled, nullptr, screen, &dst);
    }
};
