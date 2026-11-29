#ifndef UTILITIES_H
#define UTILITIES_H

#include <QObject>
#include <sstream>

class Utilities : public QObject
{
    Q_OBJECT
public:
    explicit Utilities(QObject *parent = nullptr);

    static QString pointer_to_string(const void* pointer);

signals:

};

#endif // UTILITIES_H
