#pragma once

#include <cstdint>
#include <string>

namespace bl {

class SoundBuffer {
  public:
	SoundBuffer() = default;
	~SoundBuffer();

	SoundBuffer(const SoundBuffer &)            = delete;
	SoundBuffer &operator=(const SoundBuffer &) = delete;

	SoundBuffer(SoundBuffer &&other) noexcept;
	SoundBuffer &operator=(SoundBuffer &&other) noexcept;

	bool loadFromFile(const std::string &path);
	bool loadFromMemory(const void *data, std::size_t sizeBytes, int format, int sampleRate);

	[[nodiscard]] unsigned int getId() const noexcept {
		return _id;
	}
	[[nodiscard]] bool isValid() const noexcept {
		return _id != 0;
	}
	[[nodiscard]] int channels() const noexcept {
		return _channels;
	}
	[[nodiscard]] int sampleRate() const noexcept {
		return _sampleRate;
	}
	[[nodiscard]] int bitsPerSample() const noexcept {
		return _bitsPerSample;
	}
	[[nodiscard]] float duration() const noexcept {
		return _duration;
	}

  private:
	void destroy();

	unsigned int _id            = 0;
	int          _channels      = 0;
	int          _sampleRate    = 0;
	int          _bitsPerSample = 0;
	float        _duration      = 0.0f;
};

} // namespace bl
