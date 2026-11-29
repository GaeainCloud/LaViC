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

#ifndef PICKINGTEXTURE_H
#define	PICKINGTEXTURE_H


#include "gaeactor_presentation_global.h"
class QOpenGLExtraFunctions;
class GAEACTOR_PRESENTATION_EXPORT PickingTexture
{
public:
    PickingTexture(QOpenGLExtraFunctions* _pQOpenGLExtraFunctions);

    ~PickingTexture();

    bool Init(unsigned int WindowWidth, unsigned int WindowHeight);

    void EnableWriting();
    
    void DisableWriting();
    
    struct PixelInfo {
        float ObjectID;
        float DrawID;
        float PrimID;
        
        PixelInfo()
        {
            ObjectID = 0.0f;
            DrawID = 0.0f;
            PrimID = 0.0f;
        }
    };

    PixelInfo ReadPixel(unsigned int x, unsigned int y);
private:
    void release();
    
private:
    unsigned int m_fbo;
    unsigned int m_pickingTexture;
    unsigned int m_depthTexture;
    unsigned int m_width;
    unsigned int m_height;
    QOpenGLExtraFunctions* m_pQOpenGLExtraFunctions;
};

#endif	/* PICKINGTEXTURE_H */

