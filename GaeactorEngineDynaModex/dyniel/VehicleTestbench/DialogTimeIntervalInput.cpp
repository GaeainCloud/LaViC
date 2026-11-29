#include "DialogTimeIntervalInput.h"
#include "ui_DialogTimeIntervalInput.h"

DialogTimeIntervalInput::DialogTimeIntervalInput(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::DialogTimeIntervalInput)
{
    ui->setupUi(this);
}

DialogTimeIntervalInput::~DialogTimeIntervalInput()
{
    delete ui;
}

void DialogTimeIntervalInput::init_time_interval(int dt_msec)
{
    ui->spinBoxTimeInterval->setValue(dt_msec);
}

void DialogTimeIntervalInput::on_pushButtonCancel_clicked()
{
    close();
}

void DialogTimeIntervalInput::on_pushButtonOK_clicked()
{
    emit sig_time_interval_update(ui->spinBoxTimeInterval->value());
    close();
}

