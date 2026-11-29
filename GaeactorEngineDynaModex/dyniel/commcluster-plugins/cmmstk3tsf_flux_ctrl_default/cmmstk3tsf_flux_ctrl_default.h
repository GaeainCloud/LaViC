#ifndef cmmstk3tsf_flux_ctrl_default_H
#define cmmstk3tsf_flux_ctrl_default_H

#include "CommClusterPlugins.h"

class cmmstk3tsf_flux_ctrl_default
    : public cmmstk::CommStack3TransferBase
    , public cmmstk::CommStack3TransferInterface
{
    Q_OBJECT
#if QT_VERSION >= 0x050000
    Q_PLUGIN_METADATA(IID "org.qt-project.Qt.QGenericPluginFactoryInterface" FILE "cmmstk3tsf_flux_ctrl_default.json")
#endif // QT_VERSION >= 0x050000
    Q_INTERFACES(cmmstk::CommStack3TransferInterface)

public:
    cmmstk3tsf_flux_ctrl_default(QObject* parent = nullptr);
    virtual ~cmmstk3tsf_flux_ctrl_default();

    virtual void initialize() override;
    
    cmmstk::CommStack3TransferBase* create_plugin(QObject* parent = nullptr) override;

    virtual cmmstk::CommStackEventType process_app2datalink(cmmstk::CommStackFrameElement* fe,
                                                            cmmstk::CommStackMetrics* metrics);

    virtual cmmstk::CommStackEventType process_datalink2app(cmmstk::CommStackFrameElement* fe,
                                                            cmmstk::CommStackMetrics* metrics);

    virtual QString plugin_name() override;

private:

    const QString native_plugin_name_ = "cmmstk3tsf_flux_ctrl_default";


};





#endif // cmmstk3tsf_flux_ctrl_default_H
