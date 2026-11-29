#include "TextNode.h"
#include <osg/PolygonMode>
#include <osg/PolygonOffset>

#include <osg/Depth>

#ifdef WIN32
#include <windows.h>
#endif
namespace GraphicUtil
{

void gb2312ToUnicode(const std::string& src, std::wstring& result)
{
#ifdef WIN32
    int n = MultiByteToWideChar(CP_ACP, 0, src.c_str(), (int)src.length(), NULL, 0);
    result.resize(n);
    ::MultiByteToWideChar(CP_ACP, 0, src.c_str(), (int)src.length(), (LPWSTR)result.c_str(), n);
#elif
    ///TODO:Linux
#endif

}

void unicodeToUTF8(const std::wstring &src, std::string& result)
{
    // 计算所需字节数(不包括终止符)
    int n = WideCharToMultiByte(CP_UTF8, 0, src.c_str(), (int)src.length(), NULL, 0, NULL, NULL);
    result.resize(n);
    // 实际转换(不自动添加终止符)
    ::WideCharToMultiByte(CP_UTF8, 0, src.c_str(), (int)src.length(),(char*)result.data(), n, NULL, NULL);
}

void gb2312ToUnicode_ex(const std::string& src, std::wstring& result)
{
    // 计算所需宽字符数(不包括终止符)
    int n = MultiByteToWideChar(CP_ACP, 0, src.c_str(), (int)src.length(), NULL, 0);
    result.resize(n);
    // 实际转换(不自动添加终止符)
    ::MultiByteToWideChar(CP_ACP, 0, src.c_str(), (int)src.length(),(LPWSTR)result.data(), n);
}

void gb2312ToUtf8(const std::string& src, std::string& result)
{
    std::wstring strWideChar;
    gb2312ToUnicode_ex(src, strWideChar);
    unicodeToUTF8(strWideChar, result);
}


TextNode::TextNode(const std::string& text,
                   const osg::Vec4& color /*= osg::Vec4(1.0,1.0,1.0,1.0)*/,
                   float fSize /*= 32.0f*/,
                   const osg::Vec3& position /*= osg::Vec3(0.0,0.0,0.0)*/,
                   bool bOutLine /*= false*/,
                   osg::Vec4 outLineColor /*= osg::Vec4(0.0f, 1.0f, 0.0f, 1.0f)*/,
                   float outLineSize /*= 0.07f*/,
                   bool bRenderBin /*= false*/,
                   bool bScale /*= false*/,
                   bool bTransparent /*= false*/)
    :m_text(text),
    m_color(color),
    m_fSize(fSize),
    m_position(position),
    m_bOutLine(bOutLine),
    m_outLineColor(outLineColor),
    m_foutLineSize(outLineSize),
    m_bRenderBin(bRenderBin),
    m_enableScale(bScale),
    m_bTransparent(bTransparent)
{
    initTextNode();
}

TextNode::~TextNode()
{

}
void TextNode::setText(const std::string& text)
{
    m_text = text;
#if 0
    std::wstring strWideChar;
    gb2312ToUnicode(m_text, strWideChar);
    m_pText->setText(strWideChar.c_str());
#else
    std::string str;
    gb2312ToUtf8(text,str);
    m_pText->setText(text,osgText::String::ENCODING_UTF8);
#endif
}

const std::string& TextNode::getText() const
{
    return m_text;
}
void TextNode::setColor(const osg::Vec4& color)
{
    m_color = color;
    m_pText->setColor(m_color);

}
const osg::Vec4& TextNode::getColor() const
{
    return m_color;
}

void TextNode::setSize(float fSize)
{
    m_fSize = fSize;
    m_pText->setCharacterSize(m_fSize);
    setFontResolution(16, 16);
}

const float TextNode::getSize() const
{
    return m_fSize;
}

void TextNode::setScale(bool bScale)
{
    m_enableScale = bScale;
    if(m_enableScale)
    {
        m_pText->setCharacterSizeMode(osgText::TextBase::OBJECT_COORDS);
    }
    else
    {
        m_pText->setCharacterSizeMode(osgText::TextBase::SCREEN_COORDS);
    }
}

const bool TextNode::getScale() const
{
    return m_enableScale;
}

void TextNode::setRenderBin(bool bRenderBin)
{
    m_bRenderBin = bRenderBin;

    osg::StateSet* text_stateset = m_pGeode->getOrCreateStateSet();
    if(m_bRenderBin)
    {
        text_stateset->setMode(GL_DEPTH_TEST, osg::StateAttribute::ON);
        text_stateset->setAttribute(new osg::Depth(osg::Depth::LEQUAL, 0, 1, true),
                                    osg::StateAttribute::ON); // 启用深度写入
        text_stateset->setRenderBinDetails(101, "RenderBin");
    }
    else
    {
        text_stateset->setMode(GL_DEPTH_TEST, osg::StateAttribute::OFF);
    }
}

const bool TextNode::getRenderBin() const
{
    return m_bRenderBin;
}

void TextNode::setbTransparent(bool bTransparent)
{
    m_bTransparent = bTransparent;

    osg::StateSet* text_stateset = m_pGeode->getOrCreateStateSet();
    if(m_bTransparent)
    {
        text_stateset->setMode(GL_BLEND, osg::StateAttribute::ON);
        text_stateset->setRenderingHint(osg::StateSet::TRANSPARENT_BIN);
        osg::ref_ptr<osg::PolygonMode> polyMode = new osg::PolygonMode(osg::PolygonMode::FRONT_AND_BACK, osg::PolygonMode::FILL);
        text_stateset->setAttribute(polyMode);
    }
    else
    {
        text_stateset->setMode(GL_BLEND, osg::StateAttribute::OFF);
    }
}

const bool TextNode::getbTransparent() const
{
    return m_bTransparent;
}

void TextNode::setPosition(const osg::Vec3& position)
{
    m_position = position;
    this->setMatrix(osg::Matrix::translate(position));
}

const osg::Vec3& TextNode::getPosition() const
{
    return m_position;
}

void TextNode::setFont(const std::string& fontFilePath)
{
    m_fontFilePath = fontFilePath;
    osg::ref_ptr <osgText::Font> font = osgText::readFontFile(m_fontFilePath);
    m_pText->setFont(font);
}

const std::string& TextNode::getFont() const
{
    return m_fontFilePath;
}

void TextNode::setOutLine(bool bOutLine)
{
    m_bOutLine = bOutLine;
    if (m_bOutLine)
    {
        m_pText->setBackdropType(osgText::Text::OUTLINE);
    }
    else
    {
        m_pText->setBackdropType(osgText::Text::NONE);
    }
}

bool TextNode::getOutLine() const
{
    return m_bOutLine;
}

void TextNode::setOutLineSize(float fsize)
{
    m_foutLineSize = fsize;
    m_pText->setBackdropOffset(m_foutLineSize); // 偏移量，值越大轮廓越粗
}


float TextNode::getOutLineSize() const
{
    return m_foutLineSize;
}

void TextNode::setOutLineColor(const osg::Vec4& color)
{
    m_outLineColor = color;
    m_pText->setBackdropColor(color);
}

const osg::Vec4& TextNode::getOutLineColor() const
{
    return m_outLineColor;
}

void TextNode::setVisible(bool bVisible)
{
    m_bVisible = bVisible;

    m_pGeode->setNodeMask(m_bVisible ? ~0u : 0);
    m_pText->setNodeMask(m_bVisible ? ~0u : 0);
}

const bool TextNode::getVisible() const
{
    return m_bVisible;
}

void TextNode::setFontResolution(unsigned int width, unsigned int height)
{
    m_pText->setFontResolution(width, height);
}

unsigned int TextNode::getFontWidth() const
{
    return m_pText->getFontWidth();
}

unsigned int TextNode::getFontHeight() const
{
    return m_pText->getFontHeight();
}


void TextNode::initTextNode()
{
    m_pText = new osgText::Text;
    m_pGeode = new osg::Geode;
    m_pGeode->addDrawable(m_pText);
    this->addChild(m_pGeode);
    m_pText->setDataVariance(osg::Object::DYNAMIC);
    std::string fontspath = "/fonts/simhei.ttf";
    setPosition(m_position);
    setFont(fontspath);
    setColor(m_color);
    setText(m_text);
    m_pText->setPosition(osg::Vec3d(0,0,0));
//    m_pText->setAlignment(osgText::Text::CENTER_CENTER);
    m_pText->setAlignment(osgText::Text::LEFT_BOTTOM);
    m_pText->setLayout(osgText::Text::LEFT_TO_RIGHT);
    m_pText->setAxisAlignment(osgText::Text::SCREEN);
    m_pText->setAutoRotateToScreen(true);
    m_pText->setKerningType(osgText::KERNING_DEFAULT);

    setScale(m_enableScale);
    setOutLine(m_bOutLine);
    setOutLineColor(m_outLineColor);
    setOutLineSize(m_foutLineSize);
    setSize(m_fSize);
    m_pText->setUseVertexBufferObjects(true); // 启用 VBO
    m_pText->setUseDisplayList(false);       // 禁用 Display List
    m_pText->setShaderTechnique(osgText::GREYSCALE);
    m_pText->setEnableDepthWrites(true);
    m_pText->setColorGradientMode(osgText::Text::SOLID);
    osg::StateSet* text_stateset = m_pGeode->getOrCreateStateSet();
    text_stateset->setAttributeAndModes(new osg::PolygonOffset(-1.0f, -1.0f), osg::StateAttribute::ON);
    text_stateset->setMode(GL_DEPTH_TEST, osg::StateAttribute::OFF);  // 关闭深度测试
    text_stateset->setMode(GL_LIGHTING, osg::StateAttribute::OFF);    // 关闭光照

    text_stateset->setMode(GL_LINE_SMOOTH, osg::StateAttribute::ON);
    text_stateset->setMode(GL_POINT_SMOOTH, osg::StateAttribute::ON);
    setRenderBin(m_bRenderBin);
    setbTransparent(m_bTransparent);
}

}
