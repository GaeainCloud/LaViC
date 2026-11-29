#ifndef INSTAGENTVARIABLEPOOLWRTPOI_H
#define INSTAGENTVARIABLEPOOLWRTPOI_H

#include <QObject>
#include "InstagentVariablePool.h"

namespace iagnt {

class Instagent;
class PointOfInterest;
class InstagentVariablePoolwrtPOI : public InstagentVariablePool
{
    Q_OBJECT
public:
    explicit InstagentVariablePoolwrtPOI(Instagent* agent,
                                         PointOfInterest* poi,
                                         InstagentVariableDefs * vardefs,
                                         QObject *parent);

public:

    virtual bool has_var(const QString& var);
    /**
     * @brief insert_var
     * 如果参数存在，此时注意由调用者来释放var
     * @param var
     * @return
     */
    virtual bool insert_var(InstagentVariable* var);
    virtual void reset_var(InstagentOneVariableDef* vardef);

    void init_decorator(const QString& var);
private:

    Instagent* agent_ = nullptr;
    PointOfInterest* poi_ = nullptr;
};

}



#endif // INSTAGENTVARIABLEPOOLWRTPOI_H
