#ifndef DIALOGPREPAREANDSHIFTMODE_H
#define DIALOGPREPAREANDSHIFTMODE_H

#include <QDialog>
#include <QJsonObject>
#include <QJsonDocument>

namespace Ui {
class DialogPrepareAndShiftMode;
}

class DialogPrepareAndShiftMode : public QDialog
{
    Q_OBJECT

public:
    explicit DialogPrepareAndShiftMode(QWidget *parent = nullptr);
    ~DialogPrepareAndShiftMode();

    void init(QString dynamics_file_dir, QList<int> modes);

private:

    void select_mode(int mode);

    void record_last_mode(int mode);

signals:

    void sig_params_JSON(int mode, QJsonObject paramsjo);

private slots:

    void on_pushButtonOK_clicked();

    void on_pushButtonCancel_clicked();

    void on_pushButtonOpenStashFileFolder_clicked();

    void on_comboBoxModeSelector_activated(int index);

private:
    Ui::DialogPrepareAndShiftMode *ui;

private:

    QString dynamics_file_dir_;
    int last_selected_mode_ = -1;
    int mode_size_ = 0;
};

#endif // DIALOGPREPAREANDSHIFTMODE_H
