#include "DialogLog.h"
#include "ui_DialogLog.h"

DialogLog::DialogLog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::DialogLog)
{
    ui->setupUi(this);
}

DialogLog::~DialogLog()
{
    delete ui;
}

void DialogLog::on_pushButtonOK_clicked()
{
    close();
}


void DialogLog::on_pushButtonClear_clicked()
{
    emit sig_clear_log();
}

