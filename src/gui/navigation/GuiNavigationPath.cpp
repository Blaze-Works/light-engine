#include <gui/ParentElement.hpp>
#include <gui/navigation/GuiNavigationPath.hpp>

namespace bl {

std::shared_ptr<GuiNavigationPath> GuiNavigationPath::of(Element *leaf) {
	return std::make_shared<GuiNavigationLeaf>(leaf);
}

std::shared_ptr<GuiNavigationPath> GuiNavigationPath::of(ParentElement *element, std::shared_ptr<GuiNavigationPath> childPath) {
	if (!childPath)
		return nullptr;
	return std::make_shared<GuiNavigationIntermediaryNode>(element, childPath);
}

GuiNavigationLeaf::GuiNavigationLeaf(Element *component)
    : _component(component) {
}

Element *GuiNavigationLeaf::component() const {
	return _component;
}

void GuiNavigationLeaf::focused(bool focused) {
	_component->focused(focused);
}

GuiNavigationIntermediaryNode::GuiNavigationIntermediaryNode(ParentElement *component, std::shared_ptr<GuiNavigationPath> childPath)
    : _component(component), _childPath(childPath) {
}

Element *GuiNavigationIntermediaryNode::component() const {
	return _component;
}

std::shared_ptr<GuiNavigationPath> GuiNavigationIntermediaryNode::childPath() const {
	return _childPath;
}

void GuiNavigationIntermediaryNode::focused(bool focused) {
	if (!focused)
		_component->focused(nullptr);
	else
		_component->focused(_childPath->component());
	_childPath->focused(focused);
}

} // namespace bl
