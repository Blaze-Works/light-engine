#include <audio/AudioDevice.hpp>
#include <audio/SoundBuffer.hpp>
#include <util/Logger.hpp>
#include <util/PathUtil.hpp>

#include <AL/al.h>

#include <cstring>
#include <fstream>
#include <vector>

namespace bl {

namespace {

#pragma pack(push, 1)
struct WavHeader {
	char     riff[4];
	uint32_t fileSize;
	char     wave[4];
};

struct WavFmt {
	char     fmt[4];
	uint32_t chunkSize;
	uint16_t audioFormat;
	uint16_t numChannels;
	uint32_t sampleRate;
	uint32_t byteRate;
	uint16_t blockAlign;
	uint16_t bitsPerSample;
};

struct WavData {
	char     data[4];
	uint32_t dataSize;
};

#pragma pack(pop)

bool parseWav(const std::vector<uint8_t> &bytes, std::vector<uint8_t> &pcmOut, int &channels, int &sampleRate, int &bitsPerSample) {
	if (bytes.size() < sizeof(WavHeader) + sizeof(WavFmt) + sizeof(WavData)) {
		LOG_ERROR("WAV: file too small");
		return false;
	}

	const uint8_t *p   = bytes.data();
	const uint8_t *end = bytes.data() + bytes.size();

	WavHeader header{};
	std::memcpy(&header, p, sizeof(header));
	p += sizeof(header);

	if (std::memcmp(header.riff, "RIFF", 4) != 0 || std::memcmp(header.wave, "WAVE", 4) != 0) {
		LOG_ERROR("WAV: not a RIFF/WAVE file");
		return false;
	}

	channels      = 0;
	sampleRate    = 0;
	bitsPerSample = 0;
	bool gotFmt   = false;
	bool gotData  = false;

	while (p + 8 <= end) {
		char     chunkId[4];
		uint32_t chunkSize = 0;
		std::memcpy(chunkId, p, 4);
		std::memcpy(&chunkSize, p + 4, 4);
		p += 8;

		if (p + chunkSize > end) {
			LOG_ERROR("WAV: truncated chunk");
			return false;
		}

		if (std::memcmp(chunkId, "fmt ", 4) == 0) {
			if (chunkSize < 16) {
				LOG_ERROR("WAV: fmt chunk too small");
				return false;
			}
			uint16_t audioFormat = 0;
			uint16_t numChannels = 0;
			uint32_t rate        = 0;
			uint16_t bits        = 0;
			std::memcpy(&audioFormat, p + 0, 2);
			std::memcpy(&numChannels, p + 2, 2);
			std::memcpy(&rate, p + 4, 4);
			std::memcpy(&bits, p + 14, 2);

			if (audioFormat != 1) { // PCM only
				LOG_ERROR("WAV: only uncompressed PCM is supported");
				return false;
			}
			if (numChannels < 1 || numChannels > 2) {
				LOG_ERROR("WAV: only mono/stereo supported");
				return false;
			}
			if (bits != 8 && bits != 16) {
				LOG_ERROR("WAV: only 8/16-bit PCM supported");
				return false;
			}

			channels      = numChannels;
			sampleRate    = static_cast<int>(rate);
			bitsPerSample = bits;
			gotFmt        = true;
		} else if (std::memcmp(chunkId, "data", 4) == 0) {
			pcmOut.assign(p, p + chunkSize);
			gotData = true;
		}

		p += chunkSize;
		if (chunkSize & 1)
			++p;
	}

	if (!gotFmt || !gotData) {
		LOG_ERROR("WAV: missing fmt or data chunk");
		return false;
	}
	return true;
}

ALenum toAlFormat(int channels, int bits) {
	if (channels == 1 && bits == 8)
		return AL_FORMAT_MONO8;
	if (channels == 1 && bits == 16)
		return AL_FORMAT_MONO16;
	if (channels == 2 && bits == 8)
		return AL_FORMAT_STEREO8;
	if (channels == 2 && bits == 16)
		return AL_FORMAT_STEREO16;
	return 0;
}

} // namespace

SoundBuffer::~SoundBuffer() {
	destroy();
}

SoundBuffer::SoundBuffer(SoundBuffer &&other) noexcept
    : _id(other._id),
      _channels(other._channels),
      _sampleRate(other._sampleRate),
      _bitsPerSample(other._bitsPerSample),
      _duration(other._duration) {
	other._id = 0;
}

SoundBuffer &SoundBuffer::operator=(SoundBuffer &&other) noexcept {
	if (this != &other) {
		destroy();
		_id            = other._id;
		_channels      = other._channels;
		_sampleRate    = other._sampleRate;
		_bitsPerSample = other._bitsPerSample;
		_duration      = other._duration;
		other._id      = 0;
	}
	return *this;
}

void SoundBuffer::destroy() {
	if (_id != 0) {
		alDeleteBuffers(1, &_id);
		AudioDevice::checkError("alDeleteBuffers");
		_id = 0;
	}
}

bool SoundBuffer::loadFromFile(const std::string &path) {
	std::vector<uint8_t> bytes;
	try {
		bytes = PathUtil::readResourceFileAsBytes(path);
	} catch (const std::exception &ex) {
		try {
			std::ifstream file(path, std::ios::binary | std::ios::ate);
			if (!file)
				throw std::runtime_error("cannot open file");
			auto size = file.tellg();
			file.seekg(0);
			bytes.resize(static_cast<size_t>(size));
			file.read(reinterpret_cast<char *>(bytes.data()), size);
		} catch (...) {
			LOG_ERROR(std::string("SoundBuffer: failed to read '") + path + "': " + ex.what());
			return false;
		}
	}

	if (bytes.empty()) {
		LOG_ERROR(std::string("SoundBuffer: empty file '") + path + "'");
		return false;
	}

	std::vector<uint8_t> pcm;
	int                  channels = 0, sampleRate = 0, bits = 0;
	if (!parseWav(bytes, pcm, channels, sampleRate, bits)) {
		return false;
	}

	ALenum format = toAlFormat(channels, bits);
	if (format == 0) {
		LOG_ERROR("SoundBuffer: unsupported format");
		return false;
	}

	return loadFromMemory(pcm.data(), pcm.size(), format, sampleRate);
}

bool SoundBuffer::loadFromMemory(const void *data, std::size_t sizeBytes, int format, int sampleRate) {
	destroy();

	alGenBuffers(1, &_id);
	if (!AudioDevice::checkError("alGenBuffers") || _id == 0) {
		_id = 0;
		return false;
	}

	alBufferData(_id, format, data, static_cast<ALsizei>(sizeBytes), sampleRate);
	if (!AudioDevice::checkError("alBufferData")) {
		destroy();
		return false;
	}

	switch (format) {
	case AL_FORMAT_MONO8:
		_channels      = 1;
		_bitsPerSample = 8;
		break;
	case AL_FORMAT_MONO16:
		_channels      = 1;
		_bitsPerSample = 16;
		break;
	case AL_FORMAT_STEREO8:
		_channels      = 2;
		_bitsPerSample = 8;
		break;
	case AL_FORMAT_STEREO16:
		_channels      = 2;
		_bitsPerSample = 16;
		break;
	default:
		_channels      = 1;
		_bitsPerSample = 16;
		break;
	}
    
	const int bytesPerSample = (_bitsPerSample / 8) * _channels;
	_duration                 = (bytesPerSample > 0 && sampleRate > 0) ? static_cast<float>(sizeBytes) / static_cast<float>(bytesPerSample * sampleRate) : 0.0f;
	return true;
}

} // namespace bl
