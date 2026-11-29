
#include <sqlite3.h>
#include <iostream>
#include <QCoreApplication>

#include "PropagatorBase.h"
#include "PropagatorFactory.h"

#include <QUuid>

int main(int argc, char *argv[]) {

    QCoreApplication app(argc, argv);

    int i = 0;
    std::cin >> i;

//    {

//        auto test_plugin_by_index = [](int plugin_index){
//            auto fd = ppgt::PropagatorFactory::build_propagator_by_plugin_index(plugin_index);
//            assert(fd);
//            std::cout << QString("Load FreqHopping plugin #%1 succeeded.").arg(plugin_index).toStdString() << std::endl;
//        };
//        test_plugin_by_index(0);
//        test_plugin_by_index(1);
//        test_plugin_by_index(2);
//        test_plugin_by_index(255);
//    }

    {
        // test freqhopping
//        auto fqhp = frqdst::FreqHoppingFactory::build_freqhopping_or_null("freqhopping_link16");
        auto prpgtr = ppgt::PropagatorFactory::build_propagator_by_plugin_index(0);
        prpgtr->setTransmitterLocation(118.75306910151016,
                                       24.83490243084036,
                                       500);
        prpgtr->setReceiverLocation(120.49260469521045,
                                    24.096370764320426,
                                    200);
        prpgtr->setFrequency(100000000);

        std::cout << "Propagator Loss: " << prpgtr->get_loss_in_dB()  << std::endl;

    }


    return 0;
}
