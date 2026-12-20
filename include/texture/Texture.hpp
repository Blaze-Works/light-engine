#pragma once
#include <gl/glad.h>

namespace bl {

class Texture {
  public:
	const GLuint id;
	Texture();
	~Texture() = default;
	void bind();
	void unbind();
	void setParameter(int name, int value);
	void uploadData(int width, int height, unsigned char *data);
	void uploadData(int internalFormat, int width, int height, int format, unsigned char *data);
	int  width();
	int  height();
	void width(int width);
	void height(int height);
	void setSize(int width, int height);

  private:
	int _width;
	int _height;
};

} // namespace bl
