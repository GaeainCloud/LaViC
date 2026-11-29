#include "ProjectorRuntime.h"

#include <math.h>

#include "hilbert.h"

ProjectorRuntime::ProjectorRuntime() {}

void ProjectorRuntime::initialize(
    const stl_reader::StlMesh<double, unsigned int>& mesh, ContextDataRuntime& ctx) {
    ctx.vtx3d.clear();
    ctx.faces.clear();
    ctx.centers.clear();
    ctx.n.clear();
    ctx.confront_faces_size = 0;
    ctx.confront_faces.clear();
    ctx.confront_faces_coses.clear();
    ctx.hilbert_index_to_face.clear();
    ctx.projection_points.clear();

    // 初始化包围盒最值
    ctx.minx = 1e10;
    ctx.miny = 1e10;
    ctx.minz = 1e10;
    ctx.maxx = -1e10;
    ctx.maxy = -1e10;
    ctx.maxz = -1e10;

    for (size_t ivtx = 0, nvtx = mesh.num_vrts(); ivtx < nvtx; ++ivtx) {
        arma::vec3 point;

        point[0] = mesh.raw_coords()[ivtx * 3];
        point[1] = mesh.raw_coords()[ivtx * 3 + 1];
        point[2] = mesh.raw_coords()[ivtx * 3 + 2];

        ctx.vtx3d.push_back(point);

        if (point[0] < ctx.minx) {
            ctx.minx = point[0];
        }
        if (point[1] < ctx.miny) {
            ctx.miny = point[1];
        }
        if (point[2] < ctx.minz) {
            ctx.minz = point[2];
        }

        if (point[0] > ctx.maxx) {
            ctx.maxx = point[0];
        }
        if (point[1] > ctx.maxy) {
            ctx.maxy = point[1];
        }
        if (point[2] > ctx.maxz) {
            ctx.maxz = point[2];
        }
    }

    // 包围盒尺寸
    ctx.deltax = ctx.maxx - ctx.minx;
    ctx.deltay = ctx.maxy - ctx.miny;
    ctx.deltaz = ctx.maxz - ctx.minz;

    // 提取尺寸最大值
    double max_delta = std::max(ctx.deltax, std::max(ctx.deltay, ctx.deltaz));

    // 以最大值代表米，计算Hilbert曲线的级别
    // 索引级别最大分配给每个维度值为21，因而每个维度的最大分辨率为max_delta /
    // 2^21
    double max_delta_per_level = max_delta / std::pow(2, 21);
    // 如果max_delta_per_level太小，那么取2.0米作为参考值，获得维度切分份数
    double ref_delta = 5.0;
    double delta_parts = max_delta / ref_delta;
    // 以2.0米为参考值，计算Hilbert曲线的级别
    ctx.hilbert_index_level = std::ceil(std::log2(delta_parts));
    // 计算Hilbert曲线的分母
    ctx.hilbert_index_denominator = std::pow(2, ctx.hilbert_index_level);

    for (size_t itri = 0, ntri = mesh.num_tris(); itri < ntri; ++itri) {
        // 构造三角单元索引
        arma::uvec3 face;
        face[0] = mesh.tri_corner_ind(itri, 0);
        face[1] = mesh.tri_corner_ind(itri, 1);
        face[2] = mesh.tri_corner_ind(itri, 2);
        ctx.faces.push_back(face);

        // 构造三角单元法线
        arma::vec3 normal;
        normal[0] = mesh.tri_normal(itri)[0];
        normal[1] = mesh.tri_normal(itri)[1];
        normal[2] = mesh.tri_normal(itri)[2];
        ctx.n.push_back(normal);

        // 构造三角单元格心
        ctx.centers.push_back(
            (ctx.vtx3d[face[0]] + ctx.vtx3d[face[1]] + ctx.vtx3d[face[2]]) /
            3.0);

        // 积累计算几何中心
        ctx.center += ctx.centers[itri];
    }

    // 计算几何中心
    if (mesh.num_tris() > 0) {
        ctx.center /= mesh.num_tris();
    } else {
        ctx.center = arma::vec3{0, 0, 0};
    }

    // 为正视面分配内存
    ctx.confront_faces.resize(mesh.num_tris());
    ctx.confront_faces_coses.resize(mesh.num_tris());
}

void ProjectorRuntime::project2sightplane(const arma::vec3& viewvec,
                                   ContextDataRuntime& ctx,
                                   bool remove_minus_z,
                                   double rotate_corr) {
    auto angle_dgr = [&ctx](arma::uword itri, const arma::vec3& viewvec, double& cosrad) {
        arma::vec3 n = ctx.n[itri];
        arma::vec3 nn = n / arma::norm(n);
        arma::vec3 vv = viewvec / arma::norm(viewvec);

        double dp = arma::dot(nn, vv);
        dp = dp > 1.0 ? 1.0 : dp;
        dp = dp < -1.0 ? -1.0 : dp;
        auto angle_rad = std::acos(dp);
        cosrad = dp;
        return angle_rad / arma::datum::pi * 180;
    };

    auto remove_minus_z_f = [&ctx, &remove_minus_z](arma::uword itri) {
        if (!remove_minus_z) {
            return true;
        }
        auto       face = ctx.faces[itri];
        arma::vec3 p1 = ctx.vtx3d[face(0)];
        if (p1(2) < 0) {
            return false;
        }
        arma::vec3 p2 = ctx.vtx3d[face(1)];
        if (p2(2) < 0) {
            return false;
        }
        arma::vec3 p3 = ctx.vtx3d[face(2)];
        if (p3(2) < 0) {
            return false;
        }
        return true;
    };

    ctx.confront_faces_size = 0;

    // 正视面数量记录
    arma::uword confront_acc = 0;
    double angle_rad = 0.0;
    for (arma::uword itri = 0, ntri = ctx.faces.size(); itri < ntri; ++itri) {
        auto arad = angle_dgr(itri, viewvec, angle_rad);
        auto good_face = remove_minus_z_f(itri);

        // 75度以下的正视面 且考虑是否去除负z面
        if (arad < 75.0 && good_face) {
            ctx.confront_faces[confront_acc] = itri;
            ctx.confront_faces_coses[confront_acc] = angle_rad;
            ++confront_acc;
        }
    }

    // 更新正视面数量
    ctx.confront_faces_size = confront_acc;

    // 计算正视面的格心在包围盒中的三维偏移的单位坐标
    arma::vec3 unit;
    uint64_t   hilbert_index;
    for (arma::uword i = 0; i < ctx.confront_faces_size; i++) {
        arma::uword       which_face = ctx.confront_faces[i];
        const arma::vec3& center = ctx.centers[which_face];
        unit_coord(ctx, center, unit);
        unit_to_hilbert_index(ctx, unit, hilbert_index);
        ctx.hilbert_index_to_face[hilbert_index] = i;
    }

    // 将筛选进入到ctx.hilbert_index_to_face的面片格式，投影到
    // 以ctx.center为中心，viewvec为法线所代表的平面上
//    const double rotate_corr = 25.0;
    ctx.projection_points.clear();
    for (auto pair : ctx.hilbert_index_to_face) {
        arma::uword       which_confront_face = pair.second;
        arma::uword       which_face = ctx.confront_faces[which_confront_face];
        const arma::vec3& center = ctx.centers[which_face];
        // 投影后，得到一个二维坐标
        arma::vec2 coord = project_to_plane(ctx.center, viewvec, center, rotate_corr);
        arma::vec3 proj_point = {coord[0], coord[1], ctx.confront_faces_coses[which_confront_face]};
        ctx.projection_points.push_back(proj_point);
    }
}

double ProjectorRuntime::get_rotate_corr(double target_azimuth, double radar_azimuth)
{
    return -(target_azimuth - radar_azimuth) + 90.0;
}

void ProjectorRuntime::unit_coord(const ContextDataRuntime& ctx, const arma::vec3& center,
                           arma::vec3& unit) {
    unit(0) = (center(0) - ctx.minx) / ctx.deltax;
    unit(1) = (center(1) - ctx.miny) / ctx.deltay;
    unit(2) = (center(2) - ctx.minz) / ctx.deltaz;
}

void ProjectorRuntime::unit_to_hilbert_index(const ContextDataRuntime& ctx,
                                      const arma::vec3&  unit,
                                      uint64_t&          hilbert_index) {
    const uint64_t         n = ctx.hilbert_index_denominator;
    std::vector<bitmask_t> gridCoord = {
        static_cast<bitmask_t>(unit[0] * (n - 1)),
        static_cast<bitmask_t>(unit[1] * (n - 1)),
        static_cast<bitmask_t>(unit[2] * (n - 1))};
    // 三维坐标转换为Hilbert索引
    hilbert_index = hilbert_c2i(ctx.hilbert_index_dimension, ctx.hilbert_index_level, gridCoord.data());
}

arma::vec2 ProjectorRuntime::project_to_plane(const arma::vec3 &c0, const arma::vec3 &n00, const arma::vec3 &v, double rotate_corr) {


    auto rotate_theta_3d = [](arma::vec3 n, double theta_rad) -> arma::mat33
    {
        // references: google report with ID: ADA484864
        const double& n1 = n(0);
        const double& n2 = n(1);
        const double& n3 = n(2);
        arma::mat33 ncross;
        ncross << 0.0 << -n3 <<  n2 << arma::endr
               << n3  << 0.0 << -n1 << arma::endr
               << -n2 <<  n1 << 0.0 << arma::endr;
        const arma::mat33 part1 = (1 - cos(theta_rad)) * n * n.t();
        const arma::mat33 part2 = cos(theta_rad) * arma::eye(3, 3);
        const arma::mat33 part3 = sin(theta_rad) * ncross;
        return part1 + part2 + part3;
    };

    auto rotate_theta_2d = [&rotate_theta_3d](arma::vec2 v0, double theta_rad) -> arma::vec2
    {
        arma::vec3 n = {0,0,1};
        arma::mat33 rot = rotate_theta_3d(n, theta_rad);
        arma::vec3 vorig = {v0(0), v0(1), 0};
        arma::vec3 vrot = rot * vorig;
        arma::vec2 vres = {vrot(0), vrot(1)};
        return vres;
    };

    const double epsilon = 1E-30;
    if (std::abs(n00(0)) < epsilon && std::abs(n00(1)) < epsilon) {
        arma::vec2 coord;
        arma::vec3 t = v - c0;
        coord[0] = t(0);
        coord[1] = t(1);
        coord = rotate_theta_2d(coord, rotate_corr / 180.0 * arma::datum::pi);
        return coord;
    }
    arma::vec3 n0 = arma::normalise(n00);
    // 计算投影点 p
    arma::vec3 p = v - arma::dot(v - c0, n0) * n0;

    // 计算p和c0之间距离
    double dist = arma::norm(p - c0);

    if (dist < epsilon) {
        std::cout << "Projection point is too close to Geometry Center" << std::endl;
        return arma::vec2{0, 0};
    }

    // 将n0向量投影到xoy平面获得投影三维向量
    auto n0x = n0(0);
    auto n0y = n0(1);
    arma::vec3 n0_xoy = {n0x, n0y, 0};
    // 计算n0_xoy围绕着z轴旋转90度的向量
    arma::vec3 n0_xoy_rot = {n0y, -n0x, 0};
    // 以n0_xoy_rot平面上的单位向量方向向量，构造一个新的坐标系
    arma::vec3 u = arma::normalise(n0_xoy_rot);
    // 计算v在新坐标系的基向量
    arma::vec3 v_basis = arma::cross(n0, u);

    // 计算 p 在平面上的二维坐标
    arma::vec2 coord;
    coord[0] = arma::dot(p - c0, u);
    coord[1] = arma::dot(p - c0, v_basis);

    coord = rotate_theta_2d(coord, rotate_corr / 180.0 * arma::datum::pi);

    return coord;
}
