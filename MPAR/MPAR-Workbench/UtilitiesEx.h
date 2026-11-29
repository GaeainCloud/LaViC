#ifndef UTILITIESEX_H
#define UTILITIESEX_H

#include <QByteArray>
#include <QBuffer>
#include <armadillo>

class UtilitiesEx
{
public:
    UtilitiesEx();

    static QByteArray matToByteArray(const arma::mat& matrix);
    static arma::mat byteArrayToMat(const QByteArray& byteArray);

    static QByteArray vecToByteArray(const arma::vec& vec);
    static arma::vec byteArrayToVec(const QByteArray& byteArray);
};

#endif // UTILITIESEX_H
