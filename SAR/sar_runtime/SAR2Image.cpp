#include "SAR2Image.h"

#include <QImage>
#include <QCoreApplication>
#include <QDir>

SAR2Image::SAR2Image(QObject *parent)
    : QObject{parent}
{

}

void SAR2Image::init_turbo_lut()
{
    turbo_cmap.load("turbo_cmap.txt");

    for(int i = 0; i < turbo_cmap.n_rows; ++i) {
        float r = turbo_cmap(i, 0);
        float g = turbo_cmap(i, 1);
        float b = turbo_cmap(i, 2);
        int red   = static_cast<int>(r * 255.0f);
        int green = static_cast<int>(g * 255.0f);
        int blue  = static_cast<int>(b * 255.0f);
        turbo_Lut.push_back(qRgb(red, green, blue));
    }
}

QString SAR2Image::to_iamge(const arma::mat &image_mat, std::string name)
{
    if(base_dir().isEmpty()) return "invaild base dir";
    int w = image_mat.n_cols;
    int h = image_mat.n_rows;

    QImage image(w, h, QImage::Format_RGB32);

    // double max = arma::max(arma::max(image_mat));
    // double min = arma::min(arma::min(image_mat));

    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            double value = image_mat(y, x);
            // int gray = qBound(0, static_cast<int>((value - min) / (max - min) * 255), 255);
            int gray = std::floor(value);
            image.setPixel(x, y, turbo_Lut[255-gray]);
        }
    }
    QString path = base_dir() + "/SARResult";
    // QString name = "/Smag.png";
    if(!QDir(path).exists()){
        QDir().mkpath(path);
    }
    QString fullpath = QString("%1/%2.png").arg(path).arg(QString::fromStdString(name));
    image.save(fullpath);
    return fullpath;
}

void SAR2Image::set_base_dir(const QString &dir)
{
    m_base_dir = dir;
}

QString SAR2Image::base_dir() const
{
    return m_base_dir;
}
