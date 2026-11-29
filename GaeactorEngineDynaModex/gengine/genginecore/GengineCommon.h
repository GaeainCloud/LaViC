#ifndef GENGINECOMMON_H
#define GENGINECOMMON_H

#include "gengine_global.h"
#include <QString>

#include <random>
#include <chrono>
#include <QReadWriteLock>
#include <QHash>

namespace gng {


class GENGINE_EXPORT GengineCommon
{
public:
    GengineCommon();

    static QString generate_signature();
    static QString generate_random_string(const int length);
    static QString generate_random_string_wider(const int length);
    static QString generate_random_string_core(const int length, const QString& possibleCharacters);

    /**
     * @brief reseed_random_engine
     * Under Windows 7, the randomness could not be garanteed, thus reseed another non-repeated integer
     * will improve the randomness
     * @param iseed
     */
    static void reseed_random_engine(uint32_t iseed);
    static qint32 generate_random_positive_integer();
    static quint64 generate_random_positive_uint64();
    static QByteArray generate_random_64bit_id();
    static QByteArray uint64_to_bytearray(uint64_t id);
    static uint64_t bytearray_to_uint64(const QByteArray& by);
    static bool generate_random_bool();


    static bool has_random_positive_uint64(const quint64 &random_id);
    static void init_random_positive_uint64(uint64_t random_id);

private:

    static int SIGNATURE_WIDTH;
    static std::default_random_engine rd_generator_;


    static QReadWriteLock random_uint64_contents_mutex;
    static QHash<quint64, bool> random_uint64_contents_;

};

}


#endif // GENGINECOMMON_H
