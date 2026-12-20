#include <audio/AudioDevice.hpp>
#include <util/Logger.hpp>

#include <AL/al.h>
#include <AL/alc.h>

#include <string>

namespace bl {

AudioDevice *AudioDevice::instance = nullptr;

AudioDevice &AudioDevice::getInstance() noexcept {
	if (!instance) {
		instance = new AudioDevice();
	}
	return *instance;
}

AudioDevice::~AudioDevice() {
	this->shutdown();
}

bool AudioDevice::init() {
	if (_initialized)
		return true;

	_device = alcOpenDevice(nullptr);
	if (!_device) {
		LOG_ERROR("OpenAL: failed to open default device");
		return false;
	}

	_context = alcCreateContext(static_cast<ALCdevice *>(_device), nullptr);
	if (!_context) {
		LOG_ERROR("OpenAL: failed to create context");
		alcCloseDevice(static_cast<ALCdevice *>(_device));
		_device = nullptr;
		return false;
	}

	if (!alcMakeContextCurrent(static_cast<ALCcontext *>(_context))) {
		LOG_ERROR("OpenAL: failed to make context current");
		alcDestroyContext(static_cast<ALCcontext *>(_context));
		alcCloseDevice(static_cast<ALCdevice *>(_device));
		_context = nullptr;
		_device  = nullptr;
		return false;
	}

	setListenerPosition(0.0f, 0.0f, 0.0f);
	setListenerVelocity(0.0f, 0.0f, 0.0f);
	setListenerOrientation(0.0f, 0.0f, -1.0f, 0.0f, 1.0f, 0.0f);
	setListenerGain(1.0f);

	alDistanceModel(AL_INVERSE_DISTANCE_CLAMPED);
	alDopplerFactor(1.0f);
	alSpeedOfSound(343.3f);

	_initialized = true;
	LOG_INFO(std::string("OpenAL initialized: ") + (alcGetString(static_cast<ALCdevice *>(_device), ALC_DEVICE_SPECIFIER) ? alcGetString(static_cast<ALCdevice *>(_device), ALC_DEVICE_SPECIFIER) : "unknown device"));
	return true;
}

void AudioDevice::shutdown() {
	if (!_initialized)
		return;

	alcMakeContextCurrent(nullptr);
	if (_context) {
		alcDestroyContext(static_cast<ALCcontext *>(_context));
		_context = nullptr;
	}

	if (_device) {
		alcCloseDevice(static_cast<ALCdevice *>(_device));
		_device = nullptr;
	}

	_initialized = false;
	LOG_INFO("OpenAL shut down");
}

void AudioDevice::setListenerPosition(float x, float y, float z) {
	alListener3f(AL_POSITION, x, y, z);
	checkError("setListenerPosition");
}

void AudioDevice::setListenerVelocity(float x, float y, float z) {
	alListener3f(AL_VELOCITY, x, y, z);
	checkError("setListenerVelocity");
}

void AudioDevice::setListenerOrientation(float atX, float atY, float atZ, float upX, float upY, float upZ) {
	const ALfloat orientation[6] = {atX, atY, atZ, upX, upY, upZ};
	alListenerfv(AL_ORIENTATION, orientation);
	checkError("setListenerOrientation");
}

void AudioDevice::setListenerGain(float gain) {
	alListenerf(AL_GAIN, gain);
	checkError("setListenerGain");
}

bool AudioDevice::checkError(const char *where) {
	ALenum err = alGetError();
	if (err == AL_NO_ERROR)
		return true;

	const char *msg = "unknown";
	switch (err) {
	case AL_INVALID_NAME:
		msg = "AL_INVALID_NAME";
		break;
	case AL_INVALID_ENUM:
		msg = "AL_INVALID_ENUM";
		break;
	case AL_INVALID_VALUE:
		msg = "AL_INVALID_VALUE";
		break;
	case AL_INVALID_OPERATION:
		msg = "AL_INVALID_OPERATION";
		break;
	case AL_OUT_OF_MEMORY:
		msg = "AL_OUT_OF_MEMORY";
		break;
	default:
		break;
	}
	LOG_ERROR(std::string("OpenAL error at ") + where + ": " + msg);
	return false;
}

} // namespace bl