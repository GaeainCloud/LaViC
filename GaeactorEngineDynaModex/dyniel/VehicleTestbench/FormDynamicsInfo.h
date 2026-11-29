#ifndef FORMDYNAMICSINFO_H
#define FORMDYNAMICSINFO_H

#include <QWidget>

namespace Ui {
class FormDynamicsInfo;
}

class FormDynamicsInfo : public QWidget
{
    Q_OBJECT

public:
    explicit FormDynamicsInfo(QWidget *parent = nullptr);
    ~FormDynamicsInfo();

    void update_server_info(bool asServer, QString server_info);
    void update_heartbeating();
    void update_instance_data(QString inst_data);
    void update_recording_waypoints(bool is_recording);

private:
    Ui::FormDynamicsInfo *ui;
    bool heartbeating_;
};

#endif // FORMDYNAMICSINFO_H
