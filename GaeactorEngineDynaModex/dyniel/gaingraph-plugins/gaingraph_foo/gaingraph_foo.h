#ifndef gaingraph_foo_H
#define gaingraph_foo_H

#include "GainGraphPlugins.h"

class gaingraph_foo
    : public ggph::GainGraphBase
    , public ggph::GainGraphInterface
{
    Q_OBJECT
#if QT_VERSION >= 0x050000
    Q_PLUGIN_METADATA(IID "org.qt-project.Qt.QGenericPluginFactoryInterface" FILE "gaingraph_foo.json")
#endif // QT_VERSION >= 0x050000
    Q_INTERFACES(ggph::GainGraphInterface)

public:
    gaingraph_foo(QObject* parent = nullptr);
    virtual ~gaingraph_foo();

    ggph::GainGraphBase* create_plugin(QObject* parent = nullptr) override;

    /**
     * @brief get_gain_by_pitch_and_azimuth_in_degrees
     * 给定俯仰角和方位角，计算增益
     * @param freq，工作频率，Hz
     * @param pitch0，俯仰角，°
     * @param azimuth0，方位角，°
     * @param pitchx，相对中心俯仰角偏移的俯仰角差，°
     * @param azimuthx，相对中心俯仰角偏移的方位角差，°
     * @return 增益值
     */
    virtual double get_gain_in_db_by_pitch_and_azimuth_in_degrees(double freqHz,
                                                                  double pitch0,
                                                                  double azimuth0,
                                                                  double pitchx,
                                                                  double azimuthx) override;

    virtual double get_signal_border_range(double freqHz,
                                           double Pt,
                                           double SNRmin,
                                           double PnRef,
                                           int ippgt) override;

private:

    const QString native_plugin_name_ = "gaingraph_foo";



};





#endif // gaingraph_foo_H
