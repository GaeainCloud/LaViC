#include "freqdist_prng_lcg.h"
#include <functional>

freqdist_prng_lcg::freqdist_prng_lcg(QObject *parent)
    : frqdst::FreqDistBase(parent)
{
    load_config_from_json(this->native_plugin_name_);
}

freqdist_prng_lcg::~freqdist_prng_lcg()
{
}

frqdst::FreqDistBase *freqdist_prng_lcg::create_plugin(QObject *parent)
{
    freqdist_prng_lcg* t(new freqdist_prng_lcg(parent));
    return t;
}

int freqdist_prng_lcg::get_freqdist_index(const QString &seedcode, const qint64 &timecode)
{
    // 使用当前时间作为种子
    // 生成下一个伪随机数
    auto next_random = [this](const int& seed0) {
        auto a = 0;
        auto c = 0;
        auto m = 0;
        get("a", a).get("c", c).get("m", m);
        if (m <= 0) {
            m = 2147483647;
        }
        return (a * seed0 + c) % m;
    };

    auto m = 0;
    get("m", m);
    if (m <= 0) {
        m = 2147483647;
    }
    std::hash<std::string> hasher;
    std::size_t hash_value = static_cast<int>(hasher(seedcode.toStdString()));
    int hashed_coded_value = static_cast<int>(hash_value % m);

    // 再次生成伪随机数
    auto rn = next_random(hashed_coded_value);
    rn = rn ^ timecode;
    rn = next_random(rn);
    return rn;
}


