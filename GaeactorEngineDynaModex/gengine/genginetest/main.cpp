#include <QCoreApplication>
#include "FrameEngineCore.h"
#include <iostream>

#include "GengineFuncMIMO.h"
#include "AosKernelCommon.h"

int main(int argc, char *argv[])
{
    // for debug when capturing the running process
//    auto i = 0;
//    std::cin >> i;

    QCoreApplication a(argc, argv);

    const QString engine_canonical_name = "FRAME_dynielmate_mathphys_model_protocol__R9M2F";
    auto fec = aos::FrameEngineCore::load_engine(&a, engine_canonical_name);
    if (fec != nullptr) {
        std::cout << QString("Engne: %1 loaded.").arg(fec->canonical_name()).toStdString() << std::endl;
    } else {
        std::cout << "Failed to load engine: " << engine_canonical_name.toStdString() << std::endl;
    }

    const auto engn = engine_canonical_name;


    /**
     *
     * 其中：
     *
     *
     * 将源ID是64位整数：
     * 3171717142552047251
     * 其二进制表达为：
     * 93eed4c9ef33042c
     *
     * 填写到FRAMA中
     *
     * 0845ad1bffffffff
     * 来自于这里：
     * https://h3geo.org/docs/core-library/filters
     *
     * 经度：1031234567
     * 纬度：301234567
     * 海高：657
     *
     *
     */
    const auto inframe = QByteArray("ff9aea27008b36410beaaaad4402030845ad1bffffffff0764773d8779f4119102000000002e12");

    const QString expression = R"(

        set_frame_by_hex(inframe, dbgcode);

        source_id := get_frame_str(srcidparam, dbgcode);
        result := get_frame_int(param, dbgcode);
//        get_frame_5int_vec('PARAM_longitude', 'PARAM_latitude', 'PARAM_amsl', 'PARAM_surface_coherent', 'PARAM_health', lon, lat, amsl, ongnd, health, dbgcode);
        lon := get_frame_int('PARAM_longitude', dbgcode);
        lat:= get_frame_int('PARAM_latitude', dbgcode);
        amsl := get_frame_int('PARAM_amsl', dbgcode);
        ongnd := get_frame_int('PARAM_surface_coherent', dbgcode);
        health := get_frame_int('PARAM_health', dbgcode);

    )";

    gng::GengineFuncMIMO funcmimo;
    funcmimo.add_variable("srcidparam", "PARAM_source_id");
    funcmimo.add_variable("param", "PARAM_pos_hexidx");
    funcmimo.add_variable("lon", 0);
    funcmimo.add_variable("lat", 0);
    funcmimo.add_variable("amsl", 0);
    funcmimo.add_variable("ongnd", 0);
    funcmimo.add_variable("health", 0);
    funcmimo.add_variable("inframe", inframe.toStdString());
    funcmimo.add_variable("dbgcode", 17);
    funcmimo.add_variable("result", 0);
    funcmimo.add_variable("source_id", "");
    funcmimo.set_expression(expression.toStdString());
    QString error;
    if (!funcmimo.engage(engine_canonical_name, &error)) {
        std::cout << "Failed to engage." << std::endl
                  << error.toStdString() << std::endl;
    } else {
        funcmimo.evaluate();
        auto r = funcmimo.get_variable("result");
        std::cout << "Result: "
                  << aos::AosKernelCommon::int64_to_bytearray(static_cast<qint64>(r), 8).toHex().toStdString()
                  << std::endl;
        auto v1 = funcmimo.get_variable("lon");
        std::cout << "Value1: lon: "
                  << static_cast<qint64>(v1)
                  << std::endl;
        auto v2 = funcmimo.get_variable("lat");
        std::cout << "Value2: lat: "
                  << static_cast<qint64>(v2)
                  << std::endl;
        auto v3 = funcmimo.get_variable("amsl");
        std::cout << "Value3: amsl: "
                  << static_cast<qint64>(v3)
                  << std::endl;
        auto v4 = funcmimo.get_variable("ongnd");
        std::cout << "Value4: ongnd: "
                  << static_cast<qint64>(v4)
                  << std::endl;
        auto v5 = funcmimo.get_variable("health");
        std::cout << "Value5: health: "
                  << static_cast<qint64>(v5)
                  << std::endl;
        auto s = funcmimo.get_variable_str("source_id");
        std::cout << "SrcId: source_id: "
                  << s
                  << std::endl;

        {
//            QElapsedTimer t;
//            t.start();
            auto t1 = QDateTime::currentMSecsSinceEpoch();
            const auto count = 100000;
            for (auto i = 0; i < count; ++i) {
                funcmimo.evaluate();
            }
            auto t2 = QDateTime::currentMSecsSinceEpoch();
            std::cout << "working freq(Hz): " << (count * std::pow(10.0, 3) / fabs(t2 - t1)) << std::endl;
        }

        {
            funcmimo.evaluate();
            std::cout << "param update result: " << funcmimo.get_variable("dbgcode") << std::endl;
        }
    }

    // checkout memory consumptions
    gng::GengineFuncMIMO funcmimo2;
    funcmimo2.set_expression(expression.toStdString());
    gng::GengineFuncMIMO funcmimo3;
    funcmimo3.set_expression(expression.toStdString());

    {
        gng::GengineFuncMIMO funcmimoexp;
        QString error;
        for (auto i = 0; i < 1000; ++i) {
            QString expressionx = QString("result := %1;").arg(i);
            funcmimoexp.reset();
            funcmimoexp.add_variable("result", 0);
            funcmimoexp.set_expression(expressionx.toStdString());
            funcmimoexp.engage(engine_canonical_name, &error);
            funcmimoexp.evaluate();
            std::cout << "Checking result: = " << i << std::endl;
            assert(i == funcmimoexp.get_variable("result"));
        }

    }

    return a.exec();
}
