#include <audio/AudioListener.hpp>
#include <audio/AudioDevice.hpp>

#include <AL/al.h>

namespace bl {

namespace {

ALenum toAlDistanceModel(SoundSource::DistanceModel model) {
    switch (model) {
        case SoundSource::DistanceModel::Inverse:          return AL_INVERSE_DISTANCE;
        case SoundSource::DistanceModel::InverseClamped:   return AL_INVERSE_DISTANCE_CLAMPED;
        case SoundSource::DistanceModel::Linear:           return AL_LINEAR_DISTANCE;
        case SoundSource::DistanceModel::LinearClamped:    return AL_LINEAR_DISTANCE_CLAMPED;
        case SoundSource::DistanceModel::Exponent:         return AL_EXPONENT_DISTANCE;
        case SoundSource::DistanceModel::ExponentClamped:  return AL_EXPONENT_DISTANCE_CLAMPED;
        case SoundSource::DistanceModel::None:             return AL_NONE;
    }
    return AL_INVERSE_DISTANCE_CLAMPED;
}

} // namespace

void AudioListener::update(const Camera& camera, float dt) {
    this->updateFromObject(camera, dt);
}

void AudioListener::updateFromObject(const Object3D& object, float dt) {
    const_cast<Object3D&>(object).updateWorldMatrix(true, false);

    const glm::vec3 pos = glm::vec3(object.matrixWorld[3]);
    const glm::vec3 forward = glm::normalize(glm::vec3(-object.matrixWorld[2][0], -object.matrixWorld[2][1], -object.matrixWorld[2][2]));
    const glm::vec3 up = glm::normalize(glm::vec3(object.matrixWorld[1][0], object.matrixWorld[1][1], object.matrixWorld[1][2]));

    auto& device = AudioDevice::getInstance();
    device.setListenerPosition(pos.x, pos.y, pos.z);
    device.setListenerOrientation(forward.x, forward.y, forward.z, up.x, up.y, up.z);

    if (dt > 1e-6f && _hasLastPosition) {
        const glm::vec3 vel = (pos - _lastPosition) / dt;
        device.setListenerVelocity(vel.x, vel.y, vel.z);
    } else {
        device.setListenerVelocity(0.0f, 0.0f, 0.0f);
    }
    _lastPosition = pos;
    _hasLastPosition = true;
}

void AudioListener::setGain(float gain) {
    AudioDevice::getInstance().setListenerGain(gain);
}

void AudioListener::setDistanceModel(SoundSource::DistanceModel model) {
    alDistanceModel(toAlDistanceModel(model));
    AudioDevice::checkError("AudioListener::setDistanceModel");
}

void AudioListener::setDopplerFactor(float factor) {
    alDopplerFactor(factor);
    AudioDevice::checkError("setDopplerFactor");
}

void AudioListener::setSpeedOfSound(float metersPerSecond) {
    alSpeedOfSound(metersPerSecond);
    AudioDevice::checkError("setSpeedOfSound");
}

} // namespace bl
