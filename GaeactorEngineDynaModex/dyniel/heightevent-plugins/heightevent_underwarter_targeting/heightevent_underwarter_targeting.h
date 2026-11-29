#ifndef heightevent_underwarter_targeting_H
#define heightevent_underwarter_targeting_H

#include "HeightEventPlugins.h"

class heightevent_underwarter_targeting
    : public hgtevt::HeightEventBase
    , public hgtevt::HeightEventInterface
{
    Q_OBJECT
#if QT_VERSION >= 0x050000
    Q_PLUGIN_METADATA(IID "org.qt-project.Qt.QGenericPluginFactoryInterface" FILE "heightevent_underwarter_targeting.json")
#endif // QT_VERSION >= 0x050000
    Q_INTERFACES(hgtevt::HeightEventInterface)

public:
    heightevent_underwarter_targeting(QObject* parent = nullptr);
    virtual ~heightevent_underwarter_targeting();

    hgtevt::HeightEventBase* create_plugin(QObject* parent = nullptr) override;

    virtual bool is_agent_B_in_agent_A_alpha_height_scope(double alon,
                                                          double alat,
                                                          double ahgt,
                                                          int aref,
                                                          double a_scope_radius_limit,
                                                          double blon,
                                                          double blat,
                                                          double bhgt,
                                                          int bref,
                                                          double& lower_height_limit
                                                          ) override;

private:

    const QString native_plugin_name_ = "heightevent_underwarter_targeting";



};





#endif // heightevent_underwarter_targeting_H
