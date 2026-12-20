#pragma once

#include <audio/SoundBuffer.hpp>

namespace bl {

class SoundSource {
  public:
	enum class DistanceModel {
		Inverse,
		InverseClamped,
		Linear,
		LinearClamped,
		Exponent,
		ExponentClamped,
		None
	};

	SoundSource();
	~SoundSource();

	SoundSource(const SoundSource &)            = delete;
	SoundSource &operator=(const SoundSource &) = delete;

	SoundSource(SoundSource &&other) noexcept;
	SoundSource &operator=(SoundSource &&other) noexcept;

	void setBuffer(const SoundBuffer &buffer);
	void clearBuffer();

	void play();
	void pause();
	void stop();

	void setLooping(bool loop);
	void setGain(float gain);
	void setPitch(float pitch);
	void setPosition(float x, float y, float z);
	void setVelocity(float x, float y, float z);
	void setDirection(float x, float y, float z);

	void setRelative(bool relative);

	void setDistanceModel(DistanceModel model);
	void setRefDistance(float distance);
	void setMaxDistance(float distance);
	void setRolloffFactor(float factor);

	void setConeInnerAngle(float degrees);
	void setConeOuterAngle(float degrees);
	void setConeOuterGain(float gain);

	[[nodiscard]] bool         isPlaying() const;
	[[nodiscard]] bool         isPaused() const;
	[[nodiscard]] bool         isStopped() const;
	[[nodiscard]] unsigned int id() const noexcept {
		return _id;
	}
	[[nodiscard]] bool isValid() const noexcept {
		return _id != 0;
	}

  private:
	void         destroy();
	unsigned int _id = 0;
};

} // namespace bl