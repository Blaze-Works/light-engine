#pragma once

#include <audio/SoundSource.hpp>
#include <object/camera/Camera.hpp>

#include <glm/glm.hpp>

namespace bl {

class AudioListener {
  public:
	AudioListener() = default;

	void update(const Camera &camera, float dt = 0.0f);
	void updateFromObject(const Object3D &object, float dt = 0.0f);

	void setGain(float gain);
	void setMasterVolume(float volume) {
		setGain(volume);
	}

	static void setDistanceModel(SoundSource::DistanceModel model);
	static void setDopplerFactor(float factor);
	static void setSpeedOfSound(float metersPerSecond);

  private:
	glm::vec3 _lastPosition{0.0f};
	bool      _hasLastPosition = false;
};

} // namespace bl
