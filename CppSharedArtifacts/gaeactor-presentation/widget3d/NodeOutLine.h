#ifndef NOTEOUTLINE_H
#define NOTEOUTLINE_H

#include <osgFX/Export>
#include <osgFX/Effect>

#if 1
class  NodeOutline : public osgFX::Effect
{
public:
	/// Constructor.
	NodeOutline();

	/// Copy constructor.
	NodeOutline(const NodeOutline& copy, const osg::CopyOp& op = osg::CopyOp::SHALLOW_COPY) : osgFX::Effect(copy, op) {
		_width = copy._width;
		_color = copy._color;
		_technique = copy._technique;
	}

	// Effect class info
	META_Effect(osgFX, NodeOutline, "Outline",
		"Stencil buffer based object outline effect.\n"
		"This effect needs a properly setup stencil buffer.",
		"Ulrich Hertlein");

	/// Set outline width.
	void setWidth(float w);

	/// Get outline width.
	float getWidth() const {
		return _width;
	}

	/// Set outline color.
	void setColor(const osg::Vec4& color);

	/// Get outline color.
	const osg::Vec4& getColor() const {
		return _color;
	}

protected:
	/// Destructor.
	virtual ~NodeOutline() {
	}

	/// Define available techniques.
	bool define_techniques();

private:
	/// Outline width.
	float _width;

	/// Outline color.
	osg::Vec4 _color;

	/// Technique.
	class OutlineTechnique;
	OutlineTechnique* _technique;
};

#else


/**
 * Outline effect.
 */
class NodeOutline : public osgFX::Effect
{
public:
	/// Constructor.
	NodeOutline();
	NodeOutline(const NodeOutline& copy,
		const osg::CopyOp& op = osg::CopyOp::SHALLOW_COPY)
		: osgFX::Effect(copy, op) {
		_width = copy._width;
		_color = copy._color;
	}

	// Effect class info
	META_Effect(osgFX, NodeOutline, "Outline",
		"Stencil buffer based object outlining.",
		"Ulrich Hertlein <u.hertlein@sandbox.de>");

	/// Set outline width.
	void setWidth(float w) {
		_width = w;
	}

	/// Get outline width.
	float getWidth() const {
		return _width;
	}

	/// Set outline color.
	void setColor(const osg::Vec4& col) {
		_color = col;
	}

	/// Get outline color.
	const osg::Vec4& getColor() const {
		return _color;
	}

protected:
	/// Destructor.
	virtual ~NodeOutline() {
	}

	/// Define available techniques.
	bool define_techniques();

private:
	/// Outline width.
	float _width;

	/// Outline color.
	osg::Vec4 _color;
};
#endif
#endif // NOTESTATECALLBACK_H