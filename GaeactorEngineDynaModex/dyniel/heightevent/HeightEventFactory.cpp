#include "HeightEventFactory.h"
#include "HeightEventCommon.h"
#include <QDir>
#include <QDirIterator>

std::atomic_bool hgtevt::HeightEventFactory::initialized_;
QMap<quint8, QString> hgtevt::HeightEventFactory::plugin_index_plugin_name_mapping_;

hgtevt::HeightEventFactory::HeightEventFactory(QObject *parent)
    : QObject{parent}
{

}

hgtevt::HeightEventBase *hgtevt::HeightEventFactory::build_heightevent_or_null(const QString &plugin_full_name)
{
    auto HeightEvent = hgtevt::HeightEvent::get(plugin_full_name, nullptr);
    if (!HeightEvent) {
        // throw exception
        throw std::runtime_error("Failed Instantiate HeightEvent plugin: " + plugin_full_name.toStdString());
    }
    return HeightEvent;
}

hgtevt::HeightEventBase *hgtevt::HeightEventFactory::build_heightvvent_default()
{
    auto hev = hgtevt::HeightEventFactory::build_heightevent_or_null("heightevent_earth_horizontal");
    QString settings = R"(

{
    "pluginName" : "heightevent_earth_horizontal",
    "pluginNote" : "Earth.Horizon",
    "pluginNoteI18n" : "地球地平线高度事件模型",
    "pluginDescription": {
        "introduction": "",
        "coreFunctions": [
            ""
        ],
        "functions": [
            ""
        ],
        "applicationScenarios": [
            ""
        ],
        "application": [
            ""
        ],
        "parameters": [
            {
                "name": "",
                "value": ""
            }
        ],
        "usageGuide": [
            ""
        ],
        "callSteps": [
            ""
        ],
        "faq": [
            {
                "question": "",
                "solution": ""
            }
        ]
    },
    "pluginSignature" : "heightevent_FtTLGwNiY5wsVJI6nFtR",
    "pluginDefaultSettings" : {
    },
    "pluginIndex" : 0,
    "pluginVariables" : [
        {
            "varKeyword" : "NearFieldBlindDist",
            "varType" : "Double",
            "varUnit" : "m",
            "varLimits" : "f>=0",
            "varNameEn" : "Near Field Blind Dist.",
            "varNoteEn" : "Near Field Blind Dist.",
            "varNameI18n" : "近场盲区距离",
            "varNoteI18n" : "近场盲区距离",
            "varDefault" : "1000"
        }
    ]
}

)";
    hev->load_runtime_config(settings);
    hev->initialize();
    return hev;
}

hgtevt::HeightEventBase *hgtevt::HeightEventFactory::build_heightevent_by_index(const quint8 &plugin_index)
{
    if (!initialized_) {
        initialize();
    }
    auto plugin_name = plugin_index_plugin_name_mapping_[plugin_index];
    return build_heightevent_or_null(plugin_name);
}

void hgtevt::HeightEventFactory::initialize()
{
    // scanning plugin indexes
    if (!initialized_) {
        // get plugins dir
        auto plugin_dir = hgtevt::HeightEventCommon::get_plugins_absolute_dir();
        // scanning all json files in dir
        QDirIterator it(plugin_dir, QDir::Files, QDirIterator::Subdirectories);
        while (it.hasNext()) {
            auto file_path = it.next();
            if (file_path.endsWith(".json")) {
                // read json file
                auto json = HeightEventCommon::read_json_file_object(file_path);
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
