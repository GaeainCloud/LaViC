#include "scriptfunx_agent_speak.h"
#include "ScriptDefines.h"


#include "easy/profiler.h"

double iagnt::scriptfunx_agent_speak::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)

    if (parameters.size() < 2) return 0;

    def_sfx_extract_qstring;
    const auto speaking_stuff = sfx_extract_qstring(0);
    generic_type& errorgt   = parameters[1];

    auto agent = sfx_get_agent;

    if (!agent) {
        double td = 1;
        memcpy(errorgt.data, &td, sizeof(td));
        return 0;
    }

    auto instance_name = agent->agent_instance()->agentName();
    if (instance_name.isEmpty()) {
        instance_name = agent->agent_instance()->agentNameI18n();
    }
    if (instance_name.isEmpty()) {
        instance_name = agent->agent_instance()->agentKeyword();
    }

    // TODO:
    // 将打印内容从后台的表达式，输运到前台GaeactorHub的进而释放给前台Web页面的消息框中
    // 此功能可以方便实现调试内容的打印


    // err return
    double td = 0;
    memcpy(errorgt.data, &td, sizeof(td));
    return 0;

}
