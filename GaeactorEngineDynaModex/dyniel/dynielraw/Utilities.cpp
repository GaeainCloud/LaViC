#include "Utilities.h"

Utilities::Utilities(QObject *parent)
    : QObject{parent}
{

}

QString Utilities::pointer_to_string(const void *pointer)
{
    std::stringstream ss;
    ss.str("");
    ss.clear();
    ss << pointer;
    return QString::fromStdString(ss.str());
}
