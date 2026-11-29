#include "RadioNoiseService.h"
#include "RadioNoiseMaker/RadioNoiseMaker.h"
#include <QDateTime>

namespace radionoise {

RadioNoiseMaker* RadioNoiseService::rnmkr_ = new RadioNoiseMaker(nullptr);

RadioNoiseService &RadioNoiseService::instance()
{
    static RadioNoiseService inst;
    return inst;
}

double RadioNoiseService::get_radio_noise_power(int month,
                                                int hour,
                                                double longitude,
                                                double latitude,
                                                double freq_MHz,
                                                double bandwidth)
{
//    static std::random_device rd;
//    static std::mt19937 gen(rd());
//    static std::uniform_real_distribution<double> reference(0.0, 1.0);
//    auto remap = [](double min, double max) {
//        return min + reference(gen) * (max - min);
//    };
    if (month < 0) {
        month = 0;
    }
    if (month > 11) {
        month = 11;
    }
    if (hour < 0) {
        hour = 0;
    }
    if (hour > 23) {
        hour = 23;
    }
    if (longitude < -180.0) {
        longitude = -179.9999999;
    }
    if (longitude > 180.0) {
        longitude = 179.9999999;
    }
    if (latitude < -90.0) {
        latitude = -89.9999999;
    }
    if (latitude > 90.0) {
        latitude = 89.9999999;
    }
    if (freq_MHz < 1.0) {
        freq_MHz = 1.0;
    }
    if (freq_MHz > 150.0) {
        freq_MHz = 150.0;
    }
    if (bandwidth < 100.0) {
        bandwidth = 100.0;
    }
    if (bandwidth > 1E9) {
        bandwidth = 1E9;
    }
    rnmkr_->make_noise(month,
                       hour,
                       longitude,
                       latitude,
                       freq_MHz,
                       bandwidth,
                       false);

    return rnmkr_->get_power_each_tick();

}

double RadioNoiseService::get_radio_noise_power(double longitude, double latitude, double freq_MHz, double bandwidth)
{
    // get current month by int
    // use QDateTime::currentDateTime().month() to get current month
    auto month = QDateTime::currentDateTime().date().month();
    // get current hour by int
    // use QDateTime::currentDateTime().hour() to get current hour
    auto hour = QDateTime::currentDateTime().time().hour();
    // compute the radio noise power
    return get_radio_noise_power(month, hour, longitude, latitude, freq_MHz, bandwidth);
}

}
