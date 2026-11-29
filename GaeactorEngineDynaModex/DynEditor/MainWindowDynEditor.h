#ifndef MAINWINDOWDYNEDITOR_H
#define MAINWINDOWDYNEDITOR_H

#include <QMainWindow>
#include <QSharedPointer>
#include <QWebSocket>
#include <QTimer>
#include "QJsonModel.h"

#include "redirector.h"
#include "DialogDynielSelectModelPosAttVariables.h"
#include "DialogDyniePicklTargetPosAtt.h"
#include "DialogLoadMonitorVars.h"
#include "DialogSelectModelVariableToSet.h"

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindowDynEditor; }
QT_END_NAMESPACE

class DynielCoreContainer;
class MainWindowDynEditor : public QMainWindow
{
    Q_OBJECT

public:
    MainWindowDynEditor(QWidget *parent = nullptr);
    ~MainWindowDynEditor();

    // intercept close event
    void closeEvent(QCloseEvent *event) override;

private:

    void open_project();
    void close_project();

    void init_model_tree();
    void reset_model_tree();

    void init_log();
    void reset_log();

    void plot_lon_lat_hgt(double lon, double lat, double hgt);

    void update_monitor_vars_play(const QJsonObject& mplayvalues);

private slots:

    void slot_get_coordinates(QMouseEvent* event);

    void slot_pos_att_init(QJsonArray mvja);

    void slot_target_pos_picked(double lon, double lat, double hgt, QJsonArray mvja);

    void slot_monitor_vars_updated(QJsonArray mvja);

    void slot_var_set(QJsonArray varsetja);

    // slots for websocket client
    void onConnected();
    void onTextMessageReceived(QString message);
    void onBinaryMessageReceived(QByteArray message);
    void onClosed();

    void on_actionOpen_triggered();

    void on_actionClose_triggered();

    void on_lineEditSearch_textEdited(const QString &arg1);

    void on_pushButtonSetModelVar_clicked();

    void on_actionConnect_Dyniel_Raw_Server_triggered();

    void on_actionDisconnect_Dyniel_Raw_Server_triggered();

    void on_pushButtonClearLog_clicked();

    void on_pushButtonCopyLog_clicked();

    void on_actionRawModelInit_triggered();

    void on_actionRawModelStart_triggered();

    void on_actionRawModelStop_triggered();

    void on_actionQuit_triggered();

    void on_pushButtonLoadMonitorVars_clicked();


    void on_pushButtonClearRuntimeUpdate_clicked();

    void on_actionSet_Model_Vars_triggered();

private:
    Ui::MainWindowDynEditor *ui;
    DynielCoreContainer* dynielCoreContainer_ = nullptr;
    DialogDyniePicklTargetPosAtt* DialogDyniePicklTargetPosAtt_ = nullptr;
    DialogDynielSelectModelPosAttVariables* DialogDynielSelectModelPosAttVariables_ = nullptr;
    DialogLoadMonitorVars* DialogLoadMonitorVars_ = nullptr;
    DialogSelectModelVariableToSet* DialogSelectModelVariableToSet_ = nullptr;
    QSharedPointer<QRedirectStream> qredirection;

    // websocket client to connect to dyniel raw server
    QWebSocket* dynielRawClient_ = nullptr;
    QTimer reconnection_timer_;
    std::atomic_bool reconnection_flag_{false};
    QString current_model_fullpath_;
    QString current_model_cfgjson_fullpath_;

private:

    QJsonModel* monitor_var_play_;



};
#endif // MAINWINDOWDYNEDITOR_H
