#include <color/Argb.hpp>
#include <render/ShapePath.hpp>

#include <cmath>

namespace bl {

ShapePath::ShapePath(VertexType t)
    : _type(t), _currentX(0), _currentY(0) {
}

ShapePath ShapePath::moveTo(float x, float y) {
	_vertices.push_back(x);
	_vertices.push_back(y);
	_currentX = x;
	_currentY = y;
	return *this;
}

ShapePath ShapePath::lineTo(float x, float y) {
	_vertices.push_back(x);
	_vertices.push_back(y);
	_currentX = x;
	_currentY = y;
	return *this;
}

ShapePath ShapePath::quadTo(float cx, float cy, float x, float y, int segments) {
	for (int i = 1; i <= segments; i++) {
		float t  = i / (float)segments;
		float xt = (1 - t) * (1 - t) * _currentX + 2 * (1 - t) * t * cx + t * t * x;
		float yt = (1 - t) * (1 - t) * _currentY + 2 * (1 - t) * t * cy + t * t * y;
		this->put(xt).put(yt);
	}
	_currentX = x;
	_currentY = y;

	return *this;
}

ShapePath ShapePath::cubicTo(float cx1, float cy1, float cx2, float cy2, float x, float y, int segments) {
	for (int i = 1; i <= segments; i++) {
		float t  = i / (float)segments;
		float xt = (float)(std::pow(1 - t, 3) * _currentX + 3 * std::pow(1 - t, 2) * t * cx1 + 3 * (1 - t) * t * t * cx2 + t * t * t * x);
		float yt = (float)(std::pow(1 - t, 3) * _currentY + 3 * std::pow(1 - t, 2) * t * cy1 + 3 * (1 - t) * t * t * cy2 + t * t * t * y);
		this->put(xt).put(yt);
	}
	_currentX = x;
	_currentY = y;

	return *this;
}

ShapePath ShapePath::arc(float cx, float cy, float radius, float startAngle, float endAngle, int segments) {
	for (int i = 0; i <= segments; i++) {
		float theta = startAngle + i * (endAngle - startAngle) / segments;
		float x     = cx + (float)std::cos(theta) * radius;
		float y     = cy + (float)std::sin(theta) * radius;
		this->put(x).put(y);
	}
	_currentX = _vertices[this->getVertexCount() - this->getVertexSize() - 1];
	_currentY = _vertices[this->getVertexCount() - this->getVertexSize()];

	return *this;
}

ShapePath ShapePath::color(int argb) {
	return this->color(Argb::red(argb), Argb::green(argb), Argb::blue(argb), Argb::alpha(argb));
}

ShapePath ShapePath::color(int r, int g, int b, int a) {
	this->put((float)r / 255).put((float)g / 255).put((float)b / 255).put((float)a / 255);
	return *this;
}

ShapePath ShapePath::put(float i) {
	_vertices.push_back(i);
	return *this;
}

void ShapePath::clear() {
	_vertices.clear();
}

void ShapePath::endPath() {
	_vertices.clear();
}

int ShapePath::getVertexCount() {
	return static_cast<int>(_vertices.size() / this->getVertexSize());
}

int ShapePath::getVertexSize() {
	switch (_type) {
	case (VertexType::POS_TEX_COLOR):
		return 8;
	case (VertexType::POS_TEX):
		return 4;
	case (VertexType::POS):
		return 2;
	default:
		return 0;
	}
}

int ShapePath::getBufferSize() {
	return _vertices.size() * sizeof(float);
}

std::vector<float> ShapePath::getVertices() {
	return _vertices;
}

const float *ShapePath::vertexData() {
	return _vertices.data();
}

} // namespace bl
