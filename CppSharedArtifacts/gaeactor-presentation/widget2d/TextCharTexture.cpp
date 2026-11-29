// GL includes
#include "TextCharTexture.h"

// Std. Includes
#include <iostream>
#include <string>
// GLEW
#ifdef USING_QT_OPENGL_FUNCTION
#include<QOpenGLFunctions_3_3_Compatibility>
#else
//#define GLEW_STATIC
//#include "gl/glew.h"
#include <glad/glad.h>
#endif

#include <freetype/ftglyph.h>
// GLM
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>




//------------------------------------------------------------
// FontItem
//------------------------------------------------------------
FontItem::FontItem()
{
	m_face = nullptr;
	m_antialias = false;
	m_bold = false;
	m_fontsize = 0;
}

FontItem::~FontItem()
{
	release();
}

bool FontItem::create(FT_Library library, const char *filename, int fontsize, bool bold, bool italic, bool antialias)
{
	m_library = library;
	m_fontsize = fontsize;
	m_antialias = antialias;
	m_bold = bold;


	FT_Error err;
	if ((err = FT_New_Face(library, filename, 0, &m_face)) != FT_Err_Ok)
	{
		printf("FT_New_Face() Error %d\n", err);
		return false;
	}

	FT_Select_Charmap(m_face, FT_ENCODING_UNICODE);

	if ((err = FT_Set_Char_Size(m_face, 0, m_fontsize << 6, 96, 96)) != FT_Err_Ok)
	{
		printf("FT_Set_Pixel_Sizes() Error %d\n", err);
		return false;
	}

	if (italic)
	{
		FT_Matrix m;
		m.xx = 0x10000L;
		m.xy = 0.5f * 0x10000L;
		m.yx = 0;
		m.yy = 0x10000L;
		FT_Set_Transform(m_face, &m, NULL);
	}

	return true;
}

void FontItem::release(void)
{
	FT_Error err;

	if (m_face)
	{
		if ((err = FT_Done_Face(m_face)) != FT_Err_Ok)
		{
			printf("FT_Done_Face() Error %d\n", err);
		}
		m_face = nullptr;
	}

	for (SIZE_CHAR_MAP::iterator size_char_it = m_SizeChars.begin(); size_char_it != m_SizeChars.end(); size_char_it++)
	{
		std::unordered_map<wchar_t, xCharTexture *>& _chars = size_char_it->second;
		for (CHAR_MAP::iterator it = _chars.begin(); it != _chars.end(); it++)
		{
			delete it->second;
			it->second = nullptr;
		}
		_chars.clear();
	}
	m_SizeChars.clear();
}

bool FontItem::getCharInfo(int fontsize , const wchar_t& code, xCharTexture &ch)
{
	xCharTexture *chdst = nullptr;
	SIZE_CHAR_MAP::iterator size_char_it = m_SizeChars.find(fontsize);
	if (size_char_it != m_SizeChars.end())
	{
		std::unordered_map<wchar_t, xCharTexture *>& _chars = size_char_it->second;
		CHAR_MAP::iterator it = _chars.find(code);
		if (it != _chars.end())
		{
			chdst = it->second;
			ch = *chdst;
			return true;
		}
		else
		{
			chdst = new xCharTexture();
			_chars.insert(std::pair<int, xCharTexture*>(code, chdst));
		}
	}
	else
	{
		chdst = new xCharTexture();
		std::unordered_map<wchar_t, xCharTexture *> _chars;
		_chars.insert(std::pair<int, xCharTexture*>(code, chdst));
		m_SizeChars.insert(std::make_pair(fontsize, _chars));
	}
	if (!loadChar(code, chdst))
	{
		SIZE_CHAR_MAP::iterator size_char_it = m_SizeChars.find(fontsize);
		if (size_char_it != m_SizeChars.end())
		{
			std::unordered_map<wchar_t, xCharTexture *>& _chars = size_char_it->second;
			CHAR_MAP::iterator it = _chars.find(code);
			if (it != _chars.end())
			{
				if (it->second)
				{
					delete it->second;
				}
				_chars.erase(it);
			}
		}
		return false;
	}
	ch = *chdst;
	return true;
}


void FontItem::vSetFontSize(int u32Size)
{
	FT_Set_Char_Size(m_face, 0, u32Size << 6, 96, 96);
}

bool FontItem::loadChar(const wchar_t& ch, xCharTexture *metrics)
{
	FT_Error err;

	if (FT_Load_Char(m_face, ch, FT_LOAD_RENDER | FT_LOAD_FORCE_AUTOHINT |
		(true ? FT_LOAD_TARGET_NORMAL : FT_LOAD_MONOCHROME | FT_LOAD_TARGET_MONO)))
	{
		return false;
	}

#if 1
	FT_Glyph glyph;
	if (FT_Get_Glyph(m_face->glyph, &glyph))
		return false;
	FT_Render_Glyph(m_face->glyph, FT_RENDER_MODE_LCD);//FT_RENDER_MODE_NORMAL  ); 
	FT_Glyph_To_Bitmap(&glyph, ft_render_mode_normal, 0, 1);
	FT_BitmapGlyph bitmap_glyph = (FT_BitmapGlyph)glyph;

	FT_Bitmap& bitmap = bitmap_glyph->bitmap;
#else
	FT_GlyphSlot glyph = m_face->glyph;

	FT_Render_Mode render_mode = m_antialias ? FT_RENDER_MODE_NORMAL : FT_RENDER_MODE_MONO;

	if (m_antialias && m_bold)
	{
		if ((err = FT_Outline_EmboldenXY(&glyph->outline, 60, 60)) != FT_Err_Ok)
		{
			printf("FT_Outline_EmboldenXY() Error %d\n", err);
		}
	}
	FT_Render_Glyph(glyph, render_mode);
	FT_BitmapGlyph bitmap_glyph = (FT_BitmapGlyph)glyph;
	FT_Bitmap &bitmap = glyph->bitmap;
#endif

	int width = bitmap.width;
	int height = bitmap.rows;

	m_face->size->metrics.y_ppem;
	m_face->glyph->metrics.horiAdvance;

	metrics->m_chaID = ch;
	metrics->m_Width = width;
	metrics->m_Height = height;
	metrics->m_adv_x = m_face->glyph->advance.x / 64.0f;
	metrics->m_adv_y = m_face->size->metrics.y_ppem; //m_face->glyph->metrics.horiBearingY / 64.0f;
#if 1
	metrics->m_delta_x = (float)bitmap_glyph->left;
	metrics->m_delta_y = (float)bitmap_glyph->top - height;
#else
	metrics->m_delta_x = (float)m_face->glyph->bitmap_left;
	metrics->m_delta_y = (float)m_face->glyph->bitmap_top;
#endif
	glGenTextures(1, &metrics->m_texID);
	glBindTexture(GL_TEXTURE_2D, metrics->m_texID);

	char* pBuf = new char[width * height * 4];
	for (int j = 0; j < height; j++)
	{
		for (int i = 0; i < width; i++)
		{
			unsigned char _vl = (i >= bitmap.width || j >= bitmap.rows) ? 0 : bitmap.buffer[i + bitmap.width*j];
			pBuf[(4 * i + (height - j - 1) * width * 4)] = _vl;
			pBuf[(4 * i + (height - j - 1) * width * 4) + 1] = 0xff;
			pBuf[(4 * i + (height - j - 1) * width * 4) + 2] = 0xff;
			pBuf[(4 * i + (height - j - 1) * width * 4) + 3] = 0xff;
		}
	}

	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pBuf);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexEnvi(GL_TEXTURE_2D, GL_TEXTURE_ENV_MODE, GL_REPLACE);


	// Set texture options
	//glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	//glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	//glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	//glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

	delete[]pBuf;

	return true;
}

//------------------------------------------------------------
// FontsManager
//------------------------------------------------------------
FontsManager::FontsManager()
{
	m_library = nullptr;
}

FontsManager::~FontsManager()
{
	release();
}

bool FontsManager::initialize(void)
{
	FT_Error err;

	if ((err = FT_Init_FreeType(&m_library)) != FT_Err_Ok)
	{
		printf("FT_Init_FreeType() Error %d\n", err);
		return false;
	}

	return true;
}

void FontsManager::release(void)
{
	FT_Error err;

	releaseFontInstance();

	if (m_library)
	{
		if ((err = FT_Done_FreeType(m_library)) != FT_Err_Ok)
		{
			printf("FT_Done_FreeType() Error %d\n");
		}
		m_library = nullptr;
	}
}

int FontsManager::createFontInstance(const char *filename, int fontsize, bool bold, bool italic, bool antialias)
{
	FontItem *font = new FontItem();

	if (font->create(m_library, filename, fontsize, bold, italic, antialias) != true)
	{
		delete font;
		return 0;
	}

	m_fonts.push_back(font);

	return m_fonts.size();
}

void FontsManager::releaseFontInstance()
{
	for (size_t i = 0; i < m_fonts.size(); i++)
	{
		delete m_fonts[i];
		m_fonts[i] = nullptr;
	}

	m_fonts.clear();
}

#define CONVERT_FONT_INDEX(x) (((x) < 1 || (x) > (int)m_fonts.size()) ? -1 : (x) - 1)

bool FontsManager::getCharInfo(int font_index, int fontsize, const wchar_t& code, xCharTexture &ch)
{
	int i = CONVERT_FONT_INDEX(font_index);

	if (i == -1)
	{
		return false;
	}

	FontItem *font = m_fonts[i];
	font->vSetFontSize(fontsize);
	if (font->getCharInfo(fontsize, code, ch) == false)
	{
		return false;
	}
	return true;
}

bool FontsManager::getTextInfo(int font_index, int fontsize, const std::wstring& text, tagTextChars &textInfo)
{
	std::wstring::const_iterator c;
	for (c = text.begin(); c != text.end(); c++)
	{
		const wchar_t &ch = *c;
		if (ch == '\n')
		{
			xCharTexture pCh;
			pCh.m_chaID = ch;
			textInfo.m_texturedList.emplace_back(std::move(pCh));
		}
		else
		{
			xCharTexture pCh;
			if (getCharInfo(font_index, fontsize, *c, pCh))
			{
				textInfo.m_texturedList.emplace_back(std::move(pCh));
			}
		}
	}
	return true;
}





