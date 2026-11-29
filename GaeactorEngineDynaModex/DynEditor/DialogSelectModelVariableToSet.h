#ifndef DIALOGSELECTMODELVARIABLETOSET_H
#define DIALOGSELECTMODELVARIABLETOSET_H

#include "builtin_typeid_types.h"
#include <QDialog>
#include <QTableWidget>
#include <QMap>
#include <QJsonValue>
#include "DynielCoreGlobals.h"


#include <QJsonArray>
#include <QJsonValue>
#include <QJsonObject>

namespace Ui {
class DialogSelectModelVariableToSet;
}

namespace dync {

class DynielCore;

}



class DialogSelectModelVariableToSet : public QDialog
{
    Q_OBJECT

public:
    explicit DialogSelectModelVariableToSet(QWidget *parent = nullptr);
    ~DialogSelectModelVariableToSet();

    void init(dync::DynielCore * dync);

signals:

    void sig_var_set(QJsonArray varsetja);

private:

    void load_variables_to_variable_table();

    // use this function to build a key for the variable
    // combine the values to a string and separate them with a delimiter :
    QString build_variable_key(dyne::DynCoreIndexType dcidxtype,
                               BuiltInDTypeId bitype,
                               int index,
                               QString name,
                               QString path);

private slots:

    void slot_item_selected(dyne::DynCoreIndexType dcidxtype,
                            BuiltInDTypeId bitype,
                            int index,
                            QString name,
                            QString path);

    void on_pushButtonSetVariable_clicked();

    void on_pushButtonDeleteVariable_clicked();

    void on_pushButtonClearVariables_clicked();

    void on_tableWidgetSettingVariables_itemClicked(QTableWidgetItem *item);

    void on_pushButtonClose_clicked();

    void on_tableWidgetSettingVariables_itemChanged(QTableWidgetItem *item);

private:
    Ui::DialogSelectModelVariableToSet *ui;
    dync::DynielCore *dync_ = nullptr;

private:
    QMap<QString, dyne::ModelVariable> variables_;
    QString key_selected_;
    QMap<BuiltInDTypeId, QString> type_mapping_;
};

#endif // DIALOGSELECTMODELVARIABLETOSET_H
