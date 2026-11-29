#include "Utilities.h"
#include <iostream>
#include <armadillo>
#include <QDataStream>

namespace mpar {

std::default_random_engine Utilities::rd_generator_(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::system_clock::now().time_since_epoch()).count());


Utilities::Utilities()
{

}

arma::vec3 Utilities::vecTovec3(const arma::vec &vec) {
    // Check that the input vector has at least 3 elements
    if (vec.n_elem < 3) {
        // Handle error
    }

    // Initialize a vec3 with the first three elements of vec
    arma::vec3 vec3{vec(0), vec(1), vec(2)};

    return vec3;
}

arma::vec Utilities::vec3ToVec(const arma::vec3 &vec3) {
    // Initialize a vec with the elements of vec3
    arma::vec vec = {vec3(0), vec3(1), vec3(2)};

    return vec;
}

arma::vec3 Utilities::rowvecToVec3(const arma::rowvec &vec)
{
    if (vec.n_elem < 3) {
        // Handle error
    }

    // Initialize a vec3 with the first three elements of vec
    arma::vec3 vec3{vec(0), vec(1), vec(2)};

    return vec3;
}

double Utilities::Saturate(const double Value, const double Th)
{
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
        if (std::abs(Value) <= Th) {
        return Value;
    } else {
        if (Value > 0) {
            return Th;
        } else {
            return -Th;
        }
    }
}

double Utilities::SolveSincFunction(const double Value) { 
    /**
        %SolveSincFunction    利用二分法求解Sinc函数的取值
        %输入参数：
        %   Value             Sinc函数的结果，即Sa(x)=Value
        %输出参数：
        %   result            通过二分法求解得出的自变量值，即Sa(x)=Value等式对应的x取值

        Begin = 0.1;
        End = pi;
        Middle = (Begin + End)/2; % 中值，即为最后的迭代求解值
        eps = 1.0e-9;

        while (End-Begin)/2.0 > eps
            Middle = (Begin + End)/2;
            
            if (sin(Middle)-Value*Middle)*(sin(End)-Value*End) < 0.0
                Begin = Middle;
            else
                End = Middle;
            end
        end

        result = Middle; 
     */
    double Begin = 0.1;
    double End = arma::datum::pi;
    double Middle = (Begin + End) / 2;

    double eps = 1.0e-9;

    while ((End - Begin) / 2.0 > eps) {
        Middle = (Begin + End) / 2;

        if ((std::sin(Middle) - Value * Middle) * (std::sin(End) - Value * End) < 0.0) {
            Begin = Middle;
        } else {
            End = Middle;
        }
    }

    return Middle;
}

arma::vec Utilities::fftshift(const arma::vec &x, arma::uword dim)
{
    /**
        if nargin > 1
            if (~isscalar(dim)) || floor(dim) ~= dim || dim < 1
                error(message('MATLAB:fftshift:DimNotPosInt'))
            end
            x = circshift(x,floor(size(x,dim)/2),dim);
        else
            x = circshift(x,floor(size(x)/2));
        end
     *
     */
    arma::vec xx = x;
    if (dim == 0) {
        xx = arma::shift(xx, std::floor(xx.n_rows / 2));
    } else {
        xx = arma::shift(xx, std::floor(xx.n_cols / 2), dim);
    }

    return xx;
}

arma::mat Utilities::fftshift(const arma::mat &x, arma::uword dim)
{
    /**
        if nargin > 1
            if (~isscalar(dim)) || floor(dim) ~= dim || dim < 1
                error(message('MATLAB:fftshift:DimNotPosInt'))
            end
            x = circshift(x,floor(size(x,dim)/2),dim);
        else
            x = circshift(x,floor(size(x)/2));
        end
     *
     */
    arma::mat xx = x;
    if (dim == 0) {
        xx = arma::shift(xx, std::floor(xx.n_rows / 2));
    } else {
        xx = arma::shift(xx, std::floor(xx.n_cols / 2), dim);
    }

    return xx;
    
}

arma::cx_mat Utilities::fftshift(const arma::cx_mat &x, arma::uword dim)
{
    /**
        if nargin > 1
            if (~isscalar(dim)) || floor(dim) ~= dim || dim < 1
                error(message('MATLAB:fftshift:DimNotPosInt'))
            end
            x = circshift(x,floor(size(x,dim)/2),dim);
        else
            x = circshift(x,floor(size(x)/2));
        end
     *
     */
    arma::cx_mat xx = x;
    if (dim == 0) {
        xx = arma::shift(xx, std::floor(xx.n_rows / 2));
    } else {
        xx = arma::shift(xx, std::floor(xx.n_cols / 2), dim);
    }

    return xx;
}

arma::cx_mat Utilities::circshift(const arma::cx_mat &X, arma::uvec V)
{
    arma::cx_mat XX = X;
    if (V.size() == 1) {
        // only shift 1 dimension
        arma::uword n = V(0);
        return arma::shift(XX, n);
    } else if (V.size() == 2) {
        arma::uword n0 = V(0);
        XX = arma::shift(XX, n0, 0);
        arma::uword n1 = V(1);
        XX = arma::shift(XX, n1, 1);
        return XX;
    } else {
        return XX;
    }
}

arma::cx_vec Utilities::awgn(const arma::cx_vec &y, const double snr)
{
    arma::cx_vec ysqr = y % y;
    double signal_power = arma::mean(arma::abs(ysqr));
    double noise_variance = signal_power / std::pow(10.0, snr / 10.0);
    arma::vec noise = std::sqrt(noise_variance) * randn(y.size());
    return y + noise;
}

arma::cx_rowvec Utilities::awgn(const arma::cx_rowvec &y, const double snr)
{
    arma::cx_rowvec ysqr = y % y;
    double signal_power = arma::mean(arma::abs(ysqr));
    double noise_variance = signal_power / std::pow(10.0, snr / 10.0);
    arma::rowvec noise = std::sqrt(noise_variance) * rrandn(y.size());
    return y + noise;
}

QByteArray Utilities::matToByteArray(const arma::mat &matrix)
{
    QByteArray byteArray;
    QDataStream out(&byteArray, QIODevice::WriteOnly);

    out << static_cast<qint32>(matrix.n_rows);
    out << static_cast<qint32>(matrix.n_cols);

    for (arma::uword r = 0; r < matrix.n_rows; ++r) {
        for (arma::uword c = 0; c < matrix.n_cols; ++c) {
            out << matrix(r, c);
        }
    }

    return byteArray;
}

arma::mat Utilities::byteArrayToMat(const QByteArray &byteArray)
{
    QDataStream in(byteArray);
    qint32 rows, cols;

    in >> rows;
    in >> cols;

    arma::mat matrix(rows, cols);

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            double value;
            in >> value;
            matrix(r, c) = value;
        }
    }

    return matrix;
}

QByteArray Utilities::vecToByteArray(const arma::vec &vec)
{
    QByteArray byteArray;
    QDataStream out(&byteArray, QIODevice::WriteOnly);

    out << static_cast<qint32>(vec.n_elem);

    for (arma::uword c = 0; c < vec.n_elem; ++c) {
        out << vec(c);
    }

    return byteArray;
}

arma::vec Utilities::byteArrayToVec(const QByteArray &byteArray)
{
    QDataStream in(byteArray);
    qint32 nele;

    in >> nele;

    arma::vec v(nele);

    for (int c = 0; c < nele; ++c) {
        double value;
        in >> value;
        v(c) = value;
    }

    return v;
}

double Utilities::randn()
{
    std::normal_distribution<double> n;
    return static_cast<double>(n(rd_generator_));
}

arma::vec Utilities::randn(arma::uword n)
{
    if (n <= 0) {
        return arma::vec{randn()};
    }
    arma::vec v(n);
    for (auto i = 0; i < n; ++i) {
        v(i) = randn();
    }
    return v;
}

arma::rowvec Utilities::rrandn(arma::uword n)
{
    if (n <= 0) {
        return arma::rowvec{randn()};
    }
    arma::rowvec v(n);
    for (auto i = 0; i < n; ++i) {
        v(i) = randn();
    }
    return v;
}

arma::cx_vec Utilities::cx_randn(arma::uword n)
{
    return arma::cx_vec{randn(n), randn(n)};
}

arma::cx_rowvec Utilities::cx_rrandn(arma::uword n)
{
    return arma::cx_rowvec{rrandn(n), rrandn(n)};
}




}   // namespace mpar
