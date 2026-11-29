#include "RCSFactory.h"
#include "RCSCommon.h"
#include <QDir>
#include <QDirIterator>

std::atomic_bool rcsmdl::RCSFactory::initialized_;
QMap<quint8, QString> rcsmdl::RCSFactory::plugin_index_plugin_name_mapping_;

rcsmdl::RCSFactory::RCSFactory(QObject *parent)
    : QObject{parent}
{

}

rcsmdl::RCSBase *rcsmdl::RCSFactory::build_RCS_or_null(const QString &plugin_full_name)
{
    auto RCS = rcsmdl::RCS::get(plugin_full_name, nullptr);
    if (!RCS) {
        // throw exception
        throw std::runtime_error("Failed Instantiate RCS plugin: " + plugin_full_name.toStdString());
    }
    return RCS;
}

rcsmdl::RCSBase *rcsmdl::RCSFactory::build_RCS_default()
{
    auto rcs_model = rcsmdl::RCSFactory::build_RCS_or_null("rcs_swelling_series");
    QString settings = R"(
{
    "pluginName" : "rcs_swelling_series",
    "pluginNote" : "Swelling Series",
    "pluginNoteI18n" : "Swelling系列RCS",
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
    "pluginSignature" : "rcs_9qedY48qMmzOV4qPVRzw",
    "pluginDefaultSettings" : {
    },
    "pluginIndex" : 0,
    "pluginVariables" : [
        {
            "varKeyword" : "RCSType",
            "varType" : "Integer",
            "varUnit" : "#1",
            "varLimits" : "RCSType >=0 && RCSType <= 2",
            "varNameEn" : "RCS Type",
            "varNoteEn" : "RCS Type",
            "varNameI18n" : "RCS类型",
            "varNoteI18n" : "RCS类型",
            "varDefault" : "2"
        },
        {
            "varKeyword" : "RCS0",
            "varType" : "Double",
            "varUnit" : "dBsqm",
            "varLimits" : "RCS0>=0.000001",
            "varNameEn" : "RCS Reference",
            "varNoteEn" : "RCS Reference",
            "varNameI18n" : "参考RCS",
            "varNoteI18n" : "参考RCS",
            "varDefault" : "1.0"
        }
    ]
}

)";
    rcs_model->load_runtime_config(settings);
    rcs_model->initialize();
    return rcs_model;
}

rcsmdl::RCSBase *rcsmdl::RCSFactory::build_RCS_by_index(const quint8 &plugin_index)
{
    if (!initialized_) {
        initialize();
    }
    auto plugin_name = plugin_index_plugin_name_mapping_[plugin_index];
    return build_RCS_or_null(plugin_name);
}

void rcsmdl::RCSFactory::initialize()
{
    // scanning plugin indexes
    if (!initialized_) {
        // get plugins dir
        auto plugin_dir = rcsmdl::RCSCommon::get_plugins_absolute_dir();
        // scanning all json files in dir
        QDirIterator it(plugin_dir, QDir::Files, QDirIterator::Subdirectories);
        while (it.hasNext()) {
            auto file_path = it.next();
            if (file_path.endsWith(".json")) {
                // read json file
                auto json = RCSCommon::read_json_file_object(file_path);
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
