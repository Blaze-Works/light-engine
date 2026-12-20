#pragma once

#include <gui/Element.hpp>
#include <memory>

namespace bl {

class ParentElement;

class GuiNavigationPath {
  public:
	virtual ~GuiNavigationPath()           = default;
	virtual Element *component() const     = 0;
	virtual void     focused(bool focused) = 0;

	static std::shared_ptr<GuiNavigationPath> of(Element *leaf);
	static std::shared_ptr<GuiNavigationPath> of(ParentElement *element, std::shared_ptr<GuiNavigationPath> childPath);
};

class GuiNavigationLeaf : public GuiNavigationPath {
  public:
	explicit GuiNavigationLeaf(Element *component);
	Element *component() const override;
	void     focused(bool focused) override;

  private:
	Element *_component;
};

class GuiNavigationIntermediaryNode : public GuiNavigationPath {
  public:
	GuiNavigationIntermediaryNode(ParentElement *component, std::shared_ptr<GuiNavigationPath> childPath);
	Element                           *component() const override;
	void                               focused(bool focused) override;
	std::shared_ptr<GuiNavigationPath> childPath() const;

  private:
	ParentElement                     *_component;
	std::shared_ptr<GuiNavigationPath> _childPath;
};

} // namespace bl
