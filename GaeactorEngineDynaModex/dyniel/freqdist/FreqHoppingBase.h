#ifndef FreqHoppingBase_H
#define FreqHoppingBase_H

#include <QObject>
#include <armadillo>
#include <QMutex>
#include "freqdist_export_globals.h"
#include <QHash>
#include <QJsonObject>
#include <QJsonArray>

namespace frqdst {

enum FreqSpectrumIndex {
    FSI_FREQUENCY = 0,
    FSI_BANDWDLOW = 1,
    FSI_BANDWDHGH = 2
};

enum PulseDescriptionWordIndex {

    PDWI_RP  = 0,
    PDWI_DOA = 1,
    PDWI_TOA = 2,
    PDWI_PW  = 3,
    PDWI_PA  = 4

};
//                 载频    频带下限，频带上限
//                 RF,     bwlow, bwhigh
typedef std::tuple<double, double, double> FreqSpectrum;

struct PulseDescriptionWord {

    QString pdwid;

    double RF; // 载频
    double DOA; // 到达角
    double TOA; // 到达时间
    double PW; // 脉冲宽度
    double PA; // 脉冲幅值

    double bLon; // 经度
    double bLat; // 纬度

};

class FreqDistBase;
class FREQDIST_EXPORT FreqHoppingBase : public QObject
{
    Q_OBJECT
public:
    explicit FreqHoppingBase(QObject *parent = nullptr);
    virtual ~FreqHoppingBase();

    virtual void initialize();

    virtual quint8 plugin_index();

    /**
     * @brief reseed_prng_seedcode
     * 可以通信的双方在验证频点之前，首先保证具有一致的seedcode值
     * @param seedcode
     */
    void reseed_prng_seedcode(const QString& seedcode);

    /**
     * @brief check_freqA_in_freqB
     * @param frqA
     * 频率A的中心频点在频率B中
     * @param frqB
     * @return
     */
    static bool check_freqA_in_freqB(const FreqSpectrum& frqA, const FreqSpectrum& frqB);

    /**
     * @brief probe_frequency
     * @param timecode
     * @return center freq point/freq point bandwidth
     *
     * 己方人员，获知seedcode(通常是iffcode)和当前时间后
     * 可以实现通信的收发双方，会具备同样的iffcode，这样在给定的时间timecode下，会得到非常接近的
     * <中心频率/带宽下限/带宽上限>数据对，进而可以确定收发双方可以建立通信
     */
    virtual FreqSpectrum probe_frequency(const qint64& timecode) = 0;

    /**
     * @brief probe_pulse_description_word
     * @param alon，源经度，°
     * @param alat，源纬度，°
     * @param blon，收经度，°
     * @param blat，收纬度，°
     * @param pulse_ampl，脉冲幅值，V, 脉冲峰值有赖于外部的功率和增益环境，所以要从外部输入进来设定
     * @param timecode
     * @return 反馈的频率载波RF，是通过调用probe_frequency计算的，会作为反馈信息的第一个数据呈现
     */
    virtual void probe_pulse_description_word(double alon,
                                              double alat,
                                              double blon,
                                              double blat,
                                              double pulse_ampl,
                                              double doa,
                                              const qint64& timecode,
                                              PulseDescriptionWord& PDW);


protected:

    QString prng_seedcode();

    /**
     * @brief freqdist_or_null
     * 获取频率分布发生器，发生器只能被派生类获得实例
     * @return
     */
    FreqDistBase *freqdist_or_null() const;

protected:

    void load_config_from_json(const QString& plugin_name);


    // freqdist model parameter updates
    FreqHoppingBase& update(const QString& varname, const QString& value);
    FreqHoppingBase& update(const QString& varname, int value);
    FreqHoppingBase& update(const QString& varname, double value);
    FreqHoppingBase& update(const QString& varname, const arma::ivec& ivalues);
    FreqHoppingBase& update(const QString& varname, const arma::vec& values);

    // freqdist model parameter updates
    FreqHoppingBase& get(const QString& varname, QString& value, const QString& defaultValue = "");
    FreqHoppingBase& get(const QString& varname, int& value, const int defaultValue = 0);
    FreqHoppingBase& get(const QString& varname, double& value, const double defaultValue = 0.0);
    FreqHoppingBase& get(const QString& varname, arma::ivec& ivalues, const arma::ivec& defaultValue = {});
    FreqHoppingBase& get(const QString& varname, arma::vec& values, const arma::vec& defaultValue = {});

private:

    // freqdist model parameters
    QHash<QString, QString> string_map_;
    QHash<QString, int> int_map_;
    QHash<QString, double> double_map_;
    QHash<QString, arma::ivec> ivec_map_;
    QHash<QString, arma::vec> vec_map_;

protected:

    quint8 plugin_index_core();

private:

    quint8 plugin_index_ = 255;

private:

    /**
     * @brief freqdist_
     * 频率分布发生器
     */
    FreqDistBase* freqdist_ = nullptr;

    /**
     * @brief prng_seedcode_
     * 伪随机数种子编码，通常是同一方面人员共享IFFCODE后方可具备同样的伪随机数种子码
     */
    QMutex prng_seedcode_mtx_;
    QString prng_seedcode_;


};




}



#endif // FreqDistBase_H
