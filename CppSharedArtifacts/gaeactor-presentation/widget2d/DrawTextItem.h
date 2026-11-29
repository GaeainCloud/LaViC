#ifndef DRAWTEXTITEM_H
#define DRAWTEXTITEM_H



#define COLOR_NUM (4)
#define GET_VERTEX(PTR,POSINDEX,VAL,AXIS)     \
    if(PTR)\
    {\
        VAL = PTR[3*(POSINDEX)+AXIS];\
    }

#define GET_COLOR(PTR,POSINDEX,VAL,AXIS)     \
    if(PTR)\
    {\
        VAL = PTR[COLOR_NUM*(POSINDEX)+AXIS];\
    }

#define GET_VERTEX_X(PTR,POSINDEX,VAL)      GET_VERTEX(PTR,POSINDEX,VAL,0)
#define GET_VERTEX_Y(PTR,POSINDEX,VAL)      GET_VERTEX(PTR,POSINDEX,VAL,1)
#define GET_VERTEX_Z(PTR,POSINDEX,VAL)      GET_VERTEX(PTR,POSINDEX,VAL,2)

#define GET_COLOR_R(PTR,POSINDEX,VAL)      GET_COLOR(PTR,POSINDEX,VAL,0)
#define GET_COLOR_G(PTR,POSINDEX,VAL)      GET_COLOR(PTR,POSINDEX,VAL,1)
#define GET_COLOR_B(PTR,POSINDEX,VAL)      GET_COLOR(PTR,POSINDEX,VAL,2)
#define GET_COLOR_A(PTR,POSINDEX,VAL)      GET_COLOR(PTR,POSINDEX,VAL,3)


#define SET_VERTEX(PTR,POSINDEX,VAL,AXIS)     \
    if(PTR)\
    {\
        PTR[3*(POSINDEX)+AXIS] = VAL;\
    }

#define SET_COLOR(PTR,POSINDEX,VAL,AXIS)     \
    if(PTR)\
    {\
        PTR[COLOR_NUM*(POSINDEX)+AXIS] = (1.0f*VAL/255.0f);\
    }

#define SET_VERTEX_X(PTR,POSINDEX,VAL)      SET_VERTEX(PTR,POSINDEX,VAL,0)
#define SET_VERTEX_Y(PTR,POSINDEX,VAL)      SET_VERTEX(PTR,POSINDEX,VAL,1)
#define SET_VERTEX_Z(PTR,POSINDEX,VAL)      SET_VERTEX(PTR,POSINDEX,VAL,2)

#define SET_VERTEX_XYZ(PTR,POSINDEX,VALX,VALY,VALZ)     \
    SET_VERTEX_X(PTR,POSINDEX,VALX)\
    SET_VERTEX_Y(PTR,POSINDEX,VALY)\
    SET_VERTEX_Z(PTR,POSINDEX,VALZ)

#define SET_COLOR_R(PTR,POSINDEX,VAL)      SET_COLOR(PTR,POSINDEX,VAL,0)
#define SET_COLOR_G(PTR,POSINDEX,VAL)      SET_COLOR(PTR,POSINDEX,VAL,1)
#define SET_COLOR_B(PTR,POSINDEX,VAL)      SET_COLOR(PTR,POSINDEX,VAL,2)
#define SET_COLOR_A(PTR,POSINDEX,VAL)      SET_COLOR(PTR,POSINDEX,VAL,3)

#define SET_COLOR_RGBA(PTR,POSINDEX,VALR,VALG,VALB,VALA)     \
    SET_COLOR_R(PTR,POSINDEX,VALR)\
    SET_COLOR_G(PTR,POSINDEX,VALG)\
    SET_COLOR_B(PTR,POSINDEX,VALB)\
    SET_COLOR_A(PTR,POSINDEX,VALA)


#define USING_SCALE_TEXT
#ifdef USING_SCALE_TEXT
#define TEXT_SCALE_SIZE (0.25)
#else
#define TEXT_SCALE_SIZE (0.2)
#endif

#include <QOpenGLExtraFunctions>
//#include <glad/glad.h>
#include <glm/matrix.hpp>
#include <QColor>
#include <QMap>
#include <QPair>

#include "TextCharacter.h"
#include "TextCharTexture.h"


class MapRender;
class DrawTextItem
{
public:
    DrawTextItem(MapRender* _pMapRender);
    ~DrawTextItem();
	void initOpenglFunc(QOpenGLExtraFunctions* _pQOpenGLExtraFunctions);
    void init();
    void create();
	void updateTexture(const xCharTexture &texturepos);
	void updateTexture(const Character &texturepos);
    void updateVertex();
    void setColor(GLfloat r,GLfloat g,GLfloat b,GLfloat a);
    void updateColor();

    void createVbo();
    void draw();
    void drawEle(GLint first,GLsizei count);
    void clear();
    int getIndex();

public:
    GLuint m_vao;
    GLuint  m_vboVertex;
    GLuint  m_vboColor;
    int m_pointsize;
    GLfloat * m_pVertices;
    GLfloat * m_pclolors;
    int m_usingNum;
    int m_bufferSize;
	QOpenGLExtraFunctions *m_QOpenGLExtraFunctions;

	MapRender* m_pMapRender;
};

#endif // DRAWITEM_H
