#include <object/camera/Camera.hpp>

namespace bl {

void Camera::updateMatrixWorld(bool force) {
	Object3D::updateMatrixWorld(force);
	matrixWorldInverse = glm::inverse(this->matrixWorld);
}

void Camera::updateWorldMatrix(bool updateParents, bool updateChildren) {
	Object3D::updateWorldMatrix(updateParents, updateChildren);
	matrixWorldInverse = glm::inverse(matrixWorld);
}

} // namespace bl
