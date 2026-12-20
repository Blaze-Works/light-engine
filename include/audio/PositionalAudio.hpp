
#pragma once

#include <audio/SoundBuffer.hpp>
#include <audio/SoundSource.hpp>
#include <object/Object3D.hpp>

#include <glm/glm.hpp>
#include <memory>
#include <string>

namespace bl {

class PositionalAudio : public Object3D {
  public:
	PositionalAudio();
	explicit PositionalAudio(const SoundBuffer &buffer);
	~PositionalAudio() override = default;

	void setBuffer(const SoundBuffer &buffer);
	bool load(const std::string &path);

	void play();
	void pause();
	void stop();

	void setLooping(bool loop);
	void setGain(float gain);
	void setPitch(float pitch);

	void setRefDistance(float distance);
	void setMaxDistance(float distance);
	void setRolloffFactor(float factor);
	void setDistanceModel(SoundSource::DistanceModel model);

	void setConeInnerAngle(float degrees);
	void setConeOuterAngle(float degrees);
	void setConeOuterGain(float gain);

	void update(float dt = 0.0f);

	[[nodiscard]] bool         isPlaying() const;
	[[nodiscard]] bool         isValid() const;
	[[nodiscard]] SoundSource &source() {
		return _source;
	}
	[[nodiscard]] const SoundSource &source() const {
		return _source;
	}

  private:
	SoundSource                  _source;
	std::unique_ptr<SoundBuffer> _ownedBuffer;
	glm::vec3                    _lastWorldPos{0.0f};
	bool                         _hasLastPos = false;
};

} // namespace bl
