#include "TransitionManagerBase.h"
#include "TaskPackageBase.h"
#include "InstagentCommon.h"
#include "InstagentUtilities.h"
#include "MissionManagerBase.h"

namespace iagnt {

TransitionManagerBase::TransitionManagerBase(iagnt::TaskPackageBase* transition_course,
                                             QObject *parent)
    : QObject(nullptr)
    , transition_course_(transition_course)
{

}

TransitionManagerBase::~TransitionManagerBase()
{
    if(transition_course_)
    {
        transition_course_->deleteLater();
    }
}


int iagnt::TransitionManagerBase::crs_index_to() const
{
    return crs_index_to_;
}

bool iagnt::TransitionManagerBase::is_transitioning() const
{
    return is_transitioning_;
}

void iagnt::TransitionManagerBase::set_is_transitioning(bool newIs_transitioning)
{
    is_transitioning_ = newIs_transitioning;
}

iagnt::TaskPackageBase *TransitionManagerBase::transition_course() const
{
    return transition_course_;
}

void TransitionManagerBase::set_crs_index_to(int newCrs_index_to)
{
    crs_index_to_ = newCrs_index_to;
}


void iagnt::TransitionManagerBase::step(const double &v, const double &dt, double &lon, double &lat, double &hgt, int &ref, double &roll, double &pitch, double &azimuth)
{
    this->transition_course()->step(v, dt, lon, lat, hgt, ref,
                                    roll, pitch, azimuth);
}

void TransitionManagerBase::step_prev(double &lon, double &lat, double &hgt, int &ref, double &roll, double &pitch, double &azimuth)
{
    this->transition_course()->step_prev(lon, lat, hgt, ref,
                                    roll, pitch, azimuth);
}

bool iagnt::TransitionManagerBase::overshoot()
{
    if (this->transition_course()->overshoot()) {
        return true;
    } else {
        return false;
    }
}

bool TransitionManagerBase::init_transition_settings(MissionManagerBase *parent, const int to_index)
{
    this->parent_ = parent;
    this->set_crs_index_to(to_index);

    if (!this->parent_->has_course(this->crs_index_to())) {
        return false;
    }

    // extract current course position
    double lon_from = 0.0;
    double lat_from = 0.0;
    double hgt_from = 0.0;
    int ref_from = 0;

    double lon_from_ex = 0.0;
    double lat_from_ex = 0.0;
    double hgt_from_ex = 0.0;
    int ref_from_ex = 0;

    double lon_from_exx = 0.0;
    double lat_from_exx = 0.0;
    double hgt_from_exx = 0.0;
    int ref_from_exx = 0;

    if (this->is_transitioning()) {
        this->transition_course()->position_and_extended(lon_from, lat_from, hgt_from, ref_from,
                                                         lon_from_ex, lat_from_ex, hgt_from_ex, ref_from_ex);
    } else {
        bool ok = false;
        this->parent_->current_course(ok)->position_and_extended(lon_from, lat_from, hgt_from, ref_from,
                                                                 lon_from_ex, lat_from_ex, hgt_from_ex, ref_from_ex);
    }

    bool to_ok = false;
    auto to_crs = this->parent_->get_course(to_index, to_ok);

    if (!to_ok) {
        return false;
    }
    double lon_to = 0.0;
    double lat_to = 0.0;
    double hgt_to = 0.0;
    int ref_to = 0;

    double lon_to_ex = 0.0;
    double lat_to_ex = 0.0;
    double hgt_to_ex = 0.0;
    int ref_to_ex = 0;

    to_crs->position_and_preenter(lon_to, lat_to, hgt_to, ref_to,
                                  lon_to_ex, lat_to_ex, hgt_to_ex, ref_to_ex);

    auto ratio_set = [](double a, double b, double ratio){
        return a * (1 - ratio) + b * ratio;
    };

    iagnt::InstagentWaypointEx twp;

    auto rebuild_tempwp = [&twp](const double lon,
                                 const double lat,
                                 const double hgt,
                                 const int ref,
                                 const double vt){
        twp.from_arma({lon, lat, hgt, static_cast<double>(ref), vt});
        QJsonObject twpjo;
        twp.to_json_object(twpjo);
        return twpjo;
    };

    // build transition running segment course
    QJsonArray wpja;
    wpja.append(rebuild_tempwp(lon_from     , lat_from     , hgt_from     , ref_from     , 0  ));
    wpja.append(rebuild_tempwp(lon_from_ex  , lat_from_ex  , hgt_from_ex  , ref_from_ex  , 100));

    const double ratio1 = 0.1;
    wpja.append(rebuild_tempwp(ratio_set(lon_from_ex, lon_to, ratio1),
                               ratio_set(lat_from_ex, lat_to, ratio1),
                               ratio_set(hgt_from_ex, hgt_to, ratio1),
                               ref_from_exx,
                               330)
                );

    const double ratio2 = 0.9;
    wpja.append(rebuild_tempwp(ratio_set(lon_from_ex, lon_to, ratio2),
                               ratio_set(lat_from_ex, lat_to, ratio2),
                               ratio_set(hgt_from_ex, hgt_to, ratio2),
                               ref_from_exx,
                               670)
                );

    wpja.append(rebuild_tempwp(lon_to       , lat_to       , hgt_to       , ref_to       , 1000));
    wpja.append(rebuild_tempwp(lon_to_ex    , lat_to_ex    , hgt_to_ex    , ref_to_ex    , 1100));

    auto s = iagnt::InstagentCommon::json_array_to_string(wpja);


//    QJsonObject projjson;

//    // output geojson to display and debug
//    QJsonArray features;
//    QJsonObject fjo;
//    QJsonObject gjo;
//    auto gja = QJsonArray(); // gjo["coordinates"].toArray();
//    QJsonArray coords2;
//    for(auto wpjaitem:wpja)
//    {
//        coords2.append(QJsonArray() << wpjaitem.toArray().at(0) << wpjaitem.toArray().at(1));
//    }
//    //gja.append(coords2);
//    gjo["coordinates"] = coords2;
//    gjo["type"] = "LineString";
//    fjo["geometry"] = gjo;
//    fjo["type"] = "Feature";
//    fjo["properties"] = QJsonObject();
//    features.push_back(fjo);
//    projjson.insert("features",features);
//    projjson.insert("type","FeatureCollection");
//    iagnt::InstagentCommon::write_json_file_object("./projjson2.json", projjson);

    //aos::AosKernelCommon::write_text_file("./wpja.json", s);

    auto dist = iagnt::InstagentUtilities::lonlat_distance(lon_from, lat_from,
                                                           lon_to, lat_to);
    auto dhgt = fabs(hgt_from - hgt_to);
    if (dist > 0.0 || dhgt > 0) {
        this->transition_course()->load_waypoints(wpja);
        this->transition_course()->prepare();
        this->set_is_transitioning(true);
        return true;
    } else {
        this->set_is_transitioning(false);
        return false;
    }
}

}

