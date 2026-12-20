#pragma once

#include <audio/AudioListener.hpp>
#include <audio/PositionalAudio.hpp>
#include <object/Object3D.hpp>
#include <object/camera/Camera.hpp>

namespace bl {

class AudioSystem {
  public:
	AudioSystem() = default;

	AudioListener &listener() {
		return _listener;
	}
	const AudioListener &listener() const {
		return _listener;
	}

	void update(Object3D &root, const Camera &camera, float dt);
	void updateListener(const Camera &camera, float dt);

  private:
	AudioListener _listener;
};

} // namespace bl