#include <iostream>
#include "stl_reader.h"
#include "ContextData.h"
#include "Projector.h"

#include <armadillo>
#include <QDir>
#include <QImage>
#include <QRgb>

#include "SARCore.h"

const QStringList get_filenames_in_dir(const QString &dir_str, QString filter)
{
    QDir dir(dir_str);
    dir.setNameFilters(QStringList() << filter);
    QStringList fileList = dir.entryList();
    return fileList;
}

int main(int argc, char *argv[])
{
    int i;
    std::cin >> i;

    try {

        auto dir = QString(R"(./)");
        auto filenames = get_filenames_in_dir(dir, "*.stl");

        auto project = [](const QString& filepath){

            auto qfi = QFileInfo(filepath);
            auto basename = qfi.baseName();


            double to_sqr_m = 1.0E-6;
            {
                std::cout << "----------------------" << std::endl;
                ContextData ctx;
                std::string stlfile = filepath.toStdString();
                stl_reader::StlMesh <double, unsigned int> mesh(stlfile);

                {
                    Projector::initialize(mesh, ctx);
                    // target azimuth
                    auto tgt_az = 25.0;
                    auto rdr_az = 135.0;
                    auto rot_corr  = Projector::get_rotate_corr(tgt_az, rdr_az);
                    Projector::project2sightplane({0, 0, 1}, ctx, true, rot_corr);
                }
                ctx.write_confront_trimesh(QString("%1_confront").arg(basename).toStdString());
                ctx.write_diffraction_sampling_points(QString("%1_diffraction").arg(basename).toStdString());

                sar::SARCore sar;
                arma::mat tmp;
                sar.init();
                arma::mat Smag = sar.update(600000, ctx.projection_points, tmp);

                arma::mat turbo_cmap;
                turbo_cmap.load("turbo_cmap.txt");

                std::vector<QRgb> turbo_Lut;
                for(int i = 0; i < turbo_cmap.n_rows; ++i) {
                    float r = turbo_cmap(i, 0);
                    float g = turbo_cmap(i, 1);
                    float b = turbo_cmap(i, 2);
                    int red   = static_cast<int>(r * 255.0f);
                    int green = static_cast<int>(g * 255.0f);
                    int blue  = static_cast<int>(b * 255.0f);
                    turbo_Lut.push_back(qRgb(red, green, blue));
                }

                int w = Smag.n_cols;
                int h = Smag.n_rows;
                QImage image(w, h, QImage::Format_RGB32);
                for (int y = 0; y < h; ++y) {
                    for (int x = 0; x < w; ++x) {
                        double value = Smag(y, x);
                        // int gray = qBound(0, static_cast<int>((-value) / 255 * 255), 255);
                        int gray = std::floor(value);
                        image.setPixel(x, y, turbo_Lut[255-gray]);
                    }
                }

                image.save("./Smag.png");
            }
        };

        auto filepath = QString("%1/%2").arg(dir).arg("ArleighBurkeClassDestroyer.stl");
        project(filepath);

    }
    catch (std::exception& e) {
        std::cout << e.what() << std::endl;
    }
}
