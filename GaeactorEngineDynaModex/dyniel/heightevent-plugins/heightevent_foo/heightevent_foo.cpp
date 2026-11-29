#include "heightevent_foo.h"

heightevent_foo::heightevent_foo(QObject *parent)
    : hgtevt::HeightEventBase(parent)
{
    load_config_from_json(this->native_plugin_name_);
}

heightevent_foo::~heightevent_foo()
{
}

hgtevt::HeightEventBase *heightevent_foo::create_plugin(QObject *parent)
{
    heightevent_foo* t(new heightevent_foo(parent));
    return t;
}

bool heightevent_foo::is_agent_B_in_agent_A_alpha_height_scope(double alon,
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
    return true;
}

