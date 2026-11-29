#include "DynielCore.h"

#include <QLocale>
#include <QTranslator>
#include <iostream>

/**
 * @brief the big loop of controlling the dyniel model
 * using iceoryx pubsub mechanisms
 *
 * @return
 */

int main(int argc, char *argv[])
{
    switch (argc) {
    case 0:
    case 1:
    case 2: {
        // if no enough parameters, print info and return directly
        std::cout << "No working parameters fed, `dyneialmate --path <fullpath2model>` is recommended, exiting..." << std::endl;
        return 0;
    }
    case 3:
    default: {
        // if feeding model_path variable, load model and run
        dync::DynielCore dc(argv[2], dync::INIT_BY_MODEL_PATH);
        if (!dc.isModelLoaded()) {
            std::cout << "Model loading failed. @" << argv[2] << std::endl;
            return -1;
        }
        dc.initialize();
        while(true) dc.step();
        dc.terminate();
        return 0;
    }
    }

}
