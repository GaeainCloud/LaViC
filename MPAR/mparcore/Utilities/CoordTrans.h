#ifndef COORDTRANS_H
#define COORDTRANS_H

#include <armadillo>
#include "mpar_export_globals.h"

namespace mpar {

class MPAR_EXPORT CoordTrans
{
public:

    /**

        %SinCart2AnteCart  从正弦空间坐标系到天线直角坐标系的转换公式
        % 输入参数：
        %   source      在正弦空间坐标系内表示的坐标值，输入形式为[rt,az,el]'的三维列向量（斜距、Aplha、Beta），单位分别为m，rad，rad
        % 输出参数：
        %   Coord       在雷达天线球坐标系内表示的坐标值，输出形式为[rt,az,el]'的三维列向量（距离、方位角、俯仰角），单位分别为m，rad，rad

      
     */
    static arma::vec3 SinCart2AnteCart(const arma::vec3& source);



    /**
        %SinCart2AntePolar  从正弦空间坐标系到天线球坐标系的转换公式
        % 输入参数：
        %   source      在正弦空间坐标系内表示的坐标值，输入形式为[rt,az,el]'的三维列向量（斜距、Aplha、Beta），单位分别为m，rad，rad
        % 输出参数：
        %   Coord       在雷达天线球坐标系内表示的坐标值，输出形式为[rt,az,el]'的三维列向量（距离、方位角、俯仰角），单位分别为m，rad，rad

     */
    static arma::vec3 SinCart2AntePolar(const arma::vec3& source);



    /**
        function Coord = Sine2AntePolar(source)
        %AntePolar2Sine 进行从正弦空间坐标系到天线阵面球坐标系的转换
        % 输入参数：
        %   source      目标在正弦空间坐标系下的坐标，输入形式为[rt,alpha,beta]'的三维列向量（距离、方位偏差、俯仰偏差），单位分别为m，rad，rad
        % 输出参数：
        %   Coord       目标在天线阵面球坐标系下的坐标，输出形式为[rt,az,el]'的三维列向量（距离、方位角、俯仰角），单位分别为m，rad，rad
    */

    static arma::vec3 Sine2AntePolar(const arma::vec3& source);

    /**
     * 
        %AnteCart2AntePolar 进行从天线阵面直角坐标系到天线阵面球坐标系的转换
        % 输入参数：
        %   source      目标在天线阵面直角坐标系下的坐标，输入形式为[x,y,z]'的三维列向量，单位均为m
        % 输出参数：
        %   Coord       目标在天线阵面球坐标系下的坐标，输出形式为[rt,az,el]'的三维列向量（距离、方位角、俯仰角），单位分别为m，rad，rad

    */
    static arma::vec3 AnteCart2AntePolar(const arma::vec3& source);

    /**
     *  %AnteCart2BeamCart 进行从天线阵面直角坐标系到波束指向直角坐标系的转换
        % 输入参数：
        %   source      目标在天线阵面直角坐标系下的坐标，输入形式为[x,y,z]'的三维列向量，单位均为m
        %   BeamAz      波束指向在天线阵面球坐标系内的方位角,rad
        %   BeamEl      波束指向在天线阵面球坐标系内的俯仰角,rad
        % 输出参数：
        %   Coord       在雷达站直角坐标系表示的坐标值，输入形式为[x,y,z]'的三维列向量，单位均为m

        % 经过两次旋转得到，首先绕OZ轴旋转BeamAz，然后绕新的OY轴旋转BeamEl
        % [注意]:上述两个角度已经考虑了正负取值，无需再叠加负号
    */
    static arma::vec3 AnteCart2BeamCart(const arma::vec3& source, const double BeamAz, const double BeamEl);

    /**
     *  Coord = AnteCart2RadarCart(source, az, el)
     * %AnteCart2RadarCart 进行从天线阵面直角坐标系到雷达站直角坐标系的转换
        % 输入参数：
        %   source      目标在天线阵面直角坐标系下的坐标，输入形式为[x,y,z]'的三维列向量，单位均为m
        %   az          天线阵面方位角,rad
        %   el          天线阵面倾角(俯仰角),rad
        % 输出参数：
        %   Coord       在雷达站直角坐标系表示的坐标值，输入形式为[x,y,z]'的三维列向量，单位均为m

    */
    static arma::vec3 AnteCart2RadarCart(const arma::vec3& source, const double az, const double el);

    /**
     * function Coord = AntePolar2AnteCart(source)
        %AntePolar2RadarPolar 进行从天线阵面球坐标系到天线阵面直角坐标系的转换
        % 输入参数：
        %   source      目标在天线阵面球坐标系下的坐标，输入形式为[rt,az,el]'的三维列向量（距离、方位角、俯仰角），单位分别为m，rad，rad
        % 输出参数：
        %   Coord       目标在天线阵面直角坐标系下的坐标，输出形式为[x,y,z]'的三维列向量，单位均为m

    */
    static arma::vec3 AntePolar2AnteCart(const arma::vec3& source);

    /**
     * %AntePolar2Orient   从天线阵面球坐标系到波位方位指向坐标系的转换
        % 输入参数：
        %   BeamAz          雷达波束在天线阵面球坐标系内的方位角，rad
        %   BeamEl          雷达波束在天线阵面球坐标系内的俯仰角，rad
        %   TargetAz        目标在天线阵面球坐标系内的方位角，rad
        %   TargetEl        目标在天线阵面球坐标系内的俯仰角，rad
        % 输出参数：
        %   Coord           目标在波位指向方位坐标系下的坐标，输出形式为[alpha,beta]'的二维列向量（方位偏差、俯仰偏差），单位分别为rad，rad

    */
    static arma::vec2 AntePolar2Orient(const double BeamAz, const double BeamEl, const double TargetAz, const double TargetEl);
    

    /**
     * %AntePolar2Orient_G 进行从天线阵面球坐标系到方位指向坐标系的转换(这里特指波位！)
        % 输入参数：
        %   BeamAz          阵面球坐标系下的方位角，rad
        %   BeamEl          阵面球坐标系下的俯仰角，rad
        % 输出参数：
        %   Coord           在方位指向坐标系下的坐标，输出形式为[alpha,beta]'的二维列向量（方位偏差、俯仰偏差），单位分别为rad，rad

    */
    static arma::vec2 AntePolar2Orient_G(const double BeamAz, const double BeamEl);

    /**
     * %AntePolar2RadarPolar 进行从天线阵面球坐标系到雷达站球坐标系的转换
        % 输入参数：
        %   source      目标在天线阵面球坐标系下的坐标，输入形式为[rt,az,el]'的三维列向量（距离、方位角、俯仰角），单位分别为m，rad，rad
        %   az          天线阵面方位角,rad
        %   el          天线阵面倾角(俯仰角),rad
        % 输出参数：
        %   Coord       目标在雷达站球坐标系下的坐标值，输出形式为[rt,az,el]'的三维列向量（距离、方位角、俯仰角），单位分别为m，rad，rad

    */
    static arma::vec3 AntePolar2RadarPolar(const arma::vec3& source, const double az, const double el);


    /**
     * %AntePolar2Sine 进行从天线阵面球坐标系到正弦空间坐标系的转换
        % 输入参数：
        %   source      目标在天线阵面球坐标系下的坐标，输入形式为[rt,az,el]'的三维列向量（距离、方位角、俯仰角），单位分别为m，rad，rad
        % 输出参数：
        %   Coord       目标在正弦空间坐标系下的坐标，输出形式为[rt,alpha,beta]'的三维列向量（距离、方位偏差、俯仰偏差），单位分别为m，rad，rad

    */
    static arma::vec3 AntePolar2Sine(const arma::vec3& source);

    /**
     *  %BeamCart2AnteCart 进行从波束指向直角坐标系到天线阵面直角坐标系的转换
        % 输入参数：
        %   source      目标在波束指向直角坐标系下的坐标，输入形式为[x,y,z]'的三维列向量，单位均为m
        %   BeamAz      当前波位在天线阵面球坐标系内的方位角，rad
        %   BeamEl      当前波位在天线阵面球坐标系内的俯仰角，rad
        % 输出参数：
        %   Coord       目标在天线阵面直角坐标系下的坐标，输出形式为[x,y,z]'的三维列向量，单位均为m

    */
    static arma::vec3 BeamCart2AnteCart(const arma::vec3& source, const double BeamAz, const double BeamEl);

    /**
     *  %BeamCart2Orient 进行从波束指向直角坐标系到指向方位坐标系的转换
        % 输入参数：
        %   source      目标在波束指向直角坐标系下的坐标，输入形式为[x,y,z]'的三维列向量，单位均为m
        % 输出参数：
        %   Coord       在指向方位坐标系，输入形式为[Alpha,Beta]'的二维列向量，单位均为rad

    */
    static arma::vec2 BeamCart2Orient(const arma::vec3& source);

    /**
     *  %Orient2BeamCart 进行从波束指向方位坐标系到波束指向直角坐标系的转换
        % 输入参数：
        %   source      目标在波束指向方位坐标系，输入形式为[Alpha,Beta]'的二维列向量，单位均为rad
        % 输出参数：
        %   Coord       目标在波束指向直角坐标系下的坐标，输入形式为[x,y,z]'的三维列向量，单位均为m

    */
    static arma::vec3 Orient2BeamCart(const arma::vec2& source);


    /**
     * %Orient2FronPolar 进行从波束指向方位坐标系到平面阵列球坐标系的转换
        % 输入参数：
        %   source      目标在波束指向方位坐标系下的坐标，输入形式为[Alpha,Beta]'的二维列向量，单位均为rad
        %   BeamAz      雷达波束在天线阵面球坐标系内的方位角，rad
        %   BeamEl      雷达波束在天线阵面球坐标系内的俯仰角，rad
        % 输出参数：
        %   Coord       在平面阵列球坐标系表示的坐标值，输出形式为[rt,az,el]'的三维列向量（距离、方位角、俯仰角），单位分别为m，rad，rad

    */
    static arma::vec3 Orient2FronPolar(const arma::vec2& source, const double BeamAz, const double BeamEl);

    /**
     *  %Orient2RadarPolar 进行从波束指向方位坐标系到雷达站球坐标系的转换
        % 输入参数：
        %   source      目标在波束指向方位坐标系下的坐标，输入形式为[Alpha,Beta]'的二维列向量，单位均为rad
        %   BeamAz      雷达波束在天线阵面球坐标系内的方位角，rad
        %   BeamEl      雷达波束在天线阵面球坐标系内的俯仰角，rad
        %   AntAz       天线阵面方位角,rad
        %   AntEl       天线阵面倾角(俯仰角),rad
        % 输出参数：
        %   Coord       在雷达站球坐标系表示的坐标值，输出形式为[rt,az,el]'的三维列向量（距离、方位角、俯仰角），单位分别为m，rad，rad

    */
    static arma::vec3 Orient2RadarPolar(const arma::vec2& source, const double BeamAz, const double BeamEl, const double AntAz, const double AntEl);


    /**
     * %Orient2Sine 进行从波束指向方位坐标系到正弦空间坐标系的转换
        % 输入参数：
        %   source      目标在波束指向方位坐标系下的坐标，输入形式为[Alpha,Beta]'的二维列向量，单位均为rad
        %   BeamAz      雷达波束在天线阵面球坐标系内的方位角，rad
        %   BeamEl      雷达波束在天线阵面球坐标系内的俯仰角，rad
        % 输出参数：
        %   Coord       目标在正弦空间坐标系下的坐标，输出形式为[rt,alpha,beta]'的三维列向量（距离、方位偏差、俯仰偏差），单位分别为m，rad，rad

    */
    static arma::vec3 Orient2Sine(const arma::vec2& source, const double BeamAz, const double BeamEl);


    /**
     * %Radar2Origin   进行从雷达站心系到参考坐标系(发射系)的相互转换
        % 输入参数：
        %   coord       目标在源坐标系内的坐标，可以是直角坐标，或者是球坐标
        %   src         源坐标系的位置(直角坐标，参考坐标系内表述)
        %   dst         目标坐标系的位置(直角坐标，参考坐标系内表述)
        %   Flag        坐标系类型，直角坐标('Cart')，或者是球坐标('Polar')
        % 输出参数：
        %   Coord       目标在目的坐标系内的坐标
    */
    static arma::vec3 Radar2Origin(const arma::vec3& coord, const arma::vec3& src, const arma::vec3& dst, const std::string& Flag);

    /**
     * %RadarCart2AntePolar 进行从雷达站球坐标系到天线阵面球坐标系的转换
        % 输入参数：
        %   source      目标在雷达站球坐标系下的坐标，输入形式为[rt,az,el]'的三维列向量（距离、方位角、俯仰角），单位分别为m，rad，rad
        %   az          天线阵面方位角，rad
        %   el          天线阵面俯仰角，rad
        % 输出参数：
        %   Coord       在天线阵面球坐标系表示的坐标值，输出形式为[rt,az,el]'的三维列向量（距离、方位角、俯仰角），单位分别为m，rad，rad

    */
    static arma::vec3 RadarCart2AntePolar(const arma::vec3& source, const double az, const double el);


    /**
     * %RadarCart2RadarPolar 进行从雷达站直角坐标系到雷达站球坐标系的转换
        % 输入参数：
        %   source      目标在雷达站直角坐标系下的坐标，输入形式为[x,y,z]'的三维列向量，单位均为m
        % 输出参数：
        %   Coord       目标在雷达站球坐标系下的坐标，输出形式为[rt,az,el]'的三维列向量（距离、方位角、俯仰角），单位分别为m，rad，rad

    */
    static arma::vec3 RadarCart2RadarPolar(const arma::vec3& source);


    /**
     * %RadarPolar2AntePolar 进行从雷达站球坐标系到天线阵面球坐标系的转换
        % 输入参数：
        %   source      目标在雷达站球坐标系下的坐标，输入形式为[rt,az,el]'的三维列向量（距离、方位角、俯仰角），单位分别为m，rad，rad
        %   az          天线阵面方位角，rad
        %   el          天线阵面俯仰角，rad
        % 输出参数：
        %   Coord       在天线阵面球坐标系表示的坐标值，输出形式为[rt,az,el]'的三维列向量（距离、方位角、俯仰角），单位分别为m，rad，rad

    */
    static arma::vec3 RadarPolar2AntePolar(const arma::vec3& source, const double az, const double el);

    /**
     * %RadarPolar2RadarCart 进行从雷达站球坐标系到雷达站直角坐标系的转换
        % 输入参数：
        %   source      目标在雷达站球坐标系下的坐标，输入形式为[rt,az,el]'的三维列向量（距离、方位角、俯仰角），单位分别为m，rad，rad
        % 输出参数：
        %   Coord       在雷达站直角坐标系表示的坐标值，输出形式为[x,y,z]'的三维列向量（距离分量），单位分别为m，m，m

    */
    static arma::vec3 RadarPolar2RadarCart(const arma::vec3& source);


    /**
     *  %FronCart2FronPolar 进行从平面阵列直角坐标系到平面阵列球坐标系的转换
        % 输入参数：
        %   source      目标在平面阵列直角坐标系下的坐标，输入形式为[x,y,z]'的三维列向量，单位均为m
        % 输出参数：
        %   Coord       目标在平面阵列球坐标系下的坐标，输出形式为[rt,az,el]'的三维列向量（距离、方位角、俯仰角），单位分别为m，rad，rad

    */
    static arma::vec3 FronCart2FronPolar(const arma::vec3& source);


    /**
     *  %FronCart2RadarCart 进行从平面阵列直角坐标系到雷达站球坐标系的转换
        % 输入参数：
        %   source      目标在平面阵列直角坐标系下的坐标，输入形式为[x,y,z]'的三维列向量，单位均为m
        %   az          天线阵面方位角，rad
        %   el          天线阵面俯仰角，rad
        % 输出参数：
        %   Coord       目标在雷达站球坐标系下的坐标，输出形式为[x,y,z]'的三维列向量，单位均为m

    */
    static arma::vec3 FronCart2RadarCart(const arma::vec3& source, const double az, const double el);


    /**
     * %FronPolar2FronCart 进行从平面阵列球坐标系到平面阵列直角坐标系的转换
        % 输入参数：
        %   source      目标在平面阵列球坐标系下的坐标，输入形式为[rt,az,el]'的三维列向量（距离、方位角、俯仰角），单位分别为m，rad，rad
        % 输出参数：
        %   Coord       目标在平面阵列直角坐标系下的坐标，输出形式为[x,y,z]'的三维列向量，单位均为m

    */
    static arma::vec3 FronPolar2FronCart(const arma::vec3& source);


    /**
     * %RadarCart2FronCart 进行从雷达站直角坐标系到平面阵列直角坐标系的转换
        % 输入参数：
        %   source      目标在雷达站直角坐标系下的坐标，输入形式为[x,y,z]'的三维列向量（北向、天向、东向），单位均为m
        %   az          天线阵面方位角，rad
        %   el          天线阵面俯仰角，rad
        % 输出参数：
        %   Coord       在平面阵列直角坐标系表示的坐标值，输出形式为[x,y,z]'的三维列向量（北向、天向、东向），单位均为m

    */
    static arma::vec3 RadarCart2FronCart(const arma::vec3& source, const double az, const double el);


    /**
     * %RadarCart2FronCart 进行从雷达站直角坐标系到平面阵列球坐标系的转换
        % 输入参数：
        %   source      目标在雷达站直角坐标系下的坐标，输入形式为[x,y,z]'的三维列向量（北向、天向、东向），单位均为m
        %   az          天线阵面方位角，rad
        %   el          天线阵面俯仰角，rad
        % 输出参数：
        %   Coord       在平面阵列球坐标系表示的坐标值，输出形式为[rt,az,el]'的三维列向量（距离、方位角、俯仰角），单位分别为m，rad，rad

    */
    static arma::vec3 RadarCart2FronPolar(const arma::vec3& source, const double az, const double el);


    /**
     *  %AnteCart2FronCart 进行从天线阵面直角坐标系到平面阵列直角坐标系的转换
        % 输入参数：
        %   source      目标在天线阵面直角坐标系下的坐标，输入形式为[x,y,z]'的三维列向量（北向、天向、东向），单位均为m
        % 输出参数：
        %   Coord       在平面阵列直角坐标系表示的坐标值，输出形式为[x,y,z]'的三维列向量（北向、天向、东向），单位均为m

    */
    static arma::vec3 AnteCart2FronCart(const arma::vec3& source);















    /**
     *  %Rx      绕OX轴正向旋转得到的转移矩阵（注：正向指的是逆向逆时针）
        % 输入参数
        %   phi          绕OX轴正向旋转的角度，单位为rad
        %
        % 输出参数
        %   TranMatrix    转移矩阵，即DCM矩阵，3*3维   
        % 
        % LastModifyDate: 19:00 pm, Mar. 22, 2010
        % 
    */
    static arma::mat33 Rx(const double phi);

    /**
     *  %Ry      绕OY轴正向旋转得到的转移矩阵（注：正向指的是逆向逆时针）
        % 输入参数
        %   alpha         绕OY轴正向旋转的角度，单位为rad
        %
        % 输出参数
        %   TranMatrix    转移矩阵，即DCM矩阵，3*3维   
        % 
        % LastModifyDate: 19:00 pm, Nov. 21, 2006
        % 
    */
    static arma::mat33 Ry(const double alpha);

    /**
        %Rz      绕OZ轴正向旋转得到的转移矩阵（注：正向指的是逆向逆时针）
        % 输入参数
        %   phi          绕OZ轴正向旋转的角度，单位为rad
        %
        % 输出参数
        %   TranMatrix    转移矩阵，即DCM矩阵，3*3维   
        % 
        % LastModifyDate: 19:00 pm, Nov. 21, 2006
        % 
    */
    static arma::mat33 Rz(const double phi);




};

}



#endif // COORDTRANS_H
