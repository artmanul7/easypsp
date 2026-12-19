#pragma once

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace EasypspMemory {

// Only set by the BananaOS launcher. No device I/O on other platforms.
inline bool Enabled(const char *name) {
#if defined(__linux__) && defined(SDL) && !defined(__ANDROID__)
	const char *flag = std::getenv(name);
	return flag && std::strcmp(flag, "1") == 0;
#else
	return false;
#endif
}

constexpr int64_t MiB = 1024 * 1024;
inline int64_t Available() {
	FILE *f = std::fopen("/proc/meminfo", "r");
	if (!f)
		return -1;
	char line[128];
	long long kib = -1;
	while (std::fgets(line, sizeof(line), f)) {
		if (std::sscanf(line, "MemAvailable: %lld", &kib) == 1)
			break;
	}
	std::fclose(f);
	return kib >= 0 && kib <= INT64_MAX / 1024 ? kib * 1024 : -1;
}

// Include temporary space for state serialization, Zstd and a pending restore.
// Recheck before each snapshot. A failed probe must not start recording.
constexpr int QuickRewindSeconds = 2;
constexpr int QuickRewindSlots = 5;
constexpr bool CanRecordRewind(int64_t available) { return available >= 384 * MiB; }
constexpr bool CanRestoreRewind(int64_t available) { return available >= 256 * MiB; }

// First capture still needs the full 384 MiB. On Plus the next one reuses
// the raw state. Budget two 16 MiB packed copies and 8 MiB for growth/Zstd
// above the restore floor. Unknown memory must never start a capture.
constexpr bool CanAppendRewind(int64_t available, size_t rawBytes, size_t referenceBytes = 0) {
	if (!rawBytes && !referenceBytes)
		return CanRecordRewind(available);
	const int64_t newRaw = rawBytes ? 0 : (int64_t)referenceBytes;
	return available >= (256 + 16 + 16 + 8) * MiB + newRaw;
}

// Experimental headroom for the core, graphics driver, audio and OS.
inline bool FitsISO(int64_t bytes, int64_t available) {
	return bytes > 0 && bytes <= available / 2 && available - bytes >= 384 * MiB;
}

inline bool AllowISO(int64_t bytes) {
	const int64_t available = Available();
	const bool cache = FitsISO(bytes, available);
	std::fprintf(stderr, "EASYPSP_RAM iso=%s bytes=%lld available_bytes=%lld\n",
		cache ? "cache" : "stream", (long long)bytes, (long long)available);
	return cache;
}

// Counts bound queued work, not an estimate of bytes per shader.
inline uint32_t PreloadLimit(int64_t available) {
	// Keep small warm caches usable near the low-memory cutoff. The pipeline
	// loop rechecks headroom every 32 entries and can only reduce the limit.
	if (available < 288 * MiB)
		return 0;
	if (available < 320 * MiB)
		return 64;
	if (available < 512 * MiB)
		return 128;
	if (available < 768 * MiB)
		return 256;
	return UINT32_MAX;
}

inline bool DeferShaders(int64_t count) {
	if (!Enabled("EASYPSP_RAM_VK"))
		return false;
	const int64_t available = Available();
	const uint32_t limit = PreloadLimit(available);
	const bool defer = !limit || count > limit;
	std::fprintf(stderr, "EASYPSP_RAM shaders=%s count=%lld available_bytes=%lld\n",
		defer ? "defer" : "preload", (long long)count, (long long)available);
	return defer;
}

}  // namespace EasypspMemory
