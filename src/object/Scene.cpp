#include <object/Scene.hpp>

#include <algorithm>

namespace bl {

Scene::Scene() {
	this->matrixAutoUpdate = true;
}

Object3D *Scene::adopt(std::unique_ptr<Object3D> object) {
	if (!object)
		return nullptr;
	Object3D *raw = object.get();
	_ownedChildren.push_back(std::move(object));
	this->add(raw);
	return raw;
}

Object3D *Scene::own(std::unique_ptr<Object3D> object) {
	if (!object)
		return nullptr;
	Object3D *raw = object.get();
	_ownedChildren.push_back(std::move(object));
	return raw;
}

void Scene::destroy(Object3D *object) {
	if (!object)
		return;

	this->remove(object);
	_ownedChildren.erase(std::remove_if(_ownedChildren.begin(), _ownedChildren.end(), [object](const std::unique_ptr<Object3D> &p) { return p.get() == object; }), _ownedChildren.end());
}

void Scene::clearOwned() {
	this->clear();
	_ownedChildren.clear();
}

} // namespace bl
