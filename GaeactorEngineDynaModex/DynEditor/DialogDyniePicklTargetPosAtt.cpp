#include "DynielCore.h"


#include "DialogDyniePicklTargetPosAtt.h"
#include "ui_DialogDyniePicklTargetPosAtt.h"

#include "DynEditorGlobals.h"
#include <QFileDialog>
#include <QJsonDocument>
#include <QMessageBox>
#include "DynielEditorUtilities.h"

DialogDyniePicklTargetPosAtt::DialogDyniePicklTargetPosAtt(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::DialogDyniePicklTargetPosAtt)
{
    ui->setupUi(this);

    connect(ui->widgetVariableSelection,
            &FormTreeViewDataPort::sig_item_selected,
            this,
            &DialogDyniePicklTargetPosAtt::slot_item_selected);

    ui->radioButtonTargetLon->setProperty("TargetIndex", dyne::LocalVarLon);
    ui->radioButtonTargetLat->setProperty("TargetIndex", dyne::LocalVarLat);
    ui->radioButtonTargetHeight->setProperty("TargetIndex", dyne::LocalVarHgt);

    // update split initial ratio 1:1
    QList<int> sizes;
    sizes.append(50);
    sizes.append(50);
    ui->splitter->setSizes(sizes);
    
}

DialogDyniePicklTargetPosAtt::~DialogDyniePicklTargetPosAtt()
{
    delete ui;
}

void DialogDyniePicklTargetPosAtt::init(dync::DynielCore *dync,
                                        double target_longitude,
                                        double target_latitude,
                                        QString cfgjson_filepath)
{
    this->dync_ = dync;
    this->cfgjson_filepath_ = cfgjson_filepath;
    this->target_longitude_ = target_longitude;
    this->target_latitude = target_latitude;

    ui->labelCurPickedLon->setText(QString::number(target_longitude));
    ui->labelCurPickedLat->setText(QString::number(target_latitude));

    ui->widgetVariableSelection->init(dync);
}

QString DialogDyniePicklTargetPosAtt::build_variable_key(dyne::DynCoreIndexType dcidxtype, BuiltInDTypeId bitype, int index, QString name, QString path)
{
    return QString("%1:%2:%3:%4:%5")
        .arg(static_cast<int>(dcidxtype))
        .arg(static_cast<int>(bitype))
        .arg(index)
        .arg(name)
        .arg(path);
}

void DialogDyniePicklTargetPosAtt::slot_item_selected(dyne::DynCoreIndexType dcidxtype, BuiltInDTypeId bitype, int index, QString name, QString path)
{
    //
    auto key = build_variable_key(dcidxtype,
                                  bitype,
                                  index,
                                  name,
                                  path);

    dyne::ModelVariable mv;
    mv.dcidxtype = dcidxtype;
    mv.bitype = bitype;
    mv.index = index;
    mv.name = name;
    mv.path = path;

    // get the checked radio button from button group
    auto checked_radio = ui->buttonGroup->checkedButton();
    if (!checked_radio) {
        return;
    }
    auto localopt = checked_radio->property("TargetIndex").toInt();

    this->picked_position_var_mappings_.insert(static_cast<dyne::LocalVarEnum>(localopt), mv);

    switch (localopt) {
    case dyne::LocalVarLon:{
        ui->lineEditTargetLon->setText(key);
        break;
    }
    case dyne::LocalVarLat:{
        ui->lineEditTargetLat->setText(key);
        break;
    }
    case dyne::LocalVarHgt:{
        ui->lineEditTargetHeight->setText(key);
        break;
    }
    default:{
        break;
    }
    }
}

void DialogDyniePicklTargetPosAtt::on_pushButtonLoadSettings_clicked()
{
    // open file dialog and select
    QString filename = QFileDialog::getOpenFileName(this,
                                                    tr("Open Model Config File"),
                                                    this->cfgjson_filepath_,
                                                    tr("Config Files (*.json)"));

    if (filename.isEmpty()) {
        return;
    }

    auto jo = dyne::DynielEditorUtilities::read_json_file_object(filename);

    // get the pos att variables
    QJsonArray ja = jo.value("picked_position").toArray();

    for (auto ij = 0, nj = ja.size(); ij < nj; ++ij) {
        QJsonObject localpack = ja.at(ij).toObject();
        auto localopt = static_cast<dyne::LocalVarEnum>(localpack.value("localopt").toInt());
        QJsonObject localmv = localpack.value("localmv").toObject();
        dyne::ModelVariable mv;
        mv.from_json(localmv);

        // update line edits
        auto key = build_variable_key(mv.dcidxtype,
                                      mv.bitype,
                                      mv.index,
                                      mv.name,
                                      mv.path);

        this->picked_position_var_mappings_.insert(localopt, mv);

    }

    // update line edits
    for (auto key : this->picked_position_var_mappings_.keys()) {
        auto mv = this->picked_position_var_mappings_.value((key));
        auto keystr = build_variable_key(mv.dcidxtype,
                                         mv.bitype,
                                         mv.index,
                                         mv.name,
                                         mv.path);

        switch (key) {
        case dyne::LocalVarLon:{
            ui->lineEditTargetLon->setText(keystr);
            break;
        }
        case dyne::LocalVarLat:{
            ui->lineEditTargetLat->setText(keystr);
            break;
        }
        case dyne::LocalVarHgt:{
            ui->lineEditTargetHeight->setText(keystr);
            break;
        }
        default:{
            break;
        }
        }
    }
}


void DialogDyniePicklTargetPosAtt::on_pushButtonSaveSettings_clicked()
{
    if (this->cfgjson_filepath_.isEmpty()) {
        QMessageBox::warning(this, "Warning", "Please set a model config file first.");
        return;
    }

    // save to file
    QString filename = QFileDialog::getSaveFileName(this,
                                                    tr("Save Model Config File"),
                                                    this->cfgjson_filepath_,
                                                    tr("Config Files (*.json)"));

    if (filename.isEmpty()) {
        return;
    }

    QJsonArray ja;
    for (auto key : this->picked_position_var_mappings_.keys()) {
        auto mv = this->picked_position_var_mappings_.value((key));
        auto jo = mv.to_json();
        QJsonObject localpack;
        localpack.insert("localopt", key);
        localpack.insert("localmv", jo);
        ja.append(localpack);
    }

    QJsonObject jo;
    QString error;
    if (dyne::DynielEditorUtilities::is_json_file(filename, error)) {
        // there might be already some data in the file, so we need to merge the data
        jo = dyne::DynielEditorUtilities::read_json_file_object(filename);
    }
    jo.insert("picked_position", ja);
    dyne::DynielEditorUtilities::write_json_file_object(filename, jo);
}


void DialogDyniePicklTargetPosAtt::on_pushButtonOK_clicked()
{
    // OK
    QJsonArray ja;
    for (auto key : this->picked_position_var_mappings_.keys()) {
        auto mv = this->picked_position_var_mappings_.value((key));
        auto jo = mv.to_json();
        QJsonObject localpack;
        localpack.insert("localopt", key);
        localpack.insert("localmv", jo);
        ja.append(localpack);
    }

    emit sig_target_pos_picked(this->target_longitude_,
                               this->target_latitude,
                               ui->doubleSpinBox->value(),
                               ja);

    close();
}


void DialogDyniePicklTargetPosAtt::on_pushButtonCancel_clicked()
{
    close();
}

