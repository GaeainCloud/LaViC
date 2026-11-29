#include "GainGraphFactory.h"
#include "GainGraphCommon.h"
#include <QDir>
#include <QDirIterator>

std::atomic_bool ggph::GainGraphFactory::initialized_;
QMap<quint8, QString> ggph::GainGraphFactory::plugin_index_plugin_name_mapping_;

ggph::GainGraphFactory::GainGraphFactory(QObject *parent)
    : QObject{parent}
{

}

ggph::GainGraphBase *ggph::GainGraphFactory::build_gaingraph_or_null(const QString &plugin_full_name)
{
    auto GainGraph = ggph::GainGraph::get(plugin_full_name, nullptr);
    if (!GainGraph) {
        // throw exception
        throw std::runtime_error("Failed Instantiate GainGraph plugin: " + plugin_full_name.toStdString());
    }
    return GainGraph;
}

ggph::GainGraphBase *ggph::GainGraphFactory::build_gaingraph_default()
{
    auto gg = ggph::GainGraphFactory::build_gaingraph_or_null("gaingraph_surface_array");
    QString settings = R"(

{
    "pluginName" : "gaingraph_surface_array",
    "pluginNote" : "Surface Array",
    "pluginNoteI18n" : "面阵列天线图",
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
    "pluginSignature" : "gaingraph_JuU2s8jjaxlYsThvkayG",
    "pluginDefaultSettings" : {
    },
    "pluginVariables" : [
        {
            "varKeyword" : "M",
            "varType" : "Integer",
            "varUnit" : "#",
            "varLimits" : "M > 8",
            "varNameEn" : "AzmUnitQty",
            "varNoteEn" : "Azimuth Unit Quantity Number",
            "varNameI18n" : "方位角方向阵元数量",
            "varNoteI18n" : "方位角方向阵元数量",
            "varDefault" : 8
        },
        {
            "varKeyword" : "N",
            "varType" : "Integer",
            "varUnit" : "#",
            "varLimits" : "N > 8",
            "varNameEn" : "PitchUnitQty",
            "varNoteEn" : "Pitch Unit Quantity Number",
            "varNameI18n" : "俯仰角方向阵元数量",
            "varNoteI18n" : "俯仰角方向阵元数量",
            "varDefault" : 8
        },
        {
            "varKeyword" : "FreqDesign",
            "varType" : "Double",
            "varUnit" : "Hz",
            "varLimits" : "f > 1000000.0",
            "varNameEn" : "FreqDesign",
            "varNoteEn" : "Frequency Designed",
            "varNameI18n" : "设计频率",
            "varNoteI18n" : "设计频率",
            "varDefault" : 1000000.0
        }
    ]
}


)";
    gg->load_runtime_config(settings);
    gg->initialize();
    return gg;
}

ggph::GainGraphBase *ggph::GainGraphFactory::build_gaingraph_by_index(const quint8 &plugin_index)
{
    if (!initialized_) {
        initialize();
    }
    if(!plugin_index_plugin_name_mapping_.contains(plugin_index))
    {
        return nullptr;
    }
    auto plugin_name = plugin_index_plugin_name_mapping_[plugin_index];
    return build_gaingraph_or_null(plugin_name);
}

void ggph::GainGraphFactory::initialize()
{
    // scanning plugin indexes
    if (!initialized_) {
        // get plugins dir
        auto plugin_dir = ggph::GainGraphCommon::get_plugins_absolute_dir();
        // scanning all json files in dir
        QDirIterator it(plugin_dir, QDir::Files, QDirIterator::Subdirectories);
        while (it.hasNext()) {
            auto file_path = it.next();
            if (file_path.endsWith(".json")) {
                // read json file
                auto json = GainGraphCommon::read_json_file_object(file_path);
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
