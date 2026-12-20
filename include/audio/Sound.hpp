#pragma once

#include <audio/SoundBuffer.hpp>
#include <audio/SoundSource.hpp>

#include <string>

namespace bl {

class Sound {
  public:
	Sound() = default;
	explicit Sound(const std::string &path);

	bool load(const std::string &path);

	void play() {
		_source.play();
	}
	void pause() {
		_source.pause();
	}
	void stop() {
		_source.stop();
	}

	void setLooping(bool loop) {
		_source.setLooping(loop);
	}
	void setGain(float gain) {
		_source.setGain(gain);
	}
	void setPitch(float pitch) {
		_source.setPitch(pitch);
	}
	void setPosition(float x, float y, float z) {
		_source.setPosition(x, y, z);
	}
	void setRelative(bool relative) {
		_source.setRelative(relative);
	}

	[[nodiscard]] bool         isPlaying() const;
	[[nodiscard]] bool         isValid() const;
	[[nodiscard]] SoundBuffer &buffer() {
		return _buffer;
	}
	[[nodiscard]] const SoundBuffer &buffer() const {
		return _buffer;
	}
	[[nodiscard]] SoundSource &source() {
		return _source;
	}
	[[nodiscard]] const SoundSource &source() const {
		return _source;
	}

  private:
	SoundBuffer _buffer;
	SoundSource _source;
};

} // namespace bl
