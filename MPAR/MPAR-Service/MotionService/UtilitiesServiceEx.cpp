#include "UtilitiesServiceEx.h"
#include <QDataStream>



QByteArray UtilitiesServiceEx::matToByteArray(const arma::mat &matrix) {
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

arma::mat UtilitiesServiceEx::byteArrayToMat(const QByteArray &byteArray) {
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

QByteArray UtilitiesServiceEx::vecToByteArray(const arma::vec &vec)
{
    QByteArray byteArray;
    QDataStream out(&byteArray, QIODevice::WriteOnly);

    out << static_cast<qint32>(vec.n_elem);

    for (arma::uword c = 0; c < vec.n_elem; ++c) {
        out << vec(c);
    }

    return byteArray;
}

arma::vec UtilitiesServiceEx::byteArrayToVec(const QByteArray &byteArray)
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
