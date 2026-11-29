#include "DynielCore.h"

#include "DialogLoadMonitorVars.h"
#include "ui_DialogLoadMonitorVars.h"
#include "DynielEditorUtilities.h"

DialogLoadMonitorVars::DialogLoadMonitorVars(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::DialogLoadMonitorVars)
{
    ui->setupUi(this);

    connect(ui->widgetMonitorVariables,
            &FormTreeViewDataPort::sig_item_selected,
            this,
            &DialogLoadMonitorVars::slot_item_selected);
}

DialogLoadMonitorVars::~DialogLoadMonitorVars()
{
    delete ui;
}

void DialogLoadMonitorVars::init(dync::DynielCore *dync, QString cfgjson_filepath)
{
    // load the monitor variables from the json file
    this->dync_ = dync;

    this->cfgjson_filepath_ = cfgjson_filepath;

    ui->widgetMonitorVariables->init(this->dync_);

}

QString DialogLoadMonitorVars::build_variable_key(dyne::DynCoreIndexType dcidxtype, BuiltInDTypeId bitype, int index, QString name, QString path)
{
    return QString("%1:%2:%3:%4:%5")
        .arg(static_cast<int>(dcidxtype))
        .arg(static_cast<int>(bitype))
        .arg(index)
        .arg(name)
        .arg(path);
}

void DialogLoadMonitorVars::slot_item_selected(dyne::DynCoreIndexType dcidxtype,
                                               BuiltInDTypeId bitype, int index,
                                               QString name,
                                               QString path)
{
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

    if (!this->mvs.contains(key)) {
        this->mvs.insert(key, mv);

        // update table
        ui->listWidgetMonitorVariables->clear();

        for (auto key : this->mvs.keys()) {
            auto mv = this->mvs[key];
            auto item = new QListWidgetItem(key);
            ui->listWidgetMonitorVariables->addItem(item);
        }
    }

}

void DialogLoadMonitorVars::on_pushButtonOK_clicked()
{
    QJsonArray mvja;

    for (auto key : this->mvs.keys()) {
        auto mv = this->mvs[key];
        auto mvjo = mv.to_json();
        mvja.append(mvjo);
    }

    emit sig_monitor_vars_updated(mvja);
    close();
}


void DialogLoadMonitorVars::on_pushButtonCancel_clicked()
{
    close();
}


void DialogLoadMonitorVars::on_pushButtonLoadMonitorVariables_clicked()
{
    auto cfgjson = dyne::DynielEditorUtilities::read_json_file_object(this->cfgjson_filepath_);

    // send the data to backend sandbox server, get the feedback from the server player
    auto mvja = cfgjson["monitor"].toArray();

    for (auto im = 0, nm = mvja.size(); im < nm; ++im) {
        auto mvjo = mvja.at(im).toObject();

        dyne::ModelVariable mv;
        mv.from_json(mvjo);

        auto key = build_variable_key(mv.dcidxtype,
                                      mv.bitype,
                                      mv.index,
                                      mv.name,
                                      mv.path);

        if (!this->mvs.contains(key)) {
            this->mvs.insert(key, mv);

            // update table
            ui->listWidgetMonitorVariables->clear();

            for (auto key : this->mvs.keys()) {
                auto mv = this->mvs[key];
                auto item = new QListWidgetItem(key);
                ui->listWidgetMonitorVariables->addItem(item);
            }
        }
    }

}


void DialogLoadMonitorVars::on_pushButtonSaveMonitorVariables_clicked()
{

    QJsonArray mvja;

    for (auto key : this->mvs.keys()) {
        auto mv = this->mvs[key];
        auto mvjo = mv.to_json();
        mvja.append(mvjo);
    }

    auto cfgjson = dyne::DynielEditorUtilities::read_json_file_object(this->cfgjson_filepath_);

    cfgjson["monitor"] = mvja;

    dyne::DynielEditorUtilities::write_json_file_object(this->cfgjson_filepath_, cfgjson);
}

