#ifndef TEXTCHARACTER_H
#define TEXTCHARACTER_H

#include <list>
#include <map>
#include <ft2build.h>
#include FT_FREETYPE_H
#include FT_BITMAP_H
#include FT_OUTLINE_H

#include <map>
#include <vector>
#ifdef CreateFont
#undef CreateFont
#endif
#include <QOpenGLExtraFunctions>
#include <glm/matrix.hpp>
#include "base_define.h"


#define minvalue(a,b)  (((a)>(b))?(b):(a))
#define maxvalue(a,b)  (((a)<(b))?(b):(a))

struct Character {
	int m_code;
	GLuint TextureID;   // ID handle of the glyph texture
	glm::ivec2 Size;    // Size of glyph
	glm::ivec2 Bearing;  // Offset from baseline to left/top of glyph
	GLuint Advance;    // Horizontal offset to advance to next glyph

	GLfloat xpos;
	GLfloat ypos;
	GLfloat w;
	GLfloat h;
	GLfloat yposoffset;
};

enum ENUM_TEXT_ALIGN
{
	ENUM_TEXT_ALIGN_HOR_LEFT = 0x01,
	ENUM_TEXT_ALIGN_HOR_CENTER = 0x02,
	ENUM_TEXT_ALIGN_HOR_RIGHT = 0x04,

	ENUM_TEXT_ALIGN_VER_TOP = 0x10,
	ENUM_TEXT_ALIGN_VER_CENTER = 0x20,
	ENUM_TEXT_ALIGN_VER_BOTTOM = 0x40
};

struct tagTextInfo
{
	glm::vec3 color;
	glm::mat4 projectMatrix;
	ENUM_TEXT_ALIGN alignType;
	bool bTransfer;
    LAT_LNG latlng;
	double m_x;
	double m_y;
	double m_scalex;
	double m_scaley;
	float m_size;
	std::vector<Character> m_texturedList;
	GLfloat wmax;
	GLfloat hmax;

	GLfloat xpos_start = 0;
	GLfloat ypos_start = 0;
	GLfloat m_w = 0;
	GLfloat m_h = 0;
	void calcTextInfo(float scalex, float scaley)
	{
		m_scalex = m_size * scalex;
		m_scaley = m_size * scaley;
		baseCalc();
		parseCalc();
		boundaryCalc();
	}

	void boundaryCalc()
	{
		xpos_start = 0;
		ypos_start = 0;
		m_w = 0;
		m_h = 0;
		auto itor2 = m_texturedList.cbegin();
		while (itor2 != m_texturedList.cend())
		{
			if (itor2 == m_texturedList.cbegin())
			{
				xpos_start = (*itor2).xpos;
				ypos_start = (*itor2).ypos;
			}
			m_w += (*itor2).w;
			m_h = maxvalue(m_h, (*itor2).h);
			itor2++;
		}
	}
	void baseCalc()
	{
		// Iterate through all characters
		if (alignType & ENUM_TEXT_ALIGN_HOR_RIGHT)
		{
			float x = m_x;
			float y = m_y;
			for (auto c = m_texturedList.begin(); c != m_texturedList.end(); c++)
			{
				Character &pCh = *c;
				x -= (pCh.Advance >> 6) * m_scalex;
				pCh.xpos = x - pCh.Bearing.x * m_scalex;
				pCh.ypos = y;
				if (alignType & ENUM_TEXT_ALIGN_VER_CENTER)
				{
					pCh.ypos = y - (pCh.Size.y - pCh.Bearing.y) * m_scaley;
				}
				pCh.w = pCh.Size.x * m_scalex;
				pCh.h = pCh.Size.y * m_scaley;
			}
		}
		else
		{
			float x = m_x;
			float y = m_y;
			for (auto c = m_texturedList.begin(); c != m_texturedList.end(); c++)
			{
				Character &pCh = *c;
				pCh.xpos = x + pCh.Bearing.x * m_scalex;
				pCh.ypos = y;
				if (alignType & ENUM_TEXT_ALIGN_VER_CENTER)
				{
					pCh.ypos = y - (pCh.Size.y - pCh.Bearing.y) * m_scaley;
				}
				pCh.w = pCh.Size.x * m_scalex;
				pCh.h = pCh.Size.y * m_scaley;
				x += (pCh.Advance >> 6) * m_scalex;
			}
		}
	}
	void parseCalc()
	{
		wmax = 0.0;
		hmax = 0.0;
		GLfloat hmin = 9999.0;

		GLfloat xmin = 9999.0;
		GLfloat ymin = 9999.0;
		GLfloat ymax = 0.0;
		auto itor2 = m_texturedList.cbegin();
		while (itor2 != m_texturedList.cend())
		{
			const Character & val = *itor2;
			GLfloat w = val.w;
			GLfloat h = val.h;
			wmax += w;
			hmax = maxvalue(hmax, h);
			hmin = minvalue(hmin, h);
			itor2++;
		}

		auto itor3 = m_texturedList.begin();
		while (itor3 != m_texturedList.end())
		{
			auto & val = *itor3;
			GLfloat &xpos = val.xpos;
			GLfloat &ypos = val.ypos;
			GLfloat w = val.w;
			if (alignType & ENUM_TEXT_ALIGN_HOR_LEFT)
			{
				xpos = xpos;
			}
			if (alignType & ENUM_TEXT_ALIGN_HOR_CENTER)
			{
				xpos = xpos - wmax / 2;
			}
			ypos = ypos + hmax;
			xmin = minvalue(xpos, xmin);
			ymin = minvalue(ypos, ymin);
			ymax = maxvalue(ypos, ymax);
			itor3++;
		}


		auto itor4 = m_texturedList.begin();
		while (itor4 != m_texturedList.end())
		{
			auto & val = *itor4;
			GLuint code = val.m_code;
			GLfloat &ypos = val.ypos;			
			GLfloat &yposoffset = val.yposoffset;
			if (code == 45)
			{
				if (!(ypos - ymax < 0.000001 && ypos - ymin < 0.000001))
				{
					yposoffset = 5;
				}
			}
			itor4++;
		}
	}
};

typedef unsigned char byte;

// Q_DECLARE_FLAGS(Alignment, AlignmentFlag)
// Q_DECLARE_OPERATORS_FOR_FLAGS(Alignment)

class CFontManager
{
public:
	CFontManager();
	~CFontManager();
	bool initialize(void);
	void release(void);
	int createFontInstance(const char *filename, int face, int tall, bool bold, bool italic, bool antialias);
	void releaseFontInstance(void);
	bool getCharInfo(int font_index, int code, Character &ch);
	bool getTextInfo(int font_index, const std::wstring& text, float x, float y, float scalex, float scaley, ENUM_TEXT_ALIGN alignType, std::list<std::tuple<unsigned int, unsigned int, float, float, float, float, float> > &textlist);
	bool getTextInfo(int font_index, const std::wstring& text, tagTextInfo &textInfo);
	float getTextInfoWidth(int font_index, const std::wstring& text, float scalex);
	float getTextInfoHeight(int font_index, const std::wstring& text, float scaley);
	int getFontTall(int font_index);

private:
	class CFont
	{
	public:
		CFont();
		~CFont();
		bool create(FT_Library library, const char *filename, FT_Long face_index, int tall, bool bold, bool italic, bool antialias);
		void release(void);
		bool getCharInfo(int code, Character &ch);
		int getFontTall(void);

	private:
		bool loadChar(int code, Character &metrics);
		typedef std::map<int, Character *> TCharMap;

		FT_Library                m_library;
		FT_Face                    m_face;
		bool                    m_antialias;
		bool                    m_bold;
		int                        m_tall;
#if 0
		int                        m_rgbaSize;
		unsigned char                    *m_rgba;
#endif
		TCharMap                m_chars;
	};

	FT_Library                m_library;
	std::vector<CFont *>    m_fonts;
};
#endif






