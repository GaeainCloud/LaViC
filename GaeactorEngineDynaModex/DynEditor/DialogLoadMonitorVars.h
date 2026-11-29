#ifndef DIALOGLOADMONITORVARS_H
#define DIALOGLOADMONITORVARS_H

#include "builtin_typeid_types.h"
#include <QDialog>
#include <QTableWidget>
#include <QMap>
#include <QJsonArray>
#include "DynielCoreGlobals.h"

namespace Ui {
class DialogLoadMonitorVars;
}

namespace dync {
class DynielCore;
}

class DialogLoadMonitorVars : public QDialog
{
    Q_OBJECT

public:
    explicit DialogLoadMonitorVars(QWidget *parent = nullptr);
    ~DialogLoadMonitorVars();

    void init(dync::DynielCore* dync,
              QString cfgjson_filepath);

signals:

    void sig_monitor_vars_updated(QJsonArray mvja);

private:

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

    void on_pushButtonOK_clicked();

    void on_pushButtonCancel_clicked();

    void on_pushButtonLoadMonitorVariables_clicked();

    void on_pushButtonSaveMonitorVariables_clicked();

private:
    Ui::DialogLoadMonitorVars *ui;

    dync::DynielCore* dync_;

    QString cfgjson_filepath_;

    QMap<QString, dyne::ModelVariable> mvs;
};

#endif // DIALOGLOADMONITORVARS_H
