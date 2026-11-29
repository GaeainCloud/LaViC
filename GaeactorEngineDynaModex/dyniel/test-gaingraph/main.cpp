
#include <sqlite3.h>
#include <iostream>
#include <QCoreApplication>

#include "GainGraphFactory.h"
#include "GainGraphBase.h"

int main(int argc, char *argv[]) {

    QCoreApplication app(argc, argv);

    int i = 0;
    std::cin >> i;

    {
        auto gg = ggph::GainGraphFactory::build_gaingraph_by_index(0);
        assert(gg);
        std::cout << "Load GainGraph plugin #0 succeeded." << std::endl;
        gg = ggph::GainGraphFactory::build_gaingraph_by_index(255);
        assert(gg);
        std::cout << "Load GainGraph plugin #255 succeeded." << std::endl;
    }

    {
        // test gaingraph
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

        auto freqHz = 5e9;

        auto g = gg->get_gain_in_db_by_pitch_and_azimuth_in_degrees(freqHz, 0.0, 0.0, 12.0, 12.0);
        std::cout << "Gain: " << g  << std::endl;

        auto Pt = 4e6;
        auto SNRmin = 10.0;
        auto PnRef = 1e-15;
        auto r = gg->get_signal_border_range(freqHz, Pt, SNRmin, PnRef, 0);
        std::cout << "Range: " << r  << std::endl;
    }

    {

    }

    return 0;
}
