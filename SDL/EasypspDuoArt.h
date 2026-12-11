// SPDX-License-Identifier: GPL-2.0-or-later
// Native adaptation of GtaRadar and WipeoutFont from mkaflowski/PPSSPP-Duo.
#pragma once

#include <SDL3/SDL.h>
#include <array>
#include <cctype>
#include <memory>
#include <vector>

#include "EasypspDuoGames.h"

namespace easypsp_duo {

using SurfacePtr = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>;

inline std::vector<uint8_t> ReadDisc(const char *path, uint32_t offset, size_t count) {
	const int fd = pspFileSystem.OpenFile(path, FILEACCESS_READ);
	if (fd < 0) return {};
	std::vector<uint8_t> data;
	if (!offset || pspFileSystem.SeekFile(fd, offset, FILEMOVE_BEGIN) == offset) {
		data.resize(count);
		const size_t bytes = pspFileSystem.ReadFile(fd, data.data(), count);
		data.resize(bytes <= count ? bytes : 0);
	}
	pspFileSystem.CloseFile(fd);
	return data;
}

class WipeoutFont {
public:
	struct Glyph { SDL_Rect src{}; int advance = 0, offset = 0; };
	SurfacePtr atlas{nullptr, SDL_DestroySurface};
	std::array<Glyph, 128> glyphs{};
	int line = 0;

	void Load() {
		constexpr const char *path = "disc0:/PSP_GAME/USRDIR/FE.wad";
		const auto directory = ReadDisc(path, 0, 4096);
		if (directory.size() < 8) return;
		const auto count = std::min<size_t>(Word(directory.data(), 4), (directory.size() - 8) / 16);
		for (size_t i = 0; i < count; ++i) {
			const uint8_t *entry = directory.data() + 8 + i * 16;
			if (Word(entry) != 0xD7B3DDA5) continue;
			const auto length = Word(entry, 8);
			if (length && length <= 1024 * 1024) Decode(ReadDisc(path, Word(entry, 4), length));
			return;
		}
	}

	const Glyph &Get(char c) const {
		const auto code = static_cast<unsigned char>(c);
		return glyphs[code < glyphs.size() ? std::toupper(code) : 0];
	}

	void Decode(const std::vector<uint8_t> &data) {
		if (data.size() < 28 || Word(data.data()) != 0x544E4601) return;
		const uint32_t count = Word(data.data(), 4), offsets = Word(data.data(), 12);
		const uint32_t lineHeight = Word(data.data(), 16), tex = Word(data.data(), 24);
		if (offsets > data.size() || count > (data.size() - offsets) / 4 || tex > data.size() - 28 || data.size() - tex < 0x80 || lineHeight == 0 || lineHeight > 128) return;
		const uint32_t width = Half(data.data(), tex), height = Half(data.data(), tex + 2);
		if (!width || !height || width > 1024 || height > 1024 || width % 32 || height % 8 || width * height / 2 > data.size() - tex - 0x80) return;
		SurfacePtr decoded(SDL_CreateSurface(width, height, SDL_PIXELFORMAT_ARGB8888), SDL_DestroySurface);
		if (!decoded) return;
		std::array<uint32_t, 16> palette{};
		for (size_t i = 0; i < palette.size(); ++i) palette[i] = (uint32_t(data[tex + 0x40 + i * 4]) << 24) | 0xffffff;
		const uint8_t *pixel = data.data() + tex + 0x80;
		for (unsigned yBlock = 0; yBlock < height; yBlock += 8) {
			for (unsigned xBlock = 0; xBlock < width; xBlock += 32) {
				for (unsigned y = yBlock; y < yBlock + 8; ++y) {
					auto *out = reinterpret_cast<uint32_t *>(static_cast<uint8_t *>(decoded->pixels) + y * decoded->pitch) + xBlock;
					for (unsigned i = 0; i < 32; i += 2, ++pixel) {
						out[i] = palette[*pixel & 15];
						out[i + 1] = palette[*pixel >> 4];
					}
				}
			}
		}
		for (unsigned i = 0; i < count; ++i) {
			const auto offset = Word(data.data(), offsets + i * 4);
			if (offset > data.size() - 14) continue;
			const unsigned code = Half(data.data(), offset);
			const unsigned x0 = Half(data.data(), offset + 4), x1 = Half(data.data(), offset + 6);
			const unsigned y0 = Half(data.data(), offset + 8), y1 = Half(data.data(), offset + 10);
			const int advance = static_cast<int8_t>(data[offset + 12]);
			if (code >= glyphs.size() || x0 > x1 || y0 > y1 || x1 > width || y1 > height || advance < 0) continue;
			glyphs[code] = {{int(x0), int(y0), int(x1 - x0), int(y1 - y0)}, advance, static_cast<int8_t>(data[offset + 13])};
		}
		line = lineHeight;
		SDL_SetSurfaceBlendMode(decoded.get(), SDL_BLENDMODE_BLEND);
		atlas = std::move(decoded);
	}
};

class CityMap {
public:
	SurfacePtr bitmap{nullptr, SDL_DestroySurface};
	uint32_t offset = 0x02080000;
	unsigned tiles = 0;
	bool done = false;

	template<class Reader> void LoadNext(Reader read) {
		if (done) return;
		constexpr unsigned chunkSize = 1024 * 1024;
		constexpr const char *path = "disc0:/PSP_GAME/USRDIR/MODELS/GTA3PSPHR.IMG";
		const auto bytes = read(path, offset, chunkSize);
		if (!bitmap) {
			bitmap.reset(SDL_CreateSurface(1024, 1024, SDL_PIXELFORMAT_XRGB8888));
			if (!bitmap) { done = true; return; }
			SDL_FillSurfaceRect(bitmap.get(), nullptr, SDL_MapSurfaceRGB(bitmap.get(), 38, 66, 104));
		}
		for (size_t i = 0; i + 8 <= bytes.size();) {
			constexpr char key[] = "radar";
			const auto it = std::search(bytes.begin() + i, bytes.end(), key, key + 5);
			i = static_cast<size_t>(it - bytes.begin());
			if (i + 8 > bytes.size()) break;
			if (std::isdigit(bytes[i + 5]) && std::isdigit(bytes[i + 6]) && bytes[i + 7] == 0) {
				const unsigned n = (bytes[i + 5] - '0') * 10 + bytes[i + 6] - '0';
				if (n < loaded_.size() && !loaded_[n]) {
					const size_t start = i > 0x200 ? i - 0x200 : 0;
					for (size_t j = i; j >= start + 4; --j) {
						if (memcmp(bytes.data() + j - 4, "xet\0", 4) != 0) continue;
						if (Tile(bytes, j - 4, n)) { loaded_[n] = true; ++tiles; }
						break;
					}
				}
			}
			++i;
		}
		if (tiles >= 63) done = true;
		else if (!fullScan_) { fullScan_ = true; offset = 0; }
		else if (bytes.size() < chunkSize || offset > 512 * 1024 * 1024) done = true;
		else offset += chunkSize - 32 * 1024;
	}

private:
	bool Tile(const std::vector<uint8_t> &bytes, size_t chunk, unsigned tile) {
		if (bytes.size() - chunk < 16) return false;
		const uint32_t size = Word(bytes.data(), chunk + 8);
		if (!size || size > bytes.size() - chunk) return false;
		const size_t end = chunk + size;
		size_t header = 0;
		for (size_t k = chunk + 0x20; k + 6 <= std::min(end, chunk + 0x200); ++k) {
			if (memcmp(bytes.data() + k + 1, "\x00\x07\x07\x04\x01", 5) == 0) { header = k; break; }
		}
		if (!header) return false;
		const size_t pixelsOffset = Word(bytes.data(), header - 4);
		constexpr unsigned pixelCount = 128 * 128 / 2;
		if (pixelsOffset > size || size - pixelsOffset < pixelCount + 64) return false;
		const uint8_t *pixels = bytes.data() + chunk + pixelsOffset;
		const uint8_t *p = pixels + pixelCount;
		uint32_t palette[16]{};
		for (uint32_t &rgb : palette) {
			const unsigned alpha = p[3];
			const auto interpolate = [alpha](unsigned v, unsigned sea) { return (v * alpha + sea * (255 - alpha)) / 255; };
			rgb = (interpolate(p[0], 38) << 16) | (interpolate(p[1], 66) << 8) | interpolate(p[2], 104);
			p += 4;
		}
		for (unsigned yBlock = 0; yBlock < 128; yBlock += 8) {
			for (unsigned xBlock = 0; xBlock < 128; xBlock += 32) {
				for (unsigned y = yBlock; y < yBlock + 8; ++y) {
					auto *out = reinterpret_cast<uint32_t *>(static_cast<uint8_t *>(bitmap->pixels) + (y + (tile / 8) * 128) * bitmap->pitch) + xBlock + (tile % 8) * 128;
					for (unsigned i = 0; i < 32; i += 2, ++pixels) { out[i] = palette[*pixels & 15]; out[i + 1] = palette[*pixels >> 4]; }
				}
			}
		}
		return true;
	}

	std::array<bool, 64> loaded_{};
	bool fullScan_ = false;
};

}  // namespace easypsp_duo
