#ifndef cmmstk4app_foo_H
#define cmmstk4app_foo_H

#include "CommClusterPlugins.h"

class cmmstk4app_foo
    : public cmmstk::CommStack4ApplicationBase
    , public cmmstk::CommStack4ApplicationInterface
{
    Q_OBJECT
#if QT_VERSION >= 0x050000
    Q_PLUGIN_METADATA(IID "org.qt-project.Qt.QGenericPluginFactoryInterface" FILE "cmmstk4app_foo.json")
#endif // QT_VERSION >= 0x050000
    Q_INTERFACES(cmmstk::CommStack4ApplicationInterface)

public:
    cmmstk4app_foo(QObject* parent = nullptr);
    virtual ~cmmstk4app_foo();

    virtual void initialize() override;
    
    cmmstk::CommStack4ApplicationBase* create_plugin(QObject* parent = nullptr) override;

    virtual cmmstk::CommStackEventType process_app2datalink(cmmstk::CommStackFrameElement* fe,
                                                            cmmstk::CommStackMetrics* metrics);

    virtual cmmstk::CommStackEventType process_datalink2app(cmmstk::CommStackFrameElement* fe,
                                                            cmmstk::CommStackMetrics* metrics);

    virtual QString plugin_name() override;

private:

    const QString native_plugin_name_ = "cmmstk4app_foo";


};





#endif // cmmstk4app_foo_H
