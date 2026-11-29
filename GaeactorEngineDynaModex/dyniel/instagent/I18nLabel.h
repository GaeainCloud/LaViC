#ifndef I18NLABEL_H
#define I18NLABEL_H

#include <QObject>

namespace iagnt {

class I18nLabel : public QObject
{
    Q_OBJECT
public:
    explicit I18nLabel(QObject *parent = nullptr);

    void from_json(const QJsonObject& jo);
    void to_json(QJsonObject& jo);

private:

    QString uuid_;
    QString transtgt_;

};

}



#endif // I18NLABEL_H
