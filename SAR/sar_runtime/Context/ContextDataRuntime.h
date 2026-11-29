#ifndef ContextDataRuntime_H
#define ContextDataRuntime_H

#include <armadillo>
#include <vector>
#include <string>
#include <map>

class ContextDataRuntime
{
public:

    ContextDataRuntime();
    ~ContextDataRuntime();

    // 格点3D坐标
    std::vector<arma::vec3> vtx3d;

    // 格点标号
    std::vector<arma::uvec3> faces;

    // 格心坐标
    std::vector<arma::vec3> centers;

    // 所有坐标的中心
    arma::vec3 center;

    // 包围盒最值
    double minx = 1e10, miny = 1e10, minz = 1e10;
    double maxx = -1e10, maxy = -1e10, maxz = -1e10;
    double deltax, deltay, deltaz;

    uint64_t hilbert_index_dimension = 3;
    uint64_t hilbert_index_level = 0;
    uint64_t hilbert_index_denominator = 0;

    // 法线
    std::vector<arma::vec3> n;

    
    // 正视面数量
    arma::uword confront_faces_size;

    // 正视面
    std::vector<arma::uword> confront_faces;
    std::vector<double> confront_faces_coses;

    // 记录被使用的Hilbert索引和被占用的面片格心点的索引
    std::map<uint64_t, arma::uword> hilbert_index_to_face;

    // 存储在视线方向投影面上的二维投影点和对应的散射系数（以视点和面片夹角的余弦值表示）
    std::vector<arma::vec3> projection_points;

    void write_confront_trimesh(const std::string& confront_filename);
    void write_diffraction_sampling_points(const std::string& diffraction_sampling_filename);
};

#endif // ContextDataRuntime_H
