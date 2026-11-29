#include "gaingraph_surface_array.h"
#include "PropagatorFactory.h"
#include <functional>

gaingraph_surface_array::gaingraph_surface_array(QObject *parent)
    : ggph::GainGraphBase(parent)
{
    load_config_from_json(this->native_plugin_name_);
}

gaingraph_surface_array::~gaingraph_surface_array()
{
}

ggph::GainGraphBase *gaingraph_surface_array::create_plugin(QObject *parent)
{
    gaingraph_surface_array* t(new gaingraph_surface_array(parent));
    return t;
}

void gaingraph_surface_array::initialize()
{
    ggph::GainGraphBase::initialize();

    auto M = 16;
    auto N = 16;
    get("M", M, 16).get("N", N, 16);

    p = arma::mat(3, M*N);
    double fd = 1000000.0;
    get("FreqDesign", fd, 1000000.0);
    if (fd < 150000) {
        fd = 150000;
    }

    const double c = 300000000;
    const double lambda = c / fd;
    const double d = 0.5 * lambda;

    // array unit positions
    auto ki = 0;
    for (int iii = 0; iii < N; iii++)
    {
        for (int jjj = 0; jjj < M; jjj++)
        {
            p(0, ki) = iii * d;
            p(1, ki) = jjj * d;
            p(2, ki) = 0;
            ki++;
        }
    }


}

double gaingraph_surface_array::get_gain_in_db_by_pitch_and_azimuth_in_degrees(double freqHz,
                                                                               double pitch0,
                                                                               double azimuth0,
                                                                               double pitchx,
                                                                               double azimuthx) {

    auto dpitch = fabs(pitchx - pitch0);
    auto dazimuth = azimuthx - azimuth0;
    if (dazimuth < 0) {
        dazimuth = 360.0 + dazimuth;
    }

    //k0=-2*pi/lambda*[sin(phi0*pi/180)*cos(theta0*pi/180),sin(phi0*pi/180)*sin(theta0*pi/180),cos(phi0*pi/180)].';
    //w0=exp(1i*k0.'*p);

    auto lambda = 300000000.0 / freqHz;

    auto k0 = arma::vec( {-2 * arma::datum::pi / lambda * std::sin(pitch0 * arma::datum::pi / 180) * std::cos(azimuth0 * arma::datum::pi / 180),
                          -2 * arma::datum::pi / lambda * std::sin(pitch0 * arma::datum::pi / 180) * std::sin(azimuth0 * arma::datum::pi / 180),
                          -2 * arma::datum::pi / lambda * std::cos(pitch0 * arma::datum::pi / 180)});
    arma::cx_rowvec w0 = arma::exp(arma::cx_double(0, 1) * k0.t() * p);

    auto compute_subgain = [this, &lambda, &w0](double pitch, double azimuth){
        auto k = arma::vec( {-2 * arma::datum::pi / lambda * std::sin(pitch * arma::datum::pi / 180) * std::cos(azimuth * arma::datum::pi / 180),
                             -2 * arma::datum::pi / lambda * std::sin(pitch * arma::datum::pi / 180) * std::sin(azimuth * arma::datum::pi / 180),
                             -2 * arma::datum::pi / lambda * std::cos(pitch * arma::datum::pi / 180)});
        arma::cx_rowvec v = arma::exp(arma::cx_double(0, 1) * k.t() * p);
        arma::cx_mat bmtx = w0 * v.t();
        double b00 = static_cast<double>(std::abs(bmtx(0, 0)));
        return b00;
    };

    // 峰值增益
    auto peak_gain   = compute_subgain(0, 0);
    // 采样增益
    auto sample_gain = compute_subgain(dpitch, dazimuth);

    // 20*log10(abs(b)/max(max(abs(b))));
    if (peak_gain < 1E-30) {
        peak_gain = 1E-30;
    }
    auto divide = sample_gain / peak_gain;
    if (divide <= 1E-30) {
        divide = 1E-30;
    }
    return 20.0 * std::log10(divide);

}

double gaingraph_surface_array::get_signal_border_range(double freqHz, double Pt, double SNRmin, double PnRef, int ippgt)
{

    auto ppgtmdl = ppgt::PropagatorFactory::build_propagator_by_plugin_index(ippgt);
    if (!ppgtmdl) {
        ppgtmdl = ppgt::PropagatorFactory::build_propagator_by_plugin_index(0);
    }

    auto default_loss_in_db = [](double freq, double Rkm){
        // freq Hz to MHz
        auto f = freq / 1E6;
        // Lbf = 32.45 + 20 * log10(f) + 20 * log10(distkm); in dB
        auto Lbf = 32.45 + 20 * std::log10(f) + 20 * std::log10(Rkm);
        return Lbf;
    };

    auto ppgtmdl_ok = false;

    auto calc_loss_ratio = [&ppgtmdl_ok, &ppgtmdl, &freqHz, &default_loss_in_db](double R){
        // default loss ratio
        if (ppgtmdl) {
            ppgtmdl_ok = true;
            ppgtmdl->setFrequency(freqHz);
            ppgtmdl->setRCS(1.0);
            auto loss_in_dbm = ppgtmdl->get_loss_in_dB(R / 1000.0) - 50.0;
            return loss_in_dbm;
        } else {
            return default_loss_in_db(freqHz, R / 1000.0);
        }
    };

    auto Gthe = get_gain_in_db_by_pitch_and_azimuth_in_degrees(freqHz, 0, 0, 0, 0);

    //    std::function<double(double)> calc_residual;

    auto calc_residual = [&freqHz,
                          &SNRmin,
                          &PnRef,
                          &Pt,
                          &Gthe,
                          &calc_loss_ratio](double R){
        auto PrPnMin = std::pow(10.0, SNRmin / 10.0);
        if (PnRef < 1E-30) {
            PnRef = 1E-15;
        }
        // Pt to dbmW
        auto ptdbm = 10.0 * std::log10(Pt * 1e3);
        auto loss_in_dbm = calc_loss_ratio(R);
        auto prdbm = ptdbm - loss_in_dbm;
        auto prmW = std::pow(10.0, prdbm / 10.0);
        auto prW = prmW * 1e-3;
        auto lambda = arma::datum::c_0 / freqHz;
        auto lambda2 = lambda * lambda;
        auto ptgain = std::pow(10.0, -fabs(Gthe / 10.0)) * 20.0;
        auto pi4 = 4.0 * arma::datum::pi;
        auto prG = 1000;
        return R * R - prW / PnRef * ptgain / pi4 / pi4 * lambda2 / PrPnMin * prG;
    };

    auto iter = 0;
    auto iter_max = 100;

    auto R = 100000.0;
    // Newton-Raphson method
    while (iter < iter_max) {
        auto residual = calc_residual(R);
        if (fabs(residual) < 1.0) {
            break;
        }
        auto dR = 0.1;
        auto residual1 = calc_residual(R + dR);
        auto dresidual = (residual1 - residual) / dR;
        R = R - residual / dresidual;
        iter++;
    }
    if (iter >= iter_max) {
        std::cout << "Exceed Max. Iter. @gaingraph_surface_array " << std::endl;
    }

    return R;

}

