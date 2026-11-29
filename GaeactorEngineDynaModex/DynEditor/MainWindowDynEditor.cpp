
// must be here
#include "DynielCoreContainer.h"
#include "MainWindowDynEditor.h"
#include "ui_MainWindowDynEditor.h"

#include <QDir>
#include <QFileDialog>
#include <QFileInfo>

#include <QTreeWidgetItem>
#include <QTreeWidget>

#include <QProcess>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMessageBox>

#include "DynielEditorUtilities.h"

#include "DTOs/DynielCoreDTOGlobals.h"
#include "DTOs/DynielCoreHeartbeat.h"
#include "DTOs/DynielCoreInitDTO.h"
#include "DTOs/DynielCoreStartDTO.h"
#include "DTOs/DynielCoreStopDTO.h"
#include "DTOs/DynielCorePosAtt.h"
#include "DTOs/DynielCorePositionPickDTO.h"
#include "DTOs/DynielCoreMonitorVarsDTO.h"
#include "DTOs/DynielCoreVarSetDTO.h"


MainWindowDynEditor::MainWindowDynEditor(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindowDynEditor)
    , dynielCoreContainer_(new DynielCoreContainer(this))
    , DialogDyniePicklTargetPosAtt_(new DialogDyniePicklTargetPosAtt())
    , DialogDynielSelectModelPosAttVariables_(new DialogDynielSelectModelPosAttVariables())
    , DialogLoadMonitorVars_(new DialogLoadMonitorVars())
    , DialogSelectModelVariableToSet_(new DialogSelectModelVariableToSet())
    , dynielRawClient_(new QWebSocket("DynielRawClient", QWebSocketProtocol::VersionLatest))
    , monitor_var_play_(new QJsonModel(this))
{
    ui->setupUi(this);
    this->setWindowTitle(tr("Dynamic Model (DynaModex(TM) Model Workbench)"));

    // apply the std::cout redirection to
    qredirection = QSharedPointer<QRedirectStream>(new QRedirectStream(std::cout, ui->plainTextEditLog));
    ui->plainTextEditLog->setReadOnly(true);

    reset_model_tree();

    {
        // connect to dyniel raw server
        connect(dynielRawClient_, &QWebSocket::connected, this, &MainWindowDynEditor::onConnected);
        connect(dynielRawClient_, &QWebSocket::textMessageReceived, this, &MainWindowDynEditor::onTextMessageReceived);
        connect(dynielRawClient_, &QWebSocket::binaryMessageReceived, this, &MainWindowDynEditor::onBinaryMessageReceived);
        connect(dynielRawClient_, &QWebSocket::disconnected, this, &MainWindowDynEditor::onClosed);
    }

    {
        connect(this->DialogDynielSelectModelPosAttVariables_,
                &DialogDynielSelectModelPosAttVariables::sig_pos_att_updated,
                this,
                &MainWindowDynEditor::slot_pos_att_init);

        connect(this->DialogDyniePicklTargetPosAtt_,
                &DialogDyniePicklTargetPosAtt::sig_target_pos_picked,
                this,
                &MainWindowDynEditor::slot_target_pos_picked);

        connect(this->DialogLoadMonitorVars_,
                &DialogLoadMonitorVars::sig_monitor_vars_updated,
                this,
                &MainWindowDynEditor::slot_monitor_vars_updated);

        connect(this->DialogSelectModelVariableToSet_,
                &DialogSelectModelVariableToSet::sig_var_set,
                this,
                &MainWindowDynEditor::slot_var_set);
    }

    {
        // use timer to reconnect the sandbox server
        reconnection_timer_.setInterval(5000);
        reconnection_timer_.start();
        connect(&reconnection_timer_, &QTimer::timeout, [this](){
            if (dynielRawClient_->state() == QAbstractSocket::UnconnectedState) {
                std::cout << "Reconnecting weboskcet server @ 7377" << std::endl;
                dynielRawClient_->open(QUrl("ws://localhost:7377"));
            }
        });
    }

    {
        // add label to display the connection status
        ui->statusBar->addPermanentWidget(new QLabel("Disconnected"), 1);
    }

    {
        // init the plot lon/lat/hgt
        // create a graph and add to plot widgets
        ui->widgetLonLat->addGraph();
        ui->widgetHeight->addGraph();
        
        ui->widgetLonLat->xAxis->setLabel("Longitude");
        ui->widgetLonLat->yAxis->setLabel("Latitude");
        ui->widgetHeight->xAxis->setLabel("Time");
        ui->widgetHeight->yAxis->setLabel("Height");
        // set the plot range
        ui->widgetLonLat->xAxis->setRange(-180, 180);
        ui->widgetLonLat->yAxis->setRange(-90, 90);
        ui->widgetHeight->xAxis->setRange(0, 100);
        ui->widgetHeight->yAxis->setRange(0, 1000);

        // set the plot without line segment, only points
        ui->widgetLonLat->graph(0)->setLineStyle(QCPGraph::lsNone);
        ui->widgetLonLat->graph(0)->setScatterStyle(QCPScatterStyle::ssCircle);

        ui->widgetHeight->graph(0)->setLineStyle(QCPGraph::lsLine);
        ui->widgetHeight->graph(0)->setScatterStyle(QCPScatterStyle::ssCircle);

//        connect(ui->widgetLonLat, &QCustomPlot::mousePress, this, &MainWindowDynEditor::slot_get_coordinates);
        connect(ui->widgetLonLat, &QCustomPlot::mouseDoubleClick, this, &MainWindowDynEditor::slot_get_coordinates);
    }

    {
        // maximize the window
        this->showMaximized();
    }

}

MainWindowDynEditor::~MainWindowDynEditor()
{
    delete DialogDynielSelectModelPosAttVariables_;
    delete ui;
}

void MainWindowDynEditor::closeEvent(QCloseEvent *event)
{
    // if the user is quitting the application, query the user to confirm the action whether to quit the dynielraw server
    auto reply = QMessageBox::question(this, "Quit DynModex Model Editor", "Are you sure to quit the DynModex Model Editor?", QMessageBox::Yes | QMessageBox::No);
    if (reply == QMessageBox::Yes) {
        // close the dyniel raw server
        on_actionDisconnect_Dyniel_Raw_Server_triggered();
        event->accept();
    } else {
        event->ignore();
    }
}

void MainWindowDynEditor::open_project()
{
    QString fn = QFileDialog::getOpenFileName(this,
                                              tr("Load Dyniel Model File..."),
                                              QCoreApplication::applicationDirPath(),
                                              tr("Windows Dynamic Shared Library (*.dll);;"
                                                 "Linux/Unix Dynamic Linked Library (*.so *.elf);;"
                                                 "Mac OSX Dynamic Linked Library (*.dylib *.elf)"));
    std::cout <<  QString("Dyniel Model File `%1` Openning...").arg(fn).toStdString() << std::endl;
    this->current_model_fullpath_ = fn;
    auto isloaded = dynielCoreContainer_->reloadModel(fn);
    if (isloaded) {
        // successfully loaded
        auto dync = this->dynielCoreContainer_->dynielCore();
        if (dync) {
            dync->initialize();
            init_model_tree();

            // cache and copy the model file to ./DynielModelCache/<ModelFileName>/ folder
            // if the folder does not exist, create the folder
            if (!fn.isEmpty())
            {
                if (!QDir(QCoreApplication::applicationDirPath() + "/DynielModelCache").exists())
                {
                    QDir(QCoreApplication::applicationDirPath()).mkdir("DynielModelCache");
                }

                // query the user to save the model file to the cache folder
                QMessageBox::StandardButton reply = QMessageBox::question(this,
                                                                          "Save Model File to Cache",
                                                                          "Do you want to save the model file to the cache folder?",
                                                                          QMessageBox::Yes | QMessageBox::No);
                if (reply == QMessageBox::Yes) {

                    // copy the model file to the cache folder
                    auto filename = QFileInfo(fn).fileName();
                    // remove the extension
                    filename = filename.split(".").at(0);
                    QDir qd(QString("%1/DynielModelCache/%2").arg(QCoreApplication::applicationDirPath()).arg(filename));
                    qd.mkpath(qd.absolutePath());

                    QFile qf(fn);
                    auto copied = qf.copy(qd.absoluteFilePath(QFileInfo(fn).fileName()));
                    if (copied) {
                        std::cout << "Model file copied to the cache folder @" << qd.absoluteFilePath(QFileInfo(fn).fileName()).toStdString() << std::endl;
                    } else {
                        std::cout << "Model file copy failed." << std::endl;
                    }

                    // create a file to save pos/att variables to the cache folder with the same name as the model file but with *.json extension
                    QFile qfjson(qd.absoluteFilePath(QFileInfo(fn).fileName() + ".json"));
                    // if the file is not existed, create the file
                    if (!qfjson.exists()) {
                        qfjson.open(QIODevice::WriteOnly);
                        // write an empty json object
                        QJsonObject jo;
                        QJsonDocument jd(jo);
                        qfjson.write(jd.toJson());
                        qfjson.close();

                        // update the current_model_cfgjson_fullpath_ with the full path of the json file
                        this->current_model_cfgjson_fullpath_ = qfjson.fileName();

                        std::cout << "Model config file created @" << qfjson.fileName().toStdString() << std::endl;
                    }
                } else {
                    // select no
                    // path:
                    auto filename = QFileInfo(fn).fileName();
                    // remove the extension
                    filename = filename.split(".").at(0);
                    auto path = QString("%1/DynielModelCache/%2/%3.dll.json").arg(QCoreApplication::applicationDirPath()).arg(filename).arg(filename);
                    QFileInfo qfi(path);
                    if (!qfi.exists()) {
                        // indicate the model config file is not existed
                        this->current_model_cfgjson_fullpath_ = "";
                        std::cout << "Model config file is not existed." << std::endl;
                    } else {
                        // indicate the model config file is existed
                        this->current_model_cfgjson_fullpath_ = path;
                        std::cout << "Model config file is existed. @" << this->current_model_cfgjson_fullpath_.toStdString() << std::endl;
                    }
                }

            }
        }
    }
}

void MainWindowDynEditor::close_project()
{
    auto dync = this->dynielCoreContainer_->dynielCore();
    if(dync) {
        this->dynielCoreContainer_->unloadModel();
    }
    reset_model_tree();
}

void MainWindowDynEditor::init_model_tree()
{
    auto dync = this->dynielCoreContainer_->dynielCore();
    if(dync) {
        dync->initialize();
        ui->widgetTreeWidgetDataPort->init(dync);
    }
}

void MainWindowDynEditor::reset_model_tree()
{
    ui->widgetTreeWidgetDataPort->reset();
}

void MainWindowDynEditor::init_log()
{

}

void MainWindowDynEditor::reset_log()
{
    ui->plainTextEditLog->clear();
}

void MainWindowDynEditor::plot_lon_lat_hgt(double lon, double lat, double hgt)
{
    // update plot lon/lat/hgt
    static double time = 0;

    // add data to the plot
    ui->widgetLonLat->graph(0)->addData(lon, lat);
    ui->widgetHeight->graph(0)->addData(time, hgt);

    // set grid and set the ticks
    ui->widgetLonLat->xAxis->grid()->setSubGridVisible(true);
    ui->widgetLonLat->yAxis->grid()->setSubGridVisible(true);

    ui->widgetHeight->xAxis->grid()->setSubGridVisible(true);
    ui->widgetHeight->yAxis->grid()->setSubGridVisible(true);

    // rescale the plot
    ui->widgetLonLat->rescaleAxes();
    ui->widgetHeight->rescaleAxes();

    // update the plot
    ui->widgetLonLat->replot();
    ui->widgetHeight->replot();

    // update the time
    time += 0.1;

}

void MainWindowDynEditor::update_monitor_vars_play(const QJsonObject &mplayvalues)
{
    // update monitor vars play

}

void MainWindowDynEditor::slot_get_coordinates(QMouseEvent* event) {

    double x = ui->widgetLonLat->xAxis->pixelToCoord(event->pos().x());
    double y = ui->widgetLonLat->yAxis->pixelToCoord(event->pos().y());

    std::cout << "Coordinates (lon/lat): (" << x << ", " << y << ")" << std::endl;

    if (this->current_model_cfgjson_fullpath_.isEmpty()) {
        QMessageBox::warning(this, "Model Path Empty", "The model path is empty. Load the model first.");
        return;
    }

    auto dync = this->dynielCoreContainer_->dynielCore();
    if(dync) {
        // Trigger to popup position pick up dialog
        this->DialogDyniePicklTargetPosAtt_->init(dync,
                                                  x,
                                                  y,
                                                  this->current_model_cfgjson_fullpath_);
        this->DialogDyniePicklTargetPosAtt_->setModal(true);
        this->DialogDyniePicklTargetPosAtt_->show();
    }

}

void MainWindowDynEditor::slot_pos_att_init(QJsonArray mvja)
{

//    for (auto imj = 0, nmj = mvja.size(); imj < nmj; ++imj) {
//        auto mjo = mvja.at(imj).toObject();
//        auto localopt = static_cast<dyne::LocalVarEnum>(mjo.value("localopt").toInt());
//        auto mvjo = mjo.value("localmv").toObject();
//        dyne::ModelVariable mv;
//        mv.from_json(mvjo);
//    }

    QFileInfo qfi(this->current_model_fullpath_);
    if (qfi.exists()) {
        // send the init dto
        DynielCoreInitDTO dto;
        dto.dyn_core_path = this->current_model_fullpath_;
        dto.mvja = mvja;
        auto json = dto.to_json();
        QJsonDocument jd(json);
        QString message = jd.toJson();
        this->dynielRawClient_->sendTextMessage(message);
        std::cout << "Start the model with the model path: "
                  << this->current_model_fullpath_.toStdString() << std::endl;
    } else {
        std::cout << "The model path is empty. Load the Model first."<< std::endl;
    }
}

void MainWindowDynEditor::slot_target_pos_picked(double lon, double lat, double hgt, QJsonArray mvja)
{
    if (this->reconnection_flag_ == false) {
        // send the stop message
        DynielCorePositionPickDTO dto;

        dto.tgtlon = lon;
        dto.tgtlat = lat;
        dto.tgthgt = hgt;
        dto.mvja = mvja;

        std::cout << "Position Picked @" << lon << "," << lat << std::endl;

        auto jo = dto.to_json();
        QJsonDocument jd(jo);
        QString message = jd.toJson();
        this->dynielRawClient_->sendTextMessage(message);
        std::cout << "Start the model." << std::endl;
    }
}

void MainWindowDynEditor::onTextMessageReceived(QString message)
{
    // process the message
//    std::cout << "Message Received: " << message.toStdString() << std::endl;
    // convert the message to json object
    // process the message
    // convert the message to json object
    QJsonDocument jd = QJsonDocument::fromJson(message.toUtf8());
    QJsonObject jo = jd.object();
    auto cmdtype = static_cast<DynielCoreDTOCommandType>(jo["cmdtype"].toInt());
    switch (cmdtype) {
    case DYNCORE_DTO_CMD_HEARTBEAT:
    {
        // process the heartbeat message
        DynielCoreHeartbeat dchb;
        dchb.from_json(jo);
        // update the connection status label
        static quint64 hbcount = 0;
        QString hbmsg = QString("Heartbeat: %1").arg(hbcount++);
        ui->statusBar->findChild<QLabel*>()->setText(hbmsg);
        break;
    }
    case DYNCORE_DTO_CMD_VARSET: {
        // process the variable set
        break;
    }
    case DYNCORE_DTO_CMD_POSATT: {
        DynielCorePosAtt posatt;
        posatt.from_json(jo);
        plot_lon_lat_hgt(posatt.longitude,
                         posatt.latitude,
                         posatt.height);
        std::cout << "Pos:" << posatt.longitude << "," << posatt.latitude << "," << posatt.height << std::endl;
        std::cout << "Att:" << posatt.roll << "," << posatt.pitch << "," << posatt.azimuth << std::endl;
        break;
    }
    case DYNCORE_DTO_CMD_VARPLAY: {
        DynielCoreMonitorVarsPlayDTO dto;
        dto.from_json(jo);
        auto json = dyne::DynielEditorUtilities::json_object_to_string(dto.mplayvalues);
        this->monitor_var_play_->loadJson(json.toUtf8());
        ui->treeViewValuesPlay->setModel(this->monitor_var_play_);
        break;
    }
    }
}

void MainWindowDynEditor::onBinaryMessageReceived(QByteArray message)
{
}

void MainWindowDynEditor::onClosed()
{
    std::cout << "Disconnected from Dyniel Raw Server" << std::endl;
    if (!reconnection_flag_) {
        reconnection_timer_.start();
        reconnection_flag_ = true;

        // update the connection status label
        ui->statusBar->findChild<QLabel*>()->setText("Disconnected");

    }

    ui->actionConnect_Dyniel_Raw_Server->setEnabled(true);
    ui->actionDisconnect_Dyniel_Raw_Server->setEnabled(false);

}

void MainWindowDynEditor::onConnected()
{
    std::cout << "Connected to Dyniel Raw Server" << std::endl;
    reconnection_timer_.stop();
    reconnection_flag_ = false;

    ui->actionConnect_Dyniel_Raw_Server->setEnabled(false);
    ui->actionDisconnect_Dyniel_Raw_Server->setEnabled(true);

    // update the connection status label
    ui->statusBar->findChild<QLabel*>()->setText("Connected");
}

void MainWindowDynEditor::on_actionOpen_triggered()
{
    // load lib so file
    open_project();
}


void MainWindowDynEditor::on_actionClose_triggered()
{
    close_project();
}


void MainWindowDynEditor::on_lineEditSearch_textEdited(const QString &arg1)
{
    // type sth to search
}


void MainWindowDynEditor::on_pushButtonSetModelVar_clicked()
{
    // update value by prompting a dialog
}


void MainWindowDynEditor::on_actionConnect_Dyniel_Raw_Server_triggered()
{

// start the dyniel raw server dynielraw.exe on Windows
#if defined(Q_OS_WIN)
    QString program = "dynielraw.exe";
    // in detached mode
    QProcess::startDetached(program);

#elif defined(Q_OS_LINUX)
    QString program = "dynielraw";
    // in detached mode
    QProcess::startDetached(program);

#elif defined(Q_OS_MAC)
    QString program = "dynielraw";
    // in detached mode

    QProcess::startDetached(program);
#endif

}


void MainWindowDynEditor::on_actionDisconnect_Dyniel_Raw_Server_triggered()
{
    // stop the dyniel raw server dynielraw.exe on Windows

#if defined(Q_OS_WIN)
    QString program = "taskkill";
    QStringList arguments;
    arguments << "/IM" << "dynielraw.exe" << "/F";
    QProcess::execute(program, arguments);

#elif defined(Q_OS_LINUX)

    QString program = "killall";
    QStringList arguments;
    arguments << "dynielraw";
    QProcess::execute(program, arguments);

#elif defined(Q_OS_MAC)

    QString program = "killall";
    QStringList arguments;
    arguments << "dynielraw";
    QProcess::execute(program, arguments);

#endif

}


void MainWindowDynEditor::on_pushButtonClearLog_clicked()
{
    ui->plainTextEditLog->clear();
}


void MainWindowDynEditor::on_pushButtonCopyLog_clicked()
{
    // copy the log to clipboard
    ui->plainTextEditLog->selectAll();
    ui->plainTextEditLog->copy();
}


void MainWindowDynEditor::on_actionRawModelInit_triggered()
{
    // if the server connected
    // set a init dto `DynielCoreInitDTO` to dyniel raw to start the model
    if (this->reconnection_flag_ == false) {

        // check the model path is empty or not
        if (this->current_model_cfgjson_fullpath_.isEmpty()) {
            QMessageBox::warning(this, "Model Path Empty", "The model path is empty. Load the model first.");
            return;
        }
        auto dync = this->dynielCoreContainer_->dynielCore();
        if (dync) {
            DialogDynielSelectModelPosAttVariables_->init(dync, this->current_model_cfgjson_fullpath_);
            DialogDynielSelectModelPosAttVariables_->setModal(true);
            DialogDynielSelectModelPosAttVariables_->show();
        }
    }
}


void MainWindowDynEditor::on_actionRawModelStart_triggered()
{
    // start the model
    // send the start message to the server
    // if the server connected
    if (this->reconnection_flag_ == false) {
        // send the stop message
        DynielCoreStartDTO dto;
        auto jo = dto.to_json();
        QJsonDocument jd(jo);
        QString message = jd.toJson();
        this->dynielRawClient_->sendTextMessage(message);
        std::cout << "Start the model." << std::endl;
    }

}


void MainWindowDynEditor::on_actionRawModelStop_triggered()
{
    // stop the model
    // send the stop message to the server
    // if the server connected
    if (this->reconnection_flag_ == false) {
        // send the stop message
        DynielCoreStopDTO dto;
        auto jo = dto.to_json();
        QJsonDocument jd(jo);
        QString message = jd.toJson();
        this->dynielRawClient_->sendTextMessage(message);
        std::cout << "Stop the model." << std::endl;
    }
}



void MainWindowDynEditor::on_actionQuit_triggered()
{
    // quit the app
    this->close();
}


void MainWindowDynEditor::on_pushButtonLoadMonitorVars_clicked()
{
    // load data from model cfgjson file
    if (this->current_model_cfgjson_fullpath_.isEmpty()) {
        QMessageBox::warning(this, "Model Path Empty", "The model path is empty. Load the model first.");
        return;
    }

    auto dync = this->dynielCoreContainer_->dynielCore();
    if (dync) {
        DialogLoadMonitorVars_->init(dync, this->current_model_cfgjson_fullpath_);
        DialogLoadMonitorVars_->setModal(true);
        DialogLoadMonitorVars_->show();
    }

}


void MainWindowDynEditor::slot_monitor_vars_updated(QJsonArray mvja)
{
    DynielCoreMonitorVarsDTO dto;
    dto.mvja = mvja;
    auto dtojo = dto.to_json();

    QJsonDocument jd(dtojo);
    QString message = jd.toJson();
    this->dynielRawClient_->sendTextMessage(message);
    std::cout << "Update the Monitor Variables Settings." << std::endl;
}

void MainWindowDynEditor::slot_var_set(QJsonArray varsetja)
{
    DynielCoreVarSetDTO dto;
    dto.mvja = varsetja;

    auto dtojo = dto.to_json();

    QJsonDocument jd(dtojo);
    QString message = jd.toJson();
    this->dynielRawClient_->sendTextMessage(message);
    std::cout << "Set Variable Values." << std::endl;
}


void MainWindowDynEditor::on_pushButtonClearRuntimeUpdate_clicked()
{
    // clear the runtime plots
    ui->widgetLonLat->graph(0)->data().clear();
    ui->widgetHeight->graph(0)->data().clear();

    ui->widgetLonLat->replot();
    ui->widgetHeight->replot();
}


void MainWindowDynEditor::on_actionSet_Model_Vars_triggered()
{
    // set model variable
    auto dync = this->dynielCoreContainer_->dynielCore();
    if (dync) {
        DialogSelectModelVariableToSet_->init(dync);
        DialogSelectModelVariableToSet_->setModal(true);
        DialogSelectModelVariableToSet_->show();
    }

}

