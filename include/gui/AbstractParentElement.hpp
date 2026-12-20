#pragma once

#include <gui/ParentElement.hpp>

namespace bl {

class AbstractParentElement : public ParentElement {
  public:
	AbstractParentElement();
	bool     dragging() const override;
	void     dragging(bool dragging) override;
	Element *focused() const override;
	void     focused(Element *focused) override;

  private:
	Element *_focused  = nullptr;
	bool     _dragging = false;
};

} // namespace bl
