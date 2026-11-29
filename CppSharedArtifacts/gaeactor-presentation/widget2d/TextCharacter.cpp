// GL includes
#include "TextCharacter.h"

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

// GLM
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>




//------------------------------------------------------------
// CFont
//------------------------------------------------------------
CFontManager::CFont::CFont()
{
	m_face = nullptr;
#if 0
	m_rgba = NULL;
#endif
	m_antialias = false;
	m_bold = false;
	m_tall = 0;
}

CFontManager::CFont::~CFont()
{
	release();
}

bool CFontManager::CFont::create(FT_Library library, const char *filename, FT_Long face_index, int tall, bool bold, bool italic, bool antialias)
{
	FT_Error err;

	if (tall > 256*4)
	{
		// Bigger than a page size
		return false;
	}

	if ((err = FT_New_Face(library, filename, face_index, &m_face)) != FT_Err_Ok)
	{
		printf("FT_New_Face() Error %d\n", err);
		return false;
	}

	if ((err = FT_Set_Pixel_Sizes(m_face, 0, tall)) != FT_Err_Ok)
	{
		printf("FT_Set_Pixel_Sizes() Error %d\n", err);
		return false;
	}
#if 0
	m_rgbaSize = (tall * 2) * tall * 4;

	m_rgba = new GLubyte[m_rgbaSize];

	if (m_rgba == NULL)
	{
		return false;
	}
#endif

	m_library = library;
	m_antialias = antialias;
	m_bold = bold;
	m_tall = tall;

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

void CFontManager::CFont::release(void)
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
	for (TCharMap::iterator it = m_chars.begin(); it != m_chars.end(); it++)
	{
		delete it->second;
		it->second = nullptr;
	}
	m_chars.clear();
}

bool CFontManager::CFont::getCharInfo(int code, Character &ch)
{
	// fast find it
	TCharMap::iterator it = m_chars.find(code);

	if (it != m_chars.end())
	{
		ch = *it->second;
		return true;
	}

	Character  chtmp;
	if (loadChar(code, chtmp) == false)
	{
		return false;
	}

	Character *chnew = new Character();
	*chnew = chtmp;
	ch = chtmp;
	m_chars.insert(std::pair<int, Character*>(code, chnew));
	return true;
}

int CFontManager::CFont::getFontTall(void)
{
	return m_tall;
}
#if 0
// bitmap.width  λͼ����
// bitmap.rows   λͼ�������߶ȣ�
// bitmap.pitch  λͼһ��ռ�õ��ֽ���

//MONOģʽÿ1�����ؽ���1bit���棬ֻ�кںͰס�
//1��byte���Ա���8�����أ�1��int���Ա���8*4�����ء�
void ConvertMONOToRGBA(FT_Bitmap *source, GLubyte *rgba)
{
	GLubyte *s = source->buffer;
	GLubyte *t = rgba;

	for (GLuint y = source->rows; y > 0; y--)
	{
		GLubyte *ss = s;
		GLubyte *tt = t;

		for (GLuint x = source->width >> 3; x > 0; x--)
		{
			GLuint val = *ss;

			for (GLuint i = 8; i > 0; i--)
			{
				tt[0] = tt[1] = tt[2] = tt[3] = (val & (1 << (i - 1))) ? 0xFF : 0x00;
				tt += 4;
			}

			ss += 1;
		}

		GLuint rem = source->width & 7;

		if (rem > 0)
		{
			GLuint val = *ss;

			for (GLuint x = rem; x > 0; x--)
			{
				tt[0] = tt[1] = tt[2] = tt[3] = (val & 0x80) ? 0xFF : 0x00;
				tt += 4;
				val <<= 1;
			}
		}

		s += source->pitch;
		t += source->width * 4;    //pitch
	}
}

//GRAYģʽ1��������1���ֽڱ��档
void ConvertGRAYToRGBA(FT_Bitmap *source, GLubyte *rgba)
{
	for (GLuint y = 0; y < source->rows; y++)
	{
		for (GLuint x = 0; x < source->width; x++)
		{
			GLubyte *s = &source->buffer[(y * source->pitch) + x];
			GLubyte *t = &rgba[((y * source->pitch) + x) * 4];

			t[0] = t[1] = t[2] = 0xFF;
			t[3] = *s;
		}
	}
}
#endif

bool CFontManager::CFont::loadChar(int code, Character &metrics)
{
	FT_Error err;
	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
	FT_UInt glyph_index = FT_Get_Char_Index(m_face, (FT_ULong)code);
#if 1
	if (glyph_index > 0)
	{
		if ((err = FT_Load_Glyph(m_face, glyph_index, FT_LOAD_DEFAULT)) == FT_Err_Ok)
		{
			FT_GlyphSlot glyph = m_face->glyph;

			FT_Render_Mode render_mode = m_antialias ? FT_RENDER_MODE_NORMAL : FT_RENDER_MODE_MONO;

			if (m_antialias && m_bold)
			{
				if ((err = FT_Outline_EmboldenXY(&glyph->outline, 60, 60)) != FT_Err_Ok)
				{
					printf("FT_Outline_EmboldenXY() Error %d\n", err);
				}
			}

			if ((err = FT_Render_Glyph(glyph, render_mode)) == FT_Err_Ok)
			{
				FT_Bitmap *bitmap = &glyph->bitmap;
#if 0
				switch (bitmap->pixel_mode)
				{
				case FT_PIXEL_MODE_MONO:
				{
					if (!m_antialias && m_bold)
					{
						if ((err = FT_Bitmap_Embolden(m_library, bitmap, 60, 0)) != FT_Err_Ok)
						{
							printf("FT_Bitmap_Embolden() Error %d\n", err);
						}
					}
					ConvertMONOToRGBA(bitmap, m_rgba);
					break;
				}
				case FT_PIXEL_MODE_GRAY:
				{
					ConvertGRAYToRGBA(bitmap, m_rgba);
					break;
				}
				default:
				{
					memset(m_rgba, 0xFF, m_rgbaSize);
					break;
				}
				}
#endif


				GLuint texture;
				glGenTextures(1, &texture);
				glBindTexture(GL_TEXTURE_2D, texture);
				glTexImage2D(
					GL_TEXTURE_2D,
					0,
					GL_LUMINANCE,
					bitmap->width,
					bitmap->rows,
					0,
					GL_LUMINANCE,
					GL_UNSIGNED_BYTE,
					bitmap->buffer
				);

				// Set texture options
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
				// Now store character for later use
				Character character = {
					code,
					texture,
					glm::ivec2(m_face->glyph->bitmap.width, m_face->glyph->bitmap.rows),
					glm::ivec2(m_face->glyph->bitmap_left, m_face->glyph->bitmap_top),
					(GLuint)m_face->glyph->advance.x
				};

				metrics = character;

				return true;
			}
			else
			{
				printf("FT_Render_Glyph() Error %d\n", err);
			}
		}
		else
		{
			printf("FT_Load_Glyph() Error %d\n", err);
		}
	}

	return false;
#else
	// Load character glyph
	if (FT_Load_Char(m_face, code, FT_LOAD_RENDER))
	{
		std::cout << "ERROR::FREETYTPE: Failed to load Glyph" << std::endl;
		;
	}


	// Generate texture
	GLuint texture;
	glGenTextures(1, &texture);
	glBindTexture(GL_TEXTURE_2D, texture);
	glTexImage2D(
		GL_TEXTURE_2D,
		0,
		GL_RED,
		m_face->glyph->bitmap.width,
		m_face->glyph->bitmap.rows,
		0,
		GL_RED,
		GL_UNSIGNED_BYTE,
		m_face->glyph->bitmap.buffer
	);
	// Set texture options
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	// Now store character for later use
	Character character = {
		code,
		texture,
		glm::ivec2(m_face->glyph->bitmap.width, m_face->glyph->bitmap.rows),
		glm::ivec2(m_face->glyph->bitmap_left, m_face->glyph->bitmap_top),
		(GLuint)m_face->glyph->advance.x
	};
	metrics = character;
	return true;
#endif
}

//------------------------------------------------------------
// CFontManager
//------------------------------------------------------------
CFontManager::CFontManager()
{
	m_library = nullptr;
}

CFontManager::~CFontManager()
{
	release();
}

bool CFontManager::initialize(void)
{
	FT_Error err;

	if ((err = FT_Init_FreeType(&m_library)) != FT_Err_Ok)
	{
		printf("FT_Init_FreeType() Error %d\n", err);
		return false;
	}

	return true;
}

void CFontManager::release(void)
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

int CFontManager::createFontInstance(const char *filename, int face, int tall, bool bold, bool italic, bool antialias)
{
	CFont *font = new CFont();

	if (font->create(m_library, filename, face, tall, bold, italic, antialias) != true)
	{
		delete font;
		return 0;
	}

	m_fonts.push_back(font);

	return m_fonts.size();
}

void CFontManager::releaseFontInstance()
{
	for (size_t i = 0; i < m_fonts.size(); i++)
	{
		delete m_fonts[i];
		m_fonts[i] = nullptr;
	}

	m_fonts.clear();
}

#define CONVERT_FONT_INDEX(x) (((x) < 1 || (x) > (int)m_fonts.size()) ? -1 : (x) - 1)

bool CFontManager::getCharInfo(int font_index, int code, Character &ch)
{
	int i = CONVERT_FONT_INDEX(font_index);

	if (i == -1)
	{
		return false;
	}

	CFont *font = m_fonts[i];
	if (font->getCharInfo(code, ch) == false)
	{
		return false;
	}
	return true;
}

GLfloat CFontManager::getTextInfoWidth(int font_index, const std::wstring &text, float scalex)
{
	GLfloat wmax = 0.0;
	std::wstring::const_iterator c;
	for (c = text.begin(); c != text.end(); c++)
	{
		Character pCh;
		if (getCharInfo(font_index, *c, pCh))
		{
			GLfloat w = pCh.Size.x * scalex;
			wmax += w;
		}
	}
	return wmax;
}

#define minvalue(a,b)  (((a)>(b))?(b):(a))
#define maxvalue(a,b)  (((a)<(b))?(b):(a))

GLfloat CFontManager::getTextInfoHeight(int font_index, const std::wstring &text, float scaley)
{
	GLfloat hmax = 0.0;
	std::wstring::const_iterator c;
	for (c = text.begin(); c != text.end(); c++)
	{
		Character pCh;
		if (getCharInfo(font_index, *c, pCh))
		{
			GLfloat h = pCh.Size.y * scaley;
			hmax = maxvalue(hmax, h);
		}
	}
	return hmax;
}

bool CFontManager::getTextInfo(int font_index, const std::wstring &text, float x, float y, float scalex, float scaley, ENUM_TEXT_ALIGN alignType, std::list<std::tuple<unsigned int, unsigned int, float, float, float, float, float> >&ret)
{
	// Iterate through all characters
	if (alignType & ENUM_TEXT_ALIGN_HOR_RIGHT)
	{
		std::wstring::const_reverse_iterator c;
		for (c = text.rbegin(); c != text.rend(); c++)
		{
			Character pCh;
			if (getCharInfo(font_index, *c, pCh))
			{
				x -= (pCh.Advance >> 6) * scalex;
				GLfloat xpos = x - pCh.Bearing.x * scalex;
				GLfloat ypos = y;
				if (alignType & ENUM_TEXT_ALIGN_VER_CENTER)
				{
					ypos = y - (pCh.Size.y - pCh.Bearing.y) * scaley;
				}
				GLfloat w = pCh.Size.x * scalex;
				GLfloat h = pCh.Size.y * scaley;
				ret.push_back(std::make_tuple(pCh.TextureID, pCh.m_code, xpos, ypos, w, h, 0));
			}
		}
	}
	else
	{
		std::wstring::const_iterator c;
		for (c = text.begin(); c != text.end(); c++)
		{
			Character pCh;
			if (getCharInfo(font_index, *c, pCh))
			{
				GLfloat xpos = x + pCh.Bearing.x * scalex;
				GLfloat ypos = y;
				if (alignType & ENUM_TEXT_ALIGN_VER_CENTER)
				{
					ypos = y - (pCh.Size.y - pCh.Bearing.y) * scaley;
				}
				GLfloat w = pCh.Size.x * scalex;
				GLfloat h = pCh.Size.y * scaley;
				ret.push_back(std::make_tuple(pCh.TextureID, pCh.m_code, xpos, ypos, w, h, 0));
				x += (pCh.Advance >> 6) * scalex;
			}
		}
	}
	return true;
}

bool CFontManager::getTextInfo(int font_index, const std::wstring& text, tagTextInfo &textInfo)
{
	// Iterate through all characters
	if (textInfo.alignType & ENUM_TEXT_ALIGN_HOR_RIGHT)
	{
		std::wstring::const_reverse_iterator c;
		for (c = text.rbegin(); c != text.rend(); c++)
		{
			Character pCh;
			if (getCharInfo(font_index, *c, pCh))
			{
				pCh.yposoffset = 0;
				textInfo.m_texturedList.emplace_back(std::move(pCh));
			}
		}
	}
	else
	{
		std::wstring::const_iterator c;
		for (c = text.begin(); c != text.end(); c++)
		{
			Character pCh;
			if (getCharInfo(font_index, *c, pCh))
			{
				pCh.yposoffset = 0;
				textInfo.m_texturedList.emplace_back(std::move(pCh));
			}
		}
	}
	return true;
}

int CFontManager::getFontTall(int font_index)
{
	int i = CONVERT_FONT_INDEX(font_index);

	if (i == -1)
	{
		return false;
	}

	CFont *font = m_fonts[i];

	return font->getFontTall();
}





