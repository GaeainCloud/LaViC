#include "scriptfunx_comm_send.h"
#include "ScriptDefines.h"
#include "AgentContacts.h"
#include "GaeaComm.h"
#include "GaeaCommGlobals.h"
#include "InstagentWaypointPack.h"
#include "InstagentCommon.h"
#include "InstagentVariable.h"
#include "InstagentVariablePool.h"
#include "InstagentVariables.h"
#include "StateEvaluatorSpace.h"

#include "easy/profiler.h"

double iagnt::scriptfunx_comm_send::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    if (parameters.size() < 6) return 0;

    def_sfx_extract_qstring;
    def_sfx_extract_integer;
    def_sfx_extract_number;
    def_sfx_extract_vector;
    const auto agentRcvId   = sfx_extract_qstring(0);
    const auto topic        = sfx_extract_qstring(1);
    const auto subtopic     = sfx_extract_qstring(2);
    generic_type& paramsgt        = parameters[3];
    generic_type& gt        = parameters[4];
    const auto dbgcode      = sfx_extract_integer(5);


    auto agent = sfx_get_agent;

    if (dbgcode == -1) {
        std::cout << "Debugging Context: scriptfunx_comm_send" << std::endl;
    }

    if (!agent) {
        double td = 1;
        memcpy(gt.data, &td, sizeof(td));
        return 0;
    }

    const auto agentSndId = QString::number(agent->agentId());
    auto& comm = gaeacomm::GaeaComm::getInstance();
    auto connected = comm.isCommRoutingViable(agentSndId,
                                              agentRcvId);

    if (!connected) {
        double td = 4;
        memcpy(gt.data, &td, sizeof(td));
        return 0;
    }

    if (topic.isEmpty()) {
        double td = 5;
        memcpy(gt.data, &td, sizeof(td));
        return 0;
    }

    if (subtopic.isEmpty()) {
        double td = 6;
        memcpy(gt.data, &td, sizeof(td));
        return 0;
    }

    auto common_send = [&agent,
                        &comm,
                        &agentSndId,
                        &agentRcvId,
                        &topic,
                        &subtopic,
                        &paramsgt,
                        &sfx_extract_number,
                        &sfx_extract_qstring,
                        &sfx_extract_vector,
                        &dbgcode](){
        switch (paramsgt.type) {
        case generic_type::e_scalar: {
            if (dbgcode == 2) {
                std::cout<<"scriptfunx_comm_send e_scalar "<<" agentSndId "<<agentSndId.toStdString()<<" agentRcvId "<< agentRcvId.toStdString()<<" topic "<< topic.toStdString()<<" subtopic "<< subtopic.toStdString()<<std::endl;
            }
            // perform command send
            comm.commSend(agentSndId, agentRcvId, topic, subtopic, sfx_extract_number(3));
            break;
        }
        case generic_type::e_string: {
            if (dbgcode == 2) {
                std::cout<<"scriptfunx_comm_send string "<<" agentSndId "<<agentSndId.toStdString()<<" agentRcvId "<< agentRcvId.toStdString()<<" topic "<< topic.toStdString()<<" subtopic "<< subtopic.toStdString()<<std::endl;
            }
            comm.commSend(agentSndId, agentRcvId, topic, subtopic, sfx_extract_qstring(3));
            break;
        }
        case exprtk::type_store<double>::e_vector: {
            auto ok = false;
            auto v = sfx_extract_vector(3, ok);
            auto varpool = agent->varpool();
            if(varpool)
            {
                if (varpool->varType(subtopic) == iagnt::AGENT_VARDEF_POSITION
                    && v.size() == POSITION_ELEMENT_SIZE
                    ) {
                    comm.commSendPosition(agentSndId, agentRcvId, topic, subtopic, v[0], v[1], v[2], v[3]);
                } else if (varpool->varType(subtopic) == iagnt::AGENT_VARDEF_LOCATION
                           && v.size() == LOCATION_ELEMENT_SIZE
                           ) {
                    comm.commSendLocation(agentSndId, agentRcvId, topic, subtopic, v[0], v[1], v[2], v[3], v[4]);
                }
            }
            break;
        }
        case exprtk::type_store<double>::e_unknown:
            break;
        }
    };

    if (topic == COMM_SEND_WAYPOINTS) {
        if (paramsgt.type == generic_type::e_string) {
            auto rscKey = subtopic;
            auto wpk = agent->wpk_or_null(rscKey);
            if (!wpk) {
                // update error code
                double td = 8;
                memcpy(gt.data, &td, sizeof(td));
                return 0;
            } else {

                // update the wps source agentId
                wpk->setWpsSourceAgentId(QString::number(agent->agentId()));

                // serialize the json data to a string
                QJsonObject json;
                wpk->to_json(json);
                auto jsonstr = iagnt::InstagentCommon::json_object_to_string(json);

                // send the string to target
                comm.commSend(agentSndId,
                              agentRcvId,
                              topic,
                              sfx_extract_qstring(3),  // new waypoint key
                              jsonstr);
            }
        } else {
            // update error code
            double td = 7;
            memcpy(gt.data, &td, sizeof(td));
        }
    } else if (topic == COMM_SEND_VARIABLES) {
        common_send();
    } else if (topic == COMM_SEND_DYNAMICS) {
        common_send();
    } else if (topic == COMM_SEND_ACTIONS) {
        common_send();
    }

    double td = 0;
    memcpy(gt.data, &td, sizeof(td));

    return 0;

}
