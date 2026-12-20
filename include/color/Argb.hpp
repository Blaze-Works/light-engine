#pragma once

namespace bl {

struct Argb {
	static int alpha(int argb) {
		return (argb >> 24) & 0xFF;
	}
	static int red(int argb) {
		return (argb >> 16) & 0xFF;
	}
	static int green(int argb) {
		return (argb >> 8) & 0xFF;
	}
	static int blue(int argb) {
		return argb & 0xFF;
	}
	static int getArgb(int alpha, int red, int green, int blue) {
		return (alpha << 24) | (red << 16) | (green << 8) | blue;
	}

	static int mixColor(int first, int second) {
		int _alpha = (alpha(first) + alpha(second)) / 2;
		int _red   = (red(first) + red(second)) / 2;
		int _green = (green(first) + green(second)) / 2;
		int _blue  = (blue(first) + blue(second)) / 2;

		return getArgb(_alpha, _red, _green, _blue);
	}

	static int lerp(float delta, int start, int end);
};

} // namespace bl