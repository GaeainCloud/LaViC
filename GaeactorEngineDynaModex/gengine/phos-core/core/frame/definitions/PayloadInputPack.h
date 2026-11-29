#ifndef PAYLOADINPUTPACK_H
#define PAYLOADINPUTPACK_H

#include "AosKernelCommon.h"
#include "aosk_core_export_global.h"

namespace aos {

class AOS_KERNEL_CORE_EXPORT PayloadInputPack : public QObject {
    Q_OBJECT
public:
    explicit PayloadInputPack(QObject* parent = nullptr)
        : QObject(parent)
        , name_(aos::PARAM_NAME_TYPE_PREFIX)
        , note_(aos::EMPTY_STR)
        , type_name_(GET_STRUCT_INSTANCE(aos::param_data_type_to_string)[aos::ParamDataVARIANT8])
        , order_(0)
        , unit_(aos::EMPTY_STR)
        , scale_(1.0)
        , _default_("")
        , endianness_(aos::LittleEndian)
    {

    }
    ~PayloadInputPack(){}

    void from_json(QJsonObject jo) {
        this->name_ = jo[aos::PYLD_NAME].toString();
        this->note_ = jo[aos::PYLD_NOTE].toString();
        this->type_name_ = jo[aos::PYLD_TYPENAME].toString();
        this->unit_ = jo[aos::PYLD_UNIT].toString();
        this->order_ = jo[aos::PYLD_ORDER].toInt();
        this->scale_ = jo[aos::PYLD_SCALE].toDouble();
        this->_default_ = jo[aos::PYLD_DEFAULT].toString();
        this->endianness_ = static_cast<aos::Endianness>(jo[aos::PYLD_ENDIANNESS].toInt());
    }
    void to_json(QJsonObject& jo) {
        jo[aos::PYLD_NAME] = this->name();
        jo[aos::PYLD_NOTE] = this->note();
        jo[aos::PYLD_TYPENAME] = this->type_name();
        jo[aos::PYLD_UNIT] = this->unit();
        jo[aos::PYLD_ORDER] = this->order();
        jo[aos::PYLD_SCALE] = this->scale();
        jo[aos::PYLD_DEFAULT] = this->getDefault();
        jo[aos::PYLD_ENDIANNESS] = this->getEndianness();
    }

    static QStringList column_header() {
        QStringList value;
        value
                << tr("Param.Name")
                << tr("Type")
                << tr("Order")
                << tr("Unit")
                << tr("Scale")
                << tr("Default")
                << tr("Note")
                << tr("Endianness");
        return value;
    }

    QString name() const;

    void setName(const QString &name);

    QString note() const;
    void setNote(const QString &note);

    QString type_name() const;
    void setTypeName(const QString &type_name);

    int order() const;
    void setOrder(int order);

    QString unit() const;
    void setUnit(const QString &unit);

    double scale() const;
    void setScale(double scale);

    QString getDefault() const;
    void setDefault(const QString &default_);

    aos::Endianness getEndianness() const;
    void setEndianness(const aos::Endianness &endianness);

private:

    QString name_;
    QString note_;
    QString type_name_;
    int order_;
    QString unit_;
    double scale_;
    QString _default_;
    aos::Endianness endianness_;

};

}


#endif // PAYLOADINPUTPACK_H
