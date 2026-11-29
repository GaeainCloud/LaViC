#ifndef DIALOGTIMEINTERVALINPUT_H
#define DIALOGTIMEINTERVALINPUT_H

#include <QDialog>

namespace Ui {
class DialogTimeIntervalInput;
}

class DialogTimeIntervalInput : public QDialog
{
    Q_OBJECT

public:
    explicit DialogTimeIntervalInput(QWidget *parent = nullptr);
    ~DialogTimeIntervalInput();

    void init_time_interval(int dt_msec);

signals:

    void sig_time_interval_update(int tinterv_ms);

private slots:
    void on_pushButtonCancel_clicked();

    void on_pushButtonOK_clicked();

private:
    Ui::DialogTimeIntervalInput *ui;
};

#endif // DIALOGTIMEINTERVALINPUT_H
