#include "iagnt_dynamics_glide_landing.h"
#include "InstagentUtilities.h"
#include "Instagent.h"
#include "InstagentStopCondition.h"
#include "InstagentWaypoint.h"
#include "InstagentWaypointPack.h"

iagnt_dynamics_glide_landing::iagnt_dynamics_glide_landing(QObject *parent)
    : iagnt::DynamicsBase(parent)
{
    load_config_from_json(this->native_plugin_name_);
}

iagnt_dynamics_glide_landing::~iagnt_dynamics_glide_landing()
{
}

iagnt::DynamicsBase *iagnt_dynamics_glide_landing::create_plugin(QObject *parent)
{
    iagnt_dynamics_glide_landing* t(new iagnt_dynamics_glide_landing(parent));
    return t;
}

void iagnt_dynamics_glide_landing::initialize(const QJsonObject &initjo)
{
    iagnt::DynamicsBase::initialize(initjo);

}

void iagnt_dynamics_glide_landing::finalize()
{
    iagnt::DynamicsBase::finalize();
}

QJsonObject iagnt_dynamics_glide_landing::build_runtime_last_tangent_waypoints()
{
    QJsonArray wpsja;

    // 提取最后两个点，构造一个短小的航路，作为过渡航路段
    iagnt::InstagentWaypointEx twp;
    twp.from_arma({curlon_prev_, curlat_prev_, curhgt_prev_, static_cast<double>(curref_prev_) , 0});
    QJsonObject wpjo;
    twp.to_json_object(wpjo);
    wpsja.append(wpjo);
    twp.from_arma({curlon_prev_, curlat_prev_, curhgt_prev_, static_cast<double>(curref_prev_) , 0});
    twp.to_json_object(wpjo);
    wpsja.append(wpjo);

    iagnt::InstagentKeys k;
    QJsonObject wpsjo;
    wpsjo[k.key_waypoints] = wpsja;

    return wpsjo;
}

void iagnt_dynamics_glide_landing::update_runtime_major_waypoints(const QJsonObject &wpkjo)
{
    auto wpja = iagnt::InstagentWaypointPack::extract_waypoint_array(wpkjo);

    auto lon_corr = 0.0;
    auto lat_corr = 0.0;
    auto hgt_corr = 0.0;

    auto use_correction = extract_position_correction(wpja, lon_corr, lat_corr, hgt_corr);

    iagnt::InstagentKeys k;
    QJsonArray wpsja = wpkjo[k.key_waypoints].toArray();
    assert(wpsja.size() >= 2);
    if (wpsja.size() < 2) {
        return;
    }
    iagnt::SplineTaskPackage tp(nullptr);
    tp.load_waypoints(wpsja);
    iagnt::InstagentWaypointEx twp;

    tp.fetch_waypoint(0, twp);
    if (use_correction) {
        // 使用修正量
        iagnt::DynamicsBase::apply_position_correction(twp, lon_corr, lat_corr, hgt_corr);
    }
    this->curlon_prev_ = twp.lon_;
    this->curlat_prev_ = twp.lat_;
    this->curhgt_prev_ = twp.hgt_;
    this->curref_prev_ = twp.ref_;

    std::cout.precision(17);
    std::cout<<"init prev +++++++++++"<<this->curlon_prev_<<" , "<<this->curlat_prev_<<" , "<<this->curhgt_prev_<<" , "<<this->curref_prev_<<std::endl;

    tp.fetch_waypoint(1, twp);
    if (use_correction) {
        // 使用修正量
        iagnt::DynamicsBase::apply_position_correction(twp, lon_corr, lat_corr, hgt_corr);
    }

    this->curlon_ = this->curlon_prev_+(twp.lon_ - this->curlon_prev_)*0.001;
    this->curlat_ = this->curlat_prev_+(twp.lat_ - this->curlat_prev_)*0.001;
    this->curhgt_ = this->curhgt_prev_+(twp.hgt_ - this->curhgt_prev_)*0.001;
    this->curref_ = twp.ref_;


    std::cout<<"init cur +++++++++++"<<this->curlon_<<" , "<<this->curlat_<<" , "<<this->curhgt_<<" , "<<this->curref_<<std::endl;
    auto dist = iagnt::InstagentUtilities::lonlat_distance(this->curlon_, this->curlat_, this->curlon_prev_, this->curlat_prev_);

    assert(fabs(dist) >= 1E-20 || fabs(this->curhgt_ - this->curhgt_prev_) >= 1E-20);
}

void iagnt_dynamics_glide_landing::prepare(QStringList &errors)
{
    navigate_iterations_ = NavigateIterationFlagRunning;
    m_bUpdateNavigateTgt = E_NAVIGATE_TARTEGT_PREPARE_FALG_RESET;

    // call base prepare function
    iagnt::DynamicsBase::prepare(errors);
}

void iagnt_dynamics_glide_landing::step(double &lon,
                                        double &lat,
                                        double &hgt,
                                        int &ref,
                                        double &roll,
                                        double &pitch,
                                        double &azimuth)
{
    const auto dt = this->agent()->runtime_delta_t();
    if (fabs(dt - 0.0) < EPSILON_7) {
        std::cout<<"------ error dt is zero ------ "<<this->agent()->instagent_id()<<" "<<std::endl;
    }
    auto ok = false;

    auto tgtlon = this->tgtlon_;
    auto tgtlat = this->tgtlat_;
    auto tgthgt = this->tgthgt_;
    auto tgtref = this->tgtref_;

    if (this->navigate_iterations_ == NavigateIterationFlagRunning || m_bUpdateNavigateTgt != E_NAVIGATE_TARTEGT_PREPARE_FALG_TWO)
    {
        // newly initialized guidance iterations, update the target previous positons

        this->a_x_prev_ = 0;
        this->a_y_prev_ = 0;
        this->a_z_prev_ = 0;

        this->tgtlon_prev_ = tgtlon;
        this->tgtlat_prev_ = tgtlat;
        this->tgthgt_prev_ = tgthgt;
        this->tgtref_prev_ = tgtref;

        this->reflon_ = tgtlon;
        this->reflat_ = tgtlat;
        this->refhgt_ = tgthgt;
        this->refref_ = tgtref;

        this->navigate_iterations_++;
        //std::cout <<"NavigtionReturnIteratedGracefully 1111"<<std::endl;

        // return handover position
        lon = this->curlon_;
        lat = this->curlat_;
        hgt = this->curhgt_;
        ref = this->curref_;

        const auto& hatt = this->handover_attitude();
        roll = hatt.handover_roll_;
        pitch = hatt.handover_pitch_;
        azimuth = hatt.handover_azimuth_;

        {
            // apply the speed data from the last dynamics settings
            auto speed = this->agent()->speed();

            auto dist_cur_prev = speed * dt;

            // translate current position to previous position
            iagnt::InstagentUtilities::translate_lon_lat_hgt(lon,
                                                             lat,
                                                             hgt,
                                                             dist_cur_prev,
                                                             -pitch,
                                                             azimuth + 180.0,
                                                             this->curlon_prev_,
                                                             this->curlat_prev_,
                                                             this->curhgt_prev_);

        }

        navtype_ = iagnt::NavigationReturnIteratedGracefully;
        return;
    }

    if (navtype_ == iagnt::NavigationReturnByCloseEnough)
    {
        // newly initialized guidance iterations, update the target previous positons

        this->a_x_prev_ = 0;
        this->a_y_prev_ = 0;
        this->a_z_prev_ = 0;

        this->tgtlon_prev_ = tgtlon;
        this->tgtlat_prev_ = tgtlat;
        this->tgthgt_prev_ = tgthgt;
        this->tgtref_prev_ = tgtref;

        this->reflon_ = tgtlon;
        this->reflat_ = tgtlat;
        this->refhgt_ = tgthgt;
        this->refref_ = tgtref;

        this->navigate_iterations_++;
        //std::cout <<"NavigtionReturnIteratedGracefully 1111"<<std::endl;

        // return handover position
        lon = this->curlon_;
        lat = this->curlat_;
        hgt = this->curhgt_;
        ref = this->curref_;

        const auto& hatt = this->handover_attitude();
        roll = hatt.handover_roll_;
        pitch = hatt.handover_pitch_;
        azimuth = hatt.handover_azimuth_;

        return;
    }

    // get current position
    auto curlon = 0.0;
    auto curlat =  0.0;
    auto curhgt = 0.0;
    auto curref = 0;

    double a_x_ = 0.0;
    double a_y_ = 0.0;
    double a_z_ = 0.0;

    auto get_new_aux_wps = [this,
                            &dt,
                            &curlon, &curlat, &curhgt, &curref,
                            &tgtlon, &tgtlat, &tgthgt, &tgtref, &a_x_, &a_y_, &a_z_](){

        // convert altitude to North-East-Ground (Ground Downward) coordinate
        const auto hgt_to_gneg = -1.0;
        const auto N = 4;
        const auto max_g = 30 * 9.8;

        curlon = this->curlon_;
        curlat = this->curlat_;
        curhgt = this->curhgt_;
        curref = this->curref_;

        //std::cout<<"get current_course_index:"<<mission_manager_->current_course_index()<<"["<<curlon<<" , "<<curlat<<"],"<<std::endl;
        auto curhgt_g = curhgt * hgt_to_gneg;

        auto curx = 0.0;
        auto cury = 0.0;
        iagnt::InstagentUtilities::lonlat2xy(curlon,
                                             curlat,
                                             this->reflon_,
                                             this->reflat_,
                                             curx,
                                             cury);
        arma::vec3 lcur = {curx, cury, curhgt_g};

        auto curx_prev = 0.0;
        auto cury_prev = 0.0;
        iagnt::InstagentUtilities::lonlat2xy(curlon_prev_,
                                             curlat_prev_,
                                             this->reflon_,
                                             this->reflat_,
                                             curx_prev,
                                             cury_prev);

        arma::vec3 Rcur = {curx - curx_prev,
                           cury - cury_prev,
                           curhgt_g - curhgt_prev_ * hgt_to_gneg};

        //        std::cout << "~~~~~~~~Rcur(h)~~~~~~~"
        //                  << std::endl
        //                  << curhgt_g - curhgt_prev_ * hgt_to_gneg << " dt: " << dt << std::endl;

        // current moving velocity
        arma::vec3 Vcur1 = {0.0, 0.0 ,0.0};
        if (fabs(dt) > EPSILON_12) {
            Vcur1 = Rcur / dt;
        }
        //        arma::vec3 Vcur = {a_x_*dt+Vcur1(0), a_y_*dt+Vcur1(1) ,a_z_*dt+Vcur1(2)};
        arma::vec3 Vcur = Vcur1;

        if (arma::norm(Vcur) < EPSILON_20) {
            std::cout <<"NavigtionReturnByPursuerAlmostFreezed"<<std::endl;
            return iagnt::NavigationReturnByPursuerAlmostFreezed;
        }

        // update agent speed
        this->agent()->set_speed(arma::norm(Vcur, 2));


        // get target position
        auto tgtx = 0.0;
        auto tgty = 0.0;
        iagnt::InstagentUtilities::lonlat2xy(tgtlon,
                                             tgtlat,
                                             this->reflon_,
                                             this->reflat_,
                                             tgtx,
                                             tgty);
        auto tgthgt_g = tgthgt * hgt_to_gneg;

        arma::vec3 ltgt = {tgtx, tgty, tgthgt_g};

        auto tgtx_prev = 0.0;
        auto tgty_prev = 0.0;
        iagnt::InstagentUtilities::lonlat2xy(tgtlon_prev_,
                                             tgtlat_prev_,
                                             this->reflon_,
                                             this->reflat_,
                                             tgtx_prev,
                                             tgty_prev);


        // target moving vector
        arma::vec3 Rtgt = {tgtx - tgtx_prev,
                           tgty - tgty_prev,
                           tgthgt_g - tgthgt_prev_ * hgt_to_gneg};

        // target moving velocity
        arma::vec3 Vtgt = {0.0, 0.0 ,0.0};

        // dt should be greater than 1E-12
        if (fabs(dt) > EPSILON_12) {
            Vtgt = Rtgt / dt;
        }

        // relative vector
        arma::vec3 R = ltgt - lcur;

        // relative velocity
        arma::vec3 Vr = {Vtgt - Vcur};

        // Omega of Line of Sight
        arma::vec3 Omega = arma::cross(R, Vr) / arma::dot(R, R);

        // get the acceleration
        arma::vec3 a = -N * arma::norm(Vr) / arma::norm(Vcur) * arma::cross(Vcur, Omega);

        a_x_ = a(0);
        a_y_ = a(1);
        a_z_ = a(2);

        if (arma::norm(a) > max_g) {
            std::cout <<arma::norm(a) <<" NavigtionReturnByExceedMaxOverload"<<std::endl;
            return iagnt::NavigationReturnByExceedMaxOverload;
        }

        // update Velocity
        arma::vec3 VcurNew = Vcur + a * dt;
        arma::vec3 LcurNew = lcur +VcurNew * dt;

        this->curlon_prev_ = this->curlon_;
        this->curlat_prev_ = this->curlat_;
        this->curhgt_prev_ = this->curhgt_;
        this->curref_prev_ = this->curref_;

        auto nxtlon0 = 0.0;
        auto nxtlat0 = 0.0;
        iagnt::InstagentUtilities::xy2lonlat(LcurNew(0),
                                             LcurNew(1),
                                             this->reflon_,
                                             this->reflat_,
                                             nxtlon0,
                                             nxtlat0);

        this->curlon_ = nxtlon0;
        this->curlat_ = nxtlat0;
        this->curhgt_ = LcurNew(2)* hgt_to_gneg;

        std::cout.precision(17);
        //std::cout<<"step cur "<<this->curlon_<<" , "<<this->curlat_<<" , "<<this->curhgt_<<" , "<<std::endl;


        this->tgtlon_prev_ = tgtlon;
        this->tgtlat_prev_ = tgtlat;
        this->tgthgt_prev_ = tgthgt;
        this->tgtref_prev_ = tgtref;

        this->a_x_prev_ = a_x_;
        this->a_y_prev_ = a_y_;
        this->a_z_prev_ = a_z_;



        if (arma::norm(R) < fabs(agent()->stop_cond()->vicinity_distance())) {
            std::cout <<"NavigtionReturnByCloseEnough"<<std::endl;
            return iagnt::NavigationReturnByCloseEnough;
        }
        //std::cout <<"NavigtionReturnIteratedGracefully 222"<<std::endl;
        return iagnt::NavigationReturnIteratedGracefully;

    };

    //    QList<arma::vec5> wps;

    auto pronav_exited = get_new_aux_wps();

    lon = this->curlon_;
    lat = this->curlat_;
    hgt = this->curhgt_;
    ref = this->curref_;


    this->roll_prev_ = this->roll_;
    this->pitch_prev_ = this->pitch_;
    this->azimuth_prev_ = this->azimuth_;

    this->roll_ = 0.0;

    this->pitch_ = iagnt::InstagentUtilities::lonlat_pitch(this->curlon_prev_,
                                                    this->curlat_prev_,
                                                    this->curhgt_prev_,
                                                    this->curlon_,
                                                    this->curlat_,
                                                    this->curhgt_);
    this->azimuth_ = iagnt::InstagentUtilities::lonlat_azimuth(this->curlon_prev_,
                                                        this->curlat_prev_,
                                                        this->curlon_,
                                                        this->curlat_);

    roll = this->roll_;
    pitch = this->pitch_;
    azimuth = this->azimuth_;

    if (pronav_exited != iagnt::NavigationReturnIteratedGracefully) {
        this->navigate_iterations_++;
        std::cout <<"pronav_exited"<<std::endl;
        navtype_ = pronav_exited;
        return;
    }

    this->navigate_iterations_++;
    //::cout <<"NavigtionReturnIteratedGracefully 333"<<std::endl;
    navtype_ = iagnt::NavigationReturnIteratedGracefully;



    return;
}

void iagnt_dynamics_glide_landing::position(double &lon, double &lat, double &hgt, int &ref)
{
    lon = this->curlon_;
    lat = this->curlat_;
    hgt = this->curhgt_;
    ref = this->curref_;
}

void iagnt_dynamics_glide_landing::attitude(double &roll, double &pitch, double &azimuth)
{
    roll = this->roll_;
    pitch = this->pitch_;
    azimuth = this->azimuth_;
}

void iagnt_dynamics_glide_landing::prev_position(double &lon, double &lat, double &hgt, int &ref)
{
    lon = this->curlon_prev_;
    lat = this->curlat_prev_;
    hgt = this->curhgt_prev_;
    ref = this->curref_prev_;
}

void iagnt_dynamics_glide_landing::prev_attitude(double &roll, double &pitch, double &azimuth)
{
    roll = this->roll_prev_;
    pitch = this->pitch_prev_;
    azimuth = this->azimuth_prev_;
}

void iagnt_dynamics_glide_landing::quit()
{
    navigate_iterations_ = NavigateIterationFlagExited;

    // 务必在退出时抛出这个信号
    emit sig_dynamics_quit(QJsonObject());
}

bool iagnt_dynamics_glide_landing::is_navigating()
{
    return this->navigate_iterations_ >= NavigateIterationFlagRunning;
}

iagnt::NavigationReturnType iagnt_dynamics_glide_landing::navigate(const double &dt,
                                                                   const double& tgtlon,
                                                                   const double& tgtlat,
                                                                   const double& tgthgt,
                                                                   const int& tgtref,
                                                                   const double &sim_timestamp)
{
    this->tgtlon_ = tgtlon;
    this->tgtlat_ = tgtlat;
    this->tgthgt_ = tgthgt;
    this->tgtref_ = tgtref;
    std::cout.precision(17);
    //std::cout<<"update navigate ["<<this->tgtlon_<<" , "<<this->tgtlat_<<" , "<<this->tgthgt_<<" , "<<this->tgtref_<<navtype_<<std::endl;
    switch(m_bUpdateNavigateTgt)
    {
    case E_NAVIGATE_TARTEGT_PREPARE_FALG_RESET:m_bUpdateNavigateTgt = E_NAVIGATE_TARTEGT_PREPARE_FALG_ONE;break;
    case E_NAVIGATE_TARTEGT_PREPARE_FALG_ONE:m_bUpdateNavigateTgt = E_NAVIGATE_TARTEGT_PREPARE_FALG_TWO;break;
    default:break;
    }
    return navtype_;
}
