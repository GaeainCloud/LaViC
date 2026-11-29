#ifndef TEXTNODE_H
#define TEXTNODE_H
#include <osg/Geode>
#include <osg/MatrixTransform>
#include <osgText/Text>

#include "gaeactor_presentation_global.h"
namespace GraphicUtil
{
    class GAEACTOR_PRESENTATION_EXPORT TextNode : public osg::MatrixTransform
	{
	public:
        TextNode(const std::string& text, const osg::Vec4& color = osg::Vec4(1.0,1.0,1.0,1.0), float fSize = 32.0f, const osg::Vec3& position = osg::Vec3(0.0,0.0,0.0),bool bOutLine = true, osg::Vec4 outLineColor = osg::Vec4(0.0f, 0.0f, 0.0f, 1.0f),float outLineSize = 0.01f,bool bRenderBin = true, bool bScale = false, bool bTransparent = false);
		~TextNode();
        void setText(const std::string& text);
		const std::string& getText() const;
        void setColor(const osg::Vec4& color);
		const osg::Vec4& getColor() const;
		void setSize(float fSize);
        const float getSize() const;
        void setScale(bool bScale);
        const bool getScale() const;
        void setRenderBin(bool bRenderBin);
        const bool getRenderBin() const;
        void setbTransparent(bool bTransparent);
        const bool getbTransparent() const;
        void setPosition(const osg::Vec3& position);
		const osg::Vec3& getPosition() const;
        void setFont(const std::string& fontFilePath);
		const std::string& getFont() const;
        void setOutLine(bool bOutLine);
        bool getOutLine() const;
        void setOutLineSize(float fsize);
        float getOutLineSize() const;
        void setOutLineColor(const osg::Vec4& color);
        const osg::Vec4& getOutLineColor() const;
		void setVisible(bool bVisible);
		const bool getVisible() const;
        void setFontResolution(unsigned int width, unsigned int height);
        unsigned int getFontWidth() const;
        unsigned int getFontHeight() const;
	protected:
		void initTextNode();
	protected:
        osg::ref_ptr<osg::Geode> m_pGeode;
        osg::ref_ptr<osgText::Text> m_pText;
        std::string m_text;
        osg::Vec4 m_color;
        float m_fSize;
        osg::Vec3 m_position;
        std::string m_fontFilePath;
        bool m_bOutLine;
        osg::Vec4 m_outLineColor;
        float m_foutLineSize;
        bool m_bVisible;
        bool m_bRenderBin;
        bool m_enableScale;
        bool m_bTransparent;
	};
}
#endif // TEXTNODE_H
