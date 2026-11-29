#include "scriptfunx_update_echosense.h"
#include "ScriptDefines.h"


#include "easy/profiler.h"

double iagnt::scriptfunx_update_echosense::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    typedef typename exprtk::igeneric_function<double>::generic_type generic_type;
    typedef typename generic_type::string_view string_t;
    typedef typename generic_type::scalar_view scalar_t;

    if (parameters.size() < 14) return 0;

    def_sfx_extract_qstring;
    def_sfx_extract_integer;
    def_sfx_extract_number;
    const auto fbb_bid = sfx_extract_qstring(0);
    const auto fbb_blon = sfx_extract_number(1);
    const auto fbb_blat = sfx_extract_number(2);
    const auto fbb_bhgt = sfx_extract_number(3);
    const auto fbb_bref = sfx_extract_integer(4);

    const auto fbb_aid = sfx_extract_qstring(5);
    const auto fbb_alon = sfx_extract_number(6);
    const auto fbb_alat = sfx_extract_number(7);
    const auto fbb_ahgt = sfx_extract_number(8);
    const auto fbb_aref = sfx_extract_integer(9);

    const auto fbb_abdist = sfx_extract_number(10);
    const auto spanangle = sfx_extract_number(11);
    generic_type& gt        = parameters[12];
    const auto dbgcode = sfx_extract_integer(13);


    auto agent = sfx_get_agent;

    if (dbgcode == -1) {
        std::cout << "Debugging Context: scriptfunx_generate_echosense" << std::endl;
    }

    if (!agent) {
        return 0;
    }

    //被发现者处理
    if (dbgcode == 2) {
        if(agent->agent_instance()->agentId() == fbb_bid.toULongLong())
        {
            std::cout << "scriptfunx_update_echosense" <<" sensor id "<< fbb_aid.toStdString()<<" entity id "<< fbb_bid.toStdString()<< std::endl;
        }
    }

    if(agent->agent_instance()->agentId() == fbb_bid.toULongLong())
    {
        agent->update_echosense(fbb_aid, fbb_alon, fbb_alat, fbb_ahgt, fbb_aref, fbb_bid, fbb_blon, fbb_blat,fbb_bhgt, fbb_bref, fbb_abdist,spanangle);
    }


    return 1;
}
