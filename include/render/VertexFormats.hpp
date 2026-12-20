#pragma once

namespace bl {

class VertexFormat;

struct VertexFormats {
	static VertexFormat POSITION;
	static VertexFormat POSITION_TEXTURE;
	static VertexFormat POSITION_COLOR;
	static VertexFormat POSITION_TEXTURE_COLOR;
	static VertexFormat LINES;
};

} // namespace bl