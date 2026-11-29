#include "GengineCommon.h"

std::default_random_engine gng::GengineCommon::rd_generator_(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::system_clock::now().time_since_epoch()).count());
int gng::GengineCommon::SIGNATURE_WIDTH = 10;
namespace gng {

QReadWriteLock GengineCommon::random_uint64_contents_mutex;
QHash<quint64, bool> GengineCommon::random_uint64_contents_;


GengineCommon::GengineCommon()
{
}

QString GengineCommon::generate_signature()
{
    return generate_random_string(SIGNATURE_WIDTH);
}

QString GengineCommon::generate_random_string(const int length)
{
    // 36 characters
    return generate_random_string_core(length, "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789");
}

QString GengineCommon::generate_random_string_wider(const int length)
{
    return generate_random_string_core(length, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789");
}

QString GengineCommon::generate_random_string_core(const int length, const QString &possibleCharacters)
{
    QString randomString;
    for(int i=0; i<length; ++i)
    {
        auto random = generate_random_positive_integer();
        auto index =  random % possibleCharacters.length();
        QChar nextChar = possibleCharacters.at(index);
        randomString.append(nextChar);
    }
    return randomString;
}

void GengineCommon::reseed_random_engine(uint32_t iseed)
{
    rd_generator_.seed(iseed);
}

qint32 GengineCommon::generate_random_positive_integer()
{
    std::uniform_int_distribution<qint32> u(0, INT32_MAX);
    return u(rd_generator_);
}

quint64 GengineCommon::generate_random_positive_uint64()
{
#if 1
    //////////////////////////////////////////////////////////
    auto get_generate_random_64bit_id=[]()->quint64{
        const auto data = generate_random_64bit_id();
        quint64 result = 0;
        memcpy(&result, data.data(), data.size());
        return std::move(result);
    };
    //////////////////////////////////////////////////////////
    quint64 context_script_id_ = 0;
    do
    {
        context_script_id_ = get_generate_random_64bit_id();
    }while(gng::GengineCommon::has_random_positive_uint64(context_script_id_));
    //////////////////////////////////////////////////////////
    gng::GengineCommon::init_random_positive_uint64(context_script_id_);
    return context_script_id_;
#else
    //////////////////////////////////////////////////////////
    static std::atomic<quint64> context_script_id_ = 0;
    context_script_id_++;
    return context_script_id_;
#endif
}

QByteArray GengineCommon::generate_random_64bit_id()
{
    const static QByteArray candidates = "0123456789abcdef";
    const quint32 nbits = 16;
    static std::uniform_int_distribution<quint32> u(0, nbits - 1); // uniform generation for index [0-15]
    static QByteArray buffer(nbits, 'f'); // 4bits each, 16x4bits = 64bits
    quint32 index = 0;
    for (auto j = 0; j < nbits; ++j) {
        index = u(rd_generator_); // index within 0-15
        memcpy(buffer.data() + j, candidates.data() + index, 1);
    }
    QByteArray data = QByteArray::fromHex(buffer);
    return data;
}

QByteArray GengineCommon::uint64_to_bytearray(uint64_t id)
{
    const quint32 nbits = 16;
    QByteArray by(nbits, 'f');
    memcpy(by.data(), &id, sizeof(id));
    return by;
}

uint64_t GengineCommon::bytearray_to_uint64(const QByteArray& by)
{
    quint64 result = 0;
    memcpy(&result, by.data(), by.size());
    return result;
}

bool GengineCommon::generate_random_bool()
{
    std::uniform_int_distribution<quint16> u(0, 1);
    return static_cast<bool>(u(rd_generator_));
}

bool GengineCommon::has_random_positive_uint64(const quint64& random_id)
{
    QReadLocker locker(&random_uint64_contents_mutex);
    return random_uint64_contents_.contains(random_id);
}

void GengineCommon::init_random_positive_uint64(uint64_t random_id)
{
    QWriteLocker locker(&random_uint64_contents_mutex);
    random_uint64_contents_.insert(random_id, true);
}

}
