#include <audio/Sound.hpp>

namespace bl {

Sound::Sound(const std::string &path) {
	load(path);
}

bool Sound::load(const std::string &path) {
	if (!_buffer.loadFromFile(path))
		return false;
	_source.setBuffer(_buffer);
	return true;
}

bool Sound::isPlaying() const {
	return _source.isPlaying();
}
bool Sound::isValid() const {
	return _buffer.isValid() && _source.isValid();
}

} // namespace bl
