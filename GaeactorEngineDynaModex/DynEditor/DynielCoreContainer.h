#ifndef DYNIELCORECONTAINER_H
#define DYNIELCORECONTAINER_H

#include "DynielCore.h"
#include <QObject>
#include <iostream>

class DynielCoreContainer : public QObject
{
    Q_OBJECT
public:
    explicit DynielCoreContainer(QObject *parent = nullptr);

    bool reloadModel(const QString& modelFullPath);
    void unloadModel();

    dync::DynielCore *dynielCore() const;

private:

    dync::DynielCore* dynielCore_ = nullptr;

};

#endif // DYNIELCORECONTAINER_H
