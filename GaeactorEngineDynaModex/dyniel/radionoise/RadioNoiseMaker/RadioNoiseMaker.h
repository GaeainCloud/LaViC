#ifndef RADIONOISEMAKER_H
#define RADIONOISEMAKER_H

#include <QObject>
#include <random>
#include <QHash>

namespace radionoise {

struct NoiseParams;
class RadioNoiseMaker : public QObject
{
    Q_OBJECT
public:

    explicit RadioNoiseMaker(QObject* parent);

    virtual ~RadioNoiseMaker();

    void init(const int month, const QString& datafilepath = "./data/radio_noise_data/");

    void make_noise(const int month,
                    int hour_utc,
                    double longitude_in_degree,
                    double latitude_in_degree,
                    double frequency_MHz,
                    double Bandwidth,
                    bool verbose);

    // get noise parameters
    double get_FamT();
    double get_DlT();
    double get_DuT();
    double get_power_each_tick();


private:

    QHash<int, NoiseParams*> noisePs;
//    NoiseParams* noiseP = nullptr;
    int month = 0;
    int hour = 0;
    double dBandwidth = 1e6; // 带宽，单位 Hz

    static std::random_device rd;
    static std::mt19937 generator;
    std::normal_distribution<double> distribution; // 标准正态分布


};

}



#endif // RADIONOISEMAKER_H
