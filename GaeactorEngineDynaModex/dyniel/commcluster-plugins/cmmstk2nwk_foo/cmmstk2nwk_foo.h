#ifndef cmmstk2nwk_foo_H
#define cmmstk2nwk_foo_H

#include "CommClusterPlugins.h"

class cmmstk2nwk_foo
    : public cmmstk::CommStack2NetworkBase
    , public cmmstk::CommStack2NetworkInterface
{
    Q_OBJECT
#if QT_VERSION >= 0x050000
    Q_PLUGIN_METADATA(IID "org.qt-project.Qt.QGenericPluginFactoryInterface" FILE "cmmstk2nwk_foo.json")
#endif // QT_VERSION >= 0x050000
    Q_INTERFACES(cmmstk::CommStack2NetworkInterface)

public:
    cmmstk2nwk_foo(QObject* parent = nullptr);
    virtual ~cmmstk2nwk_foo();

    virtual void initialize() override;
    
    cmmstk::CommStack2NetworkBase* create_plugin(QObject* parent = nullptr) override;

    virtual cmmstk::CommStackEventType process_app2datalink(cmmstk::CommStackFrameElement* fe,
                                                            cmmstk::CommStackMetrics* metrics) override;

    virtual cmmstk::CommStackEventType process_datalink2app(cmmstk::CommStackFrameElement* fe,
                                                            cmmstk::CommStackMetrics* metrics) override;

    virtual QString plugin_name() override;

private:

    const QString native_plugin_name_ = "cmmstk2nwk_foo";


};





#endif // cmmstk2nwk_foo_H
