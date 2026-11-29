#include "scriptfunx_set_agent_dyn_shift.h"
#include "ScriptDefines.h"
#include "DynamicsBase.h"
#include "InstagentWaypointPack.h"
#include "InstagentVariablePool.h"
#include "InstagentVariables.h"
#include "InstagentVariable.h"

#include "Instagent.h"
#include "InstagentPool.h"
#include "AosKernelCommon.h"

#include "easy/profiler.h"

double iagnt::scriptfunx_set_agent_dyn_shift::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)

    if (parameters.size() < 6) return 0;

    def_sfx_extract_qstring;
    def_sfx_extract_integer;
    const auto agentidstr  = sfx_extract_qstring(0);
    const auto tgtdynname   = sfx_extract_qstring(1);
    const auto wpsmode      = sfx_extract_integer(2);
    const auto wpkeyword    = sfx_extract_qstring(3);
    generic_type& errorgt   = parameters[4];
    const auto dbgcode      = sfx_extract_integer(5);

    Instagent * agent = nullptr;

    if(agentidstr.isEmpty())
    {
        agent = sfx_get_agent;
    }
    else
    {
        agent = iagnt::InstagentPool::instance()->instagnt_or_null(agentidstr.toULongLong());
    }

    if (!agent) {
        double td = 1;
        memcpy(errorgt.data, &td, sizeof(td));
        return 0;
    }

    auto cur_dyn = agent->current_dynamics_or_null();
    if (!cur_dyn) {
        // bad dynamics shift
        double td = 9;
        memcpy(errorgt.data, &td, sizeof(td));
        return 0;
    }



    cur_dyn->load_handover_position_and_attitude();
    auto hpos = cur_dyn->handover_position();
    auto hatt = cur_dyn->handover_attitude();

    auto make_shift = [&dbgcode,&errorgt, &tgtdynname, &agent, &hpos, &hatt](const QJsonObject& wpkjo){
        agent->shift_dynamics(tgtdynname);

        auto shift_dyn = agent->current_dynamics_or_null();
        if (shift_dyn) {
            shift_dyn->set_handover_position(hpos);
            shift_dyn->set_handover_attitude(hatt);
            shift_dyn->update_runtime_major_waypoints(wpkjo);
            QStringList errors;
            shift_dyn->prepare(errors);
            if (!errors.isEmpty()) {
                // bad dynamics prepare
                double td = 20;
                memcpy(errorgt.data, &td, sizeof(td));
                return 0;
            }
            if (dbgcode == 2)
            {
                std::cout << "scriptfunx_set_agent_dyn_shift succeed "
                          << aos::AosKernelCommon::json_object_to_string(wpkjo).toStdString()<<" \n";
            }
        } else {
            // bad dynamics shift
            double td = 9;
            memcpy(errorgt.data, &td, sizeof(td));
            return 0;
        }
        return 0;
    };

    auto make_prepare_shift = [&dbgcode,&errorgt, &tgtdynname, &agent, &hpos, &hatt](const QJsonObject& wpkjo){

        // shift dynamics
        agent->shift_dynamics(tgtdynname);

        auto shift_dyn = agent->current_dynamics_or_null();
        if (shift_dyn) {
            shift_dyn->set_handover_position(hpos);
            shift_dyn->set_handover_attitude(hatt);
            shift_dyn->prepare_and_shift_mode(shift_dyn->get_mode_default()+1, wpkjo);
            QStringList errors;
            shift_dyn->prepare(errors);
            if (!errors.isEmpty()) {
                // bad dynamics prepare
                double td = 20;
                memcpy(errorgt.data, &td, sizeof(td));
                return 0;
            }

            if (dbgcode == 2)
            {
                std::cout << "scriptfunx_set_agent_dyn_shift succeed"
                          << aos::AosKernelCommon::json_object_to_string(wpkjo).toStdString()<<" \n";
            }
        } else {
            // bad dynamics shift
            double td = 9;
            memcpy(errorgt.data, &td, sizeof(td));
            return 0;
        }
        return 0;
    };

    switch (wpsmode) {
    case E_DYN_SHIFT_DEAL_MODE_SHIFT_WPK_DIRECT: // shift wpk directly
    {
        auto wpk = agent->wpk_by_keyword_or_null(wpkeyword);
        if (wpk) {
            QJsonObject wpkjo;
            wpk->to_json(wpkjo);
            make_shift(wpkjo);
        }
        break;
    }
    case E_DYN_SHIFT_DEAL_MODE_SHIFT_WPK_WITH_PREPARE_MODE:{
        // shift wpk with prepare_mode

        auto wpk = agent->wpk_by_keyword_or_null(wpkeyword);
        if (wpk) {
            QJsonObject wpkjo;
            wpk->to_json(wpkjo);
            make_prepare_shift(wpkjo);
        }
        break;
    }
    case E_DYN_SHIFT_DEAL_MODE_SHIFT_TAGENT_WPS:{
        // shift with tangent wps
        auto wpsjo = cur_dyn->build_runtime_last_tangent_waypoints();
//        std::cout<< aos::AosKernelCommon::json_object_to_string(wpsjo).toStdString()<<"\n";
        make_shift(wpsjo);
        break;
    }
    case E_DYN_SHIFT_DEAL_MODE_SHIFT_TARGET_WPS:{
        // shift with target wps
        auto varpool = agent->varpool();
        if(varpool)
        {
            if (varpool->varType(wpkeyword) == iagnt::AGENT_VARDEF_LOCATION) {
                double lon = 0.0;
                double lat = 0.0;
                double hgt = 0.0;
                int ref = 0;
                double sim_timestamp = 0.0;
                varpool->get_var_data_location(wpkeyword, lon, lat, hgt, ref, sim_timestamp);
                auto wpsjo = cur_dyn->build_runtime_last_targeting_waypoints(lon, lat, hgt, ref);
                make_shift(wpsjo);
            }
        }

        break;
    }        
    case E_DYN_SHIFT_DEAL_MODE_SHIFT_TARGET_WPS_WITH_PREPARE_MODE:{
        // shift with target wps
        auto varpool = agent->varpool();
        if(varpool)
        {
            if (varpool->varType(wpkeyword) == iagnt::AGENT_VARDEF_LOCATION) {
                double lon = 0.0;
                double lat = 0.0;
                double hgt = 0.0;
                int ref = 0;
                double sim_timestamp = 0.0;
                varpool->get_var_data_location(wpkeyword, lon, lat, hgt, ref, sim_timestamp);
                auto wpsjo = cur_dyn->build_runtime_last_targeting_waypoints(lon, lat, hgt, ref);
                make_prepare_shift(wpsjo);
            }
        }

        break;
    }
    case E_DYN_SHIFT_DEAL_MODE_SHIFT_TARGET_WPS_WITH_CUR_POS:{
        // shift with target wps
        InstagentWaypointPack * wpk = new InstagentWaypointPack(agent,nullptr);
        QList<InstagentWaypointEx *> newWps;
        auto wp = new InstagentWaypointEx(nullptr);
        wp->lon_ = hpos.handover_lon_;
        wp->lat_ = hpos.handover_lat_;
        wp->hgt_ = hpos.handover_hgt_;
        wp->ref_ = hpos.handover_ref_;
        wp->virt_t_ = 0;

        wp->speed_ = agent->speed();
        wp->roll_ = hatt.handover_roll_;
        wp->pitch_ = hatt.handover_pitch_;
        wp->yaw_ = hatt.handover_azimuth_;
        wp->yawex_ = hatt.handover_azimuth_;

        newWps.push_back(wp);
        wpk->appendWps(newWps);

        if(!wpkeyword.isEmpty())
        {
            auto varpool = agent->varpool();
            if(varpool)
            {
                if (varpool->varType(wpkeyword) == iagnt::AGENT_VARDEF_LOCATION) {
                    double lon = 0.0;
                    double lat = 0.0;
                    double hgt = 0.0;
                    int ref = 0;
                    double sim_timestamp = 0.0;
                    varpool->get_var_data_location(wpkeyword, lon, lat, hgt, ref, sim_timestamp);
                    QList<InstagentWaypointEx *> newWps2;
                    auto wp2 = new InstagentWaypointEx(nullptr);
                    wp2->lon_ = lon;
                    wp2->lat_ = lat;
                    wp2->hgt_ = hgt;
                    wp2->ref_ = ref;

                    QList<InstagentWaypointEx*>  wpslist = wpk->wps();
                    wp2->virt_t_ = wpslist.last()->virt_t_+10;
                    wp2->speed_ = wpslist.last()->speed_;
                    wp2->roll_ = wpslist.last()->roll_;
                    wp2->pitch_ = wpslist.last()->pitch_;
                    wp2->yaw_ = wpslist.last()->yaw_;
                    wp2->yawex_ = wpslist.last()->yawex_;

                    newWps2.push_back(wp2);
                    wpk->appendWps(newWps2);
                }
            }
        }

        //////////////////////////////////////////////////////////
        //////////////////////////////////////////////////////////
        wpk->setWpsFrame(POSITION_FRAME_ABS_LLA);
        wpk->setWpsKeyword("tmpwps");
        QJsonObject wpsjo;
        wpk->to_json(wpsjo);

        wpk->deleteLater();
        make_shift(wpsjo);
        break;
    }

    case E_DYN_SHIFT_DEAL_MODE_SHIFT_TARGET_WPS_WITH_CUR_POS_WITH_PREPARE_MODE:{
        // shift with target wps
        InstagentWaypointPack * wpk = new InstagentWaypointPack(agent,nullptr);
        QList<InstagentWaypointEx *> newWps;
        auto wp = new InstagentWaypointEx(nullptr);
        wp->lon_ = hpos.handover_lon_;
        wp->lat_ = hpos.handover_lat_;
        wp->hgt_ = hpos.handover_hgt_;
        wp->ref_ = hpos.handover_ref_;
        wp->virt_t_ = 0;

        wp->speed_ = agent->speed();
        wp->roll_ = hatt.handover_roll_;
        wp->pitch_ = hatt.handover_pitch_;
        wp->yaw_ = hatt.handover_azimuth_;
        wp->yawex_ = hatt.handover_azimuth_;

        newWps.push_back(wp);
        wpk->appendWps(newWps);

        if(!wpkeyword.isEmpty())
        {
            auto varpool = agent->varpool();
            if(varpool)
            {
                if (varpool->varType(wpkeyword) == iagnt::AGENT_VARDEF_LOCATION) {
                    double lon = 0.0;
                    double lat = 0.0;
                    double hgt = 0.0;
                    int ref = 0;
                    double sim_timestamp = 0.0;
                    varpool->get_var_data_location(wpkeyword, lon, lat, hgt, ref, sim_timestamp);
                    QList<InstagentWaypointEx *> newWps2;
                    auto wp2 = new InstagentWaypointEx(nullptr);
                    wp2->lon_ = lon;
                    wp2->lat_ = lat;
                    wp2->hgt_ = hgt;
                    wp2->ref_ = ref;

                    QList<InstagentWaypointEx*>  wpslist = wpk->wps();
                    wp2->virt_t_ = wpslist.last()->virt_t_+10;
                    wp2->speed_ = wpslist.last()->speed_;
                    wp2->roll_ = wpslist.last()->roll_;
                    wp2->pitch_ = wpslist.last()->pitch_;
                    wp2->yaw_ = wpslist.last()->yaw_;
                    wp2->yawex_ = wpslist.last()->yawex_;

                    newWps2.push_back(wp2);
                    wpk->appendWps(newWps2);
                }
            }
        }

        //////////////////////////////////////////////////////////
        //////////////////////////////////////////////////////////
        wpk->setWpsFrame(POSITION_FRAME_ABS_LLA);
        wpk->setWpsKeyword("tmpwps");
        QJsonObject wpsjo;
        wpk->to_json(wpsjo);

        wpk->deleteLater();
        make_prepare_shift(wpsjo);
        break;
    }
    default:{
        break;
    }
    }

    if (dbgcode == 2)
    {
        std::cout << "Debugging Context: scriptfunx_set_agent_dyn_shift" <<agentidstr.toStdString()<<" "<<tgtdynname.toStdString() <<" "
                  << wpsmode<<" "
                  << wpkeyword.toStdString()<<" \n";
    }


    double td = 0;
    memcpy(errorgt.data, &td, sizeof(td));
    return 0;

}
