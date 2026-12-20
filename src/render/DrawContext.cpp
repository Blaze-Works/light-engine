#include <gl/ShaderPrograms.hpp>
#include <gl/glad.h>
#include <render/DrawContext.hpp>
#include <text/TextRenderer.hpp>
#include <util/Logger.hpp>
#include <util/PathUtil.hpp>
#include <util/math/MathUtils.hpp>

#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <cmath>
#include <memory>
#include <string>

namespace bl {

DrawContext::DrawContext(Window *window)
    : _debugTest(0), _layer(0), _lineWidth(1), _window(window), _path() {
}

void DrawContext::init() {
	GLuint vao;
	glGenVertexArrays(1, &vao);
	_vao = vao;

	GLuint textureVao;
	glGenVertexArrays(1, &textureVao);
	_textureVao = textureVao;

	GLuint vbo;
	glGenBuffers(1, &vbo);
	_vbo = vbo;

	this->setupShaderProgram();
}

void DrawContext::beginPath() {
	_path = ShapePath();
}

ShapePath DrawContext::moveTo(float x, float y) {
	return _path.moveTo(x, y);
}

ShapePath DrawContext::lineTo(float x, float y) {
	return _path.lineTo(x, y);
}

void DrawContext::endPath() {
	_path.endPath();
}

Window *DrawContext::window() {
	return _window;
}

void DrawContext::stroke(int r, int g, int b, int a) {
	_shader->bind();
	_shader->setUniform("uColor", (float)r / 255, (float)g / 255, (float)b / 255, (float)a / 255);
	glBindVertexArray(_vao);
	glBindBuffer(GL_ARRAY_BUFFER, _vbo);

	glBufferData(GL_ARRAY_BUFFER, _path.getBufferSize(), _path.vertexData(), GL_STREAM_DRAW);
	glDrawArrays(GL_LINE_LOOP, 0, _path.getVertexCount());

	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);

	this->endPath();
	_shader->unbind();
}

void DrawContext::fill(int r, int g, int b, int a) {
	_shader->bind();
	_shader->setUniform("uColor", (float)r / 255, (float)g / 255, (float)b / 255, (float)a / 255);

	glEnable(GL_BLEND);
	glDepthFunc(GL_LEQUAL);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	glBindVertexArray(_vao);
	glBindBuffer(GL_ARRAY_BUFFER, _vbo);

	glBufferData(GL_ARRAY_BUFFER, _path.getBufferSize(), _path.vertexData(), GL_STREAM_DRAW);
	glDrawArrays(GL_TRIANGLE_FAN, 0, _path.getVertexCount());

	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);

	this->endPath();
	_shader->unbind();
}

float DrawContext::lineWidth() {
	return _lineWidth;
}

int DrawContext::layer() {
	return _layer;
}

void DrawContext::lineWidth(float lineWidth) {
	_lineWidth = lineWidth;
	glLineWidth(_lineWidth);
}

void DrawContext::layer(int layer) {
	_layer = layer;
	float depth = 1.0f - (_layer * 0.1f);
	glDepthRange(depth, depth);
}

void DrawContext::setTransparent(bool transparent) {
	if (transparent)
		glDepthMask(GL_FALSE);
	else
		glDepthMask(GL_TRUE);
}

void DrawContext::loadFont(const std::string &path, int size, bool antiAlias) {
	this->setTextRenderer(std::make_unique<TextRenderer>(path, size, antiAlias));
}

void DrawContext::loadDebugFont(const std::string &path, int size, bool antiAlias) {
	this->setDebugTextRenderer(std::make_unique<TextRenderer>(path, size, antiAlias));
}

void DrawContext::setTextRenderer(std::shared_ptr<TextRenderer> textRenderer) {
	this->textRenderer = std::move(textRenderer);
}

void DrawContext::setDebugTextRenderer(std::shared_ptr<TextRenderer> debugTextRenderer) {
	this->debugTextRenderer = std::move(debugTextRenderer);
}

void DrawContext::drawHorizontalLine(float x1, float x2, float y, int r, int g, int b, int a) {
	this->drawLine(x1, x2, y, y, r, g, b, a);
}

void DrawContext::drawVerticalLine(float x, float y1, float y2, int r, int g, int b, int a) {
	this->drawLine(x, x, y1, y2, r, g, b, a);
}

void DrawContext::drawLine(float x1, float x2, float y1, float y2, int r, int g, int b, int a) {
	this->beginPath();
	this->moveTo(x1, y1);
	this->lineTo(x2, y2);
	this->stroke(r, g, b, a);
}

void DrawContext::drawTextureRegion(Texture &texture, float x, float y, int regX, int regY, int regWidth, int regHeight, int r, int g, int b, int a, bool flipped) {
	float x2 = x + regWidth;
	float y2 = y + regHeight;

	float s1 = (float)regX / texture.width();
	float t1 = (float)regY / texture.height();
	float s2 = (float)(regX + regWidth) / texture.width();
	float t2 = (float)(regY + regHeight) / texture.height();

	if (flipped)
		this->drawTextureRegion(texture, x, y, x2, y2, s1, t1, s2, t2, r, g, b, a);
	else
		this->drawTextureRegion(texture, x, y, x2, y2, s1, (1.0f - t2), s2, (1.0f - t1), r, g, b, a);
}

void DrawContext::drawTextureRegion(Texture &texture, float x1, float y1, float x2, float y2, float s1, float t1, float s2, float t2, int r, int g, int b, int a) {
	float vertices[24] = {
	    x1,
	    y1,
	    s1,
	    t2,
	    x1,
	    y2,
	    s1,
	    t1,
	    x2,
	    y2,
	    s2,
	    t1,

	    x2,
	    y2,
	    s2,
	    t1,
	    x2,
	    y1,
	    s2,
	    t2,
	    x1,
	    y1,
	    s1,
	    t2,
	};

	this->drawTextureBatch(texture, vertices, 24, r, g, b, a);
}

void DrawContext::drawTextureBatch(Texture &texture, const std::vector<float> &vertices, int argb) {
	this->drawTextureBatch(texture, vertices.data(), vertices.size(), argb);
}

void DrawContext::drawTextureBatch(Texture &texture, const std::vector<float> &vertices, int r, int g, int b, int a) {
	this->drawTextureBatch(texture, vertices.data(), vertices.size(), r, g, b, a);
}

void DrawContext::drawTextureBatch(Texture &texture, const float *vertices, size_t count, int r, int g, int b, int a) {
	if (count == 0)
		return;

	if (_solidBatchActive)
		this->flushSolidBatch();

	if (_textureBatchTextureId != texture.id ||
	    _textureBatchR != r ||
	    _textureBatchG != g ||
	    _textureBatchB != b ||
	    _textureBatchA != a) {
		this->flushTextureBatch();
		_textureBatchTextureId = texture.id;
		_textureBatchR         = r;
		_textureBatchG         = g;
		_textureBatchB         = b;
		_textureBatchA         = a;
	}

	const size_t maxVertices = 4 * 6 * 2048;
	if (_textureVertices.size() + count > maxVertices) {
		this->flushTextureBatch();
		_textureBatchTextureId = texture.id;
		_textureBatchR         = r;
		_textureBatchG         = g;
		_textureBatchB         = b;
		_textureBatchA         = a;
	}

	_textureVertices.insert(_textureVertices.end(), vertices, vertices + count);
}

void DrawContext::flushTextureBatch() {
	if (_textureVertices.empty() || _textureBatchTextureId == 0) {
		_textureVertices.clear();
		_textureBatchTextureId = 0;
		return;
	}

	_textureShader->bind();
	_textureShader->setUniform("uColor", (float)_textureBatchR / 255.0f, (float)_textureBatchG / 255.0f, (float)_textureBatchB / 255.0f, (float)_textureBatchA / 255.0f);
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, _textureBatchTextureId);

	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	glBindVertexArray(_textureVao);
	glBindBuffer(GL_ARRAY_BUFFER, _vbo);
	glBufferData(GL_ARRAY_BUFFER, _textureVertices.size() * sizeof(float), _textureVertices.data(), GL_DYNAMIC_DRAW);

	GLsizei totalVertices = static_cast<GLsizei>(_textureVertices.size() / 4);
	glDrawArrays(GL_TRIANGLES, 0, totalVertices);

	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);
	glBindTexture(GL_TEXTURE_2D, 0);
	_textureShader->unbind();

	_textureVertices.clear();
	_textureBatchTextureId = 0;
}

void DrawContext::drawSolidBatch(const float *vertices, size_t count, int r, int g, int b, int a) {
	if (count == 0)
		return;
	if (_textureBatchTextureId != 0)
		this->flushTextureBatch();

	if (!_solidBatchActive ||
	    _solidBatchR != r ||
	    _solidBatchG != g ||
	    _solidBatchB != b ||
	    _solidBatchA != a) {
		this->flushSolidBatch();
		_solidBatchR      = r;
		_solidBatchG      = g;
		_solidBatchB      = b;
		_solidBatchA      = a;
		_solidBatchActive = true;
	}

	const size_t maxFloats = 2 * 6 * 2048;
	if (_solidVertices.size() + count > maxFloats) {
		this->flushSolidBatch();
		_solidBatchR      = r;
		_solidBatchG      = g;
		_solidBatchB      = b;
		_solidBatchA      = a;
		_solidBatchActive = true;
	}

	_solidVertices.insert(_solidVertices.end(), vertices, vertices + count);
}

void DrawContext::flushSolidBatch() {
	if (_solidVertices.empty() || !_solidBatchActive) {
		_solidVertices.clear();
		_solidBatchActive = false;
		return;
	}

	_shader->bind();
	_shader->setUniform("uColor",
	                         (float)_solidBatchR / 255.0f,
	                         (float)_solidBatchG / 255.0f,
	                         (float)_solidBatchB / 255.0f,
	                         (float)_solidBatchA / 255.0f);

	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	glBindVertexArray(_vao);
	glBindBuffer(GL_ARRAY_BUFFER, _vbo);
	glBufferData(GL_ARRAY_BUFFER, _solidVertices.size() * sizeof(float), _solidVertices.data(), GL_DYNAMIC_DRAW);

	GLsizei totalVertices = static_cast<GLsizei>(_solidVertices.size() / 2);
	glDrawArrays(GL_TRIANGLES, 0, totalVertices);

	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);
	_shader->unbind();

	_solidVertices.clear();
	_solidBatchActive = false;
}

void DrawContext::flushAllBatches() {
	this->flushSolidBatch();
	this->flushTextureBatch();
}

void DrawContext::drawTexture(Texture &texture, float x, float y, float u0, float v0, float u1, float v1, int r, int g, int b, int a) {
	this->drawTexture(texture, x, y, texture.width(), texture.height(), u0, v0, u1, v1, r, g, b, a);
}

void DrawContext::drawTexture(Texture &texture, float x, float y, float width, float height, float u0, float v0, float u1, float v1, int r, int g, int b, int a) {
	float buffer[24] = {
	    x,
	    y,
	    u0,
	    v1,
	    x,
	    y + height,
	    u0,
	    v0,
	    x + width,
	    y + height,
	    u1,
	    v0,

	    x + width,
	    y + height,
	    u1,
	    v0,
	    x + width,
	    y,
	    u1,
	    v1,
	    x,
	    y,
	    u0,
	    v1,
	};

	this->drawTextureBatch(texture, buffer, 24, r, g, b, a);
}

void DrawContext::drawQuadWithBorder(float x, float y, float width, float height, int r, int g, int b, int a, float spacing, float stroke, int rStroke, int gStroke, int bStroke, int aStroke) {
	this->drawQuad(x, y, width, height, r, g, b, a);
	this->drawBorder(x, y, width, height, rStroke, gStroke, bStroke, aStroke, spacing, stroke);
}

void DrawContext::drawQuad(float x, float y, float width, float height, int r, int g, int b, int a) {
	this->beginPath();
	this->moveTo(x, y);
	this->lineTo(x, y + height);
	this->lineTo(x + width, y + height);
	this->lineTo(x + width, y);
	this->lineTo(x, y);
	this->fill(r, g, b, a);
}

void DrawContext::drawBorder(float x, float y, float width, float height, int r, int g, int b, int a, float spacing, float stroke) {
	float hStroke = stroke / 2;
	float x1      = x - spacing - hStroke;
	float x2      = x + width + spacing + hStroke;
	float y1      = y - spacing - hStroke;
	float y2      = y + height + spacing + hStroke;

	this->lineWidth(stroke);
	this->drawHorizontalLine(x1, x2, y1, r, g, b, a);
	this->drawHorizontalLine(x1, x2, y2, r, g, b, a);
	this->drawVerticalLine(x1, y1, y2, r, g, b, a);
	this->drawVerticalLine(x2, y1, y2, r, g, b, a);
}

void DrawContext::drawCircleWithBorder(float cx, float cy, float radius, int segments, int r, int g, int b, int a, bool fill, float spacing, float stroke, int rStroke, int gStroke, int bStroke, int aStroke) {
	this->lineWidth(stroke);
	this->drawCircle(cx, cy, radius + spacing, segments, rStroke, gStroke, bStroke, aStroke, false);
	this->drawCircle(cx, cy, radius, segments, r, g, b, a, fill);
}

void DrawContext::drawCircle(float cx, float cy, float radius, int segments, int r, int g, int b, int a, bool fill) {
	_shader->bind();
	_shader->setUniform("uColor", (float)r / 255, (float)g / 255, (float)b / 255, (float)a / 255);

	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	glBindVertexArray(_vao);
	glBindBuffer(GL_ARRAY_BUFFER, _vbo);

	this->beginPath();
	if (fill)
		this->moveTo(cx, cy);

	for (int i = 0; i <= segments; i++) {
		float angle = 2.0f * PI * float(segments - i) / float(segments);
		float px    = cx + std::cos(angle) * radius;
		float py    = cy + std::sin(angle) * radius;
		this->lineTo(px, py);
	}

	glBufferData(GL_ARRAY_BUFFER, _path.getBufferSize(), _path.vertexData(), GL_STATIC_DRAW);

	if (fill)
		glDrawArrays(GL_TRIANGLE_FAN, 0, _path.getVertexCount());
	else
		glDrawArrays(GL_LINE_LOOP, 0, _path.getVertexCount());

	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);

	this->endPath();
	_shader->unbind();
}

void DrawContext::drawText(float x, float y, const std::string &text, int r, int g, int b, int a) {
	if (text.empty())
		return;
	this->textRenderer->drawText(this, text, x, y, r, g, b, a);
}

void DrawContext::drawCenteredText(float x, float y, const std::string &text, int r, int g, int b, int a) {
	this->drawText(x - (float)this->textRenderer->width(text) / 2, y, text, r, g, b, a);
}

void DrawContext::drawTextWithShadow(float x, float y, const std::string &text, int r, int g, int b, int a) {
	if (text.empty())
		return;
	this->textRenderer->drawText(this, text, x, y, r, g, b, a, true);
}

void DrawContext::drawCenteredTextWithShadow(float x, float y, const std::string &text, int r, int g, int b, int a) {
	if (text.empty())
		return;
	this->textRenderer->drawText(this, text, x - (float)this->textRenderer->width(text) / 2, y, r, g, b, a, true);
}

float DrawContext::getTextWidth(std::string text) {
	return this->textRenderer->width(text);
}

float DrawContext::getTextHeight(std::string text) {
	return this->textRenderer->height(text);
}

void DrawContext::drawDebugText(float x, float y, const std::string &text, int r, int g, int b, int a) {
	if (text.empty())
		return;
	this->debugTextRenderer->drawText(this, text, x, y, r, g, b, a);
}

void DrawContext::drawCenteredDebugText(float x, float y, const std::string &text, int r, int g, int b, int a) {
	this->drawDebugText(x - (float)this->debugTextRenderer->width(text) / 2, y, text, r, g, b, a);
}

void DrawContext::drawDebugTextWithShadow(float x, float y, const std::string &text, int r, int g, int b, int a) {
	if (text.empty())
		return;
	this->debugTextRenderer->drawText(this, text, x, y, r, g, b, a, true);
}

void DrawContext::drawCenteredDebugTextWithShadow(float x, float y, const std::string &text, int r, int g, int b, int a) {
	if (text.empty())
		return;
	this->debugTextRenderer->drawText(this, text, x - (float)this->debugTextRenderer->width(text) / 2, y, r, g, b, a, true);
}

float DrawContext::getDebugTextWidth(std::string text) {
	return this->debugTextRenderer->width(text);
}

float DrawContext::getDebugTextHeight(std::string text) {
	return this->debugTextRenderer->height(text);
}

void DrawContext::specifyTextureAttributes() {
	_textureShader->enableVertexAttribute(0);
	_textureShader->pointVertexAttribute(0, 2, 4 * sizeof(float), (void *)0);

	_textureShader->enableVertexAttribute(1);
	_textureShader->pointVertexAttribute(1, 2, 4 * sizeof(float), (void *)(2 * sizeof(float)));
}

void DrawContext::specifyVertexAttributes() {
	_shader->enableVertexAttribute(0);
	_shader->pointVertexAttribute(0, 2, 2 * sizeof(float), 0);
}

void DrawContext::setupShaderProgram() {
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	_shader        = ShaderPrograms::POSITION;
	_textureShader = ShaderPrograms::POSITION_TEX;

	glBindBuffer(GL_ARRAY_BUFFER, _vbo);

	glBindVertexArray(_vao);
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void *)0);
	glBindVertexArray(0);

	glBindVertexArray(_textureVao);
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void *)0);
	glEnableVertexAttribArray(1);
	glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void *)(2 * sizeof(float)));
	glBindVertexArray(0);

	int width, height;
	glfwGetFramebufferSize(_window->handle(), &width, &height);
	glm::mat4 proj = glm::ortho(0.f, static_cast<float>(width), static_cast<float>(height), 0.0f, -1.0f, 1.0f);

	if (_shader) {
		_shader->bind();
		_shader->setUniform("uProjection", proj);
		_shader->unbind();
	}

	if (_textureShader) {
		_textureShader->bind();
		_textureShader->setUniform("uProjection", proj);
		_textureShader->setUniform("uTexture", 0);
		_textureShader->unbind();
	}

	glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void DrawContext::setProjection(int width, int height) {
	glm::mat4 proj = glm::ortho(0.0f, static_cast<float>(width), static_cast<float>(height), 0.0f, -1.0f, 1.0f);

	_shader->bind();
	_shader->setUniform("uProjection", proj);
	_shader->unbind();

	_textureShader->bind();
	_textureShader->setUniform("uProjection", proj);
	_textureShader->unbind();
}

} // namespace bl
