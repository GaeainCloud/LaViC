#include "ParameterEnumSet.h"
//#include "definitions/FrameDef.h"

aos::ByteEnumSet::ByteEnumSet(FrameDef* frame, QObject *parent)
    : QObject(parent)
    , frame_def_(frame)
{

}

aos::ByteEnumSet::ByteEnumSet(const aos::ByteEnumSet &bes, QObject *parent)
    : QObject(parent)
    , name_(bes.name())
    , note_(bes.note())
    , width_(bes.width())
    , by_bits_(bes.by_bits())
    , byte_enum_by_default_(bes.byte_enum_by_default())
    , frame_def_(bes.frame_def())
{
    {
        // copy byte enums
        auto bekeys = bes.byte_enums_.keys();
        for (auto bekey : bekeys) {
            auto be = bes.byte_enums_.value(bekey);
            auto newbe = new aos::ByteEnum(*be, this);
            byte_enums_.insert(bekey, newbe);
        }
    }

    {
        // copy bit enums
        auto bekeys = bes.bit_enums_.keys();
        for (auto bekey : bekeys) {
            auto be = bes.bit_enums_.value(bekey);
            auto newbe = new aos::BitBlockEnum(*be, this);
            bit_enums_.insert(bekey, newbe);
        }
    }

}

aos::ByteEnumSet &aos::ByteEnumSet::operator=(const aos::ByteEnumSet &bes)
{
    name_ = bes.name();
    note_ = bes.note();
    width_ = bes.width();
    by_bits_ = bes.by_bits();
    byte_enum_by_default_ = bes.byte_enum_by_default();
    frame_def_ = bes.frame_def();

    {
        // copy byte enums
        auto bekeys = bes.byte_enums_.keys();
        for (auto bekey : bekeys) {
            auto be = bes.byte_enums_.value(bekey);
            auto newbe = new aos::ByteEnum(*be, this);
            byte_enums_.insert(bekey, newbe);
        }
    }

    {
        // copy bit enums
        auto bekeys = bes.bit_enums_.keys();
        for (auto bekey : bekeys) {
            auto be = bes.bit_enums_.value(bekey);
            auto newbe = new aos::BitBlockEnum(*be, this);
            bit_enums_.insert(bekey, newbe);
        }
    }

    return *this;
}

aos::ByteEnum::ByteEnum(QJsonObject json, ByteEnumSet *set, QObject* parent)
    : QObject(parent)
{
    Q_UNUSED(set)
    this->bytes_ = QByteArray::fromHex(json[aos::FRAMA_ENUMS_BYTES_BYTES].toString().toLatin1());
    this->note_ = json[aos::FRAMA_ENUMS_BYTES_NOTE].toString();
    this->category_ = json[aos::FRAMA_ENUMS_BYTES_CATEGORY].toString();

}

aos::ByteEnum::ByteEnum(const aos::ByteEnum &be, QObject *parent)
    : QObject(parent)
    , bytes_(be.bytes())
    , note_(be.note())
    , category_(be.category())
    , set_(be.set_)
{

}

aos::ByteEnum &aos::ByteEnum::operator=(const aos::ByteEnum &be)
{
    this->bytes_ = be.bytes();
    this->note_ = be.note();
    this->category_ = be.category();
    this->set_ = be.set_;
    return *this;
}


QString aos::ByteEnum::note() const
{
    return note_;
}

QString aos::ByteEnum::display()
{
    return this->note() + "(" + QString(bytes().toHex(aos::HEX_SEPARATOR)) + ")";
}

void aos::ByteEnum::to_json(QJsonObject &json)
{
    json[aos::FRAMA_ENUMS_BYTES_BYTES] = QString(this->bytes().toHex());
    json[aos::FRAMA_ENUMS_BYTES_NOTE] = this->note();
    json[aos::FRAMA_ENUMS_BYTES_CATEGORY] = this->category();
}

QString aos::ByteEnum::category() const
{
    return category_;
}

void aos::ByteEnum::set_note(const QString &note)
{
    note_ = note;
}

QByteArray aos::ByteEnum::bytes() const
{
    return bytes_;
}

aos::BitBlockEnum::BitBlockEnum(QJsonObject json, ByteEnumSet *set, QObject* parent)
    : QObject(parent)
    , use_any_match_(false)
//    , anymatch_(nullptr)
    , anymatch_note_(aos::EMPTY_STR)
{
    this->set_ = set;
    this->category_ = json[aos::FRAMA_ENUMS_BITS_CATEGORY].toString();
    this->bitmask_ = QByteArray::fromHex(json[aos::FRAMA_ENUMS_BITS_BITMASK].toString().toLatin1());

    // e.g. width == 1, bitmask = 0x01
    int length = this->bitmask().size();
    Q_ASSERT(length == set->width());

    QJsonArray qja = json[aos::FRAMA_ENUMS_BITS_MASK_MAP].toArray();
    for (int ija = 0, nja = qja.size(); ija < nja; ++ija) {
        QJsonObject jo = qja[ija].toObject();
        int match = jo[aos::FRAMA_ENUMS_BITS_MASK_MAP_MATCH].toInt();
        QString note = jo[aos::FRAMA_ENUMS_BITS_MASK_MAP_NOTE].toString();
        this->mask_map_.insert(match, note);
    }

    this->set_default_match(json[aos::FRAMA_ENUMS_BITS_DEFAULT_MATCH].toInt(0));

    this->use_any_match_ = json[aos::FRAMA_ENUMS_BITS_USE_ANYMATCH].toBool(false);
    if (this->use_any_match()) {
        this->anymatch_note_ = json[aos::FRAMA_ENUMS_BITS_ANYMATCH_NOTE].toString();
//        this->any_match_map_.clear();
//        auto amja = json[aos::FRAMA_ENUMS_BITS_ANYMATCH_MAP].toArray();
//        for (auto iaj = 0, naj = amja.size(); iaj < naj; ++iaj) {
//            auto amjo = amja[iaj].toObject();
//            auto am = amjo[aos::FRAMA_ENUMS_BITS_ANY_MATCH_MAP_MATCH].toInt();
//            auto an = amjo[aos::FRAMA_ENUMS_BITS_ANY_MATCH_MAP_NOTE].toString();
//            this->any_match_map_.insert(am, an);
//        }
    }
}

aos::BitBlockEnum::BitBlockEnum(const aos::BitBlockEnum &bbe, QObject *parent)
    : QObject(parent)
    , bitmask_(bbe.bitmask())
    , mask_map_(bbe.mask_map_)
    , category_(bbe.category())
    , set_(bbe.set_)
    , use_any_match_(bbe.use_any_match())
    , anymatch_note_(bbe.anymatch_note())
{
//    if (use_any_match()) {
//        anymatch_ = new aos::BitmaskAnyMatch(*(bbe.anymatch()), this);
//    } else {
//        anymatch_ = nullptr;
//    }
}

aos::BitBlockEnum &aos::BitBlockEnum::operator=(const aos::BitBlockEnum &bbe)
{
    this->bitmask_ = bbe.bitmask();
    this->mask_map_ = bbe.mask_map_;
    this->category_ = bbe.category();
    this->set_ = bbe.set_;
    this->use_any_match_ = bbe.use_any_match();
    this->anymatch_note_ = bbe.anymatch_note();
    return *this;
}

aos::BitBlockEnum::BitBlockEnum(QString category,
                                QByteArray bitmask,
                                int match_size,
                                aos::ByteEnumSet *set,
                                QObject *parent)
    : QObject(parent)
    , bitmask_(bitmask)
    , category_(category)
    , set_(set)
    , use_any_match_(false)
    , anymatch_note_(aos::EMPTY_STR)
{
    for (auto im = 0; im < match_size; ++im) {
        this->mask_map_.insert(im, aos::EMPTY_STR);
    }
}

QString aos::BitBlockEnum::bitspan_note(int& start_index) const
{

    return aos::AosKernelCommon::bitspan_mark(this->bitmask(), start_index);


    //    auto bytes2bits = [](QByteArray bytes){
//        QBitArray bits(bytes.count() * 8);
//        for (auto i = 0, n = bytes.count(); i < n; ++i) {
//            for (auto b = 0; b < 8; ++b) {
//                // little endianness
//                bits.setBit(i * 8 + b, bytes.at(i) & (1 << b));
//            }
//        }
//        return bits;
//    };

//    // convert to bits
//    auto bits = bytes2bits(this->bitmask());
//    auto start_bit = 0;
//    auto end_bit_nxt = 0;

//    // find start bit index;
//    for (auto ib = 0, nb = bits.size(); ib < nb; ++ib) {
//        if (bits.at(ib)) {
//            start_bit = ib;
//            break;
//        }
//    }

//    // find end bit index
//    if (bits.at(bits.size() - 1)) {
//        end_bit_nxt = bits.size();
//    } else {
//        for (auto ib = start_bit + 1, nb = bits.size(); ib < nb; ++ib) {
//            if (!bits.at(ib)) {
//                end_bit_nxt = ib;
//                break;
//            }
//        }
//    }

//    // build bitspan note
//    auto bit_span = end_bit_nxt - start_bit;
//    start_index = start_bit;
//    if (bit_span == 1) {
//        return QString("bit%1").arg(start_bit);
//    } else {
//        return QString("bit%1~bit%2").arg(start_bit).arg(end_bit_nxt - 1);
//    }
}

void aos::BitBlockEnum::to_json(QJsonObject& json)
{
    json[aos::FRAMA_ENUMS_BITS_CATEGORY] = this->category();
    json[aos::FRAMA_ENUMS_BITS_BITMASK] = QString(this->bitmask().toHex());
    if (this->default_match_ != 0) {
        json[aos::FRAMA_ENUMS_BITS_DEFAULT_MATCH] = default_match();
    }

    QJsonArray qja;
    QMapIterator<int, QString> iter(this->mask_map_);
    while (iter.hasNext()) {
        iter.next();
        int match = iter.key();
        QString note = iter.value();
        QJsonObject jo;
        jo[aos::FRAMA_ENUMS_BITS_MASK_MAP_MATCH] = match;
        jo[aos::FRAMA_ENUMS_BITS_MASK_MAP_NOTE] = note;
        qja.append(jo);
    }
    json[aos::FRAMA_ENUMS_BITS_MASK_MAP] = qja;
    json[aos::FRAMA_ENUMS_BITS_USE_ANYMATCH] = this->use_any_match();
    if (this->use_any_match()) {
        json[aos::FRAMA_ENUMS_BITS_ANYMATCH_NOTE] = this->anymatch_note();
//        QJsonArray amja;
//        auto ams = this->any_match_map_.keys();
//        for (auto am : ams) {
//            QJsonObject amjo;
//            amjo[aos::FRAMA_ENUMS_BITS_ANY_MATCH_MAP_MATCH] = am;
//            amjo[aos::FRAMA_ENUMS_BITS_ANY_MATCH_MAP_NOTE] = this->any_match_map_[am];
//        }
//        json[aos::FRAMA_ENUMS_BITS_ANYMATCH_MAP] = amja;
    }
}

QString aos::BitBlockEnum::category() const
{
    return category_;
}

QString aos::BitBlockEnum::display_mask_map()
{
    QStringList result;
    for (auto key : this->mask_map_.keys()) {
        auto value = this->mask_map_.value(key);
        auto item = QString("%1:%2").arg(QString::number(key)).arg(value);
        result.append(item);
    }
    return result.join("/");
}

//void aos::BitBlockEnum::init_anymatch()
//{
//    this->anymatch_ = new aos::BitmaskAnyMatch(this);
//    this->mask_map_.clear();
//}

//aos::BitmaskAnyMatch *aos::BitBlockEnum::anymatch() const
//{
//    return anymatch_;
//}

bool aos::BitBlockEnum::use_any_match() const
{
    return use_any_match_;
}

void aos::BitBlockEnum::set_use_any_match(bool use_any_match)
{
    use_any_match_ = use_any_match;
    if (use_any_match) {
        // if use any match, clear current mask map
        this->mask_map_.clear();
    }
}

QString aos::BitBlockEnum::anymatch_note() const
{
    return anymatch_note_;
}

void aos::BitBlockEnum::set_anymatch_note(const QString &anymatch_note)
{
    anymatch_note_ = anymatch_note;
}

int aos::BitBlockEnum::default_match() const
{
    return default_match_;
}

void aos::BitBlockEnum::set_default_match(int default_match)
{
    default_match_ = default_match;
}

QMap<int, QString> aos::BitBlockEnum::mask_map() const
{
    return mask_map_;
}

QByteArray aos::BitBlockEnum::bitmask() const
{
    return bitmask_;
}

QList<int> aos::BitBlockEnum::mask_matches()
{
    return this->mask_map_.keys();
}

QString aos::BitBlockEnum::mask_or_empty(int match)
{
    if (this->mask_map_.contains(match)) {
        return this->mask_map_.value(match);
    } else {
        return aos::EMPTY_STR;
    }
}

void aos::BitBlockEnum::set_mask(int match, QString match_note)
{
    if (this->mask_map_.contains(match)) {
        this->mask_map_[match] = match_note;
    }
}

void aos::ByteEnumSet::from_json(QJsonObject jo)
{
    this->name_ = jo[aos::FRAMA_ENUMS_NAME].toString().toUtf8();
    this->note_ = jo[aos::FRAMA_ENUMS_NOTE].toString();
    this->width_ = jo[aos::FRAMA_ENUMS_WIDTH].toInt();
    this->by_bits_ = jo[aos::FRAMA_ENUMS_BY_BITS].toBool();
    if (jo.contains(aos::FRAMA_ENUMS_DEFAULT)) {
        this->byte_enum_by_default_ = QByteArray::fromHex(jo[aos::FRAMA_ENUMS_DEFAULT].toString().toUtf8());
    } else if (jo.contains(aos::FRAMA_ENUMS_BY_DEFAULT)) {
        this->byte_enum_by_default_ = QByteArray::fromHex(jo[aos::FRAMA_ENUMS_BY_DEFAULT].toString().toUtf8());
    }

    if (!this->by_bits_) {
        // 一般枚举都是整字节枚举
        QJsonArray enums_array = jo[aos::FRAMA_ENUMS_BYTES].toArray();
        for (int iea = 0, nea = enums_array.size(); iea < nea; ++iea) {
            QJsonObject enum_jo = enums_array[iea].toObject();
            aos::ByteEnum* be = new aos::ByteEnum(enum_jo, this, this);
            add_byte_enum(be);
        }
    } else {
        // 一位一位枚举
        QJsonArray enums_array = jo[aos::FRAMA_ENUMS_BITS].toArray();
        for (int iea = 0, nea = enums_array.size(); iea < nea; ++iea) {
            QJsonObject enum_jo = enums_array[iea].toObject();
            aos::BitBlockEnum* bbe = new aos::BitBlockEnum(enum_jo, this, this);
            Q_ASSERT(!bit_enums_.contains(bbe->bitmask()));
            add_bit_enum(bbe);
        }
    }
}

void aos::ByteEnumSet::to_json(QJsonObject &jo)
{
    jo[aos::FRAMA_ENUMS_NAME] = QString(this->name());
    jo[aos::FRAMA_ENUMS_WIDTH] = this->width();
    jo[aos::FRAMA_ENUMS_NOTE] = this->note();
    jo[aos::FRAMA_ENUMS_BY_BITS] = this->by_bits();
    jo[aos::FRAMA_ENUMS_BITS] = QJsonArray();
    jo[aos::FRAMA_ENUMS_DEFAULT] = QString(this->byte_enum_by_default_.toHex());
    jo[aos::FRAMA_ENUMS_BY_DEFAULT] = QString(this->byte_enum_by_default_.toHex());
    if (this->by_bits()) {
        QJsonArray qja;
        for (aos::BitBlockEnum* bbe : this->bit_enums_) {
            QJsonObject jo;
            bbe->to_json(jo);
            qja.append(jo);
        }
        jo[aos::FRAMA_ENUMS_BITS] = qja;
    } else {
        QJsonArray qja;
        for (aos::ByteEnum* be : this->byte_enums_) {
            QJsonObject jo;
            be->to_json(jo);
            qja.append(jo);
        }
        jo[aos::FRAMA_ENUMS_BYTES] = qja;
    }
}

QByteArray aos::ByteEnumSet::name() const
{
    return name_;
}

QByteArrayList aos::ByteEnumSet::byte_enum_keys()
{
    return this->byte_enums_.keys();
}

aos::ByteEnum *aos::ByteEnumSet::byte_enum_or_null(const QByteArray &keyedname)
{
    if (this->byte_enums_.contains(keyedname)) {
        return this->byte_enums_.value(keyedname);
    } else {
        return nullptr;
    }
}

QByteArrayList aos::ByteEnumSet::bit_enum_bitmasks()
{
    return this->bit_enums_.keys();
}

QByteArrayList aos::ByteEnumSet::bit_enum_bitmasks_sorted_by_start_bit(QMap<QByteArray, QString> &bitmask_bitspan_notes)
{
    QMap<int, QByteArray> bitmasks_ordered;
    auto bebitmasks = bit_enum_bitmasks();
    for (auto bebitmask : bebitmasks) {
        auto bbe = this->bit_enum_by_bitmask_or_null(bebitmask);
        auto start_index = 0;
        auto bbe_note = bbe->bitspan_note(start_index);
        bitmasks_ordered.insert(start_index, bebitmask);
        bitmask_bitspan_notes.insert(bebitmask, bbe_note);
    }
    return bitmasks_ordered.values();
}

aos::BitBlockEnum *aos::ByteEnumSet::bit_enum_by_bitmask_or_null(const QByteArray &bitmask)
{
    if (this->bit_enums_.contains(bitmask)) {
        return this->bit_enums_.value(bitmask);
    } else {
        return nullptr;
    }
}

int aos::ByteEnumSet::bit_enum_index_by_bitmask(const QByteArray &bitmask)
{
    QByteArrayList bitmasks = this->bit_enums_.keys();
    return bitmasks.indexOf(bitmask);
}

void aos::ByteEnumSet::set_by_bits(bool by_bits)
{
    by_bits_ = by_bits;
}

void aos::ByteEnumSet::add_byte_enum(aos::ByteEnum *be)
{
    if (!this->byte_enums_.contains(be->bytes())) {
        this->byte_enums_.insert(be->bytes(), be);
        if (this->byte_enum_by_default_.trimmed().isEmpty()) {
            this->byte_enum_by_default_ = this->byte_enums_.first()->bytes();
        }
    }
}

void aos::ByteEnumSet::add_bit_enum(aos::BitBlockEnum *bbe)
{
    if (!this->bit_enums_.contains(bbe->bitmask())) {
        this->bit_enums_.insert(bbe->bitmask(), bbe);
    }
}

void aos::ByteEnumSet::delete_byte_enum(const QByteArray &byte_enum_bytes)
{
    if (this->byte_enums_.contains(byte_enum_bytes)) {
        this->byte_enums_.remove(byte_enum_bytes);
        if (this->byte_enums_.size() == 0) {
            this->byte_enum_by_default_.clear();
        }
    }
}

void aos::ByteEnumSet::delete_bit_enum(const QByteArray &bitmask)
{
    if (this->bit_enums_.contains(bitmask)) {
        this->bit_enums_.remove(bitmask);
    }
}

QString aos::ByteEnumSet::explain(const QByteArray &value)
{
    if (!by_bits()) {
        if (this->byte_enum_or_null(value) != nullptr) {
            return this->byte_enum_or_null(value)->display();
        } else {
            return note();
        }
    } else {

        if (value.isEmpty()) {
            return QString(aos::BITMASK_FAILED);
        }

        QByteArrayList bitmasks = this->bit_enum_bitmasks();
        QStringList expls;
        for (QByteArray bitmask : bitmasks) {
            // extract integer value from whole byte value
            int r = aos::AosKernelCommon::bitmask_extract(bitmask, value);
            auto bbe = this->bit_enum_by_bitmask_or_null(bitmask);
            QString expl;
            if (bbe->use_any_match()) {
                expl = QString("%1%2").arg(bbe->anymatch_note()).arg(r);
            } else {
                expl = bbe->mask_or_empty(r);
            }
            if (!expl.trimmed().isEmpty()) {
                expls.append(expl);
            }
        }
        return expls.join("\n");
    }
}

aos::FrameDef *aos::ByteEnumSet::frame_def() const
{
    return frame_def_;
}

QByteArray aos::ByteEnumSet::byte_enum_by_default() const
{
    return byte_enum_by_default_;
}

void aos::ByteEnumSet::set_byte_enum_by_default(const QByteArray &byte_enum_by_default)
{
    byte_enum_by_default_ = byte_enum_by_default;
}

QByteArray aos::ByteEnumSet::get_byte_enum_by_default_or_1st_enum()
{
    if (by_bits()) {
        QByteArray bytes(this->width(), 0);
        auto bitmasks = this->bit_enum_bitmasks();
        for (auto bitmask : bitmasks) {
            auto bbe = this->bit_enum_by_bitmask_or_null(bitmask);
            auto dfltmtch = bbe->default_match();
            QByteArray badfltmtch = aos::AosKernelCommon::to_bytearray(dfltmtch, bitmask.size());
            bytes = aos::AosKernelCommon::bitmask_load(bytes, bitmask, badfltmtch);
        }
        return bytes;
    } else {
        QByteArray dflt = this->byte_enum_by_default();
        if (!dflt.isEmpty()) {
            return dflt;
        } else {
            return this->byte_enum_keys().first();
        }
    }
}

QMap<QByteArray, QString> aos::ByteEnumSet::build_selections()
{
    // data --> display
    QMap<QByteArray, QString> result;
    auto bes = this;
    QByteArrayList beks = bes->byte_enum_keys();
    for (QByteArray bek : beks) {
        aos::ByteEnum* be = bes->byte_enum_or_null(bek);
        QString indicator(be->note());
        QString bytes(be->bytes().toHex(aos::HEX_SEPARATOR));
        QByteArray be_default = bes->get_byte_enum_by_default_or_1st_enum();
        QString default_mark = "";
        if (be_default == bytes) {
            default_mark = tr("[Default]");
        }
        result.insert(be->bytes(), indicator + "(" + bytes + ")" + default_mark);
    }
    return result;
}

//bool aos::ByteEnumSet::is_marked_as_byte_key_unused(QByteArray byte_key)
//{
//    // 位枚举一定不能作为msgkey的枚举条件
//    if (this->by_bits()) return false;
//    // 报文定义没有定义好一定不包含msgkey枚举条件
//    if (this->frame_def() == nullptr) return false;
//    // 提取所有已使用的条件字节枚举对象指针列表
//    auto condition_enums = this->frame_def()->condition_byte_enums_not_by_bit();
//    auto conditions = condition_enums.keys(this);
//    // 提取当前枚举集的键集合，并断言大小等于1
//    if (conditions.size() != 1) return false; // has the only byte enum set match
//    // 提取当前枚举集的键参数
//    auto conditioned_param = conditions.at(0);
//    //
//    return !conditioned_param.isEmpty() && !this->frame_def()->has_match_conditioned_payloaded(conditions.at(0), byte_key);
//}

void aos::ByteEnumSet::auto_generate_all_1_bit_enums()
{
    if (this->by_bits()) {
        if (this->width() <= 4) {
            QByteArray ba;
            auto nbm = width() * 8;
            for (auto ibm = 0 ; ibm < nbm; ++ibm) {
                int number = 0;
                number |= 1UL << ibm; // each time shift left 1 bit
                auto bitmask = aos::AosKernelCommon::to_bytearray(number, width());
                auto bit_block_enum = new aos::BitBlockEnum(this->note(),
                                                            bitmask,
                                                            2, // 1 bit possibly 0,1 (size 2)
                                                            this,
                                                            this);
                this->add_bit_enum(bit_block_enum);
            }
        } else {
            THROW_EXCEPTION_INFO(tr("1bit enum auto-generation only supports width not greater than 4."))
        }
    }
}

//bool aos::ByteEnumSet::is_used_as_msgkey_part()
//{
//    if (this->by_bits()) {
//        // bit enum is unable to used as msgkey part
//        return false;
//    } else {
//        auto condition_enums = this->frame_def()->condition_byte_enums_not_by_bit();
//        auto conditions = condition_enums.keys(this);
//        // 提取当前枚举集的键集合，并断言大小等于1
//        if (conditions.size() != 1) return false; // has the only byte enum set match
//        return !conditions.isEmpty();
//    }
//}

void aos::ByteEnumSet::set_width(int width)
{
    width_ = width;
}

void aos::ByteEnumSet::set_note(const QString &note)
{
    note_ = note;
}

void aos::ByteEnumSet::set_name(const QByteArray &name)
{
    name_ = name;
}

QString aos::ByteEnumSet::note() const
{
    return note_;
}

bool aos::ByteEnumSet::by_bits() const
{
    return by_bits_;
}

bool aos::ByteEnumSet::has_byte_enum(const QByteArray &byte_enum)
{
    if (by_bits()) return false;
    else {
        return byte_enums_.contains(byte_enum);
    }
}

int aos::ByteEnumSet::width() const
{
    return width_;
}

//aos::BitmaskAnyMatch::BitmaskAnyMatch(aos::BitBlockEnum *bbe, QObject *parent)
//    : QObject(parent)
//    , bbe_(bbe)
//{

//}

//aos::BitmaskAnyMatch::BitmaskAnyMatch(const aos::BitmaskAnyMatch &bbm, QObject *parent)
//    : QObject(parent)
//    , bbe_(bbm.bbe_)
//{

//}

//aos::BitmaskAnyMatch &aos::BitmaskAnyMatch::operator=(const aos::BitmaskAnyMatch &bbm)
//{
//    this->bbe_ = bbm.bbe_;
//    return *this;
//}

//aos::BitBlockEnum *aos::BitmaskAnyMatch::bbe() const
//{
//    return bbe_;
//}
