#include <algorithm>
#include <cmath>
#include <random>
#include <vector>

class PerlinNoise {
  public:
	PerlinNoise(unsigned int seed = 0) {
		p.resize(256);
		for (int i = 0; i < 256; ++i)
			p[i] = i;

		std::shuffle(p.begin(), p.end(), std::default_random_engine(seed));
		p.insert(p.end(), p.begin(), p.end());
	}

	float Noise(float x, float y) const {
		int X = static_cast<int>(std::floor(x)) & 255;
		int Y = static_cast<int>(std::floor(y)) & 255;

		x -= std::floor(x);
		y -= std::floor(y);

		float u = Fade(x);
		float v = Fade(y);

		int A = p[X] + Y;
		int B = p[X + 1] + Y;

		float res = Lerp(v,
		                 Lerp(u, Grad(p[A], x, y), Grad(p[B], x - 1, y)),
		                 Lerp(u, Grad(p[A + 1], x, y - 1), Grad(p[B + 1], x - 1, y - 1)));

		return (res + 1.0f) * 0.5f;
	}

  private:
	std::vector<int> p;

	static float Fade(float t) {
		return t * t * t * (t * (t * 6 - 15) + 10);
	}

	static float Lerp(float t, float a, float b) {
		return a + t * (b - a);
	}

	static float Grad(int hash, float x, float y) {
		int   h = hash & 7;
		float u = h < 4 ? x : y;
		float v = h < 4 ? y : x;
		return ((h & 1) ? -u : u) + ((h & 2) ? -2.0f * v : 2.0f * v);
	}
};
