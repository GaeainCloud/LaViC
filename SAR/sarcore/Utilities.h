#ifndef UTILITIES_H
#define UTILITIES_H

#include <armadillo>

namespace sar {

class Utilities
{
public:
    /**
     * @brief fftshift
     * 重建Matlab函数 fftshift
     * @param x
     * @param dim
     * @return
     */
    static arma::vec fftshift(const arma::vec& x, arma::uword dim = 0);
    static arma::cx_vec fftshift(const arma::cx_vec& x, arma::uword dim = 0);
    static arma::mat fftshift(const arma::mat& x, arma::uword dim = 0);
    static arma::cx_mat fftshift(const arma::cx_mat& x, arma::uword dim = 0);

    static arma::vec ifftshift(const arma::vec& pxx);
    static arma::cx_vec ifftshift(const arma::cx_vec& pxx);
    static arma::mat ifftshift(const arma::mat& pxx);
    static arma::cx_mat ifftshift(const arma::cx_mat& pxx);
    static arma::mat ifftshift(const arma::mat& pxx, arma::uword dim);
    static arma::cx_mat ifftshift(const arma::cx_mat& pxx, arma::uword dim);

    /**
     * @brief ifftshift_ifft_ifftshift
     * pxx_r=ifftshift(ifft(ifftshift(pxx,dim)),dim);
     * @param pxx
     * @param dim
     * @return
     */
    static arma::cx_mat ifftshift_ifft_ifftshift(const arma::cx_mat& pxx, arma::uword dim);

    /**
     *
    */
    static arma::cx_mat new_ifftshift_ifft_ifftshift(const arma::cx_mat& pxx, arma::uword dim);
    static arma::cx_mat new_ifftshift(const arma::cx_mat& pxx, arma::uword dim);
    /**
     * @brief ifft
     * 虽然arma本身自带了ifft转换函数，但是似乎函数总是存在一些问题
     * 需要专门针对每一行或者列进行傅里叶逆变换
     * @param pxx
     * @param dim
     * @return
     */
    static void ifft(const arma::cx_mat& pxx, arma::uword dim, arma::mat& trsfd);

    static void ifft(const arma::cx_mat& pxx, arma::uword dim, arma::cx_mat& trsfd);

    /**
     * @brief circshift
     * Sot = circshift(Sot,[0, Npw/2]);
     * @param x
     * @return
     */
    static arma::cx_mat circshift(const arma::cx_mat& X, arma::uvec V);

    static arma::cx_mat circshift(const arma::cx_mat& X, arma::ivec V);

    /**
     * @brief kaiser
     * Kaiser Window Function
     * @param N
     * @param beta
     * @return
     */
    static std::vector<double> kaiserv(int N, double beta);
    static arma::vec kaiser(int N, double beta);
};

}



#endif // UTILITIES_H
