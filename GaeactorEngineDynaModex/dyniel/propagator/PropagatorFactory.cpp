#include "PropagatorFactory.h"
#include "PropagatorCommon.h"
#include <QDir>
#include <QDirIterator>


std::atomic_bool ppgt::PropagatorFactory::initialized_;
QMap<quint8, QString> ppgt::PropagatorFactory::plugin_index_plugin_name_mapping_;

ppgt::PropagatorFactory::PropagatorFactory(QObject *parent)
    : QObject{parent}
{

}

ppgt::PropagatorBase *ppgt::PropagatorFactory::build_propagator_or_null(const QString &plugin_full_name)
{
    auto propagator = ppgt::Propagator::get(plugin_full_name, nullptr);
    if (!propagator) {
        // throw exception
        throw std::runtime_error("Failed Instantiate Propagator plugin: " + plugin_full_name.toStdString());
    }
    return propagator;
}

ppgt::PropagatorBase * ppgt::PropagatorFactory::build_propagator_by_plugin_index(int plugin_index)
{
//    ppgt::PropagatorBase *  plugin = nullptr;
//    switch(pluginindex) {
//    case 0: {
//        plugin = build_propagator_or_null("propagator_fsppgtl_p2p");
//        break;
//    }
//    case 1: {
//        plugin = build_propagator_or_null("propagator_fsppgtl_p2area");
//        break;
//    }
//    case 2: {
//        plugin = build_propagator_or_null("propagator_fsppgtl_radar");
//        break;
//    }
//    default: {
//        plugin = build_propagator_or_null("propagator_fsppgtl_p2p");
//        break;
//    }
//    }
//    if (!plugin) {
//        plugin = build_propagator_or_null("propagator_fsppgtl_p2p");
//    }
//    return plugin;

    if (!initialized_) {
        initialize();
    }
    auto plugin_name = plugin_index_plugin_name_mapping_[plugin_index];
    return build_propagator_or_null(plugin_name);
}

void ppgt::PropagatorFactory::initialize()
{
    // scanning plugin indexes
    if (!initialized_) {
        // get plugins dir
        auto plugin_dir = ppgt::PropagatorCommon::get_plugins_absolute_dir();
        // scanning all json files in dir
        QDirIterator it(plugin_dir, QDir::Files, QDirIterator::Subdirectories);
        while (it.hasNext()) {
            auto file_path = it.next();
            if (file_path.endsWith(".json")) {
                // read json file
                auto json = ppgt::PropagatorCommon::read_json_file_object(file_path);
                // get the plugin index
                auto plugin_index = static_cast<quint8>(json["pluginIndex"].toInt());
                // extract the plugin name from filepath
                auto plugin_name = file_path.split("/").last().split(".").first();
                // cache the plugin index and plugin name
                plugin_index_plugin_name_mapping_[plugin_index] = plugin_name;
            }
        }
        // set initialized flag
        initialized_ = true;
    }
}
