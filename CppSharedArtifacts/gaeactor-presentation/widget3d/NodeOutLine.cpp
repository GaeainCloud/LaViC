#include <osgFX/Outline>
#include <osgFX/Registry>

#include <osg/Group>
#include <osg/Stencil>
#include <osg/CullFace>
#include <osg/PolygonMode>
#include <osg/LineWidth>
#include <osg/Material>
#include <osg/Texture1D>
#include "NodeOutLine.h"

#include <osg/NodeCallback>
#include <osgUtil/CullVisitor>

#include <iostream>

namespace
{
	const unsigned int Override_On = osg::StateAttribute::ON | osg::StateAttribute::OVERRIDE;
	const unsigned int Override_Off = osg::StateAttribute::OFF | osg::StateAttribute::OVERRIDE;
}

#if 1
/// Register prototype.
osgFX::Registry::Proxy proxy(new NodeOutline);

/**
	* Outline technique.
	*/
class NodeOutline::OutlineTechnique : public osgFX::Technique
{
public:
	/// Constructor.
	OutlineTechnique() : osgFX::Technique(),
		_lineWidth(), _width(2),
		_material(), _color(1, 1, 1, 1) {
	}

	/// Validate.
	bool validate(osg::State&) const {
		return true;
	}

	/// Set outline width.
	void setWidth(float w) {
		_width = w;
		if (_lineWidth.valid()) {
			_lineWidth->setWidth(w);
		}
	}

	/// Set outline color.
	void setColor(const osg::Vec4& color) {
		_color = color;
		if (_material.valid()) {
			const osg::Material::Face face = osg::Material::FRONT_AND_BACK;
			_material->setAmbient(face, osg::Vec4(0.0f, 0.0f, 0.0f, 1.0f));
			_material->setDiffuse(face, osg::Vec4(0.0f, 0.0f, 0.0f, 1.0f));
			_material->setSpecular(face, osg::Vec4(0.0f, 0.0f, 0.0f, 1.0f));
			_material->setEmission(face, color);
		}
	}

protected:
	/// Define render passes.
	void define_passes() {

		/*
			* draw
			* - set stencil buffer to ref=1 where draw occurs
			* - clear stencil buffer to 0 where test fails
			*/
		{
			osg::StateSet* state = new osg::StateSet;

			// stencil op
			osg::Stencil* stencil = new osg::Stencil;
			stencil->setFunction(osg::Stencil::ALWAYS, 1, ~0u);
			stencil->setOperation(osg::Stencil::KEEP,
				osg::Stencil::KEEP,
				osg::Stencil::REPLACE);
			state->setAttributeAndModes(stencil, Override_On);

			addPass(state);
		}

		/*
			* post-draw
			* - only draw where draw didn't set the stencil buffer
			* - draw only back-facing polygons
			* - draw back-facing polys as lines
			* - disable depth-test, lighting & texture
			*/
		{
			osg::StateSet* state = new osg::StateSet;

			// stencil op
			osg::Stencil* stencil = new osg::Stencil;
			stencil->setFunction(osg::Stencil::NOTEQUAL, 1, ~0u);
			stencil->setOperation(osg::Stencil::KEEP,
				osg::Stencil::KEEP,
				osg::Stencil::REPLACE);
			state->setAttributeAndModes(stencil, Override_On);

			// cull front-facing polys
			osg::CullFace* cullFace = new osg::CullFace;
			cullFace->setMode(osg::CullFace::FRONT);
			//			cullFace->setMode(osg::CullFace::BACK);
			state->setAttributeAndModes(cullFace, Override_On);

			// draw back-facing polygon lines
			osg::PolygonMode* polyMode = new osg::PolygonMode;
			polyMode->setMode(osg::PolygonMode::BACK, osg::PolygonMode::LINE);
			//			polyMode->setMode(osg::PolygonMode::FRONT_AND_BACK, osg::PolygonMode::LINE);

			state->setAttributeAndModes(polyMode, Override_On);

			// outline width
			_lineWidth = new osg::LineWidth;
			setWidth(_width);
			state->setAttributeAndModes(_lineWidth.get(), Override_On);

			// outline color/material
			_material = new osg::Material;
			_material->setColorMode(osg::Material::OFF);
			setColor(_color);
			state->setAttributeAndModes(_material.get(), Override_On);

			// disable modes
			state->setMode(GL_BLEND, Override_Off);
			//state->setMode(GL_DEPTH_TEST, Override_Off);
			state->setTextureMode(0, GL_TEXTURE_1D, Override_Off);
			state->setTextureMode(0, GL_TEXTURE_2D, Override_Off);
			state->setTextureMode(0, GL_TEXTURE_3D, Override_Off);

			addPass(state);
		}
	}

private:
	/// Outline width.
	osg::ref_ptr<osg::LineWidth> _lineWidth;
	float _width;

	/// Outline Material.
	osg::ref_ptr<osg::Material> _material;
	osg::Vec4 _color;
};


/**
	* Outline effect.
	*/
NodeOutline::NodeOutline() : osgFX::Effect(), _width(2), _color(1, 1, 1, 1), _technique(0)
{
}

void NodeOutline::setWidth(float w)
{
	_width = w;
	if (_technique) {
		_technique->setWidth(w);
	}
}

void NodeOutline::setColor(const osg::Vec4& color)
{
	_color = color;
	if (_technique) {
		_technique->setColor(color);
	}
}

bool NodeOutline::define_techniques()
{
	_technique = new OutlineTechnique;
	addTechnique(_technique);

	setWidth(_width);
	setColor(_color);

	return true;
}

#else
/// Register prototype.
osgFX::Registry::Proxy proxy(new NodeOutline);

/**
 * Outline technique.
 */
class OutlineTechnique : public osgFX::Technique
{
public:
	/// Constructor.
	OutlineTechnique(const NodeOutline& outline) : osgFX::Technique() {
		_outline = &outline;
	}

	/// Validate.
	bool validate(osg::State&) const {
		return true;
	}

protected:
	/// Define render passes.
	void define_passes() {

		/*
		 * draw
		 * - set stencil buffer to ref=1 where draw occurs
		 * - clear stencil buffer to 0 where test fails
		 */
		{
			osg::StateSet* state = new osg::StateSet;

			// stencil op
			osg::Stencil* stencil = new osg::Stencil;
			stencil->setFunction(osg::Stencil::ALWAYS, 1, ~0);
			stencil->setOperation(osg::Stencil::KEEP,
				osg::Stencil::KEEP,
				osg::Stencil::REPLACE);
			state->setAttributeAndModes(stencil, Override_On);

			addPass(state);
		}

		/*
		 * post-draw
		 * - only draw where draw didn't set the stencil buffer
		 * - draw only back-facing polygons
		 * - draw back-facing polys as lines
		 * - disable depth-test, lighting & texture
		 */
		{
			osg::StateSet* state = new osg::StateSet;

			// stencil op
			osg::Stencil* stencil = new osg::Stencil;
			stencil->setFunction(osg::Stencil::NOTEQUAL, 1, ~0);
			stencil->setOperation(osg::Stencil::KEEP,
				osg::Stencil::KEEP,
				osg::Stencil::REPLACE);
			state->setAttributeAndModes(stencil, Override_On);

			// cull front-facing polys
			osg::CullFace* cf = new osg::CullFace;
			cf->setMode(osg::CullFace::FRONT);
			state->setAttributeAndModes(cf, Override_On);

			// poly mode for back-facing polys
			osg::PolygonMode* pm = new osg::PolygonMode;
			pm->setMode(osg::PolygonMode::BACK, osg::PolygonMode::LINE);
			state->setAttributeAndModes(pm, Override_On);

			// outline width
			osg::LineWidth* lw = new osg::LineWidth;
			lw->setWidth(_outline->getWidth());
			state->setAttributeAndModes(lw, Override_On);

			// outline color/material
			const osg::Material::Face face = osg::Material::FRONT_AND_BACK;
			osg::Material* mtl = new osg::Material;
			mtl->setColorMode(osg::Material::AMBIENT_AND_DIFFUSE);
			mtl->setAmbient(face, _outline->getColor());
			mtl->setDiffuse(face, _outline->getColor());
			mtl->setEmission(face, _outline->getColor());
			state->setAttributeAndModes(mtl, Override_On);

			// disable modes
			state->setMode(GL_BLEND, Override_Off);
			state->setMode(GL_DEPTH_TEST, Override_Off);
			state->setTextureMode(0, GL_TEXTURE_1D, Override_Off);
			state->setTextureMode(0, GL_TEXTURE_2D, Override_Off);
			state->setTextureMode(0, GL_TEXTURE_3D, Override_Off);

			addPass(state);
		}
	}

private:
	/// Outline effect.
	osg::ref_ptr<const NodeOutline> _outline;
};

/**
 * Enable stencil clear callback.
 */
class EnableStencilCallback : public osg::NodeCallback
{
public:
	EnableStencilCallback() {}

	virtual void operator()(osg::Node* node, osg::NodeVisitor* nv) {

		osgUtil::CullVisitor* cv = dynamic_cast<osgUtil::CullVisitor*>(nv);
		if (cv) {
			// enable stencil clear on render stage
			osgUtil::RenderStage* render = cv->getRenderStage();
			unsigned int mask = render->getClearMask();
			if ((mask & GL_STENCIL_BUFFER_BIT) == 0) {
				render->setClearMask(mask | GL_STENCIL_BUFFER_BIT);
				render->setClearStencil(0);
				//std::cerr << "osgFX::Outline activated stencil/n";
			}
		}

		traverse(node, nv);
	}

private:
};

/// Constructor.
NodeOutline::NodeOutline() : osgFX::Effect()
{
	_width = 3.0f;
	_color.set(1.0f, 1.0f, 1.0f, 1.0f);
	addCullCallback(new EnableStencilCallback);
}

/// Define available techniques.
bool NodeOutline::define_techniques()
{
	addTechnique(new OutlineTechnique(*this));
	return true;
}

#endif