#include "DynamicsFactory.h"
#include "InstagentGlobals.h"
#include "InstagentCommon.h"
#include "DynamicsPlugins.h"

namespace iagnt {

DynamicsFactory::DynamicsFactory(QObject *parent)
    : QObject(nullptr)
{

}

DynamicsBase *DynamicsFactory::build_dynamics_or_null(const DynamicsSettings& dynsettings,
                                                      Instagent* agent,
                                                      QObject* parent)
{
    auto dyn = Dynamics::get(dynsettings.dynPluginName, agent);
    if (!dyn) {
        // throw exception
        throw std::runtime_error("Failed Instantiate dynamics plugin: " + dynsettings.dynPluginName.toStdString());
    }
    // Agent object should be set immediately!
    dyn->bind_agent(agent);
    return dyn;

}


}


