#pragma once

#include <gl/ShaderProgram.hpp>
#include <gl/glad.h>

#include <memory>

namespace bl {

class Framebuffer {
  public:
	GLuint fbo;
	GLuint tex;
	GLuint rbo;
	GLuint blitVao;
	GLuint blitVbo;

	Framebuffer(int w, int h, bool usedepth);
	~Framebuffer() = default;

	void   initFbo(int width, int height);
	void   beginWrite(bool setViewport);
	void   endWrite();
	void   terminate();
	GLuint getTexture() {
		return tex;
	}
	int width() {
		return _w;
	}
	int height() {
		return _h;
	}
	bool isValid() {
		return _valid;
	}
	void setShader(std::shared_ptr<ShaderProgram> shader);
	void clear();
	void resize(int width, int height);
	void checkFramebufferStatus();
	void drawFramebufferToScreen();

  private:
	int                            _w;
	int                            _h;
	bool                           _valid;
	bool                           _useDepth;
	std::shared_ptr<ShaderProgram> _blitShader;
};

} // namespace bl
