#ifndef PUBLISHERFORDYNIELMATE_H
#define PUBLISHERFORDYNIELMATE_H

#include <QObject>
namespace dyn {

class DynielConfigs;
class PublisherForDynielMate : public QObject
{
    Q_OBJECT
public:
    explicit PublisherForDynielMate(dyn::DynielConfigs* dyncfg, QObject *parent);

    void init();

    void publish();


private:

    dyn::DynielConfigs* dyncfg_ = nullptr;

};

}



#endif // PUBLISHERFORDYNIELMATE_H
