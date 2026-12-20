#include <audio/AudioSystem.hpp>

namespace bl {

void AudioSystem::updateListener(const Camera &camera, float dt) {
	_listener.update(camera, dt);
}

void AudioSystem::update(Object3D &root, const Camera &camera, float dt) {
	_listener.update(camera, dt);

	root.traverse([dt](Object3D *node) {
		if (auto *audio = dynamic_cast<PositionalAudio *>(node)) {
			audio->update(dt);
		}
	});
}

} // namespace bl
