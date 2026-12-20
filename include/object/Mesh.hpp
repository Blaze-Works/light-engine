#pragma once

#include <object/BufferGeometry.hpp>
#include <object/Material.hpp>
#include <object/Skin.hpp>

#include <gl/glad.h>
#include <memory>
#include <vector>

namespace bl {

class Mesh : public Object3D {
  public:
	std::shared_ptr<BufferGeometry> geometry;
	std::shared_ptr<Material>       material;
	std::shared_ptr<Skin>           skin;

	std::vector<float> morphTargetInfluences;

	Mesh() = default;
	Mesh(std::shared_ptr<BufferGeometry> geometry, std::shared_ptr<Material> material);
	~Mesh() override;

	Mesh(const Mesh &)            = delete;
	Mesh &operator=(const Mesh &) = delete;

	void upload();
	void updateMorphTargets();
	void draw() const;
	void dispose();

	bool isUploaded() const {
		return _uploaded;
	}
	bool isSkinned() const {
		return skin != nullptr && _hasJoints && _hasWeights;
	}
	bool hasJointAttrs() const {
		return _hasJoints;
	}
	bool hasWeightAttrss() const {
		return _hasWeights;
	}
	bool hasMorphTargets() const;

	void setMorphInfluences(const std::vector<float> &influences);
	void setMorphInfluence(size_t index, float value);

	BoundingSphere getWorldBoundingSphere() const;
	BoundingBox    getWorldBoundingBox() const;

  protected:
	BoundingBox computeLocalBoundingBox() const override;

  private:
	GLuint  _vao              = 0;
	GLuint  _vboPosition      = 0;
	GLuint  _vboNormal        = 0;
	GLuint  _vboUv            = 0;
	GLuint  _vboJoints        = 0;
	GLuint  _vboWeights       = 0;
	GLuint  _ebo              = 0;
	GLsizei _indexCount       = 0;
	GLsizei _vertexCount      = 0;
	bool    _hasIndex         = false;
	bool    _hasNormal        = false;
	bool    _hasUv            = false;
	bool    _hasJoints        = false;
	bool    _hasWeights       = false;
	bool    _uploaded         = false;
	bool    _morphNeedsUpdate = true;

	std::vector<float> _basePosition;
	std::vector<float> _baseNormal;
	bool               _morphBaseCached = false;

	void createBuffers();
	void destroyBuffers();
	void cacheMorphBase();
	void uploadPositionNormal(const std::vector<float> &pos, const std::vector<float> *normal);
};

} // namespace bl
