#pragma once

namespace bl {

class AudioDevice {
  public:
	AudioDevice() = default;
	~AudioDevice();

	AudioDevice(const AudioDevice &)            = delete;
	AudioDevice &operator=(const AudioDevice &) = delete;

	bool init();
	void shutdown();

	[[nodiscard]] bool initialized() const noexcept {
		return _initialized;
	}

	void setListenerPosition(float x, float y, float z);
	void setListenerVelocity(float x, float y, float z);
	void setListenerOrientation(float atX, float atY, float atZ, float upX, float upY, float upZ);
	void setListenerGain(float gain);

	static bool         checkError(const char *where);
	static AudioDevice &getInstance() noexcept;

  private:
	void *_device      = nullptr;
	void *_context     = nullptr;
	bool  _initialized = false;

	static AudioDevice *instance;
};

} // namespace bl
