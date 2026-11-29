#ifndef RADIONOISESERVICE_H
#define RADIONOISESERVICE_H

#include "radionoise_export_globals.h"
#include <atomic>

namespace radionoise {

class RadioNoiseMaker;
class RADIONOISE_EXPORT RadioNoiseService
{
public:

    static RadioNoiseService& instance();

    /**
     * @brief get_radio_noise_power
     * 根据采样参数不同得到不同的功率值
     * @param month 采样月份
     * @param hour 采样时间小时
     * @param longitude 经度
     * @param latitude 纬度
     * @param freq_MHz 载波频率
     * @param bandwidth 带宽频率
     * @return
     */
    static double get_radio_noise_power(int month,
                                        int hour,
                                        double longitude,
                                        double latitude,
                                        double freq_MHz,
                                        double bandwidth);

    /**
     * @brief get_radio_noise_power
     * 根据采样参数不同得到不同的功率值
     * @param longitude 经度
     * @param latitude 纬度
     * @param freq_MHz 载波频率
     * @param bandwidth 带宽频率
     * @return
     */
    static double get_radio_noise_power(double longitude,
                                        double latitude,
                                        double freq_MHz,
                                        double bandwidth);

private:

    RadioNoiseService()= default;
    ~RadioNoiseService()= default;
    RadioNoiseService(const RadioNoiseService&)= delete;
    RadioNoiseService& operator=(const RadioNoiseService&)= delete;

private:

    std::atomic_bool initialized_;
    static RadioNoiseMaker* rnmkr_;

};

}



#endif // RADIONOISESERVICE_H
