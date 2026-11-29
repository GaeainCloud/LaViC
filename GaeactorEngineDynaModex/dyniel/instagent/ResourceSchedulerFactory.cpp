#include "ResourceSchedulerFactory.h"
#include "InstagentGlobals.h"
#include "InstagentCommon.h"
#include "ResourcesSchedulerPlugins.h"

namespace iagnt {

ResourceSchedulerFactory::ResourceSchedulerFactory(QObject *parent)
    : QObject(nullptr)
{

}

ResourceSchedulerBase *ResourceSchedulerFactory::build_rscheduler_or_null(const QString& plugin_full_name,
                                                                          Instagent *agent,
                                                                          QObject *parent)
{
    auto rscheduler = iagnt::ResourceScheduler::get(plugin_full_name, agent);
    if (!rscheduler) {
        // throw exception
        throw std::runtime_error("Failed Instantiate dynamics plugin: " + plugin_full_name.toStdString());
    }
    // Agent object should be set immediately!
    rscheduler->bind_agent(agent);
    return rscheduler;
}

}
