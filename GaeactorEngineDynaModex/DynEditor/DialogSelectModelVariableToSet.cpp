
#include "DynielCore.h"
#include "builtin_typeid_types.h"
#include "DialogSelectModelVariableToSet.h"
#include "ui_DialogSelectModelVariableToSet.h"

#include <QTableWidgetItem>

DialogSelectModelVariableToSet::DialogSelectModelVariableToSet(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::DialogSelectModelVariableToSet)
{
    ui->setupUi(this);

    {
        /**
         *
         *typedef enum {
            SS_DOUBLE = 0,                       // real_T
            SS_SINGLE = 1,                       // real32_T
            SS_INT8 = 2,                         // int8_T
            SS_UINT8 = 3,                        // uint8_T
            SS_INT16 = 4,                        // int16_T
            SS_UINT16 = 5,                       // uint16_T
            SS_INT32 = 6,                        // int32_T
            SS_UINT32 = 7,                       // uint32_T
            SS_BOOLEAN = 8                       // boolean_T
        } BuiltInDTypeId;
         *
         */
        type_mapping_.insert(SS_DOUBLE,     "SS_DOUBLE");
        type_mapping_.insert(SS_SINGLE,     "SS_SINGLE");
        type_mapping_.insert(SS_INT8,       "SS_INT8");
        type_mapping_.insert(SS_UINT8,      "SS_UINT8");
        type_mapping_.insert(SS_INT16,      "SS_INT16");
        type_mapping_.insert(SS_UINT16,     "SS_UINT16");
        type_mapping_.insert(SS_INT32,      "SS_INT32");
        type_mapping_.insert(SS_UINT32,     "SS_UINT32");
        type_mapping_.insert(SS_BOOLEAN,    "SS_BOOLEAN");
    }

    connect(ui->widgetVariablePool, &FormTreeViewDataPort::sig_item_selected,
            this, &DialogSelectModelVariableToSet::slot_item_selected);
}

DialogSelectModelVariableToSet::~DialogSelectModelVariableToSet()
{
    delete ui;
}

void DialogSelectModelVariableToSet::init(dync::DynielCore *dync)
{
    this->dync_ = dync;
    this->key_selected_.clear();

    // init variable table headers
    QStringList headers;
    headers << "Type" << "Index" << "Name" << "Path" << "Value";
    ui->tableWidgetSettingVariables->setColumnCount(headers.size());
    ui->tableWidgetSettingVariables->setHorizontalHeaderLabels(headers);

    ui->widgetVariablePool->init(dync);

    this->variables_.clear();
    load_variables_to_variable_table();
}

void DialogSelectModelVariableToSet::load_variables_to_variable_table()
{
    ui->tableWidgetSettingVariables->clearContents();
    ui->tableWidgetSettingVariables->setRowCount(variables_.size());

    int row = 0;
    for (auto it = variables_.begin(); it != variables_.end(); ++it) {
        auto key = it.key();
        auto mv = it.value();

//        auto dcidxtype = mv.dcidxtype;
        auto bitype = mv.bitype;
        auto index = mv.index;
        auto name = mv.name;
        auto path = mv.path;

        auto col = 0;

        auto item = new QTableWidgetItem(type_mapping_[bitype]);
        item->setData(Qt::UserRole, key);
        ui->tableWidgetSettingVariables->setItem(row, col++, item);

        item = new QTableWidgetItem(QString::number(index));
        item->setData(Qt::UserRole, key);
        ui->tableWidgetSettingVariables->setItem(row, col++, item);

        item = new QTableWidgetItem(name);
        item->setData(Qt::UserRole, key);
        ui->tableWidgetSettingVariables->setItem(row, col++, item);

        item = new QTableWidgetItem(path);
        item->setData(Qt::UserRole, key);
        ui->tableWidgetSettingVariables->setItem(row, col++, item);

        auto itemValue = new QTableWidgetItem(mv.value.toVariant().toString());
        itemValue->setData(Qt::UserRole, key);
        ui->tableWidgetSettingVariables->setItem(row, col++, itemValue);

        row++;
    }
}

QString DialogSelectModelVariableToSet::build_variable_key(dyne::DynCoreIndexType dcidxtype,
                                                           BuiltInDTypeId bitype,
                                                           int index,
                                                           QString name,
                                                           QString path)
{
    return QString("%1:%2:%3:%4:%5")
        .arg(static_cast<int>(dcidxtype))
        .arg(static_cast<int>(bitype))
        .arg(index)
        .arg(name)
        .arg(path);
}

void DialogSelectModelVariableToSet::slot_item_selected(dyne::DynCoreIndexType dcidxtype,
                                                        BuiltInDTypeId bitype,
                                                        int index,
                                                        QString name,
                                                        QString path)
{
    auto key = build_variable_key(dcidxtype, bitype, index, name, path);
    auto it = variables_.find(key);
    if (it == variables_.end()) {
        dyne::ModelVariable mv;
        mv.dcidxtype = dcidxtype;
        mv.bitype = bitype;
        mv.index = index;
        mv.name = name;
        mv.path = path;
        variables_.insert(key, mv);
    }

    load_variables_to_variable_table();

}


void DialogSelectModelVariableToSet::on_pushButtonSetVariable_clicked()
{
    if (!this->dync_->isModelLoaded()) {
        return;
    }

    QJsonArray varja;
    for (auto key : this->variables_.keys()) {
        auto var = this->variables_.value(key);
        auto varjo = var.to_json();
        varja.append(varjo);
    }

    emit sig_var_set(varja);

}


void DialogSelectModelVariableToSet::on_pushButtonDeleteVariable_clicked()
{
    // delete one selected variable selection
    if (this->key_selected_.trimmed().isEmpty()) {
        return;
    }
    this->variables_.remove(this->key_selected_);
    load_variables_to_variable_table();
    this->key_selected_.clear();
}


void DialogSelectModelVariableToSet::on_pushButtonClearVariables_clicked()
{
    // clear all selected variable selections
    this->variables_.clear();
    this->key_selected_.clear();
    load_variables_to_variable_table();
}


void DialogSelectModelVariableToSet::on_tableWidgetSettingVariables_itemClicked(QTableWidgetItem *item)
{
    this->key_selected_ = item->data(Qt::UserRole).toString();
}


void DialogSelectModelVariableToSet::on_pushButtonClose_clicked()
{
    close();
}


void DialogSelectModelVariableToSet::on_tableWidgetSettingVariables_itemChanged(QTableWidgetItem *item)
{
    // if the text in the item changed, update the variable value
    auto key = item->data(Qt::UserRole).toString();
    auto it = variables_.find(key);
    if (it == variables_.end()) {
        return;
    }

    auto value = item->text();
    // update the it.value by type
    auto bitype = it.value().bitype;
    switch (bitype) {
    case SS_DOUBLE:
        it.value().value = value.toDouble();
        break;
    case SS_SINGLE:
        it.value().value = value.toFloat();
        break;
    case SS_INT8:
        it.value().value = value.toInt();
        break;
    case SS_UINT8:
        it.value().value = value.toInt();
        break;
    case SS_INT16:
        it.value().value = value.toInt();
        break;
    case SS_UINT16:
        it.value().value = value.toInt();
        break;
    case SS_INT32:
        it.value().value = value.toInt();
        break;
    case SS_UINT32:
        it.value().value = value.toInt();
        break;
    case SS_BOOLEAN:
        it.value().value = static_cast<bool>(value.toInt());
        break;
    default:
        break;
    }

}

