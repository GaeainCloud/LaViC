#ifndef SIMENVIRONMENT_H
#define SIMENVIRONMENT_H

#include <QObject>
#include "mpar_export_globals.h"

namespace mpar {

class MPAR_EXPORT SimEnvironment : public QObject
{
    Q_OBJECT
public:
    explicit SimEnvironment(QObject *parent = nullptr);

/**
 *  %************************************
    % 1.执行仿真初始化操作
    %************************************
    %---------------------
    % 1.1 全局参数初始化
    %---------------------
    d2r = pi/180.0; % 从°至rad的转换关系
    LightSpeed = 3.0e8; % 自由空间中的电波传输速度，m/s
    MaxSimTime = 5*60.0; % 实验场景设置的最大仿真时间，依想定确定（这里假定为5min），s
    AdvancePeriod = 100.0e-3; % 仿真推进步长（这里是以MPAR的事件调度周期为依据选取的），s
    CurSimFrame = 0; % 当前仿真总推进次数，它是执行各分系统解算的重要依据
    Nsim = length(AdvancePeriod:AdvancePeriod:MaxSimTime); % 仿真总帧数，注意仿真时间并不是从0开始的！
    SelectTarID = 2; % 针对特定编号的目标，执行后续一次、二次信息送显操作
    IsDARModel = 1; % 【新增】是否采用准确的平面阵列天线模型(0-不采用，即模拟和差接收天线模型,1-采用)

 * 
*/

    const double d2r = 3.14159265358979323846 / 180.0; // 从°至rad的转换关系
    const double LightSpeed = 3.0e8; // 自由空间中的电波传输速度，m/s
    const double MaxSimTime = 5*60.0; // 实验场景设置的最大仿真时间，依想定确定（这里假定为5min），s
    const double AdvancePeriod = 100.0e-3; // 仿真推进步长（这里是以MPAR的事件调度周期为依据选取的），s
    const int CurSimFrame = 0; // 当前仿真总推进次数，它是执行各分系统解算的重要依据
    const int Nsim = MaxSimTime / AdvancePeriod; // 仿真总帧数，注意仿真时间并不是从0开始的！
    int SelectTarID = 2; // 针对特定编号的目标，执行后续一次、二次信息送显操作
    const int IsDARModel = 1; // 【新增】是否采用准确的平面阵列天线模型(0-不采用，即模拟和差接收天线模型,1-采用)

};

}



#endif // SIMENVIRONMENT_H
