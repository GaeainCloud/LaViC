#ifndef INSTSENSINGMEDIA_H
#define INSTSENSINGMEDIA_H


#include "InstagentGlobals.h"
#include "InstFieldMediaGlobals.h"
#include <armadillo>
#include <QReadWriteLock>
#include <unordered_map>
#include "instagent_export_globals.h"
#include "transformdata_define.h"
#include "head_define.h"
namespace VariablesSpace {
    class AgentScript;
    class AgentHandle;
};

namespace ifldmd {

class SphericalAngle;
class InstSensingMediaTmpl;
class InstFieldMedia;
class InstSensingMediaSettingsBase;

typedef std::function<void (const SensingMediaIdType &newModulation_sig)> sense_update_immediately_func_callback;

class INSTAGENT_EXPORT InstSensingMedia  : public QObject
{
    friend class VariablesSpace::AgentScript;
    friend class VariablesSpace::AgentHandle;
    Q_OBJECT
public:
    
    explicit InstSensingMedia(InstSensingMediaTmpl* smdtmpl, QObject* parent);

    InstSensingMedia(const InstSensingMedia& c, QObject* parent);
    virtual ~InstSensingMedia();
    virtual void from_json(const QJsonObject& jo);
    virtual void to_json(QJsonObject& jo);
    void to_tmpl_complete_json(QJsonObject& jo);


    /**
     *
     * @brief sense
     * generate sensing media, hand over the sensing media to gaeactor(TM)
     * @brief sense
     * @param pitch
     * @param azimuth
     */
    void sense(const double &parent_lon,
               const double &parent_lat,
               const double &parent_hgt,
               const int    &parent_ref,
               double pitch,
               double azimuth);

    /**
     * Preserve an explicit script/OODA orientation across the normal passive
     * field refresh and a temporary SLEEP/resume cycle.  Platform motion must
     * continue moving the field origin, but it must not replace a target lock
     * with the platform attitude.  The override is cleared only when the
     * runtime object is loaded for a new run or rebound to another identity.
     */
    void set_orientation_override(double pitch, double azimuth);
    void set_orientation_target(double lon, double lat, double hgt);
    bool apply_orientation_override(double parent_lon,
                                    double parent_lat,
                                    double parent_hgt,
                                    double &pitch,
                                    double &azimuth) const;
    void clear_orientation_override();


    void set_echo_param(
        double pitch,
        double azimuth);



    void setOffsetRuntime(double& offset_x_rt,
                          double& offset_y_rt,
                          double& offset_z_rt,
                          double& offset_roll_rt,
                          double& offset_pitch_rt,
                          double& offset_yaw_rf);

//    /**
//     * @brief feedback
//     * get the feedback from gaeactor(TM), adjust the sensing media to orient to
//     * the feedback
//     * @param lon
//     * @param lat
//     */
//    void feedback(double lon, double lat);

    SphericalAngle *spherical_angle() const;

    HEXIDX_ARRAY h3indexlist();
    std::vector<transdata_param_seq_polygon> polygon();
    bool isUpdate();

    void setUpdate(bool bUpdate);

    const HEXIDX_ARRAY &h3indexlist_ref() const;
    const std::vector<transdata_param_seq_polygon> &polygon_ref() const;


    SensingMediaIdType tmpl_modulation_sig() const;
    SensingMediaIdType modulation_sig() const;

    WAVE_PTY_USAGE_TYPE usage_type() const;

    QString getSensorCorePlugin() const;

    QString getSensorCorePluginSettings() const;

    INT32 getWave_hgtdiff_model() const;

    INT32 getWave_hgtdiff_param1() const;

    INT32 getWave_hgtdiff_param2() const;


    bool is_deal_event(const double& _blon,const double& _blat, const double& _bhgt,const double& _bref);

    void set_modulation_sig(const SensingMediaIdType &newModulation_sig);
    void reset_runtime_state_for_reuse(const SensingMediaIdType &newModulation_sig,
                                       const InstFieldMediaSensingMediaWorkingMode &newWorkingmode);

    qint64 last_timeupdated() const;
    void update_last_timeupdated();

    int stop_sensing_in() const;
    void set_stop_sensing_in(int newStop_sensing_in);

    bool update_and_get_recycled();


    void recycle();

    void reuse(const InstFieldMediaSensingMediaWorkingMode &wkmd, const InstFieldMediaSensingMediaWorkingMode &newwkmd,
               const QString& wkmdex);


    void workingmode_update_immediately();


    void sense_update_immediately();

    void set_sense_update_immediately_func_callback(sense_update_immediately_func_callback _sense_update_immediately_func_callback);

    ifldmd::FieldMediaIndexType get_field_media_id() const;


    void set_old_sensingmedia_data(HEXIDX_ARRAY&& _lstHexidxlist,std::vector<transdata_param_seq_polygon>&& _lstpolygon,
                                   double &&_lstsensor_direction_pitch, double &&_lstsensor_direction_azimuth);
    void get_old_sensingmedia_data(HEXIDX_ARRAY& _lstHexidxlist,std::vector<transdata_param_seq_polygon>& _lstpolygon,
                                   double &_lstsensor_direction_pitch, double &_lstsensor_direction_azimuth);

    SensingMediaIdType sensingmedia_ulid() const;

    TIMESTAMP_TYPE lst_update_timestamp() const;
    void set_update_timestamp(TIMESTAMP_TYPE newLstUpdateTimeStamp);

    double last_speed() const;
    void set_last_speed(double newLast_speed);
    bool is_last_speed_zero();

    bool is_need_update(const HEXIDX_ARRAY &h3indexlist);

public:

    /**
     * @brief initialize
     * initialize the parent sensing media spherial angle settings
     */
    void prepare();

    void get_polygon(const double& lon, const double& lat, const double& hgt, const int& ref,
                     double pitch,
                     double azimuth,
                     std::vector<arma::vec2> &polygon,
                     SpherialAngleHorizontalBorderParameters& condparams);

    /**
     * @brief get_polygon_by_ring_sector
     * 生成一个环段多边形
     * @param lon
     * @param lat
     * @param hgt
     * @param ref
     * @param pitch
     * @param azimuth
     * @param inner_radius
     * @param outer_radius
     * @param polygon
     */
    void get_polygon_by_ring_sector(const double& lon, const double& lat, const double& hgt, const int& ref,
                                    double pitch,
                                    double azimuth,
                                    double inner_radius,
                                    double outer_radius,
                                    std::vector<arma::vec2> &polygon);



    InstFieldMediaSensingMediaWorkingMode workingmode() const;
    void set_workingmode(InstFieldMediaSensingMediaWorkingMode newWorkingmode);

    bool is_valid() const;
    void set_valid(bool newBValid);

    void smd_ctrl(bool bPause);

    double custom_radius() const;
    void set_custom_radius(double newCustom_radius);

    InstSensingMediaTmpl *smdtmpl() const;


    InstFieldMedia *fieldmedia() const;

    InstSensingMediaSettingsBase *settings() const;

    double get_sensor_direction_pitch() const;

    double get_sensor_direction_azimuth() const;

    double echosense_pch() const;
    void set_echosense_pch(double newEchosense_pch);

    double echosense_azm() const;
    void set_echosense_azm(double newEchosense_azm);


    bool is_modsig_association(const uint64_t &agentid, const SensingMediaIdType& modsig);
    void append_modsig_association(const uint64_t &agentid, const SensingMediaIdType& modsig);
    void remove_modsig_association(const uint64_t &agentid, const SensingMediaIdType& modsig);
    bool is_modsig_association_empty();

    int res() const;
    std::vector<std::tuple<H3INDEX, LAT_LNG>> get_discrete_points(const INT32& requestRes);
    std::vector<LAT_LNG> get_discrete_points_simple(const INT32& requestRes);
    std::vector<std::tuple<H3INDEX, std::vector<LAT_LNG>>> get_discrete_pointsBoundary();
    std::tuple<double,double,double,int,double,double> get_sensor_location_params();
private:

    /**
     * @brief modulation_sig_
     * 调制指纹，通过调制指纹唯一区分当前的感知域，感知域释放发射后，其中标识的感知域区分点也是这个调制指纹
     */
    SensingMediaIdType modulation_sig_;

    /**
     * @brief smdtmpl_
     * 父级感知域模板
     */
    InstSensingMediaTmpl* smdtmpl_ = nullptr;

    /**
     * @brief sph_angle_
     * sensing media core spherial angle object
     */
    SphericalAngle* sph_angle_ =  nullptr;

    // transient variables for memory efficiency

    QReadWriteLock polygon_mutex;
    std::vector<transdata_param_seq_polygon> polygon_;

    QReadWriteLock m_polygon_latlng_rads_mutex;
    std::vector<LAT_LNG> m_polygon_latlng_rads;
    SpherialAngleHorizontalBorderParameters condparams_;



    QReadWriteLock m_h3indexlist_mutex;
    HEXIDX_ARRAY m_h3indexlist;
    std::atomic<int> m_res;

    std::atomic_bool m_bUpdate;
    /**
     * @brief stop_sensing_in_
     * 停止感知被回收时间
     */
    int stop_sensing_in_ = -1;


    qint64 last_timeupdated_ = QDateTime::currentMSecsSinceEpoch();

    /**
     * @brief recycled_
     * 存储当前是否被回收的标志位
     */
    bool recycled_;

    double custom_radius_;

    double sensor_parent_lon;
    double sensor_parent_lat;
    double sensor_parent_hgt;
    int    sensor_parent_ref;
    double sensor_direction_pitch;
    double sensor_direction_azimuth;

    mutable QReadWriteLock m_orientation_override_mutex;
    bool m_orientation_override_active = false;
    bool m_orientation_target_active = false;
    double m_orientation_override_pitch = 0.0;
    double m_orientation_override_azimuth = 0.0;
    double m_orientation_target_lon = 0.0;
    double m_orientation_target_lat = 0.0;
    double m_orientation_target_hgt = 0.0;

    InstFieldMediaSensingMediaWorkingMode workingmode_ = FMD_WKMD____SLEEP___;

    InstFieldMediaSensingMediaWorkingMode old_workingmode_ = FMD_WKMD____SLEEP___;
    bool m_bPause;

    sense_update_immediately_func_callback m_sense_update_immediately_func_callback;


    SensingMediaIdType m_sensingmedia_ulid;
    TIMESTAMP_TYPE m_lst_update_timestamp;
    QReadWriteLock m_data_mutex;
    HEXIDX_ARRAY m_lsthexidxlist;

    double m_lstsensor_direction_pitch;
    double m_lstsensor_direction_azimuth;
    std::vector<transdata_param_seq_polygon> m_lstpolygon;
    double m_last_speed;
    bool m_bValid;

    double m_offset_x_rt;
    double m_offset_y_rt;
    double m_offset_z_rt;
    double m_offset_roll_rt;
    double m_offset_pitch_rt;
    double m_offset_yaw_rf;


    double m_echosense_pch = 0.0;
    double m_echosense_azm = 0.0;


    std::vector<LAT_LNG> m_last_polygon_latlng_degrees;
    QReadWriteLock m_association_modsig_mutex;
    std::unordered_map<QPair<TYPE_ULID,TYPE_ULID>,bool> m_association_modsig;

};

}

#endif // INSTSENSINGMEDIA_H
