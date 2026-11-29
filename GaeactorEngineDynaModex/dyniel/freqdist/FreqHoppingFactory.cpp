#include "FreqHoppingFactory.h"
#include "FreqDistCommon.h"
#include <QDir>
#include <QDirIterator>

std::atomic_bool frqdst::FreqHoppingFactory::initialized_ = false;
QMap<quint8, QString> frqdst::FreqHoppingFactory::plugin_index_plugin_name_mapping_;


frqdst::FreqHoppingFactory::FreqHoppingFactory(QObject *parent)
    : QObject{parent}
{

}

frqdst::FreqHoppingBase *frqdst::FreqHoppingFactory::build_freqhopping_or_null(const QString &plugin_full_name)
{
        auto freqhopping = frqdst::FreqHopping::get(plugin_full_name, nullptr);
    if (!freqhopping) {
        // throw exception
        throw std::runtime_error("Failed Instantiate FreqHopping plugin: " + plugin_full_name.toStdString());
    }
    return freqhopping;
}

frqdst::FreqHoppingBase *frqdst::FreqHoppingFactory::build_freqhopping_by_pluginindex_or_null(int plugin_index)
{
//    switch(plugin_index) {
//    case 0: {
//        return build_freqhopping_or_null("freqhopping_link16");
//    }
//    case 1: {
//        return build_freqhopping_or_null("freqhopping_freq_agile_radar");
//    }
//    }
    if (!initialized_) {
        initialize();
    }
    if(!plugin_index_plugin_name_mapping_.contains(plugin_index))
    {
        return nullptr;
    }

    auto plugin_name = plugin_index_plugin_name_mapping_[plugin_index];
    return build_freqhopping_or_null(plugin_name);
}


void frqdst::FreqHoppingFactory::initialize()
{
    // scanning plugin indexes
    if (!initialized_) {
        // get plugins dir
        auto plugin_dir = frqdst::FreqDistCommon::get_plugins_absolute_dir("freqhopping");
        // scanning all json files in dir
        QDirIterator it(plugin_dir, QDir::Files, QDirIterator::Subdirectories);
        while (it.hasNext()) {
            auto file_path = it.next();
            if (file_path.endsWith(".json")) {
                // read json file
                auto json = FreqDistCommon::read_json_file_object(file_path);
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

