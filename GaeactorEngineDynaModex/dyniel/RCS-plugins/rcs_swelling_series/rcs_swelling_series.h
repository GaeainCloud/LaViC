#ifndef rcs_swelling_series_H
#define rcs_swelling_series_H

#include "RCSPlugins.h"

class rcs_swelling_series
    : public rcsmdl::RCSBase
    , public rcsmdl::RCSInterface
{
    Q_OBJECT
#if QT_VERSION >= 0x050000
    Q_PLUGIN_METADATA(IID "org.qt-project.Qt.QGenericPluginFactoryInterface" FILE "rcs_swelling_series.json")
#endif // QT_VERSION >= 0x050000
    Q_INTERFACES(rcsmdl::RCSInterface)

public:
    rcs_swelling_series(QObject* parent = nullptr);
    virtual ~rcs_swelling_series();

    rcsmdl::RCSBase* create_plugin(QObject* parent = nullptr) override;

    virtual void initialize() override;

    /**
     * @brief get_rcs_simple
     * 计算简单RCS
     * @return 简单RCS
     */
    virtual double get_rcs_simple() override;

private:

    const QString native_plugin_name_ = "rcs_swelling_series";
    int RCSType_ = 2;
    double RCS0_ = 1.0;
    std::default_random_engine rd_generator_;

};





#endif // rcs_swelling_series_H
