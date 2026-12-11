// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <sstream>
#include <string>
#include <vector>

namespace easyaspect {
struct Source { const char *path, *digest; };
struct Edition { const char *id, *revision; int source, relocation; };
struct Block { int source; const char *label, *ratio, *revision; };
#include "EasyAspectCatalog.inc"

inline const Edition *Find(const std::string &id, const std::string &revision) {
	for (const auto &edition : editions)
		if (id == edition.id && revision == edition.revision) return &edition;
	return nullptr;
}

using Words = std::pair<unsigned, unsigned>;
using Formats = std::map<std::string, std::vector<Words>>;

inline Formats Parse(const Edition &edition, const std::string &text) {
	Formats result;
	std::string ratio;
	std::istringstream input(text);
	for (std::string line; std::getline(input, line);) {
		auto last = line.find_last_not_of(" \t\r");
		if (last == std::string::npos) continue;
		line.erase(last + 1);
		line.erase(0, line.find_first_not_of(" \t"));
		if (line.compare(0, 2, "_C") == 0) {
			ratio.clear();
			const auto label = line.size() >= 4 ? line.substr(4) : "";
			for (const auto &b : blocks) {
				if (edition.source == b.source && label == b.label && (!*b.revision || std::string(edition.revision) == b.revision)) {
					ratio = b.ratio;
					break;
				}
			}
		} else if (!ratio.empty() && line.compare(0, 2, "_L") == 0) {
			unsigned addr, value;
			if (sscanf(line.c_str() + 2, "%x %x", &addr, &value) != 2) return {};
			if (edition.relocation) {
				if (addr != 0x2003FF38 && addr != 0x2003FF3C) return {};
				addr += edition.relocation;
			}
			result[ratio].emplace_back(addr, value);
		}
	}
	return result;
}

inline std::string Resolve(const std::string &choice, const std::string &global, const Formats &available) {
	const auto &requested = choice == "global" ? global : choice;
	return available.count(requested) ? requested : "16:9";
}

inline float Fraction(const std::string &ratio) {
	float x, y;
	return sscanf(ratio.c_str(), "%f:%f", &x, &y) == 2 && x > 0 && y > 0 ? x / y : 0;
}

template <typename Rect>
inline Rect Fit(Rect frame, float ratio) {
	float w = std::min(frame.w, frame.h * ratio);
	float h = w / ratio;
	return Rect{frame.x + (frame.w - w) * 0.5f, frame.y + (frame.h - h) * 0.5f, w, h};
}
} // namespace easyaspect

