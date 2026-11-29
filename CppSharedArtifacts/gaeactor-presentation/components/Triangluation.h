#ifndef TRIANGUATION_H
#define TRIANGUATION_H
//#include <QKeyEvent>
#include <vector>

#include "gaeactor_presentation_global.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <QDateTime>
#include <QTimer>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtx/quaternion.hpp>
#include <glm/gtx/matrix_decompose.hpp>
#include <glm/gtx/euler_angles.hpp>
#include <QOpenGLContext>
#include <QSurface>
#include "base_define.h"


#include <iostream>
#include <glm/fwd.hpp>




#pragma pack(1)
struct tagIndex
{
    unsigned int m_a;
    unsigned int m_b;
    unsigned int m_c;
    tagIndex()
        :m_a(0),
        m_b(0),
        m_c(0)
    {}
    tagIndex(unsigned int a, unsigned int b, unsigned int c)
        :m_a(a),
        m_b(b),
        m_c(c)
    {
    }
};
#pragma pack()
typedef tagIndex TRIANGLE;

class GAEACTOR_PRESENTATION_EXPORT TriangluationHelper
{
public:
	TriangluationHelper();
	~TriangluationHelper();


    static std::vector< std::vector<LAT_LNG> > generateTriangleByGPC(std::vector<LAT_LNG>& _points);
    static std::tuple< std::vector<TRIANGLE>, std::vector<LAT_LNG>> generateTriangleByTriangle(std::vector<LAT_LNG>& _points);
private:

};


#endif
