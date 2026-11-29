#ifndef DIALOGDYNIEPICKLTARGETPOSATT_H
#define DIALOGDYNIEPICKLTARGETPOSATT_H

#include "builtin_typeid_types.h"

#include <QDialog>
#include <QTableWidget>
#include <QMap>
#include <QJsonArray>
#include "DynielCoreGlobals.h"

namespace Ui {
class DialogDyniePicklTargetPosAtt;
}

namespace dync {
class DynielCore;
}

class DialogDyniePicklTargetPosAtt : public QDialog
{
    Q_OBJECT

public:
    explicit DialogDyniePicklTargetPosAtt(QWidget *parent = nullptr);
    ~DialogDyniePicklTargetPosAtt();

    void init(dync::DynielCore* dync,
              double target_longitude,
              double target_latitude,
              QString cfgjson_filepath);

signals:

    void sig_target_pos_picked(double lon, double lat, double hgt, QJsonArray mvja);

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

    void on_pushButtonLoadSettings_clicked();

    void on_pushButtonSaveSettings_clicked();

    void on_pushButtonOK_clicked();

    void on_pushButtonCancel_clicked();

private:
    Ui::DialogDyniePicklTargetPosAtt *ui;

    dync::DynielCore* dync_ = nullptr;
    
    QMap<dyne::LocalVarEnum, dyne::ModelVariable> picked_position_var_mappings_;

    // cfgjson file path
    QString cfgjson_filepath_;

    double target_longitude_ = 0.0;
    double target_latitude = 0.0;
};

#endif // DIALOGDYNIEPICKLTARGETPOSATT_H
