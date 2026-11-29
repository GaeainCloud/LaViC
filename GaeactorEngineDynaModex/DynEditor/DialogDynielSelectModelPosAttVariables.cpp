#include "DynielCore.h"

#include "DialogDynielSelectModelPosAttVariables.h"
#include "ui_DialogDynielSelectModelPosAttVariables.h"

#include "DynEditorGlobals.h"
#include <QFileDialog>
#include <QJsonDocument>
#include <QMessageBox>
#include "DynielEditorUtilities.h"


DialogDynielSelectModelPosAttVariables::DialogDynielSelectModelPosAttVariables(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::DialogDynielSelectModelPosAttVariables)
{
    ui->setupUi(this);

    connect(ui->widgetVariableMappings,
            &FormTreeViewDataPort::sig_item_selected,
            this,
            &DialogDynielSelectModelPosAttVariables::slot_item_selected);

    ui->radioButtonLon->setProperty("PosAttIndex", dyne::LocalVarLon);
    ui->radioButtonLat->setProperty("PosAttIndex", dyne::LocalVarLat);
    ui->radioButtonHgt->setProperty("PosAttIndex", dyne::LocalVarHgt);
    ui->radioButtonRoll->setProperty("PosAttIndex", dyne::LocalVarRll);
    ui->radioButtonPitch->setProperty("PosAttIndex", dyne::LocalVarPch);
    ui->radioButtonAzimuth->setProperty("PosAttIndex", dyne::LocalVarAzm);
}

DialogDynielSelectModelPosAttVariables::~DialogDynielSelectModelPosAttVariables()
{
    delete ui;
}

void DialogDynielSelectModelPosAttVariables::init(dync::DynielCore *dync, QString cfgjson_filepath)
{
    this->dync_ = dync;
    this->cfgjson_filepath_ = cfgjson_filepath;

    ui->widgetVariableMappings->init(dync);
}

QString DialogDynielSelectModelPosAttVariables::build_variable_key(dyne::DynCoreIndexType dcidxtype, BuiltInDTypeId bitype, int index, QString name, QString path)
{
    return QString("%1:%2:%3:%4:%5")
        .arg(static_cast<int>(dcidxtype))
        .arg(static_cast<int>(bitype))
        .arg(index)
        .arg(name)
        .arg(path);
}

void DialogDynielSelectModelPosAttVariables::slot_item_selected(dyne::DynCoreIndexType dcidxtype,
                                                                BuiltInDTypeId bitype,
                                                                int index,
                                                                QString name,
                                                                QString path)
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
    auto localopt = checked_radio->property("PosAttIndex").toInt();

    this->pos_att_var_mappings_.insert(static_cast<dyne::LocalVarEnum>(localopt), mv);

    switch (localopt) {
    case dyne::LocalVarLon:{
        ui->lineEditLon->setText(key);
        break;
    }
    case dyne::LocalVarLat:{
        ui->lineEditLat->setText(key);
        break;
    }
    case dyne::LocalVarHgt:{
        ui->lineEditHgt->setText(key);
        break;
    }
    case dyne::LocalVarRll:{
        ui->lineEditRoll->setText(key);
        break;
    }
    case dyne::LocalVarPch:{
        ui->lineEditPitch->setText(key);
        break;
    }
    case dyne::LocalVarAzm:{
        ui->lineEditAzimuth->setText(key);
        break;
    }
    default:{
        break;
    }
    }
}

void DialogDynielSelectModelPosAttVariables::on_pushButtonOK_clicked()
{
    // OK
    QJsonArray ja;
    for (auto key : this->pos_att_var_mappings_.keys()) {
        auto mv = this->pos_att_var_mappings_.value((key));
        auto jo = mv.to_json();
        QJsonObject localpack;
        localpack.insert("localopt", key);
        localpack.insert("localmv", jo);
        ja.append(localpack);
    }

    emit sig_pos_att_updated(ja);

    close();
}


void DialogDynielSelectModelPosAttVariables::on_pushButtonCancel_clicked()
{
    close();
}


void DialogDynielSelectModelPosAttVariables::on_pushButtonSelectPosAttFromFile_clicked()
{
    // open file dialog and select
    QString filename = QFileDialog::getOpenFileName(this,
                                                    tr("Open Model Config File"),
                                                    this->cfgjson_filepath_,
                                                    tr("Config Files (*.json)"));

    if (filename.isEmpty()) {
        return;
    }

    QFile file(filename);
    if (!file.open(QIODevice::ReadOnly)) {
        return;
    }

    QJsonDocument jd = QJsonDocument::fromJson(file.readAll());
    QJsonObject jo = jd.object();

    // get the pos att variables
    QJsonArray ja = jo.value("pos_att").toArray();
    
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

        this->pos_att_var_mappings_.insert(localopt, mv);

    }

    // update line edits
    for (auto key : this->pos_att_var_mappings_.keys()) {
        auto mv = this->pos_att_var_mappings_.value((key));
        auto keystr = build_variable_key(mv.dcidxtype,
                                         mv.bitype,
                                         mv.index,
                                         mv.name,
                                         mv.path);

        switch (key) {
        case dyne::LocalVarLon:{
            ui->lineEditLon->setText(keystr);
            break;
        }
        case dyne::LocalVarLat:{
            ui->lineEditLat->setText(keystr);
            break;
        }
        case dyne::LocalVarHgt:{
            ui->lineEditHgt->setText(keystr);
            break;
        }
        case dyne::LocalVarRll:{
            ui->lineEditRoll->setText(keystr);
            break;
        }
        case dyne::LocalVarPch:{
            ui->lineEditPitch->setText(keystr);
            break;
        }
        case dyne::LocalVarAzm:{
            ui->lineEditAzimuth->setText(keystr);
            break;
        }
        default:{
            break;
        }
        }
    }

}


void DialogDynielSelectModelPosAttVariables::on_pushButtonSavePosAttToFile_clicked()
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
    for (auto key : this->pos_att_var_mappings_.keys()) {
        auto mv = this->pos_att_var_mappings_.value((key));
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
    jo.insert("pos_att", ja);
    dyne::DynielEditorUtilities::write_json_file_object(filename, jo);


}

