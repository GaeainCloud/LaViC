#include "freqdist_lsfr.h"
#include <functional>

freqdist_lsfr::freqdist_lsfr(QObject *parent)
    : frqdst::FreqDistBase(parent)
{
    load_config_from_json(this->native_plugin_name_);
}

freqdist_lsfr::~freqdist_lsfr()
{
}

frqdst::FreqDistBase *freqdist_lsfr::create_plugin(QObject *parent)
{
    freqdist_lsfr* t(new freqdist_lsfr(parent));
    return t;
}

int freqdist_lsfr::get_freqdist_index(const QString &seedcode, const qint64 &timecode)
{
    const int32_t TAPS[] = {0x00000001, 0x00000002, 0x00000004, 0x00000008}; // 反馈点
    const size_t TAPS_COUNT = sizeof(TAPS) / sizeof(TAPS[0]); // 反馈点的数量

    // LFSR函数，生成下一个伪随机数
    auto next_random = [&TAPS, &TAPS_COUNT](int32_t current) {
        bool feedback = false;
        for (size_t i = 0; i < TAPS_COUNT; ++i) {
            feedback ^= (current & TAPS[i]) != 0;
        }
        return (current << 1) | feedback;
    };

    auto m = 2147483647;
    std::hash<std::string> hasher;
    std::size_t hash_value = static_cast<int>(hasher(seedcode.toStdString()));
    int hashed_coded_value = static_cast<int>(hash_value % m);

    // 再次生成伪随机数
    auto rn = next_random(hashed_coded_value);
    rn = rn ^ timecode;
    rn = next_random(rn);
    return rn;
}


