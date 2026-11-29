#ifndef SAR2IMAGE_H
#define SAR2IMAGE_H

#include <QObject>
#include <armadillo>
#include <vector>
#include <QImage>

class SAR2Image : public QObject
{
    Q_OBJECT
public:
    explicit SAR2Image(QObject *parent = nullptr);

    void init_turbo_lut();

    QString to_iamge(const arma::mat& image_mat, std::string name);

    void set_base_dir(const QString& dir);

    QString base_dir() const;

signals:

private:
    std::vector<QRgb> turbo_Lut;
    arma::mat turbo_cmap;

    QString m_base_dir;
};

#endif // SAR2IMAGE_H
