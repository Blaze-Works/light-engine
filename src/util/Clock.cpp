#include <util/Clock.hpp>

#include <chrono>

namespace bl {

Clock::Clock() {
	this->reset();
}

void Clock::reset() {
	_startTime = this->getTime();
}

Time Clock::getElapsedTime() {
	long currentTime = this->getTime();
	long micros      = (currentTime - _startTime);
	return Time::microseconds(micros);
}

Time Clock::restart() {
	Time elasped = this->getElapsedTime();
	this->reset();
	return elasped;
}

long Clock::getTime() {
	auto now          = std::chrono::system_clock::now();
	auto duration     = now.time_since_epoch();
	long microseconds = std::chrono::duration_cast<std::chrono::microseconds>(duration).count();

	return microseconds;
}

} // namespace bl