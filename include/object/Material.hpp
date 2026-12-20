#pragma once

#include <color/Color.hpp>
#include <texture/Texture.hpp>

#include <glm/glm.hpp>
#include <memory>
#include <string>

namespace bl {

struct Material {
	std::string name;
	glm::vec4   color{1.0f};
	float       opacity     = 1.0f;
	bool        transparent = false;
	bool        depthTest   = true;
	bool        depthWrite  = true;
	bool        wireframe   = false;
	int         side        = 0;

	std::shared_ptr<Texture> map;

	Material() = default;
	explicit Material(const glm::vec4 &color)
	    : color(color) {
	}
	explicit Material(Color &color)
	    : color(color.color() / 255.0f) {
	}
	explicit Material(int argb) {
		Color color(argb);
		this->color   = color.color() / 255.0f;
		this->opacity = color.alpha() / 255.0f;
	}
};

} // namespace bl
