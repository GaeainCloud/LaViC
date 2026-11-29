#include "scriptfunx_set_delay_trigger_agent_speed.h"
#include "ScriptDefines.h"
#include "loghelper.h"
#include "runningmodeconfig.h"
#include "easy/profiler.h"

double iagnt::scriptfunx_set_delay_trigger_agent_speed::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    typedef typename exprtk::igeneric_function<double>::generic_type generic_type;
    typedef typename generic_type::string_view string_t;
    typedef typename generic_type::scalar_view scalar_t;

    if (parameters.size() < 6) return 0;

    def_sfx_extract_qstring;
    def_sfx_extract_number;
    def_sfx_extract_integer;
    const auto aid   = sfx_extract_qstring(0);
    const auto a_sensing_id   = sfx_extract_qstring(1);
    const auto delay_time_ms   = sfx_extract_integer(2);
    const auto speed   = sfx_extract_number(3);
    const auto bEventType   = sfx_extract_integer(4);
    const auto dbgcode = sfx_extract_integer(5);

    auto agent = sfx_get_agent;

    if (dbgcode == -1) {
        std::cout << "Debugging Context: scriptfunx_set_delay_trigger_agent_speed" << std::endl;
    }

    if (!agent) {
        return 0;
    }

    if(!runningmode::RunningModeConfig::getInstance().get_MODE_USING_939_MODE())
    {
        agent->set_delay_trigger_speed(speed,delay_time_ms);
    }
    else
    {
        switch(bEventType)
        {
        case E_EVENT_MODE_ADD:
        {
            if(!agent->is_effect_contains(aid.toULongLong(),a_sensing_id.toULongLong()))
            {
                agent->add_effects(aid.toULongLong(),a_sensing_id.toULongLong());
                //            agent->set_delay_trigger_speed(speed,delay_time_ms);
                agent->set_speed(speed);

#ifdef ENABLE_TRACE_LOG
                {
                    std::stringstream ss;
                    ss<<agent->instagent_id()<<" update_speed-- add event --- agent b id "<<aid.toStdString()<<" sensingmedia "<<a_sensing_id.toStdString() <<" set speed "<<speed<<" delay "<<delay_time_ms<<" ms ";
                    TRACE_LOG_PRINT_EX2(ss);
                }
#endif
            }
        }
        break;
        case E_EVENT_MODE_REMOVE:
        {
            agent->remove_effects(aid.toULongLong(),a_sensing_id.toULongLong());
            if(agent->is_effects_empty())
            {
                //            agent->set_delay_trigger_speed(speed,delay_time_ms);
                agent->resume();
#ifdef ENABLE_TRACE_LOG
                {
                    auto spdlst = agent->speed_last_nonzero();
                    std::stringstream ss;
                    ss<<agent->instagent_id()<<" update_speed-- remove event --- agent b id "<<aid.toStdString()<<" sensingmedia "<<a_sensing_id.toStdString() <<" set speed "<<spdlst<<" delay "<<delay_time_ms<<" ms ";
                    TRACE_LOG_PRINT_EX2(ss);
                }
#endif

            }
        }break;
        case E_EVENT_MODE_UPDATE:
        {
            if(!agent->is_effects_empty())
            {
                //           agent->set_delay_trigger_speed(speed,delay_time_ms);
                agent->set_speed(speed);


#ifdef ENABLE_TRACE_LOG
                {
                    std::stringstream ss;
                    ss<<agent->instagent_id()<<" update_speed-- update event --- agent b id "<<aid.toStdString()<<" sensingmedia "<<a_sensing_id.toStdString() <<" set speed "<<speed<<" delay "<<delay_time_ms<<" ms ";
                    TRACE_LOG_PRINT_EX2(ss);
                }
#endif

            }
        }break;
        }
    }
    if (dbgcode == 2)
    {
        std::cout << "Debugging Context: scriptfunx_set_delay_trigger_agent_speed" <<aid.toStdString() <<" "
                  << delay_time_ms<<" "
                  <<speed<<" \n";
    }
    return 0;

}
