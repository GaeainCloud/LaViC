#ifndef ICONITEM_H
#define ICONITEM_H
#include <unordered_map>
#include "Shader.h"
#include "ProjectionEPSG3857.h"
#include "components/function.h"


#define ICON_SCALE_SIZE (0.05)
class QOpenGLExtraFunctions;
class MapRender;
class IconItem
{
#pragma pack(1)
    struct vertexStruct
    {
        float x;
        float y;

    };
    struct IconVertex
    {
        vertexStruct lefttop;
        vertexStruct righttop;
        vertexStruct leftbottom;
        vertexStruct rightbottom;
    };

#pragma pack()

	struct iconinfo
	{
		LAT_LNG pos;
		Mercator merpos;
		IconVertex uv;
		float pitch;
		float roll;
		float yaw;
		bool bUpdate;
		bool bSelect;
		float fsize;
		bool bScale;
		bool bNeedTrans84GC;
		bool bVisiable;
	};
public:
    IconItem(MapRender* _pMapRender,bool bTop = false);
public:
	void initOpenglFunc(QOpenGLExtraFunctions* _pQOpenGLExtraFunctions);
	void createIcon(double w_pixel_mters, double h_pixel_mters, const char* fileName);

    void appendPos(uint64_t id, const LAT_LNG& pos, float pitch, float roll, float yaw,float fsize, bool bNeedTrans84GC, bool bScale = true);
	void clear_Items(); 
	void clearItem(uint64_t id);
	void updateInstanceVisiable(uint64_t id,bool bVisiable);
	bool isContainsItem(uint64_t id);
	void updateScale(double w_pixel_mters,	double h_pixel_mters);
    void render(Shader* mapshader, glm::mat4 &_mat_projection,bool bPickMode);
    void redrawData();
    void updateIconSelect(uint64_t id,bool bSelect);
private:
	void checkCreateIcon();

	void createTexture(int width, int height);
	bool createImage(const char* fileName);
    void updateIconVertex(IconVertex &iconvertex,const QPointF& screenpos,double _scale_x, double _scale_y);

	void updatepiexl(IconVertex &iconvertex, const QPointF &screenpos, const iconinfo& info);
private:
	unsigned    _width;
	unsigned    _height;
	unsigned    _TEXTURID;

    std::unordered_map<uint64_t, iconinfo> m_vertexinfo;

	float uv[8] = {0};
	
	double m_w_pixel_mters;
	double m_h_pixel_mters;

    QOpenGLExtraFunctions * m_pQOpenGLExtraFunctions;

	MapRender* m_pMapRender;

    bool m_bWaypoint;
	std::string m_iconpath;
	bool m_bNeedCreateIcon;
};
#endif
