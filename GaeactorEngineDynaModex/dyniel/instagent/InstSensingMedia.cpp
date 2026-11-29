#include "InstSensingMedia.h"
#include "InstFieldMedia.h"
#include "InstSensingMediaSettingsBase.h"
#include "InstagentCommon.h"
#include "SphericalAngle.h"
#include "InstSensingMediaPhysics.h"
#include "InstSensingMediaTmpl.h"
#include "easy/profiler.h"
#include "head_define.h"
#include "LocationHelper.h"

#include "InstagentUtilities.h"
#include "InstFieldMedia.h"
#include "Instagent.h"
#include "GengineCommon.h"
#include "InstagentOodaChainLog.h"
#include "src/OriginalDateTime.h"
#include "runningmodeconfig.h"

#include <geos/geom/MultiPoint.h>
#include <geos/algorithm/ConvexHull.h>
#include <geos/geom/GeometryFactory.h>
#include <cmath>

namespace ifldmd {


static geos::geom::GeometryFactory::Ptr g_factory = geos::geom::GeometryFactory::create();
InstSensingMedia::InstSensingMedia(InstSensingMediaTmpl* smdtmpl, QObject* parent)
    : QObject(nullptr)
    , modulation_sig_(iagnt::InstagentCommon::generate_random_positive_uint64())
    , smdtmpl_(smdtmpl)
    , sph_angle_(new SphericalAngle(nullptr))
    , m_bPause(false)
    , sensor_direction_pitch(0.0)
    , sensor_direction_azimuth(0.0)
    , m_sense_update_immediately_func_callback(nullptr)
    , m_sensingmedia_ulid(iagnt::InstagentCommon::generate_random_positive_uint64())
    , m_offset_x_rt(0.0)
    , m_offset_y_rt(0.0)
    , m_offset_z_rt(0.0)
    , m_offset_roll_rt(0.0)
    , m_offset_pitch_rt(0.0)
    , m_offset_yaw_rf(0.0)
{
    set_custom_radius(this->smdtmpl_->settings()->radius());

    m_bUpdate.store(false);
    recycled_ = false;
    m_bValid = false;

    m_last_speed = -1;
    m_lst_update_timestamp = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
    m_lstsensor_direction_pitch = 0.0;
    m_lstsensor_direction_azimuth = 0.0;
}

InstSensingMedia::InstSensingMedia(const InstSensingMedia &c, QObject *parent)
    : QObject(nullptr)
    , modulation_sig_(iagnt::InstagentCommon::generate_random_positive_uint64())
    , smdtmpl_(c.smdtmpl_)
    , sph_angle_(new SphericalAngle(nullptr))
    , m_sensingmedia_ulid(iagnt::InstagentCommon::generate_random_positive_uint64())
{
    set_custom_radius(this->smdtmpl_->settings()->radius());
    m_bUpdate.store(false);
    recycled_ = false;
    m_bValid = false;

    m_last_speed = -1;
    m_lst_update_timestamp = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
    m_lstsensor_direction_pitch = 0.0;
    m_lstsensor_direction_azimuth = 0.0;
}

InstSensingMedia::~InstSensingMedia()
{
    if(sph_angle_)
    {
        sph_angle_->deleteLater();
    }
}

void InstSensingMedia::from_json(const QJsonObject &jo)
{
    // A runtime sensing-media object can be reused when another simulation is
    // loaded.  Script/OODA orientation is instance-local state and must never
    // leak into the next run, even when the restored mode is not SLEEP.
    clear_orientation_override();
    InstFieldMediaKeys c;
    modulation_sig_ = jo[c.key_smd_modsig].toString().toULongLong();

    auto mode = jo[c.key_smd_mode].toInt();
    set_workingmode(static_cast<InstFieldMediaSensingMediaWorkingMode>(mode));

    this->stop_sensing_in_ = jo[c.key_smd_stopsnsin].toInt(-1);

}

void InstSensingMedia::to_json(QJsonObject &jo)
{
    QJsonObject tjo = jo;
    InstFieldMediaKeys c;
    tjo[c.key_smd_modsig] = QString::number(this->modulation_sig_);
    tjo[c.key_smd_mode] = this->workingmode();
    tjo[c.key_smd_stopsnsin] = this->stop_sensing_in();
    jo = tjo;
}

void InstSensingMedia::to_tmpl_complete_json(QJsonObject &jo)
{
    QJsonObject tjo;
    this->smdtmpl_->to_json(tjo);
    InstFieldMediaKeys c;
    tjo["modsig_id"] = QString::number(this->modulation_sig_);
    tjo[c.key_smd_mode] = this->workingmode();
    tjo[c.key_smd_stopsnsin] = this->stop_sensing_in();
    jo = tjo;
}

InstFieldMediaSensingMediaWorkingMode InstSensingMedia::workingmode() const
{
    return workingmode_;
}


void InstSensingMedia::sense(const double& parent_lon,
                             const double& parent_lat,
                             const double& parent_hgt,
                             const int   & parent_ref,
                             double pitch,
                             double azimuth)
{
    // smd_orient() establishes an absolute target direction.  The regular
    // passive-field refresh still updates the field origin as the platform
    // moves, but must keep that explicit direction across temporary
    // SLEEP/resume cycles.  A new target call overwrites it, while a true
    // runtime rebind/load clears it explicitly.
    apply_orientation_override(parent_lon, parent_lat, parent_hgt, pitch, azimuth);

    auto get_new_lon_lat = [](const double parent_lon,
                              const double parent_lat,
                              const double parent_hgt,
                              const double azimuth,
                              const double offsetx,
                              const double offsety,
                              const double offsetz,
                              double& offsetlon,
                              double& offsetlat,
                              double& offsethgt){
        auto frame_azimuth_rotate = (180.0 + azimuth) / 180.0 * arma::datum::pi;
        arma::vec2 offsetrot = iagnt::InstagentUtilities::rotate_theta(arma::vec2{offsetx, offsety},
                                                                       frame_azimuth_rotate);
        iagnt::InstagentUtilities::xy2lonlat(offsetrot(0), offsetrot(1),
                                             parent_lon, parent_lat,
                                             offsetlon, offsetlat);
        offsethgt = parent_hgt + offsetz;
    };

    EASY_FUNCTION(profiler::colors::Pink)
    // detect current working mode
    if (this->workingmode() != FMD_WKMD____SLEEP___) {
        auto settings = this->smdtmpl_->settings();
        prepare();
        std::vector<LatLng> _polygon_latlng_rads;
        std::vector<LAT_LNG> cur_polygon_latlng_degrees;
        std::vector<transdata_param_seq_polygon> _polygon_tmp;
        ///////////////////////////////////////////////////////////////////////////////////////////////////////

        InstFieldMediaOrient mediaOrient = this->smdtmpl_->fieldmedia()->orient();
        switch(mediaOrient) {
        case ifldmd::FMD_ORIENT_ALONGWP: {
            // 使用FMD_ORIENT_ALONGWP类型的感知域
            // 下一次计算agent的step时生效
            const auto radius = custom_radius();

            const auto dazm_width = this->smdtmpl_->settings()->dazm();

            this->smdtmpl_->fieldmedia()->agent()->update_dynamics_predicted_distance(radius);

            // extract the prestep wps
            const auto prestep_wps = this->smdtmpl_->fieldmedia()->instagent()->prestep_waypoints();
            const auto prestep_wps_size = this->smdtmpl_->fieldmedia()->instagent()->prestep_waypoints_valid_size();

            ///////////////////////////////////////////////////////////////////////////////////////////////////////
            std::function<LAT_LNG (const LAT_LNG&)> normalizeVector = [] (const LAT_LNG& vector)->LAT_LNG{
                double length = std::sqrt(vector.lat * vector.lat + vector.lng * vector.lng);
                if (length > 0)
                {
                    return { vector.lat / length, vector.lng / length };
                }
                else
                {
                    return { vector.lat, vector.lng };
                }
            };

            std::function<LAT_LNG (const LAT_LNG &, const LAT_LNG &, float )> extendSegmentOnPlane2=[&normalizeVector](const LAT_LNG &startPoint, const LAT_LNG &endPoint, float distance)->LAT_LNG{
                EASY_FUNCTION(profiler::colors::Blue)
                double lat1 = LocationHelper::degreeToRadian(startPoint.lat);
                double lon1 = LocationHelper::degreeToRadian(startPoint.lng);
                double lat2 = LocationHelper::degreeToRadian(endPoint.lat);
                double lon2 = LocationHelper::degreeToRadian(endPoint.lng);

                // calculate direction vector of the line segment
                double x = std::cos(lat2) * std::sin(lon2 - lon1);
                double y = std::cos(lat1) * std::sin(lat2) - std::sin(lat1) * std::cos(lat2) * std::cos(lon2 - lon1);

                // rotate direction vector 90 degrees to get perpendicular vector
                double perpX = -y;
                double perpY = x;

                LAT_LNG v{ perpY,perpX };

                LAT_LNG vtmp = normalizeVector(v);

                // extend the line segment by given distance in perpendicular direction
                double extendedLon = lon2 + vtmp.lng / 50.06145 * distance / (111320.0 * std::cos(lat1));
                double extendedLat = lat2 + vtmp.lat / 50.06145 * distance / 110574.0;

                return { LocationHelper::radianToDegree(extendedLat),LocationHelper::radianToDegree(extendedLon) };
                //                return { extendedLat, extendedLon};
            };
            ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
            //求一条线段扩展为以线段为中心线的多边形区域点列表
            auto extendLineToPolygonPlane = [&extendSegmentOnPlane2,&parent_ref](const std::vector<arma::vec4>& latlnglist, int listsize, float width, std::vector<LAT_LNG> &extentmp, std::vector<std::tuple<double,int>>& tmp_hgt_ref_)
            {
                EASY_FUNCTION(profiler::colors::Red)
                int extendcount = listsize * 2;
                extentmp.resize(extendcount + 1);
                tmp_hgt_ref_.resize(extendcount + 1);
                for (int index = 0; index < listsize; index++)
                {
                    LAT_LNG startPoint;
                    const arma::vec4 &wp_end = latlnglist.at(index);
                    LAT_LNG endPoint = LAT_LNG{static_cast<double>(wp_end(1)), static_cast<double>(wp_end(0))};
                    //求垂直 于 [startPoint, endPoint]线段 且过endpoint点的距离为指定的width 的两个扩展点
                    if (index == 0)
                    {
                        const arma::vec4 &wp_start = latlnglist.at(index + 1);
                        startPoint = LAT_LNG{static_cast<double>(wp_start(1)), static_cast<double>(wp_start(0))};
                    }
                    else
                    {
                        const arma::vec4 &wp_start = latlnglist.at(index - 1);
                        startPoint = LAT_LNG{static_cast<double>(wp_start(1)), static_cast<double>(wp_start(0))};
                    }


                    LAT_LNG extendedPoint = extendSegmentOnPlane2(startPoint, endPoint, width);
                    LAT_LNG extendedPoint2 = extendSegmentOnPlane2(startPoint, endPoint, -width);

                    if (index == 0)
                    {
                        extentmp[index] = extendedPoint2;
                        extentmp[(extendcount - 1) - index] = extendedPoint;

                        //以
                        tmp_hgt_ref_[index] = std::make_tuple( static_cast<double>(wp_end(2)), parent_ref);
                        tmp_hgt_ref_[(extendcount - 1) - index] = std::make_tuple( static_cast<double>(wp_end(2)), parent_ref);
                    }
                    else
                    {
                        extentmp[index] = extendedPoint;
                        extentmp[(extendcount - 1) - index] = extendedPoint2;

                        tmp_hgt_ref_[index] = std::make_tuple( static_cast<double>(wp_end(2)), parent_ref);
                        tmp_hgt_ref_[(extendcount - 1) - index] = std::make_tuple( static_cast<double>(wp_end(2)), parent_ref);
                    }
                }
                extentmp[extendcount] = extentmp[0];
                tmp_hgt_ref_[extendcount] = tmp_hgt_ref_[0];
            };

            std::vector<std::tuple<double,int>> _hgt_ref_tmp;
            std::vector<LAT_LNG> _polygon_latlng_degs;
            if(!prestep_wps.empty() && prestep_wps.size() >= prestep_wps_size)
            {
                extendLineToPolygonPlane(prestep_wps, prestep_wps_size, dazm_width, _polygon_latlng_degs, _hgt_ref_tmp);
            }

            _polygon_tmp.resize(_polygon_latlng_degs.size());
            _polygon_latlng_rads.resize(_polygon_latlng_degs.size());
            for(int index = 0; index < _polygon_latlng_degs.size() && index < _hgt_ref_tmp.size(); index++)
            {
                std::tuple<double,int> & hgt = _hgt_ref_tmp[index];
                _polygon_latlng_rads[index].lat = LocationHelper::degreeToRadian(_polygon_latlng_degs[index].lat);
                _polygon_latlng_rads[index].lng = LocationHelper::degreeToRadian(_polygon_latlng_degs[index].lng);

                transdata_param_seq_polygon polygonitem{(LON_LAT_TYPE)(_polygon_latlng_degs[index].lng * LON_LAT_ACCURACY),
                                                        (LON_LAT_TYPE)(_polygon_latlng_degs[index].lat * LON_LAT_ACCURACY),
                                                        (FLOAT64)(std::get<0>(hgt)) * 1000,
                                                        std::get<1>(hgt)};
                _polygon_tmp[index] = std::move(polygonitem);
            }
            cur_polygon_latlng_degrees = std::move(_polygon_latlng_degs);

            break;
        }
        case ifldmd::FMD_ORIENT____DOWN:
        case ifldmd::FMD_ORIENT______UP: {
            auto dpitch = settings->dpch();
            auto dazimuth = settings->dazm();
            auto radius = settings->radius();
//            auto pch = 150;
//            auto pch = pitch;
            auto pch = settings->pch();
//            auto azm = azimuth;
            auto azm = settings->azm();
            this->spherical_angle()->init_dpitch_and_dazimuth(dpitch, dazimuth, 0.0);
            ifldmd::SpherialAngleVerticalBorderParameters condparams;
            QList<arma::vec2> _polygon_origin;

            this->spherical_angle()->project_vertically_scan_vertically(parent_lon,
                                                                        parent_lat,
                                                                        parent_hgt,
//                                                                        700000,
                                                                        1,
                                                                        this->custom_radius(),         // radius
                                                                        pch,          // spherical angle pitch   视平面中心俯仰角
                                                                        azm,          // spherical angle azimuth 视平面中心方位角
                                                                        _polygon_origin,
                                                                        condparams);

            {
                int nj = _polygon_origin.size();
                _polygon_latlng_rads.resize(nj);
                cur_polygon_latlng_degrees.resize(nj);
                _polygon_tmp.resize(nj);
//                std::cout.precision(17);
                for (auto j = 0; j < nj; ++j)
                {
                    const double& projlon = static_cast<double>(_polygon_origin.at(j)(0));
                    const double& projlat = static_cast<double>(_polygon_origin.at(j)(1));

                    cur_polygon_latlng_degrees[j].lat = projlat;
                    cur_polygon_latlng_degrees[j].lng = projlon;

                    _polygon_latlng_rads[j].lat = LocationHelper::degreeToRadian(projlat);
                    _polygon_latlng_rads[j].lng = LocationHelper::degreeToRadian(projlon);

                    transdata_param_seq_polygon polygonitem{(LON_LAT_TYPE)(projlon*LON_LAT_ACCURACY),
                                                            (LON_LAT_TYPE)(projlat*LON_LAT_ACCURACY),
                                                            (FLOAT64)(parent_hgt)*1000,
                                                            parent_ref};
                    _polygon_tmp[j] = std::move(polygonitem);
//                        std::cout <<"["<< projlon << "," << projlat <<"],"<< std::endl;
                }
//                std::cout <<"=================================================="<<this->custom_radius()<<" "<<radius<<" "<<pch<<" "<< azm<<" "<<pitch<<" "<<azimuth<<"\n";
            }

            break;
        }
        case ifldmd::FMD_ORIENT_HORIZON:
        default: {

            std::vector<arma::vec2> _polygon_origin;

            auto offsetx = 0.0;
            auto offsety = 0.0;
            auto offsetz = 0.0;

            this->smdtmpl_->fieldmedia()->getOffsets(offsetx, offsety, offsetz);

            //            offsetx += m_offset_x_rt;
            //            offsety += m_offset_y_rt;
            //            offsetz += m_offset_z_rt;

            auto offsetlon = 0.0;
            auto offsetlat = 0.0;
            auto offsethgt = 0.0;

            // 父级承载感知域的实例的方位角不重要，因为感知域的朝向直接就是绝对的方位角
            auto parent_azimuth = 0.0;

            get_new_lon_lat(parent_lon, parent_lat, parent_hgt, parent_azimuth,
                            offsetx, offsety, offsetz,
                            offsetlon, offsetlat, offsethgt);

            if(usage_type() == WAVE_PTY_USAGE_ECHOSENSE)
            {
                get_polygon(offsetlon,
                            offsetlat,
                            offsethgt,
                            parent_ref,
                            settings->dpch(),
                            azimuth,
                            _polygon_origin,
                            this->condparams_);
            }
            else
            {
                get_polygon_by_ring_sector(offsetlon,
                                           offsetlat,
                                           offsethgt,
                                           parent_ref,
                                           settings->dpch(),
                                           azimuth,
                                           0.05 * custom_radius(),
                                           custom_radius(),
                                           _polygon_origin);
            }

            //std::cout << "------" << std::endl;
            int nj = _polygon_origin.size();
            _polygon_latlng_rads.resize(nj);
            cur_polygon_latlng_degrees.resize(nj);
            _polygon_tmp.resize(nj);
            for (auto j = 0; j < nj; ++j)
            {
                const double& projlon = static_cast<double>(_polygon_origin.at(j)(0));
                const double& projlat = static_cast<double>(_polygon_origin.at(j)(1));

                cur_polygon_latlng_degrees[j].lat = projlat;
                cur_polygon_latlng_degrees[j].lng = projlon;

                _polygon_latlng_rads[j].lat = LocationHelper::degreeToRadian(projlat);
                _polygon_latlng_rads[j].lng = LocationHelper::degreeToRadian(projlon);

                transdata_param_seq_polygon polygonitem{(LON_LAT_TYPE)(projlon*LON_LAT_ACCURACY),
                                                        (LON_LAT_TYPE)(projlat*LON_LAT_ACCURACY),
                                                        (FLOAT64)(offsethgt)*1000,
                                                        parent_ref};
                _polygon_tmp[j] = std::move(polygonitem);
                //    std::cout <<"["<< projlon << "," << projlat <<"],"<< std::endl;
            }

            break;
        }
        }
//        if (mediaOrient != ifldmd::FMD_ORIENT_ALONGWP)
//        {

//        } else {

//        }
        ///////////////////////////////////////////////////////////////////////////////////////////////////////

        if(!_polygon_latlng_rads.empty())
        {
            sensor_parent_lon = parent_lon;
            sensor_parent_lat = parent_lat;
            sensor_parent_hgt = parent_hgt;
            sensor_parent_ref = parent_ref;
            sensor_direction_pitch = pitch;
            sensor_direction_azimuth = azimuth;

            if(!(runningmode::RunningModeConfig::getInstance().get_MODE_USING_ECHO_GENERATE_DIRECT() && (ifldmd::WAVE_PTY_USAGE_ECHOSENSE == this->usage_type())))
            {
                if(runningmode::RunningModeConfig::getInstance().get_USING_DEAL_GENERATE_SENSE_BY_SWEEP())
                {
                    ///////////////////////////////////////////////////////////////////////////////////////////////////////

                    std::vector<LatLng> _polygon_latlng_result;
                    std::vector<transdata_param_seq_polygon> _polygon_result;
                    auto calc_polygon_ex=[&]()
                    {
                        EASY_FUNCTION(profiler::colors::Green)

                        if(m_last_polygon_latlng_degrees.empty())
                        {
                            _polygon_latlng_result = std::move(_polygon_latlng_rads);
                            _polygon_result = std::move(_polygon_tmp);

                            if(!cur_polygon_latlng_degrees.empty())
                            {
                                m_last_polygon_latlng_degrees = std::move(cur_polygon_latlng_degrees);
                            }
                            std::cout<<" geos polygon init \n";
                        }
                        else
                        {
                            auto latLng2WebMercator2=[](const LAT_LNG &node)->Mercator
                            {
                                Mercator mercator;
                                mercator.x = node.lng * 20037508.34 / 180;
                                mercator.y = log(tan((90 + node.lat)*M_PI / 360)) / (M_PI / 180);
                                mercator.y = mercator.y * 20037508.34 / 180;

                                return mercator; //[12727039.383734727, 3579066.6894065146]
                            };

                            auto webMercator2LatLng=[](Mercator mercator)->LAT_LNG
                            {
                                LAT_LNG node;
                                node.lng = mercator.x / 20037508.34 * 180;
                                node.lat = mercator.y / 20037508.34 * 180;
                                node.lat = 180 / M_PI * (2 * atan(exp(node.lat * M_PI / 180)) - M_PI / 2);
                                return node; //[114.3289400INDEX_MAPPING_RESOLUTION_MAX91471, 30.58574800385281]
                            };

                            std::vector<geos::geom::Coordinate> newPoints;
                            newPoints.reserve(m_last_polygon_latlng_degrees.size() + cur_polygon_latlng_degrees.size());
                            for(int m = 0;m < m_last_polygon_latlng_degrees.size(); m++)
                            {
                                geos::geom::Coordinate c;
#if 0
                            Mercator mMercator = latLng2WebMercator2(m_last_polygon_latlng_degrees.at(m));
                            c.x = mMercator.x;
                            c.y = mMercator.y;
#else
                                c.x = m_last_polygon_latlng_degrees.at(m).lat;
                                c.y = m_last_polygon_latlng_degrees.at(m).lng;
                                c.z = 0.0f;
#endif
                                newPoints.push_back(std::move(c));
                            }

                            for(int m = 0;m < cur_polygon_latlng_degrees.size(); m++)
                            {
                                geos::geom::Coordinate c;
#if 0
                            Mercator mMercator = latLng2WebMercator2(cur_polygon_latlng_degrees.at(m));
                            c.x = mMercator.x;
                            c.y = mMercator.y;
#else
                                c.x = cur_polygon_latlng_degrees.at(m).lat;
                                c.y = cur_polygon_latlng_degrees.at(m).lng;
                                c.z = 0.0f;
#endif
                                newPoints.push_back(std::move(c));
                            }

                            if(!cur_polygon_latlng_degrees.empty())
                            {
                                m_last_polygon_latlng_degrees = std::move(cur_polygon_latlng_degrees);
                            }

                            auto points  = g_factory->createMultiPoint(newPoints);

                            // 创建ConvexHull对象
                            geos::algorithm::ConvexHull hull(points);
                            // 获取凸包几何体
                            std::unique_ptr<geos::geom::Geometry> convexHull(hull.getConvexHull());

                            if(convexHull->getGeometryType() == "Polygon")
                            {
                                //                            std::cout<<" geos polygon convexhull Polygon---------------------------------------------- \n";
                                // 处理多边形
                                const geos::geom::Polygon* polygon = dynamic_cast<const geos::geom::Polygon*>(convexHull.get());
                                if (polygon)
                                {
                                    auto exteriorRing = polygon->getExteriorRing();
                                    auto coords = exteriorRing->getCoordinates();
                                    _polygon_latlng_result.resize(coords->size());
                                    _polygon_result.resize(coords->size());
                                    for (size_t i = 0; i < coords->size(); i++)
                                    {
#if 1
                                        geos::geom::Coordinate coord = coords->getAt(i);
                                        _polygon_latlng_result[i] = LatLng{LocationHelper::degreeToRadian(coord.x), LocationHelper::degreeToRadian(coord.y)};

                                        transdata_param_seq_polygon polygonitem{(LON_LAT_TYPE)(coord.y*LON_LAT_ACCURACY),
                                                                                (LON_LAT_TYPE)(coord.x*LON_LAT_ACCURACY),
                                                                                (FLOAT64)(parent_hgt)*1000,
                                                                                parent_ref};
                                        _polygon_result[i] = std::move(polygonitem);
#else
                                        geos::geom::Coordinate coord_tmp = coords->getAt(i);
                                        auto coord = webMercator2LatLng(Mercator{coord_tmp.x, coord_tmp.y});
                                        _polygon_latlng_result[i] = LatLng{LocationHelper::degreeToRadian(coord.lat), LocationHelper::degreeToRadian(coord.lng)};

                                        transdata_param_seq_polygon polygonitem{(LON_LAT_TYPE)(coord.lng*LON_LAT_ACCURACY),
                                                                                (LON_LAT_TYPE)(coord.lat*LON_LAT_ACCURACY),
                                                                                (FLOAT64)(parent_hgt)*1000,
                                                                                parent_ref};
                                        _polygon_result[i] = std::move(polygonitem);
#endif

                                    }
                                }
                            }
                            else if(convexHull->getGeometryType() == "LineString")
                            {
                                //                            std::cout<<" geos polygon convexhull LineString \n";
                                // 处理线
                                const geos::geom::LineString* line = dynamic_cast<const geos::geom::LineString*>(convexHull.get());
                                if (line) {
                                    auto coords = line->getCoordinates();
                                    for (size_t i = 0; i < coords->size(); i++) {
                                        geos::geom::Coordinate coord = coords->getAt(i);
                                        // 使用coord.x 获取经度，coord.y 获取纬度
                                    }
                                }
                            }

                            else if(convexHull->getGeometryType() == "Point")
                            {
                                std::cout<<" geos polygon convexhull Point \n";
                                // 处理点
                                const geos::geom::Point* point = dynamic_cast<const geos::geom::Point*>(convexHull.get());
                                if (point) {
                                    const geos::geom::Coordinate *coord = point->getCoordinate();
                                    // 使用coord.x 获取经度，coord.y 获取纬度
                                }
                            }
                            else if(convexHull->getGeometryType() == "GeometryCollection")
                            {
                                std::cout<<" geos polygon convexhull GeometryCollection \n";
                                // 处理几何集合
                                const geos::geom::GeometryCollection* collection = dynamic_cast<const geos::geom::GeometryCollection*>(convexHull.get());
                                if (collection) {
                                    for (size_t i = 0; i < collection->getNumGeometries(); i++) {
                                        const geos::geom::Geometry* geom = collection->getGeometryN(i);
                                        // 递归调用获取点
                                    }
                                }
                            }

                        }
                    };

                    if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_939_MODE())
                    {
                        _polygon_latlng_result = std::move(_polygon_latlng_rads);
                        _polygon_result = std::move(_polygon_tmp);
                    }
                    else
                    {
                        calc_polygon_ex();
                    }
                    ///////////////////////////////////////////////////////////////////////////////////////////////////////


                    if(!_polygon_latlng_result.empty())
                    {
                        ///////////////////////////////////////////////////////////////////////////////////////////////////////
                        HEXIDX_ARRAY _h3indexlist_tmp;
#ifdef USING_TARGET_RESOLUTION
                        LocationHelper::getPolygonOverlappingResolutionIndex(_h3indexlist_tmp, _polygon_latlng_result, INDEX_MAPPING_RESOLUTION_SENSINGMEDIA);
#else
                        m_res = LocationHelper::getPolygonRes(_polygon_latlng_result);
                        if(m_res > 0)
                        {
                            LocationHelper::getPolygonOverlappingResolutionIndex(_h3indexlist_tmp, _polygon_latlng_result, m_res);
                        }
                        {
                            QWriteLocker _polygon_latlng_rads_mutex_locker(&m_polygon_latlng_rads_mutex);
                            m_polygon_latlng_rads.resize(_polygon_latlng_result.size());
                            memcpy(m_polygon_latlng_rads.data(), _polygon_latlng_result.data(), sizeof(LatLng)*_polygon_latlng_result.size());
                        }
#endif

                        if(!_h3indexlist_tmp.empty())
                        {
                            QWriteLocker h3indexlist_locker(&m_h3indexlist_mutex);
                            if(_h3indexlist_tmp != m_h3indexlist)
                            {
                                setUpdate(true);
                                m_h3indexlist = std::move(_h3indexlist_tmp);
                            }
                        }
                        else
                        {
                            QWriteLocker h3indexlist_locker(&m_h3indexlist_mutex);
                            m_h3indexlist.clear();
                        }

                        {
                            QWriteLocker polygon_locker(&polygon_mutex);
                            //if(_polygon_tmp != polygon_)
                            {
                                polygon_ = std::move(_polygon_result);
                            }
                        }

                        ///////////////////////////////////////////////////////////////////////////////////////////////////////
                    }

                }
                else
                {
                    ///////////////////////////////////////////////////////////////////////////////////////////////////////
                    HEXIDX_ARRAY _h3indexlist_tmp;
#ifdef USING_TARGET_RESOLUTION
                    LocationHelper::getPolygonOverlappingResolutionIndex(_h3indexlist_tmp, _polygon_latlng_rads, INDEX_MAPPING_RESOLUTION_SENSINGMEDIA);
#else
                    m_res = LocationHelper::getPolygonRes(_polygon_latlng_rads);
                    if(m_res > 0)
                    {
                        LocationHelper::getPolygonOverlappingResolutionIndex(_h3indexlist_tmp, _polygon_latlng_rads, m_res);
                    }

                    {
                        QWriteLocker _polygon_latlng_rads_mutex_locker(&m_polygon_latlng_rads_mutex);
                        m_polygon_latlng_rads.resize(_polygon_latlng_rads.size());
                        memcpy(m_polygon_latlng_rads.data(), _polygon_latlng_rads.data(), sizeof(LatLng)*_polygon_latlng_rads.size());
                    }
#endif

                    if(!_h3indexlist_tmp.empty())
                    {
                        QWriteLocker h3indexlist_locker(&m_h3indexlist_mutex);
                        if(_h3indexlist_tmp != m_h3indexlist)
                        {
                            setUpdate(true);
                            m_h3indexlist = std::move(_h3indexlist_tmp);
                        }
                    }
                    else
                    {
                        QWriteLocker h3indexlist_locker(&m_h3indexlist_mutex);
                        m_h3indexlist.clear();
                    }

                    {
                        QWriteLocker polygon_locker(&polygon_mutex);
                        //if(_polygon_tmp != polygon_)
                        {
                            polygon_ = std::move(_polygon_tmp);
                        }
                    }

                    ///////////////////////////////////////////////////////////////////////////////////////////////////////
                }
            }
            else
            {
                if((ifldmd::WAVE_PTY_USAGE_ECHOSENSE == this->usage_type()))
                {
                    m_res = LocationHelper::getPolygonRes(_polygon_latlng_rads);

                    {
                        QWriteLocker _polygon_latlng_rads_mutex_locker(&m_polygon_latlng_rads_mutex);
                        m_polygon_latlng_rads.resize(_polygon_latlng_rads.size());
                        memcpy(m_polygon_latlng_rads.data(), _polygon_latlng_rads.data(), sizeof(LatLng)*_polygon_latlng_rads.size());
                    }
                }
                {
                    QWriteLocker polygon_locker(&polygon_mutex);
                    //if(_polygon_tmp != polygon_)
                    {
                        polygon_ = std::move(_polygon_tmp);
                    }
                }

                setUpdate(true);
            }
            // update last time updated
            update_last_timeupdated();
        }
        else
        {
            bool cleared_h3indexlist = false;
            bool cleared_polygon = false;
            bool cleared_polygon_latlng = false;

            {
                QWriteLocker h3indexlist_locker(&m_h3indexlist_mutex);
                if(!m_h3indexlist.empty())
                {
                    m_h3indexlist.clear();
                    cleared_h3indexlist = true;
                }
            }
            {
                QWriteLocker polygon_locker(&polygon_mutex);
                if(!polygon_.empty())
                {
                    polygon_.clear();
                    cleared_polygon = true;
                }
            }
            {
                QWriteLocker _polygon_latlng_rads_mutex_locker(&m_polygon_latlng_rads_mutex);
                if(!m_polygon_latlng_rads.empty())
                {
                    m_polygon_latlng_rads.clear();
                    cleared_polygon_latlng = true;
                }
            }

            if(cleared_h3indexlist || cleared_polygon || cleared_polygon_latlng)
            {
                setUpdate(true);
                std::cout << "[GAEA-841][sensingmedia_empty] clear_cached_empty_polygon"
                          << " modsig=" << this->modulation_sig()
                          << " usage=" << (int)this->usage_type()
                          << " field=" << this->get_field_media_id()
                          << " radius=" << this->custom_radius()
                          << " cleared_h3=" << cleared_h3indexlist
                          << " cleared_polygon=" << cleared_polygon
                          << " cleared_polygon_latlng=" << cleared_polygon_latlng
                          << " parent_lon=" << parent_lon
                          << " parent_lat=" << parent_lat
                          << " parent_hgt=" << parent_hgt
                          << " pitch=" << pitch
                          << " azimuth=" << azimuth
                          << std::endl;
            }
            // update last time updated
            update_last_timeupdated();
        }



        ////////////////////////////////////////////////////////////////////////////////
        // TODO:
        // use
        // this->polygon_
        // this->condparams_
        // to compute the transfering polygon data to gaeactor(TM)
        // generate an H3 indexes

        // !!!
        // TODO:
        // !!!
        // 需要携带一些重要信息发射出去，包括波的基本信息（含modsig），要将当前smdi也发射出去

        ////////////////////////////////////////////////////////////////////////////////
    }

    // adjust sensing media geometry

}

void InstSensingMedia::set_orientation_override(double pitch, double azimuth)
{
    if (!std::isfinite(pitch) || !std::isfinite(azimuth))
    {
        return;
    }

    QWriteLocker locker(&m_orientation_override_mutex);
    m_orientation_override_pitch = pitch;
    m_orientation_override_azimuth =
        iagnt::InstagentUtilities::canonical_direction_0_360(azimuth);
    m_orientation_target_active = false;
    m_orientation_override_active = true;
}

void InstSensingMedia::set_orientation_target(double lon, double lat, double hgt)
{
    if (!std::isfinite(lon) || !std::isfinite(lat) || !std::isfinite(hgt) ||
        lon < -180.0 || lon > 180.0 || lat < -90.0 || lat > 90.0)
    {
        return;
    }

    QWriteLocker locker(&m_orientation_override_mutex);
    m_orientation_target_lon = lon;
    m_orientation_target_lat = lat;
    m_orientation_target_hgt = hgt;
    m_orientation_target_active = true;
    m_orientation_override_active = true;
}

bool InstSensingMedia::apply_orientation_override(double parent_lon,
                                                   double parent_lat,
                                                   double parent_hgt,
                                                   double &pitch,
                                                   double &azimuth) const
{
    QReadLocker locker(&m_orientation_override_mutex);
    if (!m_orientation_override_active)
    {
        return false;
    }

    if (m_orientation_target_active)
    {
        pitch = iagnt::InstagentUtilities::lonlat_pitch(parent_lon,
                                                        parent_lat,
                                                        parent_hgt,
                                                        m_orientation_target_lon,
                                                        m_orientation_target_lat,
                                                        m_orientation_target_hgt);
        azimuth = iagnt::InstagentUtilities::lonlat_azimuth(parent_lon,
                                                            parent_lat,
                                                            m_orientation_target_lon,
                                                            m_orientation_target_lat);
    }
    else
    {
        pitch = m_orientation_override_pitch;
        azimuth = m_orientation_override_azimuth;
    }
    return true;
}

void InstSensingMedia::clear_orientation_override()
{
    QWriteLocker locker(&m_orientation_override_mutex);
    m_orientation_override_active = false;
    m_orientation_target_active = false;
    m_orientation_override_pitch = 0.0;
    m_orientation_override_azimuth = 0.0;
    m_orientation_target_lon = 0.0;
    m_orientation_target_lat = 0.0;
    m_orientation_target_hgt = 0.0;
}

void InstSensingMedia::set_echo_param(double pitch, double azimuth)
{
    m_echosense_pch = pitch;
    m_echosense_azm = azimuth;
}

void InstSensingMedia::setOffsetRuntime(double &offset_x_rt,
                                        double &offset_y_rt,
                                        double &offset_z_rt,
                                        double &offset_roll_rt,
                                        double &offset_pitch_rt,
                                        double &offset_yaw_rf)
{
    m_offset_x_rt = offset_x_rt;
    m_offset_y_rt = offset_y_rt;
    m_offset_z_rt = offset_z_rt;
    m_offset_roll_rt = offset_roll_rt;
    m_offset_pitch_rt = offset_pitch_rt;
    m_offset_yaw_rf = offset_yaw_rf;

}

void InstSensingMedia::sense_update_immediately()
{
    if(m_sense_update_immediately_func_callback)
    {
        m_sense_update_immediately_func_callback(modulation_sig_);
    }
}

void InstSensingMedia::set_sense_update_immediately_func_callback(sense_update_immediately_func_callback _sense_update_immediately_func_callback)
{
    m_sense_update_immediately_func_callback = std::move(_sense_update_immediately_func_callback);
}

FieldMediaIndexType InstSensingMedia::get_field_media_id() const
{
    if(smdtmpl_)
    {
        return smdtmpl_->fieldmedia()->field_media_id();
    }
    return -1;
}

void InstSensingMedia::set_old_sensingmedia_data(HEXIDX_ARRAY &&_lstHexidxlist, std::vector<transdata_param_seq_polygon> &&_lstpolygon,
                                                 double &&_lstsensor_direction_pitch, double &&_lstsensor_direction_azimuth)
{
    QWriteLocker locker(&m_data_mutex);
    m_lsthexidxlist = std::move(_lstHexidxlist);
    m_lstpolygon = std::move(_lstpolygon);
    m_lstsensor_direction_pitch = std::move(_lstsensor_direction_pitch);
    m_lstsensor_direction_azimuth = std::move(_lstsensor_direction_azimuth);
}

void InstSensingMedia::get_old_sensingmedia_data(HEXIDX_ARRAY &_lstHexidxlist, std::vector<transdata_param_seq_polygon> &_lstpolygon, double &_lstsensor_direction_pitch, double &_lstsensor_direction_azimuth)
{
    QWriteLocker locker(&m_data_mutex);
    _lstHexidxlist = std::move(m_lsthexidxlist);
    _lstpolygon = std::move(m_lstpolygon);    
    _lstsensor_direction_pitch = std::move(m_lstsensor_direction_pitch);
    _lstsensor_direction_azimuth = std::move(m_lstsensor_direction_azimuth);
}

//void InstSensingMedia::feedback(double lon, double lat)
//{
//    // !!!
//    // TODO:
//    // !!!
//    // 要将反馈值保存下来，动态调整实现跟踪
//}


SphericalAngle *InstSensingMedia::spherical_angle() const
{
    return sph_angle_;
}

HEXIDX_ARRAY InstSensingMedia::h3indexlist()
{
    QReadLocker locker(&m_h3indexlist_mutex);
    setUpdate(false);
    return m_h3indexlist;
}

bool InstSensingMedia::isUpdate()
{
    return m_bUpdate.load();
}

void InstSensingMedia::setUpdate(bool bUpdate)
{
    EASY_FUNCTION(profiler::colors::Pink)
    m_bUpdate.store(bUpdate);
}


std::vector<transdata_param_seq_polygon> InstSensingMedia::polygon()
{
    QReadLocker locker(&polygon_mutex);
    return polygon_;
}

const HEXIDX_ARRAY &InstSensingMedia::h3indexlist_ref() const
{
    return m_h3indexlist;
}

const std::vector<transdata_param_seq_polygon> &InstSensingMedia::polygon_ref() const
{
    return polygon_;
}

SensingMediaIdType InstSensingMedia::tmpl_modulation_sig() const
{
       return this->smdtmpl_->smdtmpl_key().toULongLong();
}

SensingMediaIdType InstSensingMedia::modulation_sig() const
{
    return modulation_sig_;
}

WAVE_PTY_USAGE_TYPE InstSensingMedia::usage_type() const
{
    auto settings = this->smdtmpl_->settings();
    return settings->physics()->usage_type();
}


QString InstSensingMedia::getSensorCorePlugin() const
{
    auto settings = this->smdtmpl_->settings();
    return settings->getSensorCorePlugin();
}

QString InstSensingMedia::getSensorCorePluginSettings() const
{
    auto settings = this->smdtmpl_->settings();
    return settings->getSensorCorePluginSettings();
}

INT32 InstSensingMedia::getWave_hgtdiff_model() const
{
    auto settings = this->smdtmpl_->settings();
    return settings->getWave_hgtdiff_model();
}

INT32 InstSensingMedia::getWave_hgtdiff_param1() const
{
    auto settings = this->smdtmpl_->settings();
    return settings->getWave_hgtdiff_param1();
}

INT32 InstSensingMedia::getWave_hgtdiff_param2() const
{
    auto settings = this->smdtmpl_->settings();
    return settings->getWave_hgtdiff_param2();
}

bool InstSensingMedia::is_deal_event(const double& _blon,const double& _blat, const double& _bhgt,const double& _bref)
{
    bool bdeal = true;
    if(getWave_hgtdiff_model() > 0)
    {
        bdeal = (_bhgt > 0) ? true : false;
    }
    else if(getWave_hgtdiff_model() < 0)
    {
        bdeal = (_bhgt < 0) ? true : false;
    }
    return bdeal;
}

void InstSensingMedia::set_modulation_sig(const SensingMediaIdType &newModulation_sig)
{
    modulation_sig_ = newModulation_sig;
}

void InstSensingMedia::reset_runtime_state_for_reuse(const SensingMediaIdType &newModulation_sig,
                                                     const InstFieldMediaSensingMediaWorkingMode &newWorkingmode)
{
    set_modulation_sig(newModulation_sig);
    m_sensingmedia_ulid = iagnt::InstagentCommon::generate_random_positive_uint64();
    recycled_ = false;
    m_bValid = false;
    m_bUpdate.store(false);
    m_last_speed = -1;
    m_lst_update_timestamp = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
    m_lstsensor_direction_pitch = 0.0;
    m_lstsensor_direction_azimuth = 0.0;
    clear_orientation_override();
    set_custom_radius(this->smdtmpl_->settings()->radius());
    set_workingmode(newWorkingmode);
    update_last_timeupdated();

    {
        QWriteLocker locker(&m_h3indexlist_mutex);
        m_h3indexlist.clear();
    }

    {
        QWriteLocker locker(&polygon_mutex);
        polygon_.clear();
    }

    {
        QWriteLocker locker(&m_data_mutex);
        m_lsthexidxlist.clear();
        m_lstpolygon.clear();
    }
}

qint64 InstSensingMedia::last_timeupdated() const
{
    return last_timeupdated_;
}

void InstSensingMedia::update_last_timeupdated()
{
    EASY_FUNCTION(profiler::colors::Pink)
    last_timeupdated_ = QDateTime::currentMSecsSinceEpoch();
}


int InstSensingMedia::stop_sensing_in() const
{
    return stop_sensing_in_;
}

void InstSensingMedia::set_stop_sensing_in(int newStop_sensing_in)
{
    stop_sensing_in_ = newStop_sensing_in;
}

bool InstSensingMedia::update_and_get_recycled()
{
    if(stop_sensing_in() <= 0)
    {
        this->recycled_ = false;
        return this->recycled_;
    }
    this->recycled_ = QDateTime::currentMSecsSinceEpoch() - last_timeupdated() > stop_sensing_in();
    return this->recycled_;
}

void InstSensingMedia::recycle()
{
    const auto workingmode_before = this->workingmode();
    const bool valid_before = this->is_valid();
    this->set_workingmode(ifldmd::FMD_WKMD____SLEEP___);
    iagnt::debug::append_lavic_ooda_chain_log(QStringLiteral("inst_smd_recycle"),
                                              QStringLiteral("smd=%1 modsig=%2 usage=%3 workingmode_before=%4 workingmode_after=%5 valid_before=%6 valid_after=%7")
                                                  .arg(this->sensingmedia_ulid())
                                                  .arg(this->modulation_sig())
                                                  .arg(static_cast<int>(this->usage_type()))
                                                  .arg(static_cast<int>(workingmode_before))
                                                  .arg(static_cast<int>(this->workingmode()))
                                                  .arg(valid_before ? 1 : 0)
                                                  .arg(this->is_valid() ? 1 : 0));

    //std::cout<<"smds_modify_sig 5 "<<std::endl;
    smdtmpl_->deal_smds_modify_sig_func_callback();
}

void InstSensingMedia::reuse(const InstFieldMediaSensingMediaWorkingMode &wkmd,const InstFieldMediaSensingMediaWorkingMode &newwkmd, const QString &wkmdex)
{
    if (wkmdex.trimmed().isEmpty()) {
        if (smdtmpl_->init_working_mode() == wkmd) {
            this->set_workingmode(newwkmd);
            workingmode_update_immediately();
        }
    } else {
        if (smdtmpl_->init_working_mode() == wkmd && smdtmpl_->smdtmpl_keyword().contains(wkmdex)) {
            this->set_workingmode(newwkmd);
            workingmode_update_immediately();
        }
    }
}

void InstSensingMedia::workingmode_update_immediately()
{
    if(smdtmpl_)
    {
        smdtmpl_->deal_smds_modify_sig_func_callback();
    }
}

void InstSensingMedia::prepare()
{
    EASY_FUNCTION(profiler::colors::Pink)
    auto settings = this->smdtmpl_->settings();
    this->spherical_angle()->init_dpitch_and_dazimuth(settings->dpch(),
                                                      settings->dazm(),
                                                      settings->epls());
}

void InstSensingMedia::get_polygon(const double &lon,
                                   const double &lat,
                                   const double &hgt,
                                   const int &ref,
                                   double pitch,
                                   double azimuth,
                                   std::vector<arma::vec2> &polygon,
                                   SpherialAngleHorizontalBorderParameters &condparams)
{
    EASY_FUNCTION(profiler::colors::Green)
    //    smd->spherical_angle()->update_pitch_and_azimuth(pitch, azimuth);
    //    auto lon = 0.0;
    //    auto lat = 0.0;
    //    auto hgt = 0.0;
    //    auto ref = 0;
    //
    this->spherical_angle()->project_vertically_scan_horizontally(lon,
                                                                  lat,
                                                                  hgt,
                                                                  ref,
                                                                  custom_radius(),
                                                                  pitch,
                                                                  azimuth,
                                                                  polygon,
                                                                  condparams
                                                                  );
}

void InstSensingMedia::get_polygon_by_ring_sector(const double &lon,
                                                  const double &lat,
                                                  const double &hgt,
                                                  const int &ref,
                                                  double pitch,
                                                  double azimuth,
                                                  double inner_radius,
                                                  double outer_radius,
                                                  std::vector<arma::vec2> &polygon)
{
    this->spherical_angle()->project_vertically_scan_ring_sector(lon,
                                                                 lat,
                                                                 hgt,
                                                                 ref,
                                                                 inner_radius,
                                                                 outer_radius,
                                                                 pitch,
                                                                 azimuth,
                                                                 polygon);
}

void InstSensingMedia::set_workingmode(InstFieldMediaSensingMediaWorkingMode newWorkingmode)
{
    workingmode_ = newWorkingmode;
    if(workingmode_ == FMD_WKMD____SLEEP___)
    {
        old_workingmode_ = workingmode_;
        m_bPause = true;
    }
    else
    {
        m_bPause = false;
    }
}

bool InstSensingMedia::is_valid() const
{
    return m_bValid;
}

void InstSensingMedia::set_valid(bool newBValid)
{
    m_bValid = newBValid;
}

void InstSensingMedia::smd_ctrl(bool bPause)
{
    if(m_bPause != bPause)
    {
        if(bPause)
        {
            old_workingmode_ = workingmode_;
            set_workingmode(FMD_WKMD____SLEEP___);
        }
        else
        {
            set_workingmode(old_workingmode_);
        }
        m_bPause = bPause;
    }
}

double InstSensingMedia::custom_radius() const
{
    return custom_radius_;
}

void InstSensingMedia::set_custom_radius(double newCustom_radius)
{
    custom_radius_ = newCustom_radius;
}

InstSensingMediaTmpl *InstSensingMedia::smdtmpl() const
{
    return smdtmpl_;
}

InstFieldMedia *InstSensingMedia::fieldmedia() const
{
    return this->smdtmpl_->fieldmedia();
}

InstSensingMediaSettingsBase *InstSensingMedia::settings() const
{
    return this->smdtmpl_->settings();
}

double InstSensingMedia::get_sensor_direction_pitch() const
{
    return sensor_direction_pitch;
}

double InstSensingMedia::get_sensor_direction_azimuth() const
{
    return sensor_direction_azimuth;
}

double InstSensingMedia::echosense_pch() const
{
    return m_echosense_pch;
}

void InstSensingMedia::set_echosense_pch(double newEchosense_pch)
{
    m_echosense_pch = newEchosense_pch;
}

double InstSensingMedia::echosense_azm() const
{
    return m_echosense_azm;
}

void InstSensingMedia::set_echosense_azm(double newEchosense_azm)
{
    m_echosense_azm = newEchosense_azm;
}

bool InstSensingMedia::is_modsig_association(const uint64_t &agentid, const SensingMediaIdType &modsig)
{
    QPair<TYPE_ULID,TYPE_ULID> KEY = qMakePair(agentid, modsig);
    QReadLocker locker(&m_association_modsig_mutex);
    auto itor = std::find_if(m_association_modsig.begin(),
                             m_association_modsig.end(),[&](const std::unordered_map<QPair<TYPE_ULID,TYPE_ULID>,bool>::value_type &vt){
                                 return vt.first == KEY;
                             });
    if(itor != m_association_modsig.end())
    {
        return true;
    }
    return false;
}

void InstSensingMedia::append_modsig_association(const uint64_t &agentid, const SensingMediaIdType &modsig)
{
    QPair<TYPE_ULID,TYPE_ULID> KEY = qMakePair(agentid, modsig);
    QWriteLocker locker(&m_association_modsig_mutex);
    m_association_modsig.insert(std::make_pair(KEY,true));
}

void InstSensingMedia::remove_modsig_association(const uint64_t &agentid, const SensingMediaIdType &modsig)
{
    QPair<TYPE_ULID,TYPE_ULID> KEY = qMakePair(agentid, modsig);
    QWriteLocker locker(&m_association_modsig_mutex);
    auto itor = std::find_if(m_association_modsig.begin(),
                             m_association_modsig.end(),[&](const std::unordered_map<QPair<TYPE_ULID,TYPE_ULID>,bool>::value_type &vt){
                                 return vt.first == KEY;
                             });
    if(itor != m_association_modsig.end())
    {
        m_association_modsig.erase(itor);
    }
}

bool InstSensingMedia::is_modsig_association_empty()
{
    QReadLocker locker(&m_association_modsig_mutex);
    return m_association_modsig.empty();
}

int InstSensingMedia::res() const
{
    return m_res.load();
}

std::vector<std::tuple<H3INDEX, LAT_LNG> > InstSensingMedia::get_discrete_points(const INT32& requestRes)
{
    std::vector<std::tuple<H3INDEX, LAT_LNG>> ret;
    HEXIDX_ARRAY _h3indexlist;
    int generate_res = m_res;
    bool bNeedGenerate = false;
    bool bEmpty = false;
    {
        QReadLocker locker(&m_h3indexlist_mutex);
        bEmpty = m_h3indexlist.empty();
    }
    if(!(requestRes == -1 || (requestRes == m_res)) || bEmpty)
    {
        bNeedGenerate = true;
        if(requestRes > 0 && requestRes <= 15)
        {
            generate_res = requestRes;
        }
        else
        {
//            std::vector<LatLng> _polygon_latlng_rads;
//            {
//                QReadLocker _polygon_latlng_rads_mutex_locker(&m_polygon_latlng_rads_mutex);
//                _polygon_latlng_rads.resize(m_polygon_latlng_rads.size());
//                memcpy(_polygon_latlng_rads.data(), m_polygon_latlng_rads.data(), sizeof(LAT_LNG)*m_polygon_latlng_rads.size());
//            }
            generate_res = m_res + 2;
            generate_res = (std::min)(generate_res, 15);
        }
    }
    if(!bNeedGenerate)
    {
        QReadLocker locker(&m_h3indexlist_mutex);
        _h3indexlist = m_h3indexlist;
    }
    else
    {
        std::vector<LatLng> _polygon_latlng_rads;
        {
            QReadLocker _polygon_latlng_rads_mutex_locker(&m_polygon_latlng_rads_mutex);
            _polygon_latlng_rads.resize(m_polygon_latlng_rads.size());
            memcpy(_polygon_latlng_rads.data(), m_polygon_latlng_rads.data(), sizeof(LAT_LNG)*m_polygon_latlng_rads.size());
        }
        LocationHelper::getPolygonResulutionIndex(_h3indexlist, _polygon_latlng_rads, generate_res);
    }

    ret.resize(_h3indexlist.size());
    for(int i = 0; i < _h3indexlist.size(); i++)
    {
        auto &h3 = _h3indexlist.at(i);
        LatLng _location;
        LocationHelper::doCell(_location, h3);
        LAT_LNG location;
        location.lng = LocationHelper::radianToDegree(_location.lng);
        location.lat = LocationHelper::radianToDegree(_location.lat);
        std::tuple<H3INDEX, LAT_LNG> val = std::make_tuple(h3,  std::move(location));
        ret[i] = std::move(val);
    }

    return ret;
}

std::vector<LAT_LNG> InstSensingMedia::get_discrete_points_simple(const INT32& requestRes)
{
    std::vector<LAT_LNG> ret;
    HEXIDX_ARRAY _h3indexlist;
    int generate_res = m_res;
    bool bNeedGenerate = false;
    bool bEmpty = false;
    {
        QReadLocker locker(&m_h3indexlist_mutex);
        bEmpty = m_h3indexlist.empty();
    }
    if(!(requestRes == -1 || (requestRes == m_res)) || bEmpty)
    {
        bNeedGenerate = true;
        if(requestRes > 0 && requestRes <= 15)
        {
            generate_res = requestRes;
        }
        else
        {
//            std::vector<LatLng> _polygon_latlng_rads;
//            {
//                QReadLocker _polygon_latlng_rads_mutex_locker(&m_polygon_latlng_rads_mutex);
//                _polygon_latlng_rads.resize(m_polygon_latlng_rads.size());
//                memcpy(_polygon_latlng_rads.data(), m_polygon_latlng_rads.data(), sizeof(LAT_LNG)*m_polygon_latlng_rads.size());
//            }
            generate_res = m_res + 2;
            generate_res = (std::min)(generate_res, 15);
        }
    }
    if(!bNeedGenerate)
    {
        QReadLocker locker(&m_h3indexlist_mutex);
        _h3indexlist = m_h3indexlist;
    }
    else
    {
        std::vector<LatLng> _polygon_latlng_rads;
        {
            QReadLocker _polygon_latlng_rads_mutex_locker(&m_polygon_latlng_rads_mutex);
            _polygon_latlng_rads.resize(m_polygon_latlng_rads.size());
            memcpy(_polygon_latlng_rads.data(), m_polygon_latlng_rads.data(), sizeof(LAT_LNG)*m_polygon_latlng_rads.size());
        }
        LocationHelper::getPolygonResulutionIndex(_h3indexlist, _polygon_latlng_rads, generate_res);
    }

    ret.resize(_h3indexlist.size());
    for(int i = 0; i < _h3indexlist.size(); i++)
    {
        auto &h3 = _h3indexlist.at(i);
        LatLng _location;
        LocationHelper::doCell(_location, h3);
        LAT_LNG location;
        location.lng = LocationHelper::radianToDegree(_location.lng);
        location.lat = LocationHelper::radianToDegree(_location.lat);
        ret[i] = std::move(location);
    }

    return ret;
}

std::vector<std::tuple<H3INDEX, std::vector<LAT_LNG> > > InstSensingMedia::get_discrete_pointsBoundary()
{
    HEXIDX_ARRAY _h3indexlist;
    {
        QReadLocker locker(&m_h3indexlist_mutex);
        _h3indexlist = m_h3indexlist;
    }
    std::vector<std::tuple<H3INDEX, CellBoundary>> boundarys;
    LocationHelper::getIndexBoundary(boundarys, _h3indexlist);
    std::vector<std::tuple<H3INDEX, std::vector<LAT_LNG>>>  ret;
    ret.resize(boundarys.size());
    for(int i = 0; i < boundarys.size(); i++)
    {
        auto &boundaryitem = boundarys.at(i);
        H3INDEX h3index = std::get<0>(boundaryitem);
        CellBoundary boundary = std::get<1>(boundaryitem);
        std::vector<LAT_LNG> geoPosList;
        geoPosList.resize(boundary.numVerts);
        for (int v = 0; v < boundary.numVerts; v++)
        {
            geoPosList[v].lat = LocationHelper::radianToDegree(boundary.verts[v].lat);
            geoPosList[v].lng = LocationHelper::radianToDegree(boundary.verts[v].lng);
        }
        std::tuple<H3INDEX, std::vector<LAT_LNG>> val = std::make_tuple(h3index,  std::move(geoPosList));
        ret[i] = std::move(val);
    }
    return ret;
}

std::tuple<double, double, double, int, double, double> InstSensingMedia::get_sensor_location_params()
{
    return std::make_tuple(sensor_parent_lon,
                           sensor_parent_lat,
                           sensor_parent_hgt,
                           sensor_parent_ref,
                           sensor_direction_pitch,
                           sensor_direction_azimuth);
}


SensingMediaIdType InstSensingMedia::sensingmedia_ulid() const
{
    return m_sensingmedia_ulid;
}

TIMESTAMP_TYPE InstSensingMedia::lst_update_timestamp() const
{
    return m_lst_update_timestamp;
}

void InstSensingMedia::set_update_timestamp(TIMESTAMP_TYPE newLstUpdateTimeStamp)
{
    m_lst_update_timestamp = newLstUpdateTimeStamp;
}

double InstSensingMedia::last_speed() const
{
    return m_last_speed;
}

void InstSensingMedia::set_last_speed(double newLast_speed)
{
    m_last_speed = newLast_speed;
}

bool InstSensingMedia::is_last_speed_zero()
{
    if (fabs(m_last_speed - 0.0) > EPSILON_7) {
        return false;
    }
    return true;
}

bool InstSensingMedia::is_need_update(const HEXIDX_ARRAY &h3indexlist)
{
    bool bUpdate = false;
    if(h3indexlist.empty())
    {
        QWriteLocker locker(&m_data_mutex);
        if(!this->m_lsthexidxlist.empty())
        {
            bUpdate = true;
        }
    }
    else
    {
        QWriteLocker locker(&m_data_mutex);
        if(!this->m_lsthexidxlist.empty() && h3indexlist != this->m_lsthexidxlist)
        {
            bUpdate = true;
        }
    }
    return bUpdate;
}

}
