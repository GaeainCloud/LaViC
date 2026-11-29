#ifndef cmmstk1dlk_foo_H
#define cmmstk1dlk_foo_H

#include "CommClusterPlugins.h"

class cmmstk1dlk_foo
    : public cmmstk::CommStack1DataLinkBase
    , public cmmstk::CommStack1DataLinkInterface
{
    Q_OBJECT
#if QT_VERSION >= 0x050000
    Q_PLUGIN_METADATA(IID "org.qt-project.Qt.QGenericPluginFactoryInterface" FILE "cmmstk1dlk_foo.json")
#endif // QT_VERSION >= 0x050000
    Q_INTERFACES(cmmstk::CommStack1DataLinkInterface)

public:
    cmmstk1dlk_foo(QObject* parent = nullptr);
    virtual ~cmmstk1dlk_foo();

    virtual void initialize() override;
    
    cmmstk::CommStack1DataLinkBase* create_plugin(QObject* parent = nullptr) override;

    virtual cmmstk::CommStackEventType process_app2datalink(cmmstk::CommStackFrameElement* fe,
                                                            cmmstk::CommStackMetrics* metrics) override;

    virtual cmmstk::CommStackEventType process_datalink2app(cmmstk::CommStackFrameElement* fe,
                                                            cmmstk::CommStackMetrics* metrics) override;

    virtual QString plugin_name() override;


private:

    const QString native_plugin_name_ = "cmmstk1dlk_foo";

};





#endif // cmmstk1dlk_foo_H
