#pragma once

#include <gui/ScreenPos.hpp>
#include <gui/navigation/NavigationAxis.hpp>
#include <gui/navigation/NavigationDirection.hpp>

#include <optional>

namespace bl {

class ScreenRect {
  public:
	ScreenRect(int sameAxis, int otherAxis, int width, int height);
	ScreenRect(const ScreenPos &position, int width, int height);
	static ScreenRect         empty();
	static ScreenRect         of(NavigationAxis axis, int sameAxisCoord, int otherAxisCoord, int sameAxisLength, int otherAxisLength);
	ScreenRect                add(const NavigationDirection &direction) const;
	int                       length(NavigationAxis axis) const;
	int                       getBoundingCoordinate(const NavigationDirection &direction) const;
	ScreenRect                getBorder(const NavigationDirection &direction) const;
	bool                      overlaps(const ScreenRect &other) const;
	bool                      overlaps(const ScreenRect &other, NavigationAxis axis) const;
	int                       center(NavigationAxis axis) const;
	std::optional<ScreenRect> intersection(const ScreenRect &other) const;
	int                       top() const;
	int                       bottom() const;
	int                       left() const;
	int                       right() const;
	bool                      contains(int x, int y) const;
	const ScreenPos          &position() const;
	int                       width() const;
	int                       height() const;

  private:
	ScreenPos                _position;
	int                      _width;
	int                      _height;
	static const ScreenRect *_emptyRect;
};

} // namespace bl
