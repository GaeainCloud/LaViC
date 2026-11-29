#include "IconItem.hpp"

//#include <gles2/gl2.h>
#include <QDebug>
//#include <FreeImage/FreeImage.h>
//#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>
#include <iostream>
#include <QOpenGLExtraFunctions>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtx/quaternion.hpp>
#include <glm/gtx/matrix_decompose.hpp>
#include <glm/gtx/euler_angles.hpp>
#include "components/function.h"
#include "maprender.h"
#include "pickidmanager.h"
#include "settingsconfig.h"

IconItem::IconItem(MapRender* _pMapRender, bool bTop)
    :m_pQOpenGLExtraFunctions(nullptr)
    , m_pMapRender(_pMapRender)
    , m_bWaypoint(bTop)
{
    _width = 0;
    _height = 0;
    _TEXTURID = 0;

    uv[0] = 0;
    uv[1] = 0;
    uv[2] = 1;
    uv[3] = 0;
    uv[4] = 0;
    uv[5] = 1;
    uv[6] = 1;
    uv[7] = 1;

}

void IconItem::initOpenglFunc(QOpenGLExtraFunctions* _pQOpenGLExtraFunctions)
{
	m_pQOpenGLExtraFunctions = _pQOpenGLExtraFunctions;
	checkCreateIcon();
}

void IconItem::createIcon(double w_pixel_mters, double h_pixel_mters, const char* fileName)
{
	m_iconpath = fileName;
	//m_scale = scale;
	m_w_pixel_mters = w_pixel_mters;
	m_h_pixel_mters = h_pixel_mters;
	m_bNeedCreateIcon = true;
	checkCreateIcon();
}

void IconItem::checkCreateIcon()
{
	if (m_bNeedCreateIcon && m_pQOpenGLExtraFunctions)
	{
		m_bNeedCreateIcon = false;
		createTexture(_width, _height);
		createImage(m_iconpath.c_str());
	}
}

void IconItem::createTexture(int width, int height)
{
    m_pQOpenGLExtraFunctions->glGenTextures(1, &_TEXTURID);
    m_pQOpenGLExtraFunctions->glBindTexture(GL_TEXTURE_2D, _TEXTURID);
    //m_pQOpenGLExtraFunctions->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    //m_pQOpenGLExtraFunctions->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    m_pQOpenGLExtraFunctions->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    m_pQOpenGLExtraFunctions->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    m_pQOpenGLExtraFunctions->glTexImage2D(
        GL_TEXTURE_2D,      //! 指定是二维图片
        0,                  //! 指定为第一级别，纹理可以做mipmap,即lod,离近的就采用级别大的，远则使用较小的纹理
        GL_RGBA,            //! 纹理的使用的存储格式
		width,
		height,
        0,                  //! 是否的边
        GL_RGBA,                //! 数据的格式，bmp中，windows,操作系统中存储的数据是bgr格式
        GL_UNSIGNED_BYTE,   //! 数据是8bit数据
        0
        );
    m_pQOpenGLExtraFunctions->glBindTexture(GL_TEXTURE_2D, 0);

}

bool IconItem::createImage(const char* fileName)
{
    int width, height, nrChannels;
    unsigned char *pixels = stbi_load(fileName, &width, &height, &nrChannels, 0);
    _width = width;
    _height = height;
    if (pixels)
    {
        m_pQOpenGLExtraFunctions->glBindTexture(GL_TEXTURE_2D, _TEXTURID);
        m_pQOpenGLExtraFunctions->glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, _width, _height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
        m_pQOpenGLExtraFunctions->glGenerateMipmap(GL_TEXTURE_2D);
    }
    else
    {
        std::cout << "Failed to load texture" << std::endl;
    }
    stbi_image_free(pixels);
    return true;
}

void IconItem::updateScale(double w_pixel_mters, double h_pixel_mters)
{
	m_w_pixel_mters = w_pixel_mters;
	m_h_pixel_mters = h_pixel_mters;
    //m_scale = 1.0;
	//std::cout << m_scale << std::endl;
    redrawData();
}

void IconItem::updateIconVertex(IconVertex &iconvertex,const QPointF& screenpos, double _pixel_x, double _pixel_y)
{
	if (m_bWaypoint)
	{
		iconvertex.lefttop.x = screenpos.x() - _pixel_x / 2;
		iconvertex.lefttop.y = screenpos.y() + _pixel_y;
		iconvertex.righttop.x = screenpos.x() + _pixel_x / 2;
		iconvertex.righttop.y = screenpos.y() + _pixel_y;
		iconvertex.leftbottom.x = screenpos.x() - _pixel_x / 2;
		iconvertex.leftbottom.y = screenpos.y();
		iconvertex.rightbottom.x = screenpos.x() + _pixel_x / 2;
		iconvertex.rightbottom.y = screenpos.y();
	}
	else
	{
		iconvertex.lefttop.x = screenpos.x() - _pixel_x / 2;
		iconvertex.lefttop.y = screenpos.y() + _pixel_y / 2;
		iconvertex.righttop.x = screenpos.x() + _pixel_x / 2;
		iconvertex.righttop.y = screenpos.y() + _pixel_y / 2;
		iconvertex.leftbottom.x = screenpos.x() - _pixel_x /2;
		iconvertex.leftbottom.y = screenpos.y() - _pixel_y / 2;
		iconvertex.rightbottom.x = screenpos.x() + _pixel_x / 2;
		iconvertex.rightbottom.y = screenpos.y() - _pixel_y / 2;
	}
}

void IconItem::updatepiexl(IconVertex &iconvertex, const QPointF &screenpos, const iconinfo& info)
{
	double _pixel_x;
	double _pixel_y;
	if (info.bScale)
	{
		_pixel_x = info.fsize / m_w_pixel_mters;
		_pixel_y = info.fsize / m_h_pixel_mters;
	}
	else
	{
		_pixel_x = info.fsize *_width;
		_pixel_y = info.fsize *_height;
	}
	if (info.bSelect)
	{
		_pixel_x *= 2;
		_pixel_y *= 2;
	}
	updateIconVertex(iconvertex, screenpos, _pixel_x, _pixel_y); 
}
void IconItem::appendPos(uint64_t id, const LAT_LNG& pos, float pitch, float roll, float yaw, float fsize, bool bNeedTrans84GC, bool bScale)
{
    LAT_LNG curpos{pos.lat, pos.lng};
    if (!SettingsConfig::getInstance().lavic_desktop_cfg().m_showmap)
	{
		if (bNeedTrans84GC && m_pMapRender->bTransfer())
		{
			auto corretgeo = projectionmercator::ProjectionEPSG3857::wgs84_to_gcj02(curpos.lat, curpos.lng);
            curpos = corretgeo;
		}
	}
	else
	{
		if (m_pMapRender->bTransfer())
		{
			auto corretgeo = projectionmercator::ProjectionEPSG3857::wgs84_to_gcj02(curpos.lat, curpos.lng);
            curpos = corretgeo;
		}
	}
    Mercator cworldpos = FunctionAssistant::latLng2WebMercator(curpos);
    auto itor = m_vertexinfo.find(id);
    if (itor != m_vertexinfo.end())
    {
        auto & info = itor->second;
        info.pos = pos;
        Mercator & centerworldpo = info.merpos;
        IconVertex &iconvertex = info.uv;

        info.pitch = pitch;
        info.roll = roll;
        info.yaw = yaw;
		info.fsize = fsize;
		info.bScale = bScale;
		
		bool &bUpdate = info.bUpdate;
        auto  screenpos = m_pMapRender->worldToScreenF(cworldpos);

		updatepiexl(iconvertex, screenpos, info);

        centerworldpo = std::move(cworldpos);
        bUpdate = true;
    }
    else
    {
        IconVertex iconvertex;
        auto  screenpos = m_pMapRender->worldToScreenF(cworldpos);
		iconinfo info{ pos, std::move(cworldpos), std::move(iconvertex), pitch, roll, yaw, true,false,fsize,bScale,bNeedTrans84GC,true};


		updatepiexl(iconvertex, screenpos, info);

        if(m_pMapRender->eRenderMode() == MapRender::E_RENDER_MODE_SELECT || m_pMapRender->eRenderMode() == MapRender::E_RENDER_MODE_SELECT_PATH)
        {
            PickIdManager::getInstance().appendId(EVENT_KEY_TYPE{id,id,id}, PickIdManager::E_ITEM_TYPE_ICON);
        }
        m_vertexinfo.insert(std::make_pair(id, std::move(info)));
    }
}
void IconItem::clear_Items()
{
	m_vertexinfo.clear();
}

void IconItem::updateInstanceVisiable(uint64_t id, bool bVisiable)
{
	auto itor = m_vertexinfo.find(id);
	if (itor != m_vertexinfo.end())
	{
		itor->second.bVisiable = bVisiable;
	}
}

void IconItem::clearItem(uint64_t id)
{
    auto itor = m_vertexinfo.find(id);
    if (itor != m_vertexinfo.end())
    {
		m_vertexinfo.erase(itor);
    }
}

bool IconItem::isContainsItem(uint64_t id)
{
	auto itor = m_vertexinfo.find(id);
	if (itor != m_vertexinfo.end())
	{
		return true;
	}
	return false;
}

void IconItem::render(Shader* mapshader, glm::mat4 &_mat_projection, bool bPickMode)
{
	checkCreateIcon();
	if (m_pQOpenGLExtraFunctions)
	{
		auto itor = m_vertexinfo.begin();
		while (itor != m_vertexinfo.end())
		{
			if (!itor->second.bVisiable)
			{
				itor++;
				continue;
			}
			auto &id = itor->first;
			auto & info = itor->second;
			Mercator & centerworldpo = info.merpos;
			IconVertex &iconvertex = info.uv;
			float &pitch = info.pitch;
			float &roll = info.roll;
			float &yaw = info.yaw;
			float &fsize = info.fsize;
			bool &bUpdate = info.bUpdate;

			//if(bUpdate)
			{
				glm::mat4 _mat_view = glm::mat4(1.0f);//创建一个单位矩阵
				glm::mat4 _mat_model = glm::mat4(1.0f);//创建一个单位矩阵
				QRectF rc(QPointF(iconvertex.lefttop.x, iconvertex.lefttop.y), QPointF(iconvertex.rightbottom.x, iconvertex.rightbottom.y));
				_mat_model = glm::translate(_mat_model, glm::vec3(rc.center().x(), rc.center().y(), 0));
				//_mat_model = glm::scale(_mat_model, glm::vec3(fsize, fsize, fsize));
				_mat_model = glm::rotate(_mat_model, glm::radians(-yaw), glm::vec3(0, 0, 1));
				//_mat_model = glm::rotate(_mat_model, glm::radians(pitch), glm::vec3(0, 1, 0));
				//_mat_model = glm::rotate(_mat_model, glm::radians(roll), glm::vec3(1, 0, 0));
				_mat_model = glm::translate(_mat_model, glm::vec3(-rc.center().x(), -rc.center().y(), 0));

				glm::mat4 _mat_mvp = _mat_projection * _mat_view * _mat_model;
				mapshader->setMat4("_MVP", _mat_mvp);
				if (bPickMode)
				{
					auto cl = PickIdManager::getInstance().getColor(EVENT_KEY_TYPE{ id,id,id });
					mapshader->setVec4("gColor", cl);
				}
				m_pQOpenGLExtraFunctions->glBindTexture(GL_TEXTURE_2D, _TEXTURID);
				mapshader->setVertexAttribPointer("_position", (float*)(&iconvertex));
				mapshader->setVertexAttribPointer("_uv", uv);
				m_pQOpenGLExtraFunctions->glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
				m_pQOpenGLExtraFunctions->glBindTexture(GL_TEXTURE_2D, 0);
			}

			bUpdate = false;
			itor++;
		}
	}
}

void IconItem::redrawData()
{
    auto itor = m_vertexinfo.begin();
    while (itor != m_vertexinfo.end())
    {
        auto & info = itor->second;
        LAT_LNG curpos = info.pos;
        Mercator & centerworldpo = info.merpos;
        if (!SettingsConfig::getInstance().lavic_desktop_cfg().m_showmap)
		{
			if (info.bNeedTrans84GC && m_pMapRender->bTransfer())
			{
				auto corretgeo = projectionmercator::ProjectionEPSG3857::wgs84_to_gcj02(curpos.lat, curpos.lng);
                curpos = corretgeo;
			}
		}
		else
		{
			if (m_pMapRender->bTransfer())
			{
				auto corretgeo = projectionmercator::ProjectionEPSG3857::wgs84_to_gcj02(curpos.lat, curpos.lng);
                curpos = corretgeo;
			}
		}

        centerworldpo = FunctionAssistant::latLng2WebMercator(curpos);
        auto  screenpos = m_pMapRender->worldToScreenF(centerworldpo);
        IconVertex &iconvertex = info.uv;
        bool &bUpdate = info.bUpdate;
        bool &bSelect = info.bSelect;

		updatepiexl(iconvertex, screenpos, info);

        bUpdate = true;
        itor++;
    }
}

void IconItem::updateIconSelect(uint64_t id, bool bSelect)
{
    auto updateSelectStatus=[&](iconinfo &info){
        LAT_LNG curpos = info.pos;
        Mercator & centerworldpo = info.merpos;
        if (!SettingsConfig::getInstance().lavic_desktop_cfg().m_showmap)
		{
			if (info.bNeedTrans84GC && m_pMapRender->bTransfer())
			{
				auto corretgeo = projectionmercator::ProjectionEPSG3857::wgs84_to_gcj02(curpos.lat, curpos.lng);
                curpos = corretgeo;
			}
		}
		else
		{
			if (m_pMapRender->bTransfer())
			{
				auto corretgeo = projectionmercator::ProjectionEPSG3857::wgs84_to_gcj02(curpos.lat, curpos.lng);
                curpos = corretgeo;
			}
		}
        centerworldpo = FunctionAssistant::latLng2WebMercator(curpos);
        auto  screenpos = m_pMapRender->worldToScreenF(centerworldpo);
        IconVertex &iconvertex = info.uv;
        bool &bUpdate = info.bUpdate;

		updatepiexl(iconvertex, screenpos, info);

        bUpdate = true;
    };
    auto _vertexinfoitor = std::find_if(m_vertexinfo.begin(),
                                        m_vertexinfo.end(),
                                        [&](const std::unordered_map<uint64_t, iconinfo> ::value_type &vt){
                                            return vt.second.bSelect && vt.first != id;
                                        });
    if (_vertexinfoitor != m_vertexinfo.end())
    {
        auto & info = _vertexinfoitor->second;
        info.bSelect = false;
        updateSelectStatus(info);
    }

    auto itor = m_vertexinfo.find(id);
    if (itor != m_vertexinfo.end())
    {
        auto & info = itor->second;
        info.bSelect = bSelect;
        updateSelectStatus(info);
    }
}

