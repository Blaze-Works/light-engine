#include <gl/ShaderLoader.hpp>
#include <render/AntiAliasing.hpp>
#include <util/PathUtil.hpp>

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace bl {

namespace {

GLuint createColorTex(int w, int h) {
	GLuint tex = 0;
	glGenTextures(1, &tex);
	glBindTexture(GL_TEXTURE_2D, tex);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glBindTexture(GL_TEXTURE_2D, 0);
	return tex;
}

GLuint createDepthTex(int w, int h) {
	GLuint tex = 0;
	glGenTextures(1, &tex);
	glBindTexture(GL_TEXTURE_2D, tex);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, w, h, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glBindTexture(GL_TEXTURE_2D, 0);
	return tex;
}

void checkFbo(const char *label) {
	GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
	if (status != GL_FRAMEBUFFER_COMPLETE) {
		throw std::runtime_error(std::string("AntiAliasing FBO incomplete (") + label + "): " +
		                         std::to_string(status));
	}
}

} // namespace

AntiAliasing::~AntiAliasing() {
	destroyTargets();
	if (_quadVao) {
		glDeleteVertexArrays(1, &_quadVao);
		_quadVao = 0;
	}
}

int AntiAliasing::clampSamples(int samples) {
	GLint maxSamples = 4;
	glGetIntegerv(GL_MAX_SAMPLES, &maxSamples);
	if (maxSamples < 1)
		maxSamples = 1;
	samples = std::max(1, samples);
	// Prefer power-of-two common values
	if (samples >= 8 && maxSamples >= 8)
		return 8;
	if (samples >= 4 && maxSamples >= 4)
		return 4;
	if (samples >= 2 && maxSamples >= 2)
		return 2;
	return 1;
}

void AntiAliasing::setMode(AAMode mode) {
	if (_mode == mode)
		return;
	_mode       = mode;
	_hasHistory = false;
	if (_width > 0 && _height > 0) {
		destroyTargets();
		if (_mode != AAMode::None)
			createTargets();
	}
}

void AntiAliasing::setMSAASamples(int samples) {
	int s = clampSamples(samples);
	if (s == _msaaSamples)
		return;
	_msaaSamples = s;
	if (_mode == AAMode::MSAA || _mode == AAMode::MSAA_FXAA) {
		if (_width > 0 && _height > 0) {
			destroyTargets();
			createTargets();
		}
	}
}

void AntiAliasing::resize(int width, int height) {
	if (width <= 0 || height <= 0)
		return;
	if (width == _width && height == _height)
		return;
	_width      = width;
	_height     = height;
	_hasHistory = false;
	destroyTargets();
	if (_mode != AAMode::None)
		createTargets();
}

void AntiAliasing::destroyTargets() {
	auto delFbo = [](GLuint &id) {
		if (id) {
			glDeleteFramebuffers(1, &id);
			id = 0;
		}
	};
	auto delRbo = [](GLuint &id) {
		if (id) {
			glDeleteRenderbuffers(1, &id);
			id = 0;
		}
	};
	auto delTex = [](GLuint &id) {
		if (id) {
			glDeleteTextures(1, &id);
			id = 0;
		}
	};

	delFbo(_msaaFbo);
	delRbo(_msaaColorRbo);
	delRbo(_msaaDepthRbo);
	delFbo(_sceneFbo);
	delTex(_sceneColor);
	delTex(_sceneDepth);
	delTex(_historyTex);
	delFbo(_taaFbo);
	delTex(_taaColor);
	_outputColor = 0;
}

void AntiAliasing::createTargets() {
	if (_width <= 0 || _height <= 0)
		return;

	const bool needMsaa = (_mode == AAMode::MSAA || _mode == AAMode::MSAA_FXAA) && _msaaSamples > 1;
	// Scene color/depth for post paths + MSAA resolve target
	const bool needScene =
	    _mode == AAMode::FXAA || _mode == AAMode::TAA || _mode == AAMode::MSAA_FXAA || _mode == AAMode::MSAA;

	if (needMsaa) {
		glGenFramebuffers(1, &_msaaFbo);
		glBindFramebuffer(GL_FRAMEBUFFER, _msaaFbo);

		glGenRenderbuffers(1, &_msaaColorRbo);
		glBindRenderbuffer(GL_RENDERBUFFER, _msaaColorRbo);
		glRenderbufferStorageMultisample(GL_RENDERBUFFER, _msaaSamples, GL_RGBA8, _width, _height);
		glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, _msaaColorRbo);

		glGenRenderbuffers(1, &_msaaDepthRbo);
		glBindRenderbuffer(GL_RENDERBUFFER, _msaaDepthRbo);
		glRenderbufferStorageMultisample(GL_RENDERBUFFER, _msaaSamples, GL_DEPTH_COMPONENT24, _width, _height);
		glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, _msaaDepthRbo);

		checkFbo("msaa");
		glBindFramebuffer(GL_FRAMEBUFFER, 0);
	}

	if (needScene) {
		_sceneColor = createColorTex(_width, _height);
		_sceneDepth = createDepthTex(_width, _height);

		glGenFramebuffers(1, &_sceneFbo);
		glBindFramebuffer(GL_FRAMEBUFFER, _sceneFbo);
		glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, _sceneColor, 0);
		glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, _sceneDepth, 0);
		checkFbo("scene");
		glBindFramebuffer(GL_FRAMEBUFFER, 0);
	}

	if (_mode == AAMode::TAA) {
		_historyTex = createColorTex(_width, _height);
		_taaColor   = createColorTex(_width, _height);
		glGenFramebuffers(1, &_taaFbo);
		glBindFramebuffer(GL_FRAMEBUFFER, _taaFbo);
		glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, _taaColor, 0);
		checkFbo("taa");
		glBindFramebuffer(GL_FRAMEBUFFER, 0);
	}
}

void AntiAliasing::ensureShaders() {
	if (!_fxaaShader) {
		_fxaaShader = std::make_unique<ShaderProgram>(ShaderLoader::getShaderById("fxaa"));
	}
	if (!_taaShader) {
		_taaShader = std::make_unique<ShaderProgram>(ShaderLoader::getShaderById("taa"));
	}
	if (!_blitShader) {
		_blitShader = std::make_unique<ShaderProgram>(ShaderLoader::getShaderById("blit"));
	}
}

void AntiAliasing::ensureQuad() {
	if (_quadVao)
		return;
	glGenVertexArrays(1, &_quadVao);
}

void AntiAliasing::drawFullscreen() {
	ensureQuad();
	glBindVertexArray(_quadVao);
	glDrawArrays(GL_TRIANGLES, 0, 3);
	glBindVertexArray(0);
}

glm::vec2 AntiAliasing::haltonJitter(int index, int width, int height) {
	// Halton sequence base 2 / 3
	auto radicalInverse = [](int n, int base) {
		float result = 0.0f;
		float f      = 1.0f / float(base);
		while (n > 0) {
			result += f * float(n % base);
			n /= base;
			f /= float(base);
		}
		return result;
	};
	int   i  = (index % 16) + 1;
	float hx = radicalInverse(i, 2);
	float hy = radicalInverse(i, 3);
	// Map to pixel offsets in NDC
	return glm::vec2((hx - 0.5f) * 2.0f / float(width),
	                 (hy - 0.5f) * 2.0f / float(height));
}

void AntiAliasing::begin(Camera *camera) {
	if (_mode == AAMode::None || _width <= 0)
		return;
	if (!_sceneFbo && !_msaaFbo)
		createTargets();

	_activeCamera      = camera;
	const bool useMsaa = (_mode == AAMode::MSAA || _mode == AAMode::MSAA_FXAA) && _msaaFbo;

	if (_mode == AAMode::TAA && camera) {
		_savedProjection = camera->projectionMatrix;
		glm::vec2 jitter = haltonJitter(_frameIndex, _width, _height);

		camera->projectionMatrix[2][0] += jitter.x;
		camera->projectionMatrix[2][1] += jitter.y;
		camera->projectionMatrixInverse = glm::inverse(camera->projectionMatrix);
		_frameIndex++;
	}

	GLuint target = useMsaa ? _msaaFbo : _sceneFbo;
	glBindFramebuffer(GL_FRAMEBUFFER, target);
	glViewport(0, 0, _width, _height);
	glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	glEnable(GL_DEPTH_TEST);
}

void AntiAliasing::resolveMSAAToScene() {
	if (!_msaaFbo || !_sceneFbo)
		return;
	glBindFramebuffer(GL_READ_FRAMEBUFFER, _msaaFbo);
	glBindFramebuffer(GL_DRAW_FRAMEBUFFER, _sceneFbo);
	glBlitFramebuffer(0, 0, _width, _height,
	                  0, 0, _width, _height,
	                  GL_COLOR_BUFFER_BIT, GL_NEAREST);
	// Depth for TAA path when combined — not used for MSAA_FXAA typically
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void AntiAliasing::runFXAA(GLuint srcColor, GLuint dstFbo, int dstW, int dstH) {
	ensureShaders();
	glBindFramebuffer(GL_FRAMEBUFFER, dstFbo);
	glViewport(0, 0, dstW, dstH);
	glDisable(GL_DEPTH_TEST);
	glDisable(GL_BLEND);

	_fxaaShader->bind();
	_fxaaShader->setUniform("uColor", 0);
	_fxaaShader->setUniform("uTexelSize", glm::vec2(1.0f / float(_width), 1.0f / float(_height)));
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, srcColor);
	drawFullscreen();
	_fxaaShader->unbind();
	glBindTexture(GL_TEXTURE_2D, 0);
}

void AntiAliasing::runTAA(GLuint srcColor, GLuint srcDepth) {
	ensureShaders();
	if (!_activeCamera)
		return;

	glm::mat4 unjitteredVP = _savedProjection * _activeCamera->matrixWorldInverse;
	glm::mat4 invVP        = glm::inverse(unjitteredVP);

	glBindFramebuffer(GL_FRAMEBUFFER, _taaFbo);
	glViewport(0, 0, _width, _height);
	glDisable(GL_DEPTH_TEST);
	glDisable(GL_BLEND);

	_taaShader->bind();
	_taaShader->setUniform("uCurrent", 0);
	_taaShader->setUniform("uHistory", 1);
	_taaShader->setUniform("uDepth", 2);
	_taaShader->setUniform("uInvViewProj", invVP);
	_taaShader->setUniform("uPrevViewProj", _prevViewProj);
	_taaShader->setUniform("uTexelSize", glm::vec2(1.0f / float(_width), 1.0f / float(_height)));
	_taaShader->setUniform("uHistoryWeight", _taaHistoryWeight);
	_taaShader->setUniform("uHasHistory", _hasHistory ? 1 : 0);

	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, srcColor);
	glActiveTexture(GL_TEXTURE1);
	glBindTexture(GL_TEXTURE_2D, _historyTex);
	glActiveTexture(GL_TEXTURE2);
	glBindTexture(GL_TEXTURE_2D, srcDepth);

	drawFullscreen();
	_taaShader->unbind();

	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, 0);

	copyToHistory(_taaColor);
	_prevViewProj = unjitteredVP;
	_hasHistory   = true;
	_outputColor  = _taaColor;
}

void AntiAliasing::copyToHistory(GLuint srcColor) {
	// Blit via shader into historyTex_ using sceneFbo temporarily or dedicated
	// Reuse taaFbo path: bind FBO with history as color attachment
	GLuint tmpFbo = 0;
	glGenFramebuffers(1, &tmpFbo);
	glBindFramebuffer(GL_FRAMEBUFFER, tmpFbo);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, _historyTex, 0);

	ensureShaders();
	glViewport(0, 0, _width, _height);
	glDisable(GL_DEPTH_TEST);
	_blitShader->bind();
	_blitShader->setUniform("uColor", 0);
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, srcColor);
	drawFullscreen();
	_blitShader->unbind();

	glBindFramebuffer(GL_FRAMEBUFFER, 0);
	glDeleteFramebuffers(1, &tmpFbo);
}

void AntiAliasing::blitToDefault(GLuint srcColor, int dstW, int dstH) {
	ensureShaders();
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
	glViewport(0, 0, dstW, dstH);
	glDisable(GL_DEPTH_TEST);
	glDisable(GL_BLEND);
	glClear(GL_COLOR_BUFFER_BIT);

	_blitShader->bind();
	_blitShader->setUniform("uColor", 0);
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, srcColor);
	drawFullscreen();
	_blitShader->unbind();
	glBindTexture(GL_TEXTURE_2D, 0);

	_outputColor = srcColor;
}

void AntiAliasing::end(int dstWidth, int dstHeight, bool presentToScreen) {
	if (_mode == AAMode::None)
		return;

	// Restore camera projection if TAA jittered it
	if (_mode == AAMode::TAA && _activeCamera) {
		_activeCamera->projectionMatrix        = _savedProjection;
		_activeCamera->projectionMatrixInverse = glm::inverse(_savedProjection);
	}

	const bool usedMsaa = (_mode == AAMode::MSAA || _mode == AAMode::MSAA_FXAA) && _msaaFbo;

	switch (_mode) {
	case AAMode::MSAA:
		if (usedMsaa) {
			if (presentToScreen) {
				glBindFramebuffer(GL_READ_FRAMEBUFFER, _msaaFbo);
				glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
				glBlitFramebuffer(0, 0, _width, _height,
				                  0, 0, dstWidth, dstHeight,
				                  GL_COLOR_BUFFER_BIT, GL_LINEAR);
				glBindFramebuffer(GL_FRAMEBUFFER, 0);
			} else if (_sceneFbo) {
				resolveMSAAToScene();
				_outputColor = _sceneColor;
			}
		}
		break;

	case AAMode::FXAA:
		if (presentToScreen) {
			runFXAA(_sceneColor, 0, dstWidth, dstHeight);
		}
		_outputColor = _sceneColor;
		break;

	case AAMode::MSAA_FXAA:
		resolveMSAAToScene();
		if (presentToScreen) {
			runFXAA(_sceneColor, 0, dstWidth, dstHeight);
		}
		_outputColor = _sceneColor;
		break;

	case AAMode::TAA:
		runTAA(_sceneColor, _sceneDepth);
		if (presentToScreen) {
			blitToDefault(_taaColor, dstWidth, dstHeight);
		}
		_outputColor = _taaColor;
		break;

	default:
		break;
	}

	_activeCamera = nullptr;
	glEnable(GL_DEPTH_TEST);
}

void AntiAliasing::presentColorTexture(GLuint colorTex, int srcW, int srcH, int dstW, int dstH) {
	if (!colorTex || srcW < 1 || srcH < 1)
		return;

	// Ensure size matches for texel uniforms
	if (srcW != _width || srcH != _height) {
		resize(srcW, srcH);
	}
	ensureShaders();

	switch (_mode) {
	case AAMode::FXAA:
	case AAMode::MSAA_FXAA:
		runFXAA(colorTex, 0, dstW, dstH);
		_outputColor = colorTex;
		break;
	case AAMode::None:
	case AAMode::MSAA:
	case AAMode::TAA:
	default:
		blitToDefault(colorTex, dstW, dstH);
		break;
	}
	glEnable(GL_DEPTH_TEST);
}

} // namespace bl