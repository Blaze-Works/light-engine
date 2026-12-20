#include <audio/SoundSource.hpp>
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

SoundSource::SoundSource() {
    alGenSources(1, &_id);
    if (!AudioDevice::checkError("alGenSources")) {
        _id = 0;
        return;
    }
    
    alSourcei(_id, AL_SOURCE_RELATIVE, AL_TRUE);
    alSource3f(_id, AL_POSITION, 0.0f, 0.0f, 0.0f);
    alSource3f(_id, AL_VELOCITY, 0.0f, 0.0f, 0.0f);
    alSource3f(_id, AL_DIRECTION, 0.0f, 0.0f, 0.0f);
    alSourcef(_id, AL_GAIN, 1.0f);
    alSourcef(_id, AL_PITCH, 1.0f);
    alSourcef(_id, AL_REFERENCE_DISTANCE, 1.0f);
    alSourcef(_id, AL_MAX_DISTANCE, 1000.0f);
    alSourcef(_id, AL_ROLLOFF_FACTOR, 1.0f);
    alSourcef(_id, AL_CONE_INNER_ANGLE, 360.0f);
    alSourcef(_id, AL_CONE_OUTER_ANGLE, 360.0f);
    alSourcef(_id, AL_CONE_OUTER_GAIN, 0.0f);
}

SoundSource::~SoundSource() {
    destroy();
}

SoundSource::SoundSource(SoundSource&& other) noexcept : _id(other._id) {
    other._id = 0;
}

SoundSource& SoundSource::operator=(SoundSource&& other) noexcept {
    if (this != &other) {
        destroy();
        _id = other._id;
        other._id = 0;
    }
    return *this;
}

void SoundSource::destroy() {
    if (_id != 0) {
        alSourceStop(_id);
        alSourcei(_id, AL_BUFFER, 0);
        alDeleteSources(1, &_id);
        AudioDevice::checkError("alDeleteSources");
        _id = 0;
    }
}

void SoundSource::setBuffer(const SoundBuffer& buffer) {
    if (!isValid() || !buffer.isValid()) return;
    alSourcei(_id, AL_BUFFER, static_cast<ALint>(buffer.getId()));
    AudioDevice::checkError("setBuffer");
}

void SoundSource::clearBuffer() {
    if (!isValid()) return;
    alSourceStop(_id);
    alSourcei(_id, AL_BUFFER, 0);
    AudioDevice::checkError("clearBuffer");
}

void SoundSource::play() {
    if (!isValid()) return;
    alSourcePlay(_id);
    AudioDevice::checkError("play");
}

void SoundSource::pause() {
    if (!isValid()) return;
    alSourcePause(_id);
    AudioDevice::checkError("pause");
}

void SoundSource::stop() {
    if (!isValid()) return;
    alSourceStop(_id);
    AudioDevice::checkError("stop");
}

void SoundSource::setLooping(bool loop) {
    if (!isValid()) return;
    alSourcei(_id, AL_LOOPING, loop ? AL_TRUE : AL_FALSE);
}

void SoundSource::setGain(float gain) {
    if (!isValid()) return;
    alSourcef(_id, AL_GAIN, gain);
}

void SoundSource::setPitch(float pitch) {
    if (!isValid()) return;
    alSourcef(_id, AL_PITCH, pitch);
}

void SoundSource::setPosition(float x, float y, float z) {
    if (!isValid()) return;
    alSource3f(_id, AL_POSITION, x, y, z);
}

void SoundSource::setVelocity(float x, float y, float z) {
    if (!isValid()) return;
    alSource3f(_id, AL_VELOCITY, x, y, z);
}

void SoundSource::setDirection(float x, float y, float z) {
    if (!isValid()) return;
    alSource3f(_id, AL_DIRECTION, x, y, z);
}

void SoundSource::setRelative(bool relative) {
    if (!isValid()) return;
    alSourcei(_id, AL_SOURCE_RELATIVE, relative ? AL_TRUE : AL_FALSE);
}

void SoundSource::setDistanceModel(DistanceModel model) {
    alDistanceModel(toAlDistanceModel(model));
    AudioDevice::checkError("setDistanceModel");
}

void SoundSource::setRefDistance(float distance) {
    if (!isValid()) return;
    alSourcef(_id, AL_REFERENCE_DISTANCE, distance);
}

void SoundSource::setMaxDistance(float distance) {
    if (!isValid()) return;
    alSourcef(_id, AL_MAX_DISTANCE, distance);
}

void SoundSource::setRolloffFactor(float factor) {
    if (!isValid()) return;
    alSourcef(_id, AL_ROLLOFF_FACTOR, factor);
}

void SoundSource::setConeInnerAngle(float degrees) {
    if (!isValid()) return;
    alSourcef(_id, AL_CONE_INNER_ANGLE, degrees);
}

void SoundSource::setConeOuterAngle(float degrees) {
    if (!isValid()) return;
    alSourcef(_id, AL_CONE_OUTER_ANGLE, degrees);
}

void SoundSource::setConeOuterGain(float gain) {
    if (!isValid()) return;
    alSourcef(_id, AL_CONE_OUTER_GAIN, gain);
}

bool SoundSource::isPlaying() const {
    if (!isValid()) return false;
    ALint state = 0;
    alGetSourcei(_id, AL_SOURCE_STATE, &state);
    return state == AL_PLAYING;
}

bool SoundSource::isPaused() const {
    if (!isValid()) return false;
    ALint state = 0;
    alGetSourcei(_id, AL_SOURCE_STATE, &state);
    return state == AL_PAUSED;
}

bool SoundSource::isStopped() const {
    if (!isValid()) return false;
    ALint state = 0;
    alGetSourcei(_id, AL_SOURCE_STATE, &state);
    return state == AL_STOPPED || state == AL_INITIAL;
}

} // namespace bl
