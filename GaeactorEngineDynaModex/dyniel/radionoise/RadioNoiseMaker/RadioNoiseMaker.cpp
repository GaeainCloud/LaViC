#include "RadioNoiseMaker.h"
#include "Noise.h"
#include "NoiseMemory.h"
#include "common.h"

namespace radionoise {

std::random_device RadioNoiseMaker::rd;
std::mt19937 RadioNoiseMaker::generator(RadioNoiseMaker::rd());

RadioNoiseMaker::RadioNoiseMaker(QObject *parent)
    : QObject(parent)
{

}

RadioNoiseMaker::~RadioNoiseMaker()
{
    qDeleteAll(this->noisePs);
    this->noisePs.clear();
}

void RadioNoiseMaker::init(const int month, const QString& dataFilePath)
{
    this->month = month;
    if (this->noisePs.contains(month)) {
        return;
    }
    auto noiseP = new NoiseParams();
    auto alloc_ok = AllocateNoiseMemory(noiseP);
    if (RTN_ALLOCATEP372OK != alloc_ok) {
        printf("AllocateNoiseMemory() Run Failed!\n");
    }
    auto read_ok = ReadFamDud(
        noiseP,
        dataFilePath.toStdString().c_str(),
        month
        );
    if (RTN_READFAMDUDOK != read_ok) {
        printf("ReadFamDud() Run Failed!\n");
    } else {
        this->noisePs.insert(month, noiseP);
    }
}

void RadioNoiseMaker::make_noise(const int month,
                                 int hour_utc,
                                 double longitude_in_degree,
                                 double latitude_in_degree,
                                 double frequency_MHz,
                                 double Bandwidth,
                                 bool verbose)
{
    if (frequency_MHz > 150.0) {
        // 频率过高会导致大气噪声水平差值带来溢出值此时需要限制载波带宽
        frequency_MHz = 150.0;
    }
    init(month);
    auto noiseP = this->noisePs.value(month);
    Noise(
        noiseP,
        hour_utc,
        longitude_in_degree * D2R,
        latitude_in_degree * D2R,
        frequency_MHz
        );

    this->hour = hour_utc;

    // 将 dB 值转换为线性比例的功率值
    dBandwidth = Bandwidth;

    // 根据FamT, DuT, DlT计算对数正态分布的标准偏差
    auto CalculateSigma = [](double FamT_db, double DuT_db, double DlT_db) {
        // 将dB值转换为线性比例的功率值
        double FamT = std::pow(10.0, (FamT_db / 10.0));
        double DuT = std::pow(10.0, (DuT_db / 10.0));
        double DlT = std::pow(10.0, (DlT_db / 10.0));
        double DmT = (DuT + DlT) * 0.5;
        // 计算对数正态分布的标准偏差
        return std::log(DmT / FamT);
    };

    auto sigma = CalculateSigma(noiseP->FamT, noiseP->DuT, noiseP->DlT);
    distribution = std::normal_distribution<double>(0.0, fabs(sigma));

    if (verbose) {
        const char* monthnames[] = {
            "JANUARY ",
            "FEBRUARY",
            "MARCH",
            "APRIL",
            "MAY",
            "JUNE",
            "JULY",
            "AUGUST",
            "SEPTEMBER",
            "OCTOBER",
            "NOVEMBER",
            "DECEMBER"
        };



        printf("**********************************************************\n");
        printf("\tITU-R Study Group 3: Radiowave Propagation\n");
        printf("**********************************************************\n");
        printf("**********************************************************\n");
        printf("\n");
        printf("\t%s : %d (UTC) (1 to 24)\n", monthnames[month], hour + 1);
        printf("\t%5.4f (lon deg) %5.4f (lat deg)\n", longitude_in_degree, latitude_in_degree);
        printf("\t%5.3f (MHz)\n", frequency_MHz);
        printf("\n");
        printf("\t[FaA]  Noise Component (Atmospheric): %5.3f\n", noiseP->FaA);
        printf("\t[DuA]  Upper Decile    (Atmospheric): %5.3f\n", noiseP->DuA);
        printf("\t[DlA]  Lower Decile    (Atmospheric): %5.3f\n", noiseP->DlA);
        printf("\t[FaM]  Noise Component    (Man-Made): %5.3f\n", noiseP->FaM);
        printf("\t[DuM]  Upper Decile       (Man-Made): %5.3f\n", noiseP->DuM);
        printf("\t[DlM]  Lower Decile       (Man-Made): %5.3f\n", noiseP->DlM);
        printf("\t[FaG]  Noise Component    (Galactic): %5.3f\n", noiseP->FaG);
        printf("\t[DuG]  Upper Decile       (Galactic): %5.3f\n", noiseP->DuG);
        printf("\t[DlG]  Lower Decile       (Galactic): %5.3f\n", noiseP->DlG);
        printf("\t[FamT] Noise                 (Total): %5.3f\n", noiseP->FamT);
        printf("\t[DuT]  Upper Decile          (Total): %5.3f\n", noiseP->DuT);
        printf("\t[DlT]  Lower Decile          (Total): %5.3f\n", noiseP->DlT);
        printf("\n");
        printf("**********************************************************\n");
    }

}

double RadioNoiseMaker::get_power_each_tick()
{

    auto get_power_each_tick_core = [this](){
        // 生成对数正态分布的随机噪声因子
        double noiseFactor = distribution(generator);

        // 常数定义
        const double k = 1.38e-23; // 玻尔兹曼常数，单位 J/K
        const double T0 = 290; // 参考温度，单位 K

        // 计算噪声功率，单位为W
        auto noiseP = this->noisePs.value(this->month);
        double noisePower = k * T0 * dBandwidth * std::pow(noiseP->FamT * std::exp(noiseFactor), 2);
        return noisePower;
    };

    const auto lowest_noise_power = 1E-5;
    auto noisePower = get_power_each_tick_core();
    auto max_n_tries = 5;
    for (auto i = 0; i < max_n_tries; ++i) {
        if (noisePower > lowest_noise_power) {
            noisePower = get_power_each_tick_core();
        } else {
            break;
        }
    }
    if (noisePower > lowest_noise_power) {
        noisePower = 1E-15;
    }


    return noisePower;
}



}


