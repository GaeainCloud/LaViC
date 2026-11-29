#include "FormDynamicsInfo.h"
#include "ui_FormDynamicsInfo.h"

FormDynamicsInfo::FormDynamicsInfo(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::FormDynamicsInfo)
{
    ui->setupUi(this);
}

FormDynamicsInfo::~FormDynamicsInfo()
{
    delete ui;
}

void FormDynamicsInfo::update_server_info(bool asServer, QString server_info)
{
    if (asServer) {
        ui->labelServerClient->setText(QString("[PID%1]Server@%2")
                                           .arg(qApp->applicationPid())
                                           .arg(server_info));
    } else {
        ui->labelServerClient->setText(QString("[PID%1]Client@%2")
                                           .arg(qApp->applicationPid())
                                           .arg(server_info));
    }
}

void FormDynamicsInfo::update_heartbeating()
{
    //
    if (this->heartbeating_) {
        // update pixmap by path ":/icons/heart-ok.png"
        ui->labelHeartbeating->setPixmap(QPixmap("://resources/icons/heart-ok.png"));
        this->heartbeating_ = false;
    } else {
        // update pixmap by path ":/icons/heartbeat.png"
        ui->labelHeartbeating->setPixmap(QPixmap("://resources/icons/heartbeat.png"));
        this->heartbeating_ = true;
    }
}

void FormDynamicsInfo::update_instance_data(QString inst_data)
{
    ui->labelInstanceData->setText(inst_data);
}

void FormDynamicsInfo::update_recording_waypoints(bool is_recording)
{
    static int recording = 0;
    if (is_recording) {
        switch(recording % 6) {
        case 0: {
            ui->labelRecordingStatus->setText("Recording[-].....");
            break;
        }
        case 1: {
            ui->labelRecordingStatus->setText("Recording[/]..........");
            break;
        }
        case 2: {
            ui->labelRecordingStatus->setText("Recording[|]...............");
            break;
        }
        case 3: {
            ui->labelRecordingStatus->setText("Recording[\\].....");
            break;
        }
        case 4: {
            ui->labelRecordingStatus->setText("Recording[-]..........");
            break;
        }
        default: {
            ui->labelRecordingStatus->setText("Recording[*]");
            break;
        }
        }
        recording++;
    } else {
        ui->labelRecordingStatus->setText("Record Stopped.");
    }
}
