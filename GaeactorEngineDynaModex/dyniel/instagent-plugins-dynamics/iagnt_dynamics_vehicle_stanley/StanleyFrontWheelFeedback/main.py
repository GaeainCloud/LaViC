import copy

from bicycle_model import Vehicle, VehicleInfo, draw_trailer
from stanley import stanley_control, calc_target_index, normalize_angle
import numpy as np
import matplotlib.pyplot as plt
import math
import imageio

MAX_SIMULATION_TIME = 200.0# 程序最大运行时间200*dt

def xy2lonlat(x, y, lon0, lat0):
    # 将车辆坐标系下的x,y坐标转换为经纬度坐标
    # x: 车辆坐标系下的x坐标
    # y: 车辆坐标系下的y坐标
    # lon0: 参考点的经度
    # lat0: 参考点的纬度
    # 返回值: (lon, lat)
    # 1度=111km
    lon = lon0 + x / 111000.0
    lat = lat0 + y / 111000.0
    return lon, lat

def frefpath2lonlat(ref_path, lon0, lat0):
    # 将参考轨迹的x,y坐标转换为经纬度坐标
    # ref_path: 参考轨迹，每一行是一个点的x,y坐标
    # lon0: 参考点的经度
    # lat0: 参考点的纬度
    # 返回值: lonlat_path, 每一行是一个点的经纬度坐标
    lonlat_path = []
    for i in range(ref_path.shape[0]):
        lon, lat = xy2lonlat(ref_path[i, 0], ref_path[i, 1], lon0, lat0)
        lonlat_path.append([lon, lat, 0, 0, i])
    return lonlat_path # np.array(lonlat_path)

def cal_phi(ref_path, i):
    if i == len(ref_path) - 1:
        return math.atan2(ref_path[i, 1] - ref_path[i - 1, 1], ref_path[i, 0] - ref_path[i - 1, 0])
    else:
        return math.atan2(ref_path[i + 1, 1] - ref_path[i, 1], ref_path[i + 1, 0] - ref_path[i, 0])


def main():
    # 设置跟踪轨迹
    ref_path = np.zeros((100, 3))
    ref_path[:, 0] = np.linspace(0, 50, 100)  # x坐标
    ref_path[:, 1] = 10 * np.sin(ref_path[:, 0] / 20.0)  # y坐标
    ref_path[:, 2] = [cal_phi(ref_path, i) for i in range(len(ref_path))]  # 参考轨迹上点的切线方向的角度,近似计算
    # 反向时记得反路点航向角
    ref_path_reversed = copy.deepcopy(ref_path[::-1])# 一定一定用深拷贝记得
    ref_path_reversed[:, 2] = ref_path_reversed[:, 2]-3.14# 反向时记得反路点航向角
    ref_path_reversed[:, 1] = ref_path_reversed[:, 1] - 1# 错开一点
    ref_path = np.concatenate((ref_path, ref_path_reversed), axis=0)

    # 将轨迹点x坐标和y坐标转换为经纬度坐标，参考经纬度为 119.2853900055863, 25.330854169607704
    # 开始转换
    refpath2lonlat = frefpath2lonlat(ref_path, 119.2853900055863, 25.330854169607704)
    # 构造JSON格式的数据，每个经纬点格式为 {"wpsCore" : [119.2853900055863, 25.330854169607704, 0, 0, t]}, 其中随着序号增加t递增
    # 将每个{"wpsCore":[]}数据放到一个{"wps" : [{"wpsCore":[]},{"wpsCore":[]},{"wpsCore":[]},...]}中, 保存为json文件 ref_path.json
    for i in range(len(refpath2lonlat)):
        refpath2lonlat[i] = [refpath2lonlat[i][0], refpath2lonlat[i][1], 0, 0, i]
    ref_path_json = {"wps":[]}
    for i in range(len(refpath2lonlat)):
        ref_path_json["wps"].append({"wpsCore":refpath2lonlat[i], "useExt" : 0})
    # 保存为json文件
    import json
    with open("ref_path.json", "w") as f:
        json.dump(ref_path_json, f, indent=4)

    # 保存经纬度参数到GeoJSON文件，几何模式为LineString
    # 构造GeoJSON格式的数据
    ref_path_geojson = {"type": "FeatureCollection", "features": []}
    ref_path_geojson["features"].append({"type": "Feature", "properties": {}, "geometry": {"type": "LineString", "coordinates": []}})
    for i in range(len(refpath2lonlat)):
        ref_path_geojson["features"][0]["geometry"]["coordinates"].append([refpath2lonlat[i][0], refpath2lonlat[i][1]])
    # 保存为GeoJSON文件
    with open("ref_path.geojson", "w") as f:
        json.dump(ref_path_geojson, f, indent=4)
        

    

        



    # 假设车辆初始位置为（0，0），航向角yaw=pi/2，速度为2m/s，时间周期dt为0.1秒
    vehicle = Vehicle(x=0.0,
                      y=0.0,
                      yaw=np.pi / 2,
                      v=2.0,
                      dt=0.1,
                      l=VehicleInfo.L)

    target_ind, error_front_axle = calc_target_index(vehicle, ref_path[:, 0], ref_path[:, 1],0)
    time = 0.0# 初始时间

    # 记录车辆轨迹
    trajectory_x = []
    trajectory_y = []
    lat_err = []  # 记录横向误差

    i = 0
    image_list = []  # 存储图片
    plt.figure(1)

    last_idx = ref_path.shape[0] - 2# 跟踪轨迹的最后一个点的索引
    while MAX_SIMULATION_TIME >= time and last_idx > target_ind:
        time += vehicle.dt  # 累加一次时间周期

        # stanley
        delta_f, target_ind = stanley_control(vehicle, ref_path[:, 0], ref_path[:, 1], ref_path[:, 2], target_ind)
        print (delta_f,target_ind)
        # 横向误差计算
        nearest_index, e_y = calc_target_index(vehicle, ref_path[:, 0], ref_path[:, 1],target_ind)
        lat_err.append(e_y)

        # 更新车辆状态
        vehicle.update(0.0, delta_f, np.pi / 10)  # 由于假设纵向匀速运动，所以加速度a=0.0
        trajectory_x.append(vehicle.x + vehicle.L * np.cos(vehicle.yaw))
        trajectory_y.append(vehicle.y + vehicle.L * np.sin(vehicle.yaw))

        # 显示动图
        plt.cla()
        plt.plot(ref_path[:, 0], ref_path[:, 1], '-.b', linewidth=1.0)
        draw_trailer(vehicle.x, vehicle.y, vehicle.yaw, vehicle.steer, plt)

        plt.plot(trajectory_x, trajectory_y, "-r", label="trajectory")
        plt.plot(ref_path[target_ind, 0], ref_path[target_ind, 1], "go", label="target")
        plt.axis("equal")
        plt.grid(True)
        plt.pause(0.001)
        plt.savefig("temp.png")
        i += 1
    #     if (i % 50) > 0:
    #         image_list.append(imageio.imread("temp.png"))
    #
    # imageio.mimsave("display.gif", image_list, duration=0.1)

    plt.figure(2)
    plt.subplot(2, 1, 1)
    plt.plot(ref_path[:, 0], ref_path[:, 1], '-.b', linewidth=1.0)
    plt.plot(trajectory_x, trajectory_y, 'r')
    plt.title("actual tracking effect")

    plt.subplot(2, 1, 2)
    plt.plot(lat_err)
    plt.title("lateral error")
    plt.show()


if __name__ == '__main__':
    main()