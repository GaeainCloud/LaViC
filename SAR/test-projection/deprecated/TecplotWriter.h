#ifndef TECPLOTWRITER_H
#define TECPLOTWRITER_H

#include <QObject>
#include "ContextData.h"

class TecplotWriter : public QObject
{
    Q_OBJECT
public:
    explicit TecplotWriter(QObject *parent = nullptr);

    static void write(const ContextData& ctx, const std::string& file);

signals:

public slots:
};

#endif // TECPLOTWRITER_H
