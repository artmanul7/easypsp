// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <cstdint>

// All state belongs to the emulation thread. Host timing must not enter save states.
struct EasypspSmartFrameskip {
	double previous = 0.0;
	double hostSeconds = 0.0;
	double emulatedSeconds = 0.0;
	uint64_t layout = 0;
	int stable = 0;
	int cooldown = 0;
	int slow = 0;
	int recovered = 0;
	int frames = 0;
	int skipped = 0;
	bool active = false;

	void ResetWindow() {
		hostSeconds = emulatedSeconds = 0.0;
		frames = skipped = 0;
	}

	bool ShouldSkip(double now, double step, bool lastSkipped, bool paused,
		bool blockingReadback, uint64_t key, bool late) {
		const double elapsed = now - previous;
		if (paused || elapsed <= 0.0 || step <= 0.0 || step > 0.1) {
			*this = {};
			previous = now;
			return false;
		}
		previous = now;
		// Copying the current render target to a texture can be a same-frame
		// effect. Keep the veto on blocking readbacks to emulated memory.
		if (blockingReadback) {
			cooldown = 60;
			stable = 0;
		} else if (cooldown > 0) {
			--cooldown;
		}
		if (key != layout) {
			stable = 0;
			layout = key;
		}
		if (!lastSkipped && !blockingReadback && stable < 8)
			++stable;
		if (elapsed > 0.120) {
			// A single long stall is not sustained overload.
			ResetWindow();
			slow = recovered = 0;
			return false;
		}

		hostSeconds += elapsed;
		emulatedSeconds += step;
		++frames;
		if (lastSkipped)
			++skipped;
		if (hostSeconds >= 0.25) {
			const double speed = emulatedSeconds / hostSeconds;
			if (!active) {
				slow = speed < 0.90 ? slow + 1 : 0;
				if (slow >= 2) {
					active = true;
					recovered = slow = 0;
				}
			} else {
				// Full speed sustained only by frequent skips is not recovery.
				recovered = speed >= 0.98 && skipped * 10 <= frames ? recovered + 1 : 0;
				if (recovered >= 4) {
					active = false;
					recovered = slow = 0;
				}
			}
			ResetWindow();
		}
		return active && late && !lastSkipped && stable >= 8 && cooldown == 0;
	}
};
