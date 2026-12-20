#include <object/Mesh.hpp>

#include <algorithm>
#include <cmath>
#include <limits>
#include <util/Window.hpp>

namespace bl {

Mesh::Mesh(std::shared_ptr<BufferGeometry> geometry, std::shared_ptr<Material> material)
    : geometry(std::move(geometry)), material(std::move(material)) {
	if (this->geometry) {
		auto it = this->geometry->morphAttributes.find("position");
		if (it != this->geometry->morphAttributes.end())
			this->morphTargetInfluences.assign(it->second.size(), 0.0f);
		this->upload();
		_morphNeedsUpdate = this->hasMorphTargets();
	}
}

Mesh::~Mesh() {
	this->destroyBuffers();
}

void Mesh::createBuffers() {
	if (_vao == 0)
		glGenVertexArrays(1, &_vao);
	if (_vboPosition == 0)
		glGenBuffers(1, &_vboPosition);
	if (_vboNormal == 0)
		glGenBuffers(1, &_vboNormal);
	if (_vboUv == 0)
		glGenBuffers(1, &_vboUv);
	if (_vboJoints == 0)
		glGenBuffers(1, &_vboJoints);
	if (_vboWeights == 0)
		glGenBuffers(1, &_vboWeights);
	if (_ebo == 0)
		glGenBuffers(1, &_ebo);
}

void Mesh::destroyBuffers() {
	if (!Window::isOpenGLContextAlive()) {
		_vao             = 0;
		_vboPosition     = 0;
		_vboNormal       = 0;
		_vboUv           = 0;
		_vboJoints       = 0;
		_vboWeights      = 0;
		_ebo             = 0;
		_uploaded        = false;
		_morphBaseCached = false;
		return;
	}

	if (_vao) {
		glDeleteVertexArrays(1, &_vao);
		_vao = 0;
	}
	if (_vboPosition) {
		glDeleteBuffers(1, &_vboPosition);
		_vboPosition = 0;
	}
	if (_vboNormal) {
		glDeleteBuffers(1, &_vboNormal);
		_vboNormal = 0;
	}
	if (_vboUv) {
		glDeleteBuffers(1, &_vboUv);
		_vboUv = 0;
	}
	if (_vboJoints) {
		glDeleteBuffers(1, &_vboJoints);
		_vboJoints = 0;
	}
	if (_vboWeights) {
		glDeleteBuffers(1, &_vboWeights);
		_vboWeights = 0;
	}
	if (_ebo) {
		glDeleteBuffers(1, &_ebo);
		_ebo = 0;
	}
	_uploaded        = false;
	_morphBaseCached = false;
}

void Mesh::upload() {
	if (!this->geometry)
		return;

	this->createBuffers();
	glBindVertexArray(_vao);

	auto uploadAttr = [](GLuint vbo, const BufferAttribute *attr, GLuint location) -> bool {
		if (!attr || attr->count() <= 0) {
			glDisableVertexAttribArray(location);
			return false;
		}

		glBindBuffer(GL_ARRAY_BUFFER, vbo);
		glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(attr->byteLength()), attr->data(), GL_STATIC_DRAW);
		glEnableVertexAttribArray(location);
		glVertexAttribPointer(location, attr->itemSize, GL_FLOAT, attr->normalized ? GL_TRUE : GL_FALSE, 0, nullptr);

		return true;
	};

	const BufferAttribute *pos = this->geometry->getAttribute("position");
	if (pos && pos->count() > 0) {
		uploadAttr(_vboPosition, pos, 0);
		_vertexCount = static_cast<GLsizei>(pos->count());
	} else {
		_vertexCount = 0;
	}

	const BufferAttribute *normal = this->geometry->getAttribute("normal");
	_hasNormal                    = uploadAttr(_vboNormal, normal, 1);

	const BufferAttribute *uv = this->geometry->getAttribute("uv");
	_hasUv                    = uploadAttr(_vboUv, uv, 2);

	const BufferAttribute *joints = this->geometry->getAttribute("joints");
	_hasJoints                    = uploadAttr(_vboJoints, joints, 3);

	const BufferAttribute *weights = this->geometry->getAttribute("weights");
	_hasWeights                    = uploadAttr(_vboWeights, weights, 4);

	_hasIndex = this->geometry->hasIndex();
	if (_hasIndex) {
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, _ebo);
		glBufferData(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLsizeiptr>(this->geometry->index.size() * sizeof(unsigned int)), this->geometry->index.data(), GL_STATIC_DRAW);
		_indexCount = static_cast<GLsizei>(this->geometry->index.size());
	} else {
		_indexCount = 0;
	}

	glBindVertexArray(0);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
	_uploaded         = true;
	_morphBaseCached  = false;
	_morphNeedsUpdate = this->hasMorphTargets();
}

void Mesh::uploadPositionNormal(const std::vector<float> &pos, const std::vector<float> *normal) {
	glBindVertexArray(_vao);

	if (!pos.empty()) {
		glBindBuffer(GL_ARRAY_BUFFER, _vboPosition);
		glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(pos.size() * sizeof(float)), pos.data(), GL_DYNAMIC_DRAW);
		glEnableVertexAttribArray(0);
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, nullptr);
	}

	if (normal && !normal->empty()) {
		glBindBuffer(GL_ARRAY_BUFFER, _vboNormal);
		glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(normal->size() * sizeof(float)), normal->data(), GL_DYNAMIC_DRAW);
		glEnableVertexAttribArray(1);
		glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 0, nullptr);
	}

	glBindVertexArray(0);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void Mesh::draw() const {
	if (!_uploaded || _vao == 0)
		return;

	glBindVertexArray(_vao);

	GLsizei count = _hasIndex ? _indexCount : _vertexCount;
	int     start = this->geometry ? this->geometry->drawRange.start : 0;

	if (this->geometry && this->geometry->drawRange.count >= 0) {
		count = this->geometry->drawRange.count;
	}

	if (_hasIndex) {
		glDrawElements(GL_TRIANGLES, count, GL_UNSIGNED_INT, reinterpret_cast<const void *>(static_cast<uintptr_t>(start) * sizeof(unsigned int)));
	} else {
		glDrawArrays(GL_TRIANGLES, start, count);
	}

	glBindVertexArray(0);
}

void Mesh::dispose() {
	this->destroyBuffers();
	if (this->geometry)
		this->geometry->dispose();
}

bool Mesh::hasMorphTargets() const {
	if (!this->geometry)
		return false;

	auto it = this->geometry->morphAttributes.find("position");
	return it != this->geometry->morphAttributes.end() && !it->second.empty();
}

void Mesh::setMorphInfluences(const std::vector<float> &influences) {
	this->morphTargetInfluences = influences;
	_morphNeedsUpdate           = true;
}

void Mesh::setMorphInfluence(size_t index, float value) {
	if (index < 0)
		return;
	if (index >= this->morphTargetInfluences.size())
		this->morphTargetInfluences.resize(index + 1, 0.0f);

	this->morphTargetInfluences[index] = value;
}

void Mesh::cacheMorphBase() {
	if (!this->geometry || _morphBaseCached)
		return;
	if (const BufferAttribute *pos = this->geometry->getAttribute("position"))
		_basePosition = pos->array;
	if (const BufferAttribute *nrm = this->geometry->getAttribute("normal"))
		_baseNormal = nrm->array;

	_morphBaseCached = true;
}

void Mesh::updateMorphTargets() {
	if (!this->geometry || !_morphNeedsUpdate || !this->hasMorphTargets())
		return;

	this->cacheMorphBase();
	if (_basePosition.empty())
		return;

	auto posIt = this->geometry->morphAttributes.find("postion");
	if (posIt == this->geometry->morphAttributes.end())
		return;

	const auto  &posTargets  = posIt->second;
	const size_t targetCount = posTargets.size();
	if (this->morphTargetInfluences.size() < targetCount)
		this->morphTargetInfluences.resize(targetCount, 0.0f);

	std::vector<float> blended = _basePosition;
	for (size_t t = 0; t < targetCount; t++) {
		float w = this->morphTargetInfluences[t];

		if (std::abs(w) < 1e-8f)
			continue;
		const auto  &delta = posTargets[t].array;
		const size_t n     = std::min(blended.size(), delta.size());

		for (size_t i = 0; i < n; i++)
			blended[i] += w * delta[i];
	}

	std::vector<float>        blendedN;
	const std::vector<float> *nrmPtr = nullptr;
	auto                      nrmIt  = this->geometry->morphAttributes.find("normal");

	if (nrmIt != this->geometry->morphAttributes.end() && !_baseNormal.empty()) {
		blendedN                = _baseNormal;
		const auto  &nrmTargets = nrmIt->second;
		const size_t nt         = std::min(targetCount, nrmTargets.size());

		for (size_t t = 0; t < nt; t++) {
			float w = this->morphTargetInfluences[t];
			if (std::abs(w) < 1e-8f)
				continue;

			const auto  &delta = nrmTargets[t].array;
			const size_t n     = std::min(blendedN.size(), delta.size());

			for (size_t i = 0; i < n; i++)
				blendedN[i] += w * delta[i];
		}

		for (size_t i = 0; i + 2 < blendedN.size(); i += 3) {
			glm::vec3 n(blendedN[i], blendedN[i + 1], blendedN[i + 2]);
			float     len = glm::length(n);

			if (len > 1e-8f) {
				n /= len;
				blendedN[i]     = n.x;
				blendedN[i + 1] = n.y;
				blendedN[i + 2] = n.z;
			}
		}

		nrmPtr = &blendedN;
	}

	this->uploadPositionNormal(blended, nrmPtr);
	_morphNeedsUpdate = false;
}

BoundingSphere Mesh::getWorldBoundingSphere() const {
	BoundingSphere out;
	if (!this->geometry)
		return out;

	if (!this->geometry->boundingSphereCenter || !this->geometry->boundingSphereRadius)
		const_cast<BufferGeometry *>(geometry.get())->computeBoundingSphere();
	if (!this->geometry->boundingSphereCenter || !this->geometry->boundingSphereRadius)
		return out;

	glm::vec3 localCenter = *geometry->boundingSphereCenter;
	float     localRadius = *geometry->boundingSphereRadius;
	glm::vec3 worldCenter = glm::vec3(this->matrixWorld * glm::vec4(localCenter, 1.0f));
	glm::vec3 scale(
	    glm::length(glm::vec3(this->matrixWorld[0])),
	    glm::length(glm::vec3(this->matrixWorld[1])),
	    glm::length(glm::vec3(this->matrixWorld[2])));

	float maxScale = std::max(scale.x, std::max(scale.y, scale.z));
	out.center     = worldCenter;
	out.radius     = localRadius * maxScale;
	out.valid      = true;
	return out;
}

BoundingBox Mesh::getWorldBoundingBox() const {
	BoundingBox out;
	if (!this->geometry)
		return out;

	if (!this->geometry->boundingBoxMin || !this->geometry->boundingBoxMax)
		return out;

	glm::vec3 mn = *this->geometry->boundingBoxMin;
	glm::vec3 mx = *this->geometry->boundingBoxMax;

	glm::vec3 corners[8] = {
	    {mn.x, mn.y, mn.z},
	    {mx.x, mn.y, mn.z},
	    {mn.x, mx.y, mn.z},
	    {mx.x, mx.y, mn.z},
	    {mn.x, mn.y, mx.z},
	    {mx.x, mn.y, mx.z},
	    {mn.x, mx.y, mx.z},
	    {mx.x, mx.y, mx.z},
	};

	glm::vec3 wmin(std::numeric_limits<float>::max());
	glm::vec3 wmax(std::numeric_limits<float>::lowest());

	for (const glm::vec3 &c : corners) {
		glm::vec3 w = glm::vec3(this->matrixWorld * glm::vec4(c, 1.0f));
		wmin        = glm::min(wmin, w);
		wmax        = glm::max(wmax, w);
	}

	out.min   = wmin;
	out.max   = wmax;
	out.valid = true;
	return out;
}

BoundingBox Mesh::computeLocalBoundingBox() const {
	BoundingBox out;
	if (!this->geometry)
		return out;
	if (!this->geometry->boundingBoxMin || !this->geometry->boundingBoxMax)
		const_cast<BufferGeometry *>(this->geometry.get())->computeBoundingBox();
	if (!this->geometry->boundingBoxMin || !this->geometry->boundingBoxMax)
		return out;

	out.min   = *this->geometry->boundingBoxMin;
	out.max   = *this->geometry->boundingBoxMax;
	out.valid = true;
	return out;
}

} // namespace bl
