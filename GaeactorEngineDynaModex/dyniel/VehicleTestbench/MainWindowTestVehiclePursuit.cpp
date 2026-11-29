#include "MainWindowTestVehiclePursuit.h"
#include "ui_MainWindowTestVehiclePursuit.h"

#include <QFileDialog>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonObject>
#include <QInputDialog>

#include <QTextStream>
#include <QSettings>

#include "TestTools.h"
#include "InstagentController.h"
#include "InstagentUtilities.h"

MainWindowTestVehiclePursuit::MainWindowTestVehiclePursuit(QWidget *parent)
    : QMainWindow(parent), ui(new Ui::MainWindowTestVehiclePursuit), DialogTimeIntervalInput_(new DialogTimeIntervalInput()), DialogPrepareAndShiftMode_(new DialogPrepareAndShiftMode()), asServer_(false)
{
    ui->setupUi(this);
    qredirection = QSharedPointer<QRedirectStream>(new QRedirectStream(std::cout, ui->plainTextEditLogs));

    // set window title
    this->setWindowTitle(build_window_title(""));

    // maximize window
    this->showMaximized();

    // Assuming the total size of the splitter is 130 (10 + 3 = 13, 10/13 * 130 = 100, 3/13 * 130 = 30)
    int totalSize = ui->splitter->width(); // Get the total width of the splitter
    int firstWidgetSize = (10.0 / 13.0) * totalSize;
    int secondWidgetSize = (3.0 / 13.0) * totalSize;

    ui->splitter->setSizes(QList<int>() << firstWidgetSize << secondWidgetSize);

    {
        // initialize graph
        // x-axis: longitude
        // y-axis: latitude
        // set labels
        ui->widgetTrajDisplay->xAxis->setLabel("Longitude");
        ui->widgetTrajDisplay->yAxis->setLabel("Latitude");

        // set the plot is scalable
        ui->widgetTrajDisplay->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom | QCP::iSelectPlottables);
    }

    {
        connect(DialogTimeIntervalInput_,
                &DialogTimeIntervalInput::sig_time_interval_update,
                this,
                &MainWindowTestVehiclePursuit::slot_agent_update_time_interval);
    }

    {
        connect(DialogPrepareAndShiftMode_,
                &DialogPrepareAndShiftMode::sig_params_JSON,
                this,
                &MainWindowTestVehiclePursuit::slot_agent_current_dynamics_mode_shift);
    }
}

MainWindowTestVehiclePursuit::~MainWindowTestVehiclePursuit()
{
    delete DialogPrepareAndShiftMode_;
    delete DialogTimeIntervalInput_;
    delete ui;
}

void MainWindowTestVehiclePursuit::start_record_waypoints(bool overwrite)
{
    // open file for text writing
    if (overwrite)
    {
        file_waypoints_.setFileName("VehicleTestbench_Status_Records.txt");
        file_waypoints_.open(QIODevice::WriteOnly | QIODevice::Text);
    }
    else
    {
        file_waypoints_.setFileName("VehicleTestbench_Status_Records.txt");
        file_waypoints_.open(QIODevice::Append | QIODevice::Text);
    }

    file_opened_ = file_waypoints_.isOpen();

}

void MainWindowTestVehiclePursuit::stop_record_waypoints()
{
    if (file_opened_)
    {
        file_waypoints_.close();
        file_opened_ = false;
    }
}

void MainWindowTestVehiclePursuit::write_waypoint_to_file(QString wpstr, QString posstr)
{
    static QString wpstr0;
    static QString posstr0;
    if (file_opened_)
    {
        if (posstr0 == posstr) {
            return;
        }
        wpstr0 = wpstr;
        QTextStream out(&file_waypoints_);
        out << wpstr << "\n";
    }
}

void MainWindowTestVehiclePursuit::init(bool asServer)
{
    this->asServer_ = asServer;
    if (asServer)
    {
        // initialize server
        m_pWebSocketServer = new QWebSocketServer(QStringLiteral("Vehicle Pursuit Workbench Server"),
                                                  QWebSocketServer::NonSecureMode,
                                                  this);
        if (m_pWebSocketServer->listen(QHostAddress(m_strServerIP), m_nServerPort))
        {
            connect(m_pWebSocketServer,
                    &QWebSocketServer::newConnection,
                    this,
                    &MainWindowTestVehiclePursuit::onServerNewConnection);
            connect(m_pWebSocketServer,
                    &QWebSocketServer::closed,
                    this,
                    &MainWindowTestVehiclePursuit::onServerClosed);

            // update the display
            ui->plainTextEditLogs->appendPlainText(QString("Vehicle Pursuit Workbench Server is listening on %1:%2")
                                                       .arg(m_strServerIP)
                                                       .arg(m_nServerPort));
            ui->widgetInfo->update_server_info(asServer, QString("%1:%2").arg(m_strServerIP).arg(m_nServerPort));
            connect(&serverHeartbeatTimer,
                    &QTimer::timeout,
                    this,
                    &MainWindowTestVehiclePursuit::onServerHeartbeating);
            serverHeartbeatTimer.start(1000);
        }
    }
    else
    {
        // initialize client
        m_pWebSocketClient = new QWebSocket();

        connect(m_pWebSocketClient,
                &QWebSocket::connected,
                this,
                &MainWindowTestVehiclePursuit::onClientConnected);
        connect(m_pWebSocketClient,
                &QWebSocket::disconnected,
                this,
                &MainWindowTestVehiclePursuit::onClientClosed);
        connect(m_pWebSocketClient,
                &QWebSocket::textMessageReceived,
                this,
                &MainWindowTestVehiclePursuit::onClientTextMessageReceived);

        m_pWebSocketClient->open(QUrl(QStringLiteral("ws://") + m_strServerIP + QStringLiteral(":") + QString::number(m_nServerPort)));

        // reconnect timer connection
        connect(&clientRconnectTimer, &QTimer::timeout, this, &MainWindowTestVehiclePursuit::onClientReconnect);
        clientRconnectTimer.setInterval(5000);
        clientRconnectTimer.start();

        connect(&clientHeartbeatTimer, &QTimer::timeout, this, &MainWindowTestVehiclePursuit::onClientHeartbeating);
        clientHeartbeatTimer.start(1000);
    }
}

void MainWindowTestVehiclePursuit::load_waypoint_pack(QJsonArray wpkja)
{
}

QString MainWindowTestVehiclePursuit::build_window_title(const QString &filename)
{
    return QString("Vehicle Pursuit Workbench - %1").arg(filename);
}

void MainWindowTestVehiclePursuit::slot_agent_step_lon_lat(double lon, double lat)
{
    // prepare and draw lon/lat plot
    // dynamically draw the trajectory

    // reading a display settings configs file to set the display settings
    // for the trajectory plot
    auto display_lon00lat00 = false;
    {
        QSettings settings("display_settings.ini", QSettings::IniFormat);
        settings.beginGroup("Trajectory");
        display_lon00lat00 = settings.value("display_lon00lat00", false).toBool();
        settings.endGroup();
    }

     if (!display_lon00lat00)
    {
        if (lon < 1E-6 || lat < 1E-6)
        {
            // lon lat zeros will display nothing
            return;
        }
    }

    this->graph_traj_->setPen(QPen(Qt::black));
    this->graph_traj_->setLineStyle(QCPGraph::lsNone);
    this->graph_traj_->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssTriangle, 20));

    this->graph_traj_->addData(lon, lat);
    // grid on
    this->ui->widgetTrajDisplay->xAxis->grid()->setVisible(true);
    this->ui->widgetTrajDisplay->yAxis->grid()->setVisible(true);
    // ticks and subticks on
    this->ui->widgetTrajDisplay->xAxis->setTicks(true);
    this->ui->widgetTrajDisplay->yAxis->setTicks(true);
    this->ui->widgetTrajDisplay->xAxis->setSubTicks(true);
    this->ui->widgetTrajDisplay->yAxis->setSubTicks(true);
    // rescale lon/lat plot
    this->ui->widgetTrajDisplay->rescaleAxes();

    // replot
    this->ui->widgetTrajDisplay->replot();
}

void MainWindowTestVehiclePursuit::slot_agent_step_lon_lat_yaw(double lon, double lat, double yaw)
{
    // prepare and draw lon/lat plot
    // dynamically draw the trajectory

    auto display_lon00lat00 = false;
    {
        QSettings settings("display_settings.ini", QSettings::IniFormat);
        settings.beginGroup("Trajectory");
        display_lon00lat00 = settings.value("display_lon00lat00", false).toBool();
        settings.endGroup();
    }

    if (!display_lon00lat00)
    {
        if (lon < 1E-6 || lat < 1E-6)
        {
            // lon lat zeros will display nothing
            return;
        }
    }

    this->graph_traj_->setPen(QPen(Qt::black));
    this->graph_traj_->setLineStyle(QCPGraph::lsNone);
    this->graph_traj_->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssTriangle, 20));

    {
        QCPItemLine *arrow = new QCPItemLine(ui->widgetTrajDisplay);

        // Set the start and end points of the arrow
        double lonhead = 0.0;
        double lathead = 0.0;
        iagnt::InstagentUtilities::translate_lon_lat(lon, lat,
                                                     0.5,
                                                     yaw,
                                                     lonhead, lathead);

        arrow->start->setCoords(lon, lat);       // replace with your actual coordinates
        arrow->end->setCoords(lonhead, lathead); // replace with your actual coordinates

        // Set the style of the arrow head
        arrow->setHead(QCPLineEnding::esSpikeArrow);

        // Optionally, you can also set the color and width of the arrow
        arrow->setPen(QPen(Qt::black, 2));

        // Replot to show the new arrow
        ui->widgetTrajDisplay->replot();
    }

    this->graph_traj_->addData(lon, lat);
    // grid on
    this->ui->widgetTrajDisplay->xAxis->grid()->setVisible(true);
    this->ui->widgetTrajDisplay->yAxis->grid()->setVisible(true);
    // ticks and subticks on
    this->ui->widgetTrajDisplay->xAxis->setTicks(true);
    this->ui->widgetTrajDisplay->yAxis->setTicks(true);
    this->ui->widgetTrajDisplay->xAxis->setSubTicks(true);
    this->ui->widgetTrajDisplay->yAxis->setSubTicks(true);
    // rescale lon/lat plot
    this->ui->widgetTrajDisplay->rescaleAxes();

    // replot
    this->ui->widgetTrajDisplay->replot();
}

void MainWindowTestVehiclePursuit::slot_server_send_agent_step_info_elaborated(QString id,
                                                                               double t,
                                                                               double dt,
                                                                               double lon,
                                                                               double lat,
                                                                               double hgt,
                                                                               double roll,
                                                                               double pitch,
                                                                               double azimuth,
                                                                               double speed)
{
    if (asServer_)
    {
        leader_data_block.update(id,
                                 dt,
                                 lon,
                                 lat,
                                 hgt,
                                 roll,
                                 pitch,
                                 azimuth,
                                 speed);
        auto jo = leader_data_block.to_json();
        // convert to json string
        QJsonDocument jd(jo);
        QString strjd = jd.toJson(QJsonDocument::Compact);

        PackUp packup;
        packup.pack_id = "LeaderDataBlock";
        packup.pack_string = strjd;
        auto jo_packup = packup.to_json();

        // convert to json string
        QJsonDocument jd_packup(jo_packup);
        QString strjd_packup = jd_packup.toJson(QJsonDocument::Compact);

        auto keys = this->m_clients.keys();
        for (auto key : keys)
        {
            auto pSocket = this->m_clients.value(key);
            pSocket->sendTextMessage(strjd_packup);
        }
    }

    // write to file
    bool recording = this->is_recording_waypoints_;
    bool opened = this->file_opened_;
    if (recording && opened)
    {
        // write to file
        QString wpstr = QString("%1 %2 %3 %4 %5 %6 %7 %8 %9")
                            .arg(t, 0, 'E', 7)
                            .arg(dt, 0, 'E', 7)
                            .arg(lon, 0, 'E', 7)
                            .arg(lat, 0, 'E', 7)
                            .arg(hgt, 0, 'E', 7)
                            .arg(roll, 0, 'E', 7)
                            .arg(pitch, 0, 'E', 7)
                            .arg(azimuth, 0, 'E', 7)
                            .arg(speed, 0, 'E', 7);
        QString locstr = QString("%1 %2 %3")
                             .arg(lon, 0, 'E', 7)
                             .arg(lat, 0, 'E', 7)
                             .arg(hgt, 0, 'E', 7);
        this->write_waypoint_to_file(wpstr, locstr);
    }
}

void MainWindowTestVehiclePursuit::slot_agent_update_time_interval(int dt_ms)
{
    this->iagnt_ctrl_->set_time_interval(dt_ms / 1000.0);
}

void MainWindowTestVehiclePursuit::slot_agent_current_dynamics_mode_shift(int mode, QJsonObject paramsjo)
{
    this->iagnt_ctrl_->shift_mode(mode, paramsjo);
}

void MainWindowTestVehiclePursuit::on_actionLoad_Vehicle_Dynamics_triggered()
{
    // load file from folder
    QString filename = QFileDialog::getOpenFileName(this, "Open Vehicle Dynamics File", QDir::currentPath(), "Vehicle Dynamics Files (*.json)");
    if (filename.isEmpty())
        return;

    // check existence of file
    QFileInfo qfi(filename);
    if (!qfi.exists())
        return;

    // read file
    auto json = TestTools::read_json_file_object(filename);
    if (json.isEmpty()){
        return;
    }

    // get filepath directory from filename
    QFileInfo qfi_dir(filename);
    QString dir = qfi_dir.absoluteDir().absolutePath();

    // set the directory for the dynamics file
    this->dynamics_file_directory_ = dir;

    // initialize instagent
    if (iagnt_ctrl_ == nullptr)
    {
        iagnt_ctrl_ = new InstagentController(this);

        this->graph_wppk_ = ui->widgetTrajDisplay->addGraph();
        this->graph_traj_ = ui->widgetTrajDisplay->addGraph();
    }
    iagnt_ctrl_->init(json);
    //    connect(iagnt_ctrl_,
    //            &InstagentController::sig_agent_step_lon_lat,
    //            this,
    //            &MainWindowTestVehiclePursuit::slot_agent_step_lon_lat);

    connect(iagnt_ctrl_,
            &InstagentController::sig_agent_step_lon_lat_yaw,
            this,
            &MainWindowTestVehiclePursuit::slot_agent_step_lon_lat_yaw);

    if (asServer_)
    {
        connect(iagnt_ctrl_,
                &InstagentController::sig_agent_step_data_elaborated,
                this,
                &MainWindowTestVehiclePursuit::slot_server_send_agent_step_info_elaborated);
    }

    // set window title
    this->setWindowTitle(build_window_title(filename));

    // draw lon/lat plot
    std::vector<std::pair<double, double>> lon_lat_list;
    iagnt_ctrl_->get_agent_lon_lat_list(lon_lat_list);
    if (lon_lat_list.size() > 0)
    {
        // grid on
        this->ui->widgetTrajDisplay->xAxis->grid()->setVisible(true);
        this->ui->widgetTrajDisplay->yAxis->grid()->setVisible(true);
        // ticks and subticks on
        this->ui->widgetTrajDisplay->xAxis->setTicks(true);
        this->ui->widgetTrajDisplay->yAxis->setTicks(true);
        this->ui->widgetTrajDisplay->xAxis->setSubTicks(true);
        this->ui->widgetTrajDisplay->yAxis->setSubTicks(true);
        // set precision
        this->ui->widgetTrajDisplay->xAxis->setNumberPrecision(12);
        this->ui->widgetTrajDisplay->yAxis->setNumberPrecision(12);

//        // prepare and draw lon/lat plot
//        // set line style to red and width to 2
//        this->graph_wppk_->setPen(QPen(Qt::red));
//        this->graph_wppk_->setLineStyle(QCPGraph::lsNone);
//        this->graph_wppk_->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssCircle, 5));

//        for (auto lon_lat : lon_lat_list)
//        {
//            // draw lon/lat plot
//            this->graph_wppk_->addData(lon_lat.first, lon_lat.second);
//        }

        // rescale lon/lat plot
        this->ui->widgetTrajDisplay->rescaleAxes();

        // replot
        this->ui->widgetTrajDisplay->replot();
    }

    ui->actionClearPrevious->setEnabled(true);
}

void MainWindowTestVehiclePursuit::on_actionUnload_Vehicle_Dynamics_triggered()
{
    if (iagnt_ctrl_ != nullptr)
    {
        iagnt_ctrl_->deleteLater();
        iagnt_ctrl_ = nullptr;

        // clear graphs
        this->graph_wppk_->data()->clear();
        this->graph_traj_->data()->clear();

        // clear widget
        this->ui->widgetTrajDisplay->clearGraphs();
        this->ui->widgetTrajDisplay->clearItems();
        this->ui->widgetTrajDisplay->replot();

        ui->actionClearPrevious->setEnabled(false);

        // clear the window title
        this->setWindowTitle(build_window_title(""));

        // clear the dynamics file directory
        this->dynamics_file_directory_ = "";
    }
}

void MainWindowTestVehiclePursuit::on_actionLoad_Waypoint_Pack_triggered()
{
}

void MainWindowTestVehiclePursuit::on_actionInput_Waypoint_Pack_triggered()
{
}

void MainWindowTestVehiclePursuit::on_actionRun_One_triggered()
{
    if (!this->iagnt_ctrl_) {
        return;
    }
    this->iagnt_ctrl_->run();
}

void MainWindowTestVehiclePursuit::on_actionRun_All_triggered()
{
    if (!this->iagnt_ctrl_) {
        return;
    }
    this->iagnt_ctrl_->run();
}

void MainWindowTestVehiclePursuit::on_actionStop_One_triggered()
{
    if (!this->iagnt_ctrl_) {
        return;
    }
    this->iagnt_ctrl_->stop();
}

void MainWindowTestVehiclePursuit::on_actionStop_All_triggered()
{
    if (!this->iagnt_ctrl_) {
        return;
    }
    this->iagnt_ctrl_->stop();
}

void MainWindowTestVehiclePursuit::on_actionSet_Time_Interval_triggered()
{
    // popup a dialog to set time interval for agent step
    // set time interval
    DialogTimeIntervalInput_->init_time_interval(this->iagnt_ctrl_->time_interval());
    DialogTimeIntervalInput_->setModal(true);
    DialogTimeIntervalInput_->show();
}

void MainWindowTestVehiclePursuit::on_actionPrepare_And_Shift_Mode_triggered()
{
    if (!this->iagnt_ctrl_) {
        return;
    }
    auto modes = this->iagnt_ctrl_->get_modes();
    DialogPrepareAndShiftMode_->init(this->dynamics_file_directory_, modes);
    DialogPrepareAndShiftMode_->setModal(true);
    DialogPrepareAndShiftMode_->show();
}

void MainWindowTestVehiclePursuit::on_actionClearPrevious_triggered()
{
    if (!this->graph_traj_) {
        return;
    }
    if (!this->graph_wppk_) {
        return;
    }
    // clear previous track points
    // clear graph
    this->graph_traj_->data()->clear();
    this->graph_wppk_->data().clear();

    //    this->ui->widgetTrajDisplay->clearGraphs();
    this->ui->widgetTrajDisplay->clearItems();
    this->ui->widgetTrajDisplay->replot();
}

void MainWindowTestVehiclePursuit::on_pushButtonClearLogs_clicked()
{
    ui->plainTextEditLogs->clear();
}

void MainWindowTestVehiclePursuit::onServerNewConnection()
{
    auto pSocket = m_pWebSocketServer->nextPendingConnection();
    auto socketPointerString = Utils::pointer2string(pSocket);

    // 每一次连接都会生成一个新的socket，根据socket的指针地址来区分不同的socket
    if (m_clients.contains(socketPointerString))
    {
        // close the socket
        pSocket->close();
        pSocket->deleteLater();
        return;
    }

    connect(pSocket, &QWebSocket::disconnected, this, &MainWindowTestVehiclePursuit::onServerSocketDisconnected);
    connect(pSocket, &QWebSocket::textMessageReceived, this, &MainWindowTestVehiclePursuit::onServerProcessTextMessage);

    m_clients[socketPointerString] = pSocket;
}

void MainWindowTestVehiclePursuit::onServerProcessTextMessage(QString message)
{
    auto pClient = qobject_cast<QWebSocket *>(sender());
    auto socketPointerString = Utils::pointer2string(pClient);
    if (m_clients.contains(socketPointerString))
    {
        // process message
        // send message back
        pClient->sendTextMessage(message);
    }
}

void MainWindowTestVehiclePursuit::onServerSocketDisconnected()
{
    auto pClient = qobject_cast<QWebSocket *>(sender());
    if (pClient)
    {
        auto socketPointerString = Utils::pointer2string(pClient);
        if (m_clients.contains(socketPointerString))
        {
            m_clients.remove(socketPointerString);
            pClient->deleteLater();
        }
    }
}

void MainWindowTestVehiclePursuit::onServerClosed()
{
    m_clients.clear();
}

void MainWindowTestVehiclePursuit::onServerHeartbeating()
{
    // server heartbeating
    ui->widgetInfo->update_heartbeating();
    ui->widgetInfo->update_recording_waypoints(this->is_recording_waypoints_);
}

void MainWindowTestVehiclePursuit::onClientConnected()
{
    // send message to server
    // send message to server
    QJsonObject obj;
    obj["type"] = "client";
    obj["message"] = "Hello, Server!";
    QJsonDocument doc(obj);
    m_pWebSocketClient->sendTextMessage(doc.toJson(QJsonDocument::Compact));

    // reconnect timer stop
    clientRconnectTimer.stop();

    // update the display
    clientHeartbeatTimer.start(1000);

    auto info = QString("%1:%2").arg(m_strServerIP).arg(m_nServerPort);
    std::cout << "Connected to Server: " << info.toStdString() << std::endl;

    ui->widgetInfo->update_server_info(asServer_, info);
}

void MainWindowTestVehiclePursuit::onClientTextMessageReceived(QString message)
{
    // process the received message
    // covnert the message to packup
    PackUp packup;
    QJsonDocument jd = QJsonDocument::fromJson(message.toUtf8());
    packup.from_json(jd.object());

    // process the packup
    if (packup.pack_id == "LeaderDataBlock")
    {
        // convert the pack string to json
        QJsonDocument jd_pack = QJsonDocument::fromJson(packup.pack_string.toUtf8());
        LeaderDataBlock ldr;
        ldr.from_json(jd_pack.object());

        // update the agent data according to the leader data
        iagnt_ctrl_->update_leader(ldr.ldr_dt,
                                   ldr.ldr_lon,
                                   ldr.ldr_lat,
                                   ldr.ldr_hgt,
                                   0,
                                   ldr.ldr_roll,
                                   ldr.ldr_pitch,
                                   ldr.ldr_azimuth,
                                   ldr.ldr_speed,
                                   ldr.ldr_acceleration,
                                   ldr.ldr_azimuth_speed,
                                   0.0,
                                   0.0,
                                   0.0);
        if (!asServer_)
        {
            //            // client update the received data
            //            std::cout << "[dt,lon,lat,hgt,roll,pitch,azimuth,speed,acc,azispeed]"
            //                      << ldr.ldr_dt
            //                      << ","
            //                      << ldr.ldr_lon
            //                      << ","
            //                      << ldr.ldr_lat
            //                      << ","
            //                      << ldr.ldr_hgt
            //                      << ","
            //                      << ldr.ldr_roll
            //                      << ","
            //                      << ldr.ldr_pitch
            //                      << ","
            //                      << ldr.ldr_azimuth
            //                      << ","
            //                      << ldr.ldr_speed
            //                      << ","
            //                      << ldr.ldr_acceleration
            //                      << ","
            //                      << ldr.ldr_azimuth_speed
            //                      << std::endl;

            // update the display
            QTextStream ts;
            ts << "[dt,lon,lat,hgt,roll,pitch,azimuth,speed,acc,azispeed]"
               << ldr.ldr_dt
               << ","
               << ldr.ldr_lon
               << ","
               << ldr.ldr_lat
               << ","
               << ldr.ldr_hgt
               << ","
               << ldr.ldr_roll
               << ","
               << ldr.ldr_pitch
               << ","
               << ldr.ldr_azimuth
               << ","
               << ldr.ldr_speed
               << ","
               << ldr.ldr_acceleration
               << ","
               << ldr.ldr_azimuth_speed;

            // ts to qstring
            auto str = ts.readAll();

            // update heartbeating signal
            ui->widgetInfo->update_heartbeating();
            ui->widgetInfo->update_recording_waypoints(this->is_recording_waypoints_);
            ui->widgetInfo->update_instance_data(str);
        }
    }
}

void MainWindowTestVehiclePursuit::onClientClosed()
{
    // reconnect
    clientRconnectTimer.start(5000);

    // update the display
    clientHeartbeatTimer.stop();
}

void MainWindowTestVehiclePursuit::onClientReconnect()
{
    auto urlstr = QStringLiteral("ws://") + m_strServerIP + QStringLiteral(":") + QString::number(m_nServerPort);
    m_pWebSocketClient->open(QUrl(urlstr));
    std::cout << "Connecting: " << urlstr.toStdString() << std::endl;
}

void MainWindowTestVehiclePursuit::onClientHeartbeating()
{
    // client heartbeating
    ui->widgetInfo->update_heartbeating();
    ui->widgetInfo->update_recording_waypoints(this->is_recording_waypoints_);
}

void MainWindowTestVehiclePursuit::on_actionRecord_Waypoints_to_File_triggered()
{
    if (this->is_recording_waypoints_) {
        QMessageBox msgBox;
        msgBox.setText("Record Waypoints to File");
        msgBox.setInformativeText("Stop Recording Waypoints to File?");
        msgBox.setStandardButtons(QMessageBox::Ok | QMessageBox::Cancel);
        msgBox.setDefaultButton(QMessageBox::Cancel);
        int ret = msgBox.exec();
        if (ret == QMessageBox::Cancel) {
            return;
        }

        stop_record_waypoints();
        
    } else {
        // query the user to append or overwrite the file
        QMessageBox msgBox;
        msgBox.setText("Record Waypoints to File");
        msgBox.setInformativeText("Append or Overwrite the File?");
        msgBox.setStandardButtons(QMessageBox::Cancel);
        msgBox.setDefaultButton(QMessageBox::Cancel);
        // add buttons
        // add Append Button
        QPushButton *appendButton = msgBox.addButton(tr("Append"), QMessageBox::ApplyRole);
        // add Overwrite Button
        QPushButton *overwriteButton = msgBox.addButton(tr("Overwrite"), QMessageBox::ApplyRole);
        
        msgBox.exec();
        
        if (msgBox.clickedButton() == appendButton) {
            start_record_waypoints(false);
        } else if (msgBox.clickedButton() == overwriteButton) {
            start_record_waypoints(true);
        } else {
            return;
        }
    }
    this->is_recording_waypoints_ = this->is_recording_waypoints_ ? false : true;
    ui->actionRecord_Waypoints_to_File->setChecked(this->is_recording_waypoints_);
}

