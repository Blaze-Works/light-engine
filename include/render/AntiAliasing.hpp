#pragma once

#include <gl/ShaderProgram.hpp>
#include <gl/glad.h>
#include <object/camera/Camera.hpp>

#include <glm/glm.hpp>
#include <memory>

namespace bl {

enum class AAMode {
	None = 0,
	MSAA,
	FXAA,
	TAA,
	MSAA_FXAA
};

class AntiAliasing {
  public:
	AntiAliasing() = default;
	~AntiAliasing();

	AntiAliasing(const AntiAliasing &)            = delete;
	AntiAliasing &operator=(const AntiAliasing &) = delete;

	void   setMode(AAMode mode);
	AAMode mode() const {
		return _mode;
	}
	void setMSAASamples(int samples);
	int  msaaSamples() const {
        return _msaaSamples;
	}
	void setTAAHistoryWeight(float w) {
		_taaHistoryWeight = glm::clamp(w, 0.5f, 0.99f);
	}

	void resize(int width, int height);
	int  width() const {
        return _width;
	}
	int height() const {
		return _height;
	}

	void begin(Camera *camera = nullptr);
	void end(int dstWidth, int dstHeight, bool presentToScreen = true);

	GLuint colorTexture() const {
		return _outputColor;
	}

	bool isEnabled() const {
		return _mode != AAMode::None;
	}
	void presentColorTexture(GLuint colorTex, int srcW, int srcH, int dstW, int dstH);

  private:
	AAMode _mode             = AAMode::None;
	int    _width            = 0;
	int    _height           = 0;
	int    _msaaSamples      = 4;
	float  _taaHistoryWeight = 0.9f;

	GLuint _msaaFbo      = 0;
	GLuint _msaaColorRbo = 0;
	GLuint _msaaDepthRbo = 0;
	GLuint _sceneFbo     = 0;
	GLuint _sceneColor   = 0;
	GLuint _sceneDepth   = 0;
	GLuint _historyTex   = 0;
	GLuint _taaFbo       = 0;
	GLuint _taaColor     = 0;

	glm::mat4 _prevViewProj{1.0f};
	glm::mat4 _savedProjection{1.0f};
	bool      _hasHistory   = false;
	int       _frameIndex   = 0;
	Camera   *_activeCamera = nullptr;

	GLuint _outputColor = 0;
	GLuint _quadVao     = 0;

	std::unique_ptr<ShaderProgram> _fxaaShader;
	std::unique_ptr<ShaderProgram> _taaShader;
	std::unique_ptr<ShaderProgram> _blitShader;

	void destroyTargets();
	void createTargets();
	void ensureShaders();
	void ensureQuad();
	void drawFullscreen();
	void resolveMSAAToScene();
	void runFXAA(GLuint srcColor, GLuint dstFbo, int dstW, int dstH);
	void runTAA(GLuint srcColor, GLuint srcDepth);
	void blitToDefault(GLuint srcColor, int dstW, int dstH);
	void copyToHistory(GLuint srcColor);

	static glm::vec2 haltonJitter(int index, int width, int height);
	static int       clampSamples(int samples);
};

} // namespace bl
