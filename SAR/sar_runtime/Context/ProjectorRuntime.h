#ifndef ProjectorRuntime_H
#define ProjectorRuntime_H

#include "ContextDataRuntime.h"
#include "stl_reader.h"

class ProjectorRuntime
{
public:

    ProjectorRuntime();

    static void initialize(const stl_reader::StlMesh <double, unsigned int> &mesh,
                           ContextDataRuntime& ctx);

    /**
     * @brief project2sightplane
     * @param viewvec，视线向量
     * @param ctx，上下文对象
     * @param remove_minus_z 是否去除负z
     * @param rotate_corr 旋转矫正
     * rotate_corr 是偏角修正，要综合考虑SAR雷达的扫略方向和目标朝向
                   一般情况下rotate_corr = -(target_azimuth - radar_azimuth) + 2 * pi, in degree
     */
    static void project2sightplane(const arma::vec3& viewvec,
                                   ContextDataRuntime& ctx,
                                   bool remove_minus_z,
                                   double rotate_corr);

    // rotate_corr = -(target_azimuth - radar_azimuth) + 2 * pi, in degree
    static double get_rotate_corr(double target_azimuth, double radar_azimuth);

private:

    static void unit_coord(const ContextDataRuntime &ctx, const arma::vec3& center, arma::vec3& unit);

    static void unit_to_hilbert_index(const ContextDataRuntime &ctx, const arma::vec3& unit, uint64_t& hilbert_index);
    // static void hilbert_index_to_unit(const ContextDataRuntime &ctx, const uint64_t& hilbert_index, arma::vec3& unit);
    
    // 计算点 v 投影到平面 K 上的二维坐标
    // c0 是平面 K 上的一点，n0 是过 c0平面 K 的法向量
    // rotate_corr 是偏角修正，要综合考虑SAR雷达的扫略方向和目标朝向
    // 一般情况下rotate_corr = -(target_azimuth - radar_azimuth) + 2 * pi, in degree
    //
    static arma::vec2 project_to_plane(const arma::vec3& c0, const arma::vec3& n0, const arma::vec3& v, double rotate_corr);

};

#endif // ProjectorRuntime_H
