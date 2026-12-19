#pragma once

// Negative choices preserve the existing INI numbering (Auto=0 and PSP=1..10).
namespace EasypspResolution {
constexpr int Half = -2;
constexpr int ThreeQuarters = -1;
constexpr float Scale(int value) {
	return value == Half ? 0.5f : value == ThreeQuarters ? 0.75f : value < Half ? 1.0f : float(value);
}

// Keep small effects and unaligned data buffers at PSP resolution. Only use
// fractional scales where both extents map exactly, including padded strides.
constexpr float TargetScale(float scale, int width, int height) {
	if (scale >= 1.0f)
		return scale;
	const int mask = scale == 0.5f ? 1 : 3;
	return width >= 480 && height >= 272 && ((width | height) & mask) == 0 ? scale : 1.0f;
}

constexpr int Extent(int length, float scale) {
	const int pixels = int(length * scale);
	return length > 0 && pixels == 0 ? 1 : pixels;
}
}
