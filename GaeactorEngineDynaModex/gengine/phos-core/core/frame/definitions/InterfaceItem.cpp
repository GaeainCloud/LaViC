#include "InterfaceItem.h"
#include "ParameterDef.h"

aos::InterfaceItem::InterfaceItem(QObject *parent)
    : QObject(parent)
{

}

void aos::InterfaceItem::to_json(QJsonObject &jo)
{
    jo[aos::frama_interf_item_param_name] = QString(this->src_param_name_);
    jo[aos::frama_interf_item_depth] = this->depth_;
}

void aos::InterfaceItem::init(int depth,
                              int index,
                              aos::ParameterDefEx *pdefx)
{
    this->depth_ = depth;
    this->src_param_name_ = pdefx->pdef()->name();
    this->src_note_ = pdefx->pdef()->note();
    this->src_start_index_ = pdefx->byte_start_index();
    this->src_param_width_ = pdefx->pdef()->width();
    this->index_ = index;
}

void aos::InterfaceItem::init(int depth,
                              int index,
                              int src_byte_start_index,
                              int src_param_width,
                              aos::ParameterDef *pdef)
{
    this->depth_ = depth;
    this->src_param_name_ = pdef->name();
    this->src_note_ = pdef->note();
    this->src_start_index_ = src_byte_start_index;
    this->src_param_width_ = src_param_width;
    this->index_ = index;
}

int aos::InterfaceItem::depth() const
{
    return depth_;
}

void aos::InterfaceItem::set_depth(int depth)
{
    depth_ = depth;
}

QByteArray aos::InterfaceItem::src_param_name() const
{
    return src_param_name_;
}

void aos::InterfaceItem::set_src_param_name(const QByteArray &param_name)
{
    src_param_name_ = param_name;
}

int aos::InterfaceItem::index() const
{
    return index_;
}

void aos::InterfaceItem::set_index(int index)
{
    index_ = index;
}

QString aos::InterfaceItem::tgt_param_name() const
{
    return tgt_param_name_;
}

void aos::InterfaceItem::set_tgt_param_name(const QString &tgt_param_name)
{
    tgt_param_name_ = tgt_param_name;
}

int aos::InterfaceItem::src_start_index() const
{
    return src_start_index_;
}

void aos::InterfaceItem::set_src_start_index(int src_start_index)
{
    src_start_index_ = src_start_index;
}

int aos::InterfaceItem::src_param_width() const
{
    return src_param_width_;
}

void aos::InterfaceItem::set_src_param_width(int src_param_width)
{
    src_param_width_ = src_param_width;
}

QString aos::InterfaceItem::src_note() const
{
    return src_note_;
}

void aos::InterfaceItem::set_src_note(const QString &src_note)
{
    src_note_ = src_note;
}

aos::ParamMappingDataType aos::InterfaceItem::tgt_param_type() const
{
    return tgt_param_type_;
}

void aos::InterfaceItem::set_tgt_param_type(const aos::ParamMappingDataType &tgt_param_type)
{
    tgt_param_type_ = tgt_param_type;
}

QString aos::InterfaceItem::src_tgt_conv() const
{
    return src_tgt_conv_;
}

void aos::InterfaceItem::set_src_tgt_conv(const QString &src_tgt_conv)
{
    src_tgt_conv_ = src_tgt_conv;
}
