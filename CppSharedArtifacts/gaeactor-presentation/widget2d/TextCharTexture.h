#ifndef TEXTCHARTEXTURE_H
#define TEXTCHARTEXTURE_H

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


#include "TextCharacter.h"

#define DEFAULT_FONT_SIZE (16)

struct xCharTexture
{
	GLuint  m_texID;
	wchar_t m_chaID;
	int     m_Width;
	int     m_Height;

	int     m_adv_x;
	int     m_adv_y;
	int     m_delta_x;
	int     m_delta_y;

	double m_x;
	double m_y;
	bool bScreen;
	double show_w;
	double show_h;
	double ch_x;
	double ch_y;
public:
	xCharTexture()
	{
		m_texID = 0;
		m_chaID = 0;
		m_Width = 0;
		m_Height = 0;

		m_adv_x = 0;
		m_adv_y = 0;
		m_delta_x = 0;
		m_delta_y = 0;

		show_w = 0.0;
		show_h = 0.0;
		ch_x = 0.0;
		ch_y = 0.0;
	}
};

//enum ENUM_TEXT_ALIGN
//{
//	ENUM_TEXT_ALIGN_HOR_LEFT = 0x01,
//	ENUM_TEXT_ALIGN_HOR_CENTER = 0x02,
//	ENUM_TEXT_ALIGN_HOR_RIGHT = 0x04,
//
//	ENUM_TEXT_ALIGN_VER_TOP = 0x10,
//	ENUM_TEXT_ALIGN_VER_CENTER = 0x20,
//	ENUM_TEXT_ALIGN_VER_BOTTOM = 0x40
//};

#define minvalue(a,b)  (((a)>(b))?(b):(a))
#define maxvalue(a,b)  (((a)<(b))?(b):(a))
struct tagTextChars
{
	glm::vec3 color;
	glm::mat4 projectMatrix;
	ENUM_TEXT_ALIGN alignType;
	bool bTransfer;
	bool bScreen;
    LAT_LNG latlng;
	double m_x;
	double m_y;
	double m_scalex;
	double m_scaley;
	int m_max_w;
	int m_max_h;
	std::vector<xCharTexture> m_texturedList;

	GLfloat xpos_start = 0;
	GLfloat ypos_start = 0;
	GLfloat m_w = 0;
	GLfloat m_h = 0;
	bool bVisiable = true;
	tagTextChars()
	{
		m_max_w = 900;
		m_max_h = 25;
	}
	void calcTextInfo(float scalex, float scaley)
	{
#if 1
		m_scalex = scalex * 5;
		m_scaley = scaley * 5;
#else
		m_scalex = 1;
		m_scaley = 1;
#endif

		if (bScreen)
		{
			m_scalex = 1;
			m_scaley = 1;
		}
		posCalc();
	}

	void posCalc()
	{
		xpos_start = std::numeric_limits<double>::max();
		ypos_start = std::numeric_limits<double>::max();
		m_w = 0;
		m_h = 0;
		double xx = m_x;
		double yy = m_y;
		double sy = yy;
		double scale_maxW = m_max_w * m_scalex;
		double scale_maxH = m_max_h * m_scaley;
		double height = 5 * m_scaley;
		if (alignType & ENUM_TEXT_ALIGN_HOR_RIGHT)
		{
			double sx = xx + scale_maxW;
			for (auto c = m_texturedList.begin(); c != m_texturedList.end(); c++)
			{
				xCharTexture &pCh = *c;
				pCh.m_x = m_scalex;
				pCh.m_y = m_scaley;
				pCh.bScreen = bScreen;
				if (pCh.m_chaID == '\n')
				{
					//����
					m_w = maxvalue(((xx + scale_maxW) - sx), m_w);
					sx = xx + scale_maxW;
					sy += scale_maxH + height;
					continue;
				}
				//�������ź���ַ��Ŀ�Ⱥ͸߶�
				pCh.show_w = pCh.m_Width * m_scalex;
				pCh.show_h = pCh.m_Height * m_scaley;

				//�������ź���ַ�����ʾλ��
				pCh.ch_x = sx - pCh.m_delta_x * m_scalex;
				pCh.ch_y = sy /*- pCh.show_h - (double)(pCh.m_delta_y) * m_scaley*/;
				xpos_start = minvalue(pCh.ch_x, xpos_start);
				ypos_start = minvalue(pCh.ch_y, ypos_start);
				//ͳ��һ�е����ĸ߶�
				if (scale_maxH < pCh.show_h)
				{
					scale_maxH = pCh.show_h;
				}
				//�ۼƵ�ǰ���ַ����е���ʾλ��

				sx -= pCh.m_adv_x*m_scalex;
				m_w = maxvalue(((xx + scale_maxW) - sx), m_w);
				if (sx < xx)
				{
					//����һ����������� ����
					sx = xx + scale_maxW;
					sy += scale_maxH + height;
				}
			}
			m_h = sy + scale_maxH + height - yy;
		}
		else
		{
			double sx = xx;
			for (auto c = m_texturedList.begin(); c != m_texturedList.end(); c++)
			{
				xCharTexture &pCh = *c;
				pCh.m_x = m_scalex;
				pCh.m_y = m_scaley;
				pCh.bScreen = bScreen;
				if (pCh.m_chaID == '\n')
				{
					//����
					m_w = maxvalue((sx - xx), m_w);
					sx = xx;
					sy += scale_maxH + height;
					continue;
				}
				//�������ź���ַ��Ŀ�Ⱥ͸߶�
				pCh.show_w = pCh.m_Width * m_scalex;
				pCh.show_h = pCh.m_Height * m_scaley;

				//�������ź���ַ�����ʾλ��
				pCh.ch_x = sx + pCh.m_delta_x * m_scalex;
				pCh.ch_y = sy /*- pCh.show_h - (double)(pCh.m_delta_y) * m_scaley*/;
				xpos_start = minvalue(pCh.ch_x, xpos_start);
				ypos_start = minvalue(pCh.ch_y, ypos_start);

				//ͳ��һ�е����ĸ߶�
				if (scale_maxH < pCh.show_h)
				{
					scale_maxH = pCh.show_h;
				}
				//�ۼƵ�ǰ���ַ����е���ʾλ��

				sx += pCh.m_adv_x*m_scalex;
				m_w = maxvalue((sx - xx), m_w);
				if (sx > xx + scale_maxW)
				{
					//����һ����������� ����
					sx = xx;
					sy += scale_maxH + height;
				}
			}

			m_h = sy + scale_maxH + height - yy;
		}
	}
};

class FontItem
{
public:
	FontItem();
	~FontItem();
	bool create(FT_Library library, const char *filename, int fontszie, bool bold, bool italic, bool antialias);
	void release(void);
	bool getCharInfo(int fontsize, const wchar_t& code, xCharTexture &ch);

	void vSetFontSize(int u32Size);

private:
	bool loadChar(const wchar_t& code, xCharTexture *metrics);
	typedef std::unordered_map<wchar_t, xCharTexture *> CHAR_MAP;

	typedef std::unordered_map<int, CHAR_MAP> SIZE_CHAR_MAP;

	FT_Library              m_library;
	FT_Face                 m_face;
	bool                    m_antialias;
	bool                    m_bold;

	int						m_fontsize;

	CHAR_MAP                m_chars;

	SIZE_CHAR_MAP			m_SizeChars;
};

class FontsManager
{
public:
	FontsManager();
	~FontsManager();
	bool initialize(void);
	void release(void);
	int createFontInstance(const char *filename, int fontsize, bool bold, bool italic, bool antialias);
	void releaseFontInstance(void);
	bool getCharInfo(int font_index, int fontsize, const wchar_t& code, xCharTexture &ch);
	bool getTextInfo(int font_index, int fontsize, const std::wstring& text, tagTextChars &textInfo);

private:
	FT_Library                m_library;
	std::vector<FontItem *>    m_fonts;
};
#endif






