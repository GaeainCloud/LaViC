#ifndef DIALOGLOG_H
#define DIALOGLOG_H

#include <QDialog>

namespace Ui {
class DialogLog;
}

class DialogLog : public QDialog
{
    Q_OBJECT

public:
    explicit DialogLog(QWidget *parent = nullptr);
    ~DialogLog();

signals:

    void sig_clear_log();

private slots:

    void on_pushButtonOK_clicked();

    void on_pushButtonClear_clicked();

private:
    Ui::DialogLog *ui;
};

#endif // DIALOGLOG_H
