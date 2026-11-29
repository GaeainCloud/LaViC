#include "DialogPrepareAndShiftMode.h"
#include "ui_DialogPrepareAndShiftMode.h"

#include <QDesktopServices>
#include <QDir>
#include <QJsonObject>
#include <iostream>

DialogPrepareAndShiftMode::DialogPrepareAndShiftMode(QWidget *parent) : QDialog(parent),
                                                                        ui(new Ui::DialogPrepareAndShiftMode)
{
    ui->setupUi(this);
}

DialogPrepareAndShiftMode::~DialogPrepareAndShiftMode()
{
    delete ui;
}

void DialogPrepareAndShiftMode::init(QString dynamics_file_dir, QList<int> modes)
{
    this->mode_size_ = modes.size();

    if (this->mode_size_ == 0)
    {
        std::cout << "Mode Size is 0" << std::endl;
        return;
    }


    ui->comboBoxModeSelector->clear();
    for (auto mode : modes)
    {
        ui->comboBoxModeSelector->addItem(QString::number(mode), mode);
    }
    this->dynamics_file_dir_ = dynamics_file_dir;

    if (modes.size() > 0)
    {
        if (this->last_selected_mode_ == -1)
        {
            this->last_selected_mode_ = modes[0];
        }
        select_mode(modes[0]);
    }
}

void DialogPrepareAndShiftMode::select_mode(int mode)
{
    if (this->mode_size_ == 0)
    {
        std::cout << "Mode Size is 0" << std::endl;
        return;
    }

    // there are file start with the mode number in the stash folder
    // load the options from the file
    auto optionstr = QString::number(mode);

    // update last selected mode
    this->last_selected_mode_ = mode;

    // get files in the stash folder and find the file with the mode number
    // with format <mode number>-<mode name>.json
    QDir dir(this->dynamics_file_dir_);
    QStringList filters;
    filters << optionstr + "-*.json";

    auto files = dir.entryList(filters, QDir::Files, QDir::Name);

    // get the first file
    if (files.size() > 0)
    {
        // get the first file
        auto filename = files[0];
        // build the filepath 
        auto filepath = this->dynamics_file_dir_ + "/" + filename;

        // read the json file from the option files
        QFile file(filepath);
        // load to json
        QJsonObject jo;
        if (file.open(QIODevice::ReadOnly))
        {
            // update the mode file name to label
            ui->labelModeFileName->setText(filename);

            // load the whole file to a json object
            QTextStream in(&file);
            // JSON should be formatted as UTF-8
            QJsonDocument doc = QJsonDocument::fromJson(in.readAll().toUtf8());
            jo = doc.object();
        }
        file.close();

        // convert the json object to string
        QJsonDocument doc(jo);
        QString strJson(doc.toJson(QJsonDocument::Indented));

        // set the options
        ui->plainTextEditParamsJSON->setPlainText(strJson);

        // set the immediately flag
        ui->checkBoxPerformImmediately->setChecked(jo["immediately"].toBool());
    }
}

void DialogPrepareAndShiftMode::on_pushButtonOK_clicked()
{
    if (this->mode_size_ == 0)
    {
        std::cout << "Mode Size is 0" << std::endl;
        return;
    }

    auto pjostr = ui->plainTextEditParamsJSON->toPlainText();

    // convert the qstring to json object
    QJsonDocument doc = QJsonDocument::fromJson(pjostr.toUtf8());
    QJsonObject pjo = doc.object();

    // 是否立即执行
    pjo["immediately"] = ui->checkBoxPerformImmediately->isChecked();

    emit sig_params_JSON(ui->comboBoxModeSelector->currentData().toInt(), pjo);

    // stash the options to current folder
    // current selection
    auto option = ui->comboBoxModeSelector->currentData().toInt();
    auto optionstr = QString::number(option);
    auto options = pjostr;

    QFile file("options.txt");
    // load to json
    QJsonObject jo;
    if (file.open(QIODevice::ReadOnly))
    {
        // load the whole file to a json object
        QTextStream in(&file);
        QJsonDocument doc = QJsonDocument::fromJson(in.readAll().toUtf8());
        jo = doc.object();
    }
    file.close();

    // update the options
    jo[optionstr] = pjo;

    close();
}

void DialogPrepareAndShiftMode::on_pushButtonCancel_clicked()
{
    if (this->mode_size_ == 0)
    {
        std::cout << "Mode Size is 0" << std::endl;
        return;
    }

    close();
}

void DialogPrepareAndShiftMode::on_pushButtonOpenStashFileFolder_clicked()
{
    if (this->mode_size_ == 0)
    {
        std::cout << "Mode Size is 0" << std::endl;
        return;
    }

    // open current file folder
    QDesktopServices::openUrl(QUrl::fromLocalFile(this->dynamics_file_dir_));
}

void DialogPrepareAndShiftMode::on_comboBoxModeSelector_activated(int index)
{
    if (this->mode_size_ == 0)
    {
        std::cout << "Mode Size is 0" << std::endl;
        return;
    }
    
    // change option and search for the corresponding options in file options.txt
    auto mode_option = ui->comboBoxModeSelector->currentData().toInt();

    select_mode(mode_option);

//    auto mode_optionstr = QString::number(mode_option);

//    QFile file("options.txt");
//    // load to json
//    QJsonObject jo;
//    if (file.open(QIODevice::ReadOnly))
//    {
//        // load the whole file to a json object
//        QTextStream in(&file);
//        QJsonDocument doc = QJsonDocument::fromJson(in.readAll().toUtf8());
//        jo = doc.object();
//    }

//    // get the options
//    auto mode_options = jo[mode_optionstr].toObject();

//    // convert the json object to string
//    QJsonDocument doc(mode_options);
//    QString strJson(doc.toJson(QJsonDocument::Compact));

//    // set the options
//    ui->plainTextEditParamsJSON->setPlainText(strJson);

//    // set the immediately flag
//    ui->checkBoxPerformImmediately->setChecked(mode_options["immediately"].toBool());

//    file.close();
}
