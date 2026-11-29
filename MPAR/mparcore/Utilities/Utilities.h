#ifndef UTILITIES_H
#define UTILITIES_H

#include <armadillo>
#include "base.h"
#include "window.h"
#include <QByteArray>
#include "mpar_export_globals.h"

namespace mpar {

class MPAR_EXPORT Utilities
{
public:
    Utilities();

    static arma::vec3 vecTovec3(const arma::vec& vec);
    static arma::vec vec3ToVec(const arma::vec3& vec3);
    static arma::vec3 rowvecToVec3(const arma::rowvec& vec);

    /**
     *  function saValue = Saturate(Value,Th)
        %FN_Saturate  门限判决函数
        % 输入参数：
        %   Value       原始输入值
        %   Th          判决门限值
        % 输出参数：
        %   saValue     经过门限判决后的输出值

        if abs(Value) <= Th
                saValue = Value;
        else
            if Value > 0
                saValue = Th;
            else
                saValue = -Th;
            end
        end

        end
    *
    */
    static double Saturate(const double Value, const double Th);

    /**
        %SolveSincFunction    利用二分法求解Sinc函数的取值
        %输入参数：
        %   Value             Sinc函数的结果，即Sa(x)=Value
        %输出参数：
        %   result            通过二分法求解得出的自变量值，即Sa(x)=Value等式对应的x取值
     *
     */
    static double SolveSincFunction(const double Value);

    /**
     * @brief fftshift
     * 重建Matlab函数 fftshift
     * @param x
     * @param dim
     * @return
     */
    static arma::vec fftshift(const arma::vec& x, arma::uword dim = 0);
    static arma::mat fftshift(const arma::mat& x, arma::uword dim = 0);
    static arma::cx_mat fftshift(const arma::cx_mat& x, arma::uword dim = 0);

    /**
     * @brief circshift
     * Sot = circshift(Sot,[0, Npw/2]);
     * @param x
     * @return
     */
    static arma::cx_mat circshift(const arma::cx_mat& X, arma::uvec V);

    /**
     * @brief 
     *  rewrite an awgn function which add a Gaussian White noise data to a signal y by a SNR value, 
     * like y = awgn(y, SNR) will add a Gaussian White Noise signal to y by Signal/Noise Ratio SNR? 
     * generate code in C++ Armadillo to do this.
     * @param y 
     * @param snr 
     * @return arma::vec 
     */
    static arma::cx_vec awgn(const arma::cx_vec& y, const double snr);
    static arma::cx_rowvec awgn(const arma::cx_rowvec& y, const double snr);

    static QByteArray matToByteArray(const arma::mat& matrix);
    static arma::mat byteArrayToMat(const QByteArray& byteArray);

    static QByteArray vecToByteArray(const arma::vec& vec);
    static arma::vec byteArrayToVec(const QByteArray& byteArray);

    /**
     * @brief randn
     * generte a randon number against Normal Distribution
     * @return
     */
    static double randn();

    /**
     * @brief randn
     * generate random vector with each value against Normal Distribution
     * @param n
     * @return
     */
    static arma::vec randn(arma::uword n);
    static arma::rowvec rrandn(arma::uword n);

    /**
     * @brief cx_randn
     * generate random complex vector with each real/image value against Normal Distribution
     * @param n
     * @return
     */
    static arma::cx_vec cx_randn(arma::uword n);
    static arma::cx_rowvec cx_rrandn(arma::uword n);

private:

    static std::default_random_engine rd_generator_;


};

}



#endif // UTILITIES_H
