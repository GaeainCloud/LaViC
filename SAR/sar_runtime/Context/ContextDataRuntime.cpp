#include "ContextDataRuntime.h"

ContextDataRuntime::ContextDataRuntime()
{

}

ContextDataRuntime::~ContextDataRuntime(){}

void ContextDataRuntime::write_confront_trimesh(const std::string &confront_filename)
{
    // write triangle face data to confront_filename_T.txt
    // write vertex data to confront_filename_x.txt, confront_filename_y.txt, confront_filename_z.txt

    {
        std::ofstream f(confront_filename + "_T.txt");
        for (int i = 0; i < this->confront_faces_size; i++) {
            auto which_face = this->confront_faces[i];
            f << this->faces[which_face](0) << " " << this->faces[which_face](1) << " " << this->faces[which_face](2) << std::endl;
        }
        f.close();
    }
    {
        std::ofstream f(confront_filename + "_x.txt");
        // write all vertices with the original ordered coordinates
        for (int iv = 0, nv = this->vtx3d.size(); iv < nv; ++iv) {
            f << this->vtx3d[iv](0) << std::endl;
        }
        f.close();
    }
    {
        std::ofstream f(confront_filename + "_y.txt");
        for (int iv = 0, nv = this->vtx3d.size(); iv < nv; ++iv) {
            f << this->vtx3d[iv](1) << std::endl;
        }
        f.close();
    }
    {
        std::ofstream f(confront_filename + "_z.txt");
        for (int iv = 0, nv = this->vtx3d.size(); iv < nv; ++iv) {
            f << this->vtx3d[iv](2) << std::endl;
        }
        f.close();
    }
}

void ContextDataRuntime::write_diffraction_sampling_points(const std::string &diffraction_sampling_filename)
{
    // 将投影点写入文件
    std::ofstream f(diffraction_sampling_filename + "_projection_points.txt");
    for (auto& p : this->projection_points) {
        f << p(0) << " " << p(1) << " " << p(2) << std::endl;
    }
    f.close();
}
