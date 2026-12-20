#pragma once

#include <color/Color.hpp>
#include <texture/Texture.hpp>

#include <map>
#include <memory>
#include <string>

#include <ft2build.h>
#include FT_FREETYPE_H

namespace bl {

struct Glyph {
	int   width;
	int   height;
	int   textureX;
	int   textureY;
	int   textureLeft;
	int   textureTop;
	float advanceX;
};

class DrawContext;

class TextRenderer {
  public:
	TextRenderer(const std::string &fontPath, int size, bool antiAlias);
	~TextRenderer() = default;
	Texture                  createFontTexture(FT_Face face, bool antiAlias);
	int                      width(const std::string &text);
	int                      height(const std::string &text);
	std::shared_ptr<Texture> texture();
	void                     drawText(DrawContext *context, const std::string &text, float x, float y, int r, int g, int b, int a);
	void                     drawText(DrawContext *context, const std::string &text, float x, float y, int r, int g, int b, int a, bool hasShadow);
	void                     drawText(DrawContext *context, const std::string &text, float x, float y, int argb, bool hasShadow = false) {
        this->drawText(context, text, x, y, Argb::red(argb), Argb::green(argb), Argb::blue(argb), Argb::alpha(argb), hasShadow);
	}
	void drawText(DrawContext *context, const std::string &text, float x, float y, Color color, bool hasShadow = false) {
		this->drawText(context, text, x, y, color.red(), color.green(), color.blue(), color.alpha(), hasShadow);
	}

  private:
	int                      _fontHeight;
	int                      _maxAscent;
	std::map<char, Glyph>    _glyphs;
	std::shared_ptr<Texture> _texture;
	void                     drawTextInternal(DrawContext *context, std::string &text, float x, float y, int r, int g, int b, int a);
};

} // namespace bl
