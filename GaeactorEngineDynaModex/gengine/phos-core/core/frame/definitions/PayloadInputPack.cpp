#include "PayloadInputPack.h"


QString aos::PayloadInputPack::name() const
{
    return name_;
}

void aos::PayloadInputPack::setName(const QString &name)
{
    name_ = name;
}

QString aos::PayloadInputPack::note() const
{
    return note_;
}

void aos::PayloadInputPack::setNote(const QString &note)
{
    note_ = note;
}

QString aos::PayloadInputPack::type_name() const
{
    return type_name_;
}

void aos::PayloadInputPack::setTypeName(const QString &type_name)
{
    type_name_ = type_name;
}

int aos::PayloadInputPack::order() const
{
    return order_;
}

void aos::PayloadInputPack::setOrder(int order)
{
    order_ = order;
}

QString aos::PayloadInputPack::unit() const
{
    return unit_;
}

void aos::PayloadInputPack::setUnit(const QString &unit)
{
    unit_ = unit;
}

double aos::PayloadInputPack::scale() const
{
    return scale_;
}

void aos::PayloadInputPack::setScale(double scale)
{
    scale_ = scale;
}

QString aos::PayloadInputPack::getDefault() const
{
    return _default_;
}

void aos::PayloadInputPack::setDefault(const QString &default_)
{
    _default_ = default_;
}

aos::Endianness aos::PayloadInputPack::getEndianness() const
{
    return endianness_;
}

void aos::PayloadInputPack::setEndianness(const aos::Endianness &endianness)
{
    endianness_ = endianness;
}
