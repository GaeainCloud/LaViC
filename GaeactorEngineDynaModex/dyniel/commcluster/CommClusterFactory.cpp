#include "CommClusterFactory.h"

cmmstk::CommClusterFactory::CommClusterFactory(QObject *parent)
    : QObject{parent}
{

}

cmmstk::CommStack1DataLinkBase *cmmstk::CommClusterFactory::build_cmmstk1dlk_or_null(const QString &plugin_full_name)
{
    auto commstack_datalink = cmmstk::CommStack1DataLink::get(plugin_full_name, nullptr);
    if (!commstack_datalink) {
        // throw exception
        throw std::runtime_error("Failed Instantiate CommStack1DataLink plugin: " + plugin_full_name.toStdString());
    }
    return commstack_datalink;
}

cmmstk::CommStack2NetworkBase *cmmstk::CommClusterFactory::build_cmmstk2nwk_or_null(const QString &plugin_full_name)
{
    auto commstack_datalink = cmmstk::CommStack2Network::get(plugin_full_name, nullptr);
    if (!commstack_datalink) {
        // throw exception
        throw std::runtime_error("Failed Instantiate CommStack2Network plugin: " + plugin_full_name.toStdString());
    }
    return commstack_datalink;
}

cmmstk::CommStack3TransferBase *cmmstk::CommClusterFactory::build_cmmstk3tsf_or_null(const QString &plugin_full_name)
{
    auto commstack_datalink = cmmstk::CommStack3Transfer::get(plugin_full_name, nullptr);
    if (!commstack_datalink) {
        // throw exception
        throw std::runtime_error("Failed Instantiate CommStack3Transfer plugin: " + plugin_full_name.toStdString());
    }
    return commstack_datalink;
}

cmmstk::CommStack4ApplicationBase *cmmstk::CommClusterFactory::build_cmmstk4app_or_null(const QString &plugin_full_name)
{
    auto commstack_datalink = cmmstk::CommStack4Application::get(plugin_full_name, nullptr);
    if (!commstack_datalink) {
        // throw exception
        throw std::runtime_error("Failed Instantiate CommStack4Application plugin: " + plugin_full_name.toStdString());
    }
    return commstack_datalink;
}
