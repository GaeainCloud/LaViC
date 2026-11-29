/*
        Copyright 2011 Etay Meiri

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

#ifndef PICKINGOBJECT_H
#define	PICKINGOBJECT_H

#include "gaeactor_presentation_global.h"
#include <stdint.h>
class QOpenGLExtraFunctions;
class GAEACTOR_PRESENTATION_EXPORT PickingObject
{
public:
    PickingObject(QOpenGLExtraFunctions* _pQOpenGLExtraFunctions);

    ~PickingObject();

    bool Init(unsigned int WindowWidth, unsigned int WindowHeight);

    void EnableWriting();
    
    void DisableWriting();

    uint32_t ReadPixel(unsigned int x, unsigned int y);
private:
    void release();
private:
    unsigned int m_fbo;
    unsigned int m_pickingcolor;
    unsigned int m_depthbuffer;
    unsigned int m_width;
    unsigned int m_height;
    QOpenGLExtraFunctions* m_pQOpenGLExtraFunctions;
};

#endif	/* PICKINGTEXTURE_H */

