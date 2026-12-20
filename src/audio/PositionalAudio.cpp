#include <audio/PositionalAudio.hpp>

namespace bl {

PositionalAudio::PositionalAudio() {
	_source.setRelative(false);
	_source.setConeInnerAngle(360.0f);
	_source.setConeOuterAngle(360.0f);
}

PositionalAudio::PositionalAudio(const SoundBuffer &buffer)
    : PositionalAudio() {
	setBuffer(buffer);
}

void PositionalAudio::setBuffer(const SoundBuffer &buffer) {
	_source.setBuffer(buffer);
}

bool PositionalAudio::load(const std::string &path) {
	_ownedBuffer = std::make_unique<SoundBuffer>();
	if (!_ownedBuffer->loadFromFile(path)) {
		_ownedBuffer.reset();
		return false;
	}
	_source.setBuffer(*_ownedBuffer);
	return true;
}

void PositionalAudio::play() {
	_source.play();
}
void PositionalAudio::pause() {
	_source.pause();
}
void PositionalAudio::stop() {
	_source.stop();
}

void PositionalAudio::setLooping(bool loop) {
	_source.setLooping(loop);
}
void PositionalAudio::setGain(float gain) {
	_source.setGain(gain);
}
void PositionalAudio::setPitch(float pitch) {
	_source.setPitch(pitch);
}

void PositionalAudio::setRefDistance(float distance) {
	_source.setRefDistance(distance);
}
void PositionalAudio::setMaxDistance(float distance) {
	_source.setMaxDistance(distance);
}
void PositionalAudio::setRolloffFactor(float factor) {
	_source.setRolloffFactor(factor);
}
void PositionalAudio::setDistanceModel(SoundSource::DistanceModel model) {
	_source.setDistanceModel(model);
}

void PositionalAudio::setConeInnerAngle(float degrees) {
	_source.setConeInnerAngle(degrees);
}
void PositionalAudio::setConeOuterAngle(float degrees) {
	_source.setConeOuterAngle(degrees);
}
void PositionalAudio::setConeOuterGain(float gain) {
	_source.setConeOuterGain(gain);
}

void PositionalAudio::update(float dt) {
	updateWorldMatrix(true, false);

	const glm::vec3 pos     = glm::vec3(matrixWorld[3]);
	const glm::vec3 forward = glm::normalize(glm::vec3(-matrixWorld[2][0], -matrixWorld[2][1], -matrixWorld[2][2]));

	_source.setPosition(pos.x, pos.y, pos.z);
	_source.setDirection(forward.x, forward.y, forward.z);

	if (dt > 1e-6f && _hasLastPos) {
		const glm::vec3 vel = (pos - _lastWorldPos) / dt;
		_source.setVelocity(vel.x, vel.y, vel.z);
	} else {
		_source.setVelocity(0.0f, 0.0f, 0.0f);
	}

	_lastWorldPos = pos;
	_hasLastPos   = true;
}

bool PositionalAudio::isPlaying() const {
	return _source.isPlaying();
}
bool PositionalAudio::isValid() const {
	return _source.isValid();
}

} // namespace bl
