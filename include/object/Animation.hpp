#pragma once

#include <object/Object3D.hpp>

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

#include <string>
#include <vector>

namespace bl {

enum class AnimationInterpolation {
	Linear,
	Step,
	CubicSpline
};

enum class AnimationPath {
	Translation,
	Rotation,
	Scale,
	Weights
};

struct AnimationTrack {
	Object3D              *target        = nullptr;
	AnimationPath          path          = AnimationPath::Translation;
	AnimationInterpolation interpolation = AnimationInterpolation::Linear;
	std::vector<float>     times;
	std::vector<float>     values;
};

struct AnimationClip {
	std::string                 name;
	float                       duration = 0.0f;
	std::vector<AnimationTrack> tracks;
};

class AnimationPlayer {
  public:
	float time    = 0.0f;
	float speed   = 1.0f;
	bool  looping = true;
	bool  playing = true;

	int lastSampledTracks = 0;

	void clear() {
		_tracks.clear();
		_name.clear();
		_duration               = 0.0f;
		this->time              = 0.0f;
		this->lastSampledTracks = 0;
	}

	void setClip(const AnimationClip &clip) {
		_tracks   = clip.tracks;
		_name     = clip.name;
		_duration = clip.duration;
		if (_duration <= 0.0f) {
			for (const auto &tr : _tracks) {
				if (!tr.times.empty())
					_duration = std::max(_duration, tr.times.back());
			}
		}
		this->time              = 0.0f;
		this->lastSampledTracks = 0;
	}

	void setClip(const AnimationClip *clip) {
		if (!clip) {
			this->clear();
			return;
		}
		this->setClip(*clip);
	}

	const std::string &clipName() const {
		return _name;
	}
	float duration() const {
		return _duration;
	}
	int trackCount() const {
		return static_cast<int>(_tracks.size());
	}

	void play() {
		this->playing = true;
	}
	void pause() {
		this->playing = false;
	}
	void stop() {
		this->playing = false;
		this->time    = 0.0f;
	}

	void evaluate(float t) {
		this->time = t;
		sampleAll();
	}

	void update(float deltaSeconds);

  private:
	std::vector<AnimationTrack> _tracks;
	std::string                 _name;
	float                       _duration = 0.0f;

	void        sampleAll();
	static void sampleTrack(const AnimationTrack &track, float t);
	static void findKey(const std::vector<float> &times, float t, int &i0, int &i1, float &alpha);
};

} // namespace bl
