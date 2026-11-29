#ifndef rcs_foo_H
#define rcs_foo_H

#include "RCSPlugins.h"

class rcs_foo
    : public rcsmdl::RCSBase
    , public rcsmdl::RCSInterface
{
    Q_OBJECT
#if QT_VERSION >= 0x050000
    Q_PLUGIN_METADATA(IID "org.qt-project.Qt.QGenericPluginFactoryInterface" FILE "rcs_foo.json")
#endif // QT_VERSION >= 0x050000
    Q_INTERFACES(rcsmdl::RCSInterface)

public:
    rcs_foo(QObject* parent = nullptr);
    virtual ~rcs_foo();

    rcsmdl::RCSBase* create_plugin(QObject* parent = nullptr) override;

    /**
     * @brief get_rcs_simple
     * 计算简单RCS
     * @return 简单RCS
     */
    virtual double get_rcs_simple() override;

private:

    const QString native_plugin_name_ = "rcs_foo";



};





#endif // rcs_foo_H
