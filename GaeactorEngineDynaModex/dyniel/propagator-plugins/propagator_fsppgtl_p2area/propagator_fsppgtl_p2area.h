#ifndef propagator_fsppgtl_p2area_H
#define propagator_fsppgtl_p2area_H

#include "PropagatorPlugins.h"

class propagator_fsppgtl_p2area
    : public ppgt::PropagatorBase
    , public ppgt::PropagatorInterface
{
    Q_OBJECT
#if QT_VERSION >= 0x050000
    Q_PLUGIN_METADATA(IID "org.qt-project.Qt.QGenericPluginFactoryInterface" FILE "propagator_fsppgtl_p2area.json")
#endif // QT_VERSION >= 0x050000
    Q_INTERFACES(ppgt::PropagatorInterface)

public:
    propagator_fsppgtl_p2area(QObject* parent = nullptr);
    virtual ~propagator_fsppgtl_p2area();

    ppgt::PropagatorBase* create_plugin(QObject* parent = nullptr) override;

    /**
     * @brief get_loss_in_dB
     * @return the Lbf of power loss in dB
     * use P_res = P_0 * 10^(Lbf / -10) to compute the power resident against the original power0
     * @param distkm0, 取值-1.0，如果取值大于0，此时直接使用distkm作为计算损失的影响值
     * @return 计算损失分贝
     */
    virtual double get_loss_in_dB(double distkm0 = -1.0) override;

private:

    const QString native_plugin_name_ = "propagator_fsppgtl_p2area";



};





#endif // propagator_fsppgtl_p2area_H
