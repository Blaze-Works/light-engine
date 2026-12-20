#pragma once

#include <util/Time.hpp>

namespace bl {

class Clock {
  public:
	Clock();
	~Clock();

	void reset();
	Time getElapsedTime();
	Time restart();
	long getTime();

  private:
	long _startTime;
};

} // namespace bl