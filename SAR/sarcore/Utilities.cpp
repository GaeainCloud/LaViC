#include "Utilities.h"

namespace sar {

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

arma::cx_vec Utilities::fftshift(const arma::cx_vec &x, arma::uword dim)
{
    arma::cx_vec xx = x;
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

arma::vec Utilities::ifftshift(const arma::vec &pxx)
{
    arma::vec x(pxx.n_elem);
    x = arma::shift(pxx, -ceil(pxx.n_elem / 2));
    return x;
}

arma::cx_vec Utilities::ifftshift(const arma::cx_vec &pxx)
{
    arma::cx_vec x(pxx.n_elem);
    x = arma::shift(pxx, -ceil(pxx.n_elem / 2));
    return x;
}

arma::mat Utilities::ifftshift(const arma::mat &pxx)
{
    arma::uword R = pxx.n_rows;
    arma::uword C = pxx.n_cols;
    arma::mat x(R, C);
    x = arma::shift(pxx, -std::ceil(R / 2), 0);
    x = arma::shift(x, -std::ceil(C / 2), 1);
    return x;
}

arma::cx_mat Utilities::ifftshift(const arma::cx_mat &pxx)
{
    arma::uword R = pxx.n_rows;
    arma::uword C = pxx.n_cols;
    arma::cx_mat x(R, C);
    x = arma::shift(pxx, -std::ceil(R / 2), 0);
    x = arma::shift(x, -std::ceil(C / 2), 1);
    return x;
}

arma::mat Utilities::ifftshift(const arma::mat &pxx, arma::uword dim)
{
    arma::uword R = pxx.n_rows;
    arma::uword C = pxx.n_cols;
    arma::mat x(R, C);
    switch(dim) {
    case 0: {
        x = arma::shift(pxx, std::ceil(R / 2), 0);
        break;
    }
    case 1: {
        x = arma::shift(pxx, std::ceil(C / 2), 1);
        break;
    }
    }
    return x;
}

arma::cx_mat Utilities::ifftshift(const arma::cx_mat &pxx, arma::uword dim)
{
    arma::uword R = pxx.n_rows;
    arma::uword C = pxx.n_cols;
    arma::cx_mat x(R, C);
    switch(dim) {
    case 0: {
        x = arma::shift(pxx, std::ceil(R / 2), 0);
        break;
    }
    case 1: {
        x = arma::shift(pxx, std::ceil(C / 2), 1);
        break;
    }
    }
    return x;
}

arma::cx_mat Utilities::ifftshift_ifft_ifftshift(const arma::cx_mat &pxx, arma::uword dim)
{
    arma::cx_mat Sac_tifftshift = Utilities::ifftshift(pxx, dim);  // check
    arma::cx_mat Sac_ifft;
    Utilities::ifft(Sac_tifftshift, dim, Sac_ifft);
    arma::cx_mat Sac_t = Utilities::ifftshift(Sac_ifft, dim);
    return Sac_t;
}

arma::cx_mat Utilities::new_ifftshift_ifft_ifftshift(const arma::cx_mat &pxx, arma::uword dim)
{
    arma::cx_mat pxx_res = new_ifftshift(pxx, dim);
    arma::cx_mat tmp = arma::ifft(pxx_res);
    arma::cx_mat result = new_ifftshift(tmp, dim);
    return result;
}

arma::cx_mat Utilities::new_ifftshift(const arma::cx_mat &pxx, arma::uword dim)
{
    arma::cx_mat out = pxx;
    int n_rows = pxx.n_rows;
    int n_cols = pxx.n_cols;
    if(dim == 1){
        int mid = pxx.n_rows / 2;
        for(int i = 0; i < n_rows; ++i){
            for(int j = 0; j < n_cols; ++j){
                out(i, j) = pxx((i + mid) % n_rows, j);
            }
        }
    } else if(dim == 2){
        int mid = pxx.n_cols / 2;
        for(int i = 0; i < n_rows; ++i){
            for(int j = 0; j < n_cols; ++j){
                out(i, j) = pxx(i, (j + mid) % n_cols);
            }
        }
    }
    return out;
}

void Utilities::ifft(const arma::cx_mat &pxx, arma::uword dim, arma::mat& trsfd)
{
    switch(dim) {
    case 0: {
        trsfd.set_size(pxx.n_rows, pxx.n_cols);
        arma::vec sample_real(pxx.n_rows);
        arma::vec sample_imag = arma::zeros(pxx.n_rows);
        arma::cx_mat sample(pxx.n_rows, 1);
        arma::cx_mat sample_ifft = sample;
        sample.zeros();
        arma::uword ncols = pxx.n_cols;
        for (arma::uword icol = 0; icol < ncols; ++icol) {
            sample_real = arma::abs(pxx.col(icol));
            sample.col(0) = arma::cx_vec(sample_real, sample_imag);
            sample_ifft = arma::ifft(sample);
            trsfd.col(icol) = arma::abs(sample_ifft.col(0));
        }
        break;
    }
    case 1: {
        ifft(pxx.st(), 0, trsfd);
        break;
    }
    }
}

void Utilities::ifft(const arma::cx_mat &pxx, arma::uword dim, arma::cx_mat &trsfd)
{
    switch(dim) {
    case 0: {
        trsfd.set_size(pxx.n_rows, pxx.n_cols);
        arma::vec sample_real(pxx.n_rows);
        arma::vec sample_imag = arma::zeros(pxx.n_rows);
        arma::cx_mat sample(pxx.n_rows, 1);
        arma::cx_mat sample_ifft = sample;
        sample.zeros();
        arma::uword ncols = pxx.n_cols;
        for (arma::uword icol = 0; icol < ncols; ++icol) {
            sample_real = arma::abs(pxx.col(icol));
            sample.col(0) = arma::cx_vec(sample_real, sample_imag);
            sample_ifft = arma::ifft(sample);
            trsfd.col(icol) = sample_ifft.col(0);
        }
        break;
    }
    case 1: {
        ifft(pxx.st(), 0, trsfd);
        break;
    }
    }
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

arma::cx_mat Utilities::circshift(const arma::cx_mat &X, arma::ivec V)
{
    arma::cx_mat XX = X;
    if (V.size() == 1) {
        // only shift 1 dimension
        arma::sword n = V(0);
        return arma::shift(XX, n);
    } else if (V.size() == 2) {
        arma::sword n0 = V(0);
        XX = arma::shift(XX, n0, 0);
        arma::sword n1 = V(1);
        XX = arma::shift(XX, n1, 1);
        return XX;
    } else {
        return XX;
    }
}

std::vector<double> Utilities::kaiserv(int N, double beta) {

    auto bessel_i0 = [](double x) {
        return std::cyl_bessel_i(0, x);
    };

    auto fix = [](double x) {
        if (x > 0) {
            return std::floor(x);
        } else {
            return std::ceil(x);
        }
    };

    int nw = std::round(N);
    double bes = std::abs(bessel_i0(beta));
    int odd = nw % 2;
    double xind = (nw - 1.0) * (nw - 1.0);
    int n = static_cast<int>(fix((nw + 1) / 2.0));
    std::vector<double> xi(n, 0.0);
    std::vector<double> w0(n, 0.0);
    std::vector<double> w_full(n + n - (odd + 1) + 1, 0.0);
    for (auto i = 0; i < n; ++i) {
        auto xii = i + 0.5 * (1.0 - odd);
        xi[i] = 4.0 * xii * xii;
        w0[i] = std::cyl_bessel_i(0, beta * std::sqrt(1.0 - xi[i] / xind)) / bes;
    }
    auto copyi = 0;
    auto copyj = 0;
    for (copyj = n - 1; copyi < n && copyj >= 0; ++copyi, --copyj) {
        w_full[copyi] = w0[copyj];
    }
    for (auto copyk = odd; copyk < n; ++copyk, ++copyi) {
        w_full[copyi] = w0[copyk];
    }
    return w_full;
}

arma::vec Utilities::kaiser(int N, double beta)
{
    return arma::vec(kaiserv(N, beta));
}

}


