#include <iostream>
#include "DynielCore.h"
#include "UDPClient.h"
#include "VariableOperationUDP.h"
#include "DynielGlobals.h"
#include <QCoreApplication>
#include <QDateTime>
#include <QHash>
#include <QDebug>
#include <QCoreApplication>
#include <QJsonObject>

#include "DynielCommon.h"
#include "configs/DynielConfigs.h"
#include "configs/PublisherForDynielMate.h"

dync::DynielCore *init(int argc, char *argv[], dyn::DynielConfigs* dyncfg);
dync::DynielCore *configDynielCore(const QString& cfgsig, dyn::DynielConfigs* dyncfg);
void bindTimer(UDPClient& timerClient, dync::DynielCore& dc, dyn::DynielConfigs* dyncfg);
void bindOperations(VariableOperationUdp& variableOperationUdp,
                    dync::DynielCore& dc);
void print_help();

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    // get a dyniel configurations object
    auto dyncfg = new dyn::DynielConfigs(qApp);
    // only set well configured when using --config start option
    dyncfg->setWellConfigured(false);
    dyncfg->setDirectMode(false);

    auto dc = init(argc, argv, dyncfg);
    if (!dc) {
        return EXIT_FAILURE;
    }

    UDPClient timerClient;
    bindTimer(timerClient, *dc, dyncfg);

    VariableOperationUdp variableOperationUdp;
    bindOperations(variableOperationUdp, *dc);

    return app.exec();
}

void print_help() {
    std::cout << "Ways to start dyniel: " << std::endl
              << "-[1] dyniel <model-name>\t\t where the <model-name> file should be in the same folder as dyniel executable." << std::endl
              << "-[2] dyniel --path <path-to-model-file>\t\t load model by model file path directly." << std::endl << std::endl
              << "-[3] dyniel --mdlname <model-name>\t\t the same way as [1]" << std::endl
              << "-[4] dyniel --config <config-signature> --voucher <voucher-string>\t\t dyniel will search the configuration file from current directory and running with the voucher." << std::endl
              << "-[5] dyniel --config <config-name>, \t\t dyniel will directly load <config-name>.dyniel.json and the model.so should be in the same directory." << std::endl
              ;
}

/**
 * @brief initialize
 * @param argc
 * @param argv
 * @return
 *
 *
 *
 *
 *
 */
dync::DynielCore *init(int argc, char *argv[], dyn::DynielConfigs* dyncfg) {



    dync::DynielCore* dc = nullptr;

    switch(argc) {
    case 1:
    default: {
        // no args
        print_help();
        break;
    }
    case 2: {
        const auto modelname = std::string(argv[1]);
        dc = new dync::DynielCore(modelname, dync::INIT_BY_MODEL_NAME);
        if (dc == nullptr || !dc->isModelLoaded()) {
            std::cout << "Failed to load model by name: `" << modelname << "`" << std::endl;
            print_help();
            return nullptr;
        }
        std::cout << "Loading model by name: `" << modelname << "`" << std::endl;
        break;
    }
    case 3: {
        const auto option = std::string(argv[1]);
        if (option == "--path") {
            auto modelpath = std::string(argv[2]);
            dc = new dync::DynielCore(modelpath, dync::INIT_BY_MODEL_PATH);
            if (dc == nullptr || !dc->isModelLoaded()) {
                std::cout << "Failed to load model by path: `" << modelpath << "`" << std::endl;
                print_help();
                return nullptr;
            }
            std::cout << "Loaded model by path: `" << modelpath << "`" << std::endl;
        } else if (option == "--mdlname") {
            auto modelname = std::string(argv[2]);
            dc = new dync::DynielCore(modelname, dync::INIT_BY_MODEL_NAME);
            if (dc == nullptr || !dc->isModelLoaded()) {
                std::cout << "Failed to load model by name: `" << modelname << "`" << std::endl;
                print_help();
                return nullptr;
            }
            std::cout << "Loaded model by name: `" << modelname << "`" << std::endl;
        } else if (option == "--config") {
            // dyniel --config config-name
            //   0       1        2
            auto cfgsig = std::string(argv[2]);
            dyncfg->setDirectMode(true);
            dc = configDynielCore(QString::fromStdString(cfgsig), dyncfg);
            if (dc == nullptr || !dc->isModelLoaded()) {
                std::cout << "Failed to load model by config: `" << cfgsig << "`" << std::endl;
                print_help();
                return nullptr;
            }
        } else {
            print_help();
        }

        break;
    }
    case 5: {
        auto envpath = dyn::DynielCommon::getEnvRootPath();
        if (envpath.trimmed().isEmpty()) {
            std::cout << "Environment Location Failed since the environment path is empty." << std::endl;
            return nullptr;
        }
        const auto option = std::string(argv[1]);
        if (option == "--config") {
            auto cfgsig = std::string(argv[2]);
            auto option_voucher = std::string(argv[3]);
            if (option_voucher == "--voucher") {
                auto voucher = std::string(argv[4]);
                dyncfg->setVoucher(QString::fromStdString(voucher));
            } else {
                print_help();
                break;
            }
            dc = configDynielCore(QString::fromStdString(cfgsig), dyncfg);
        } else {
            print_help();
        }
        break;
    }
    }

    if (dc == nullptr) {
        std::cout << "Failed to initialize model, no loading info fed. " << std::endl;
        return nullptr;
    }


    // initialize the dyniel model core
    dc->initialize();

    return dc;

}



dync::DynielCore * configDynielCore(const QString& cfgsig, dyn::DynielConfigs *dyncfg) {

    if (dyncfg == nullptr) {
        return nullptr;
    }

    const auto direct_mode = dyncfg->getDirectMode();

    auto cfgfilepath = dyn::DynielCommon::getConfigFilePath(cfgsig, direct_mode);
    QString error;
    auto cfgjo = dyn::DynielCommon::readJsonObject(cfgfilepath, error);
    if (!error.isEmpty()) {
        std::cout << "Error Encountered: " << std::endl
                  << error.toStdString() << std::endl;
        return nullptr;
    }

    dyncfg->from(cfgjo);
    // update the well configured flag when well configured
    dyncfg->setWellConfigured(true);

    auto modelpath = dyn::DynielCommon::getModelPath(cfgsig, dyncfg->modelName(), direct_mode);
    auto dc = new dync::DynielCore(modelpath.toStdString(), dync::INIT_BY_MODEL_PATH);
    if (dc == nullptr || !dc->isModelLoaded()) {
        std::cout << "Failed to load model by config: `" << cfgfilepath.toStdString() << "`" << std::endl;
        std::cout << "                     by modelpath: `" << modelpath.toStdString() << "`" << std::endl;
        print_help();
        return nullptr;
    }
    std::cout << "Loaded model by config: `" << cfgfilepath.toStdString() << "`" << std::endl;
    return dc;
}


/**
 * @brief bindTimer
 * @param timerClient
 * @param dc
 *
 *
 *
 *
 *
 */
void bindTimer(UDPClient& timerClient, dync::DynielCore& dc, dyn::DynielConfigs* dyncfg) {

    const quint16 timer_port = 5000;
    timerClient.init(timer_port);
    //Connect timerClient with dc
    auto publisher = new dyn::PublisherForDynielMate(dyncfg, dyncfg);
    publisher->init();

    QObject::connect(&timerClient, &UDPClient::timerMsg, [=](const QString& msg) mutable {
        // stepping model by timer msg
        dc.step();
        if (dyncfg->wellConfigured()) {
            // if well configured, configurations are loaded, publish model data to dyniel mate
            publisher->publish();
        }
        // mapping the variables to iceoryx ipc mechanisms
    });

}


/**
 * @brief bindOperations
 * @param variableOperationUdp
 * @param dc
 *
 *
 *
 *
 *
 *
 */
void bindOperations(VariableOperationUdp& variableOperationUdp,
                    dync::DynielCore& dc) {

    static dyn::IndexTypeHelper idxt_helper;
    QObject::connect(&variableOperationUdp, &VariableOperationUdp::operationReceived, [=](const VariableOperation::Operation& operation) mutable {
        //TODO: Switch by op
        operation.op();
        QStringList pathPart = QString::fromStdString(operation.varPath()).split("/");
        if (pathPart.size() != 2) {
            return;
        }
        auto idxTypName = QString::fromStdString(pathPart[0].toLower().toStdString());
        auto indexType = idxt_helper.name2Enum.value(idxTypName);
        auto index = pathPart[1].toInt();
        switch (indexType) {
            case dyn::IndexType::RootInput: {
                void* input = dc.getRootInputSignalPointer(index);
                double* double_input = static_cast<double*>(input);
                int* int_input       = static_cast<int*>(input);
                if (input) {
                    switch (operation.value()._d()) {
                    case 1:
                        *int_input = operation.value().int_value();
                        break;
                    case 2:
                        *double_input = operation.value().float_value();
                        break;
                    default:
                        break;
                    }
                }
            }
            default:
                break;
        }
    });
}
