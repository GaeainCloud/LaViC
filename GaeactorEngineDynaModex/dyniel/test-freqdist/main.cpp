
#include <sqlite3.h>
#include <iostream>
#include <QCoreApplication>

#include "FreqDistBase.h"
#include "FreqHoppingBase.h"
#include "FreqHoppingFactory.h"

#include <QUuid>

int main(int argc, char *argv[]) {

    QCoreApplication app(argc, argv);

//    int i = 0;
//    std::cin >> i;

    {
        std::cout << "-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-" << std::endl;
        auto fd = frqdst::FreqHoppingFactory::build_freqhopping_by_pluginindex_or_null(0);
        assert(fd);
        std::cout << "Load FreqHopping plugin #0 succeeded." << std::endl;
        fd = frqdst::FreqHoppingFactory::build_freqhopping_by_pluginindex_or_null(1);
        assert(fd);
        std::cout << "Load FreqHopping plugin #1 succeeded." << std::endl;
        fd = frqdst::FreqHoppingFactory::build_freqhopping_by_pluginindex_or_null(255);
        assert(fd);
        std::cout << "Load FreqHopping plugin #255 succeeded." << std::endl;
    }

    {
        std::cout << "-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-" << std::endl;
        // test freqhopping
//        auto fqhp = frqdst::FreqHoppingFactory::build_freqhopping_or_null("freqhopping_link16");
        auto fqhp = frqdst::FreqHoppingFactory::build_freqhopping_by_pluginindex_or_null(0);
        fqhp->initialize();
        // generate uuid, here supposed to be iffcode
        QUuid uuid = QUuid::createUuid();
        fqhp->reseed_prng_seedcode(uuid.toString());
        auto epoch = QDateTime::currentMSecsSinceEpoch();
        auto frqspc1 = fqhp->probe_frequency(epoch);
        auto frqspc2 = fqhp->probe_frequency(epoch);

        std::cout << "Freqency 1 (MHz): " << std::get<0>(frqspc1) / 1e6  << std::endl;
        std::cout << "Freqency 2 (MHz): " << std::get<0>(frqspc2) / 1e6  << std::endl;

    }

    {
        std::cout << "-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-" << std::endl;
        // test freqhopping
//        auto fqhp = frqdst::FreqHoppingFactory::build_freqhopping_or_null("freqhopping_freq_agile_radar");
        auto fqhp = frqdst::FreqHoppingFactory::build_freqhopping_by_pluginindex_or_null(1);
        fqhp->initialize();
        // generate uuid, here supposed to be iffcode
        QUuid uuid = QUuid::createUuid();
        fqhp->reseed_prng_seedcode(uuid.toString());
        auto epoch = QDateTime::currentMSecsSinceEpoch();
        auto frqspc1 = fqhp->probe_frequency(epoch);
        auto frqspc2 = fqhp->probe_frequency(epoch);

        std::cout << "Freqency 1 (MHz): " << std::get<0>(frqspc1) / 1e6  << std::endl;
        std::cout << "Freqency 2 (MHz): " << std::get<0>(frqspc2) / 1e6  << std::endl;

    }

    {
        std::cout << "-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-" << std::endl;
        // test freqhopping
        auto fqhp = frqdst::FreqHoppingFactory::build_freqhopping_by_pluginindex_or_null(2);
        fqhp->initialize();
        // generate uuid, here supposed to be iffcode
        QUuid uuid = QUuid::createUuid();
        fqhp->reseed_prng_seedcode(uuid.toString());
        auto epoch = QDateTime::currentMSecsSinceEpoch();
        auto frqspc = fqhp->probe_frequency(epoch);

        std::cout << "Freqency Low (MHz): " << std::get<0>(frqspc) / 1.0e6 + std::get<1>(frqspc) / 1.0e6  << std::endl;
        std::cout << "Freqency Hgh (MHz): " << std::get<0>(frqspc) / 1.0e6 + std::get<2>(frqspc) / 1.0e6  << std::endl;

    }

    {
        std::cout << "-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-" << std::endl;
        // test freqhopping
        auto fqhp = frqdst::FreqHoppingFactory::build_freqhopping_by_pluginindex_or_null(3);
        fqhp->initialize();
        // generate uuid, here supposed to be iffcode
        QUuid uuid = QUuid::createUuid();
        fqhp->reseed_prng_seedcode(uuid.toString());
        auto epoch = QDateTime::currentMSecsSinceEpoch();
        auto frqspc = fqhp->probe_frequency(epoch);

        std::cout << "Freqency Low (MHz): " << std::get<0>(frqspc) / 1.0e6 + std::get<1>(frqspc) / 1.0e6  << std::endl;
        std::cout << "Freqency Hgh (MHz): " << std::get<0>(frqspc) / 1.0e6 + std::get<2>(frqspc) / 1.0e6  << std::endl;

    }

    {
        std::cout << "-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-" << std::endl;
        // test freqhopping interference
        auto fqhp_uniform = frqdst::FreqHoppingFactory::build_freqhopping_by_pluginindex_or_null(2);
        fqhp_uniform->initialize();
        // generate uuid, here supposed to be iffcode
        QUuid uuid = QUuid::createUuid();
        fqhp_uniform->reseed_prng_seedcode(uuid.toString());
        auto epoch = QDateTime::currentMSecsSinceEpoch();
        auto frqspc_uniform = fqhp_uniform->probe_frequency(epoch);


        auto fqhp_link16 = frqdst::FreqHoppingFactory::build_freqhopping_by_pluginindex_or_null(0);
        fqhp_link16->initialize();
        // generate uuid, here supposed to be iffcode
        QUuid uuid2 = QUuid::createUuid();
        fqhp_link16->reseed_prng_seedcode(uuid2.toString());
        auto frqspc_link16 = fqhp_link16->probe_frequency(epoch);

        auto is_link16_interfered = frqdst::FreqHoppingBase::check_freqA_in_freqB(frqspc_link16, frqspc_uniform);

        std::cout << "Interference Source(Hz) : "
                  << std::get<frqdst::FSI_FREQUENCY>(frqspc_uniform) + std::get<frqdst::FSI_BANDWDLOW>(frqspc_uniform)
                  << "~"
                  << std::get<frqdst::FSI_FREQUENCY>(frqspc_uniform) + std::get<frqdst::FSI_BANDWDHGH>(frqspc_uniform)
                  << std::endl;
        std::cout << "Link 16 Frequency(Hz) : "
                  << std::get<frqdst::FSI_FREQUENCY>(frqspc_link16) + std::get<frqdst::FSI_BANDWDLOW>(frqspc_link16)
                  << "~"
                  << std::get<frqdst::FSI_FREQUENCY>(frqspc_link16) + std::get<frqdst::FSI_BANDWDHGH>(frqspc_link16)
                  << std::endl;
        std::cout << (is_link16_interfered ? "Interfered" : "Not Interfered") << std::endl;

        assert(is_link16_interfered);

    }

    return 0;
}
