#ifndef DATAFUSIONERBASE_H
#define DATAFUSIONERBASE_H

#include <QObject>

namespace iagnt {

/**
 * @brief The DataFusionerBase class
 * 数据融合算法基类
 *
 */
class DataFusionerBase : public QObject
{
    Q_OBJECT
public:
    explicit DataFusionerBase(QObject *parent = nullptr);

private:

};

}



#endif // DATAFUSIONERBASE_H
