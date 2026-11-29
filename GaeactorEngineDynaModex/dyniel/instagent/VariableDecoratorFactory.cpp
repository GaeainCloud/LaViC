#include "VariableDecoratorFactory.h"
#include "InstagentGlobals.h"
#include "InstagentCommon.h"
#include "VariableDecoratorPlugins.h"

iagnt::VariableDecoratorFactory::VariableDecoratorFactory(QObject *parent)
    : QObject(nullptr)
{

}

iagnt::VariableDecoratorBase *iagnt::VariableDecoratorFactory::build_vardecorator_or_null(const QString &plugin_full_name,
                                                                                          Instagent *agent,
                                                                                          QString bind_key,
                                                                                          QObject *parent)
{
    auto vardecorator = iagnt::VariableDecorator::get(plugin_full_name, agent);
    if (!vardecorator) {
        // throw exception
        throw std::runtime_error("Failed Instantiate dynamics plugin: " + plugin_full_name.toStdString());
    }
    // Agent object should be set immediately!
    vardecorator->bind_agent(agent, bind_key);
    return vardecorator;
}
