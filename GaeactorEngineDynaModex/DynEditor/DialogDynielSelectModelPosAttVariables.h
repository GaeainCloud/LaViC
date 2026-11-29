#ifndef DIALOGDYNIELSELECTMODELPOSATTVARIABLES_H
#define DIALOGDYNIELSELECTMODELPOSATTVARIABLES_H

#include "builtin_typeid_types.h"

#include <QDialog>
#include <QTableWidget>
#include <QMap>
#include <QJsonArray>
#include "DynielCoreGlobals.h"

namespace Ui {
class DialogDynielSelectModelPosAttVariables;
}

namespace dync {
class DynielCore;
}


class DialogDynielSelectModelPosAttVariables : public QDialog
{
    Q_OBJECT

public:
    explicit DialogDynielSelectModelPosAttVariables(QWidget *parent = nullptr);
    ~DialogDynielSelectModelPosAttVariables();

    void init(dync::DynielCore* dync, QString cfgjson_filepath);

private:

    QString build_variable_key(dyne::DynCoreIndexType dcidxtype,
                               BuiltInDTypeId bitype,
                               int index,
                               QString name,
                               QString path);

signals:

    void sig_pos_att_updated(QJsonArray mvja);

private slots:

    void slot_item_selected(dyne::DynCoreIndexType dcidxtype,
                            BuiltInDTypeId bitype,
                            int index,
                            QString name,
                            QString path);

    void on_pushButtonOK_clicked();

    void on_pushButtonCancel_clicked();

    void on_pushButtonSelectPosAttFromFile_clicked();

    void on_pushButtonSavePosAttToFile_clicked();

private:
    Ui::DialogDynielSelectModelPosAttVariables *ui;

    dync::DynielCore* dync_ = nullptr;

    QMap<dyne::LocalVarEnum, dyne::ModelVariable> pos_att_var_mappings_;

    // cfgjson file path
    QString cfgjson_filepath_;
};

#endif // DIALOGDYNIELSELECTMODELPOSATTVARIABLES_H
