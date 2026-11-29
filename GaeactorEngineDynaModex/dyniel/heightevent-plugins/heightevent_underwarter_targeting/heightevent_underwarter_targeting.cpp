#include "heightevent_underwarter_targeting.h"
#include "HeightEventCommon.h"

heightevent_underwarter_targeting::heightevent_underwarter_targeting(QObject *parent)
    : hgtevt::HeightEventBase(parent)
{
    load_config_from_json(this->native_plugin_name_);
}

heightevent_underwarter_targeting::~heightevent_underwarter_targeting()
{
}

hgtevt::HeightEventBase *heightevent_underwarter_targeting::create_plugin(QObject *parent)
{
    heightevent_underwarter_targeting* t(new heightevent_underwarter_targeting(parent));
    return t;
}

bool heightevent_underwarter_targeting::is_agent_B_in_agent_A_alpha_height_scope(double alon,
                                                                                                double alat,
                                                                                                double ahgt,
                                                                                                int aref,
                                                                                                double a_scope_radius_limit,
                                                                                                double blon,
                                                                                                double blat,
                                                                                                double bhgt,
                                                                                                int bref,
                                                                                                double& lower_height_limit)
{
    // check if agent B is in agent A's alpha height scope
    // the agent b height will be less than zero since it is underwater
    // the agent a height will be greater than zero since it is in the air
    // the agent a height will be greater than the agent b height and the agent b height will be less than zero
    if (ahgt > 0 && bhgt < 0)
    {
        // check if agent B is in agent A's alpha scope
        double distance = hgtevt::HeightEventCommon::compute_bigcircle_distance_in_meters(alon, alat, blon, blat);
        if (distance <= a_scope_radius_limit)
        {
            lower_height_limit = 500;
            return true;
        } else {
            return false;
        }
    } else {
        return false;
    }
}

