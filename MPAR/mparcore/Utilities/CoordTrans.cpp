#include "CoordTrans.h"
#include "Utilities.h"

namespace mpar {

arma::vec3 CoordTrans::SinCart2AnteCart(const arma::vec3 &source)
{
    /**
     * 
        function Coord = SinCart2AnteCart(source)
        %SinCart2AnteCart  从正弦空间坐标系到天线直角坐标系的转换公式
        % 输入参数：
        %   source      在正弦空间坐标系内表示的坐标值，输入形式为[rt,az,el]'的三维列向量（斜距、Aplha、Beta），单位分别为m，rad，rad
        % 输出参数：
        %   Coord       在雷达天线球坐标系内表示的坐标值，输出形式为[rt,az,el]'的三维列向量（距离、方位角、俯仰角），单位分别为m，rad，rad

        PosInAnteCart = zeros(3,1);

        PosInAnteCart(1) = source(1)*source(2);
        PosInAnteCart(2) = source(1)*source(3);

        if source(2)^2 + source(3)^2 > source(1)
            PosInAnteCart(3) = 0.0;
        else
            PosInAnteCart(3) = source(1)*sqrt(1 - source(2)^2 - source(3)^2);
        end

        Coord = PosInAnteCart;

        end 
     * 
     */
    arma::vec3 PosInAnteCart = arma::zeros<arma::vec>(3);

    PosInAnteCart(0) = source(0) * source(1);
    PosInAnteCart(1) = source(0) * source(2);

    if (source(1) * source(1) + source(2) * source(2) > source(0)) {
        PosInAnteCart(2) = 0.0;
    } else {
        PosInAnteCart(2) = source(0) * std::sqrt(1 - source(1) * source(1) - source(2) * source(2));
    }

    return PosInAnteCart;
}

arma::vec3 CoordTrans::SinCart2AntePolar(const arma::vec3 &source)
{
    /**
        function Coord = SinCart2AntePolar(source)
        %SinCart2AntePolar  从正弦空间坐标系到天线球坐标系的转换公式
        % 输入参数：
        %   source      在正弦空间坐标系内表示的坐标值，输入形式为[rt,az,el]'的三维列向量（斜距、Aplha、Beta），单位分别为m，rad，rad
        % 输出参数：
        %   Coord       在雷达天线球坐标系内表示的坐标值，输出形式为[rt,az,el]'的三维列向量（距离、方位角、俯仰角），单位分别为m，rad，rad

        PosInAnteCart = zeros(3,1);

        PosInAnteCart(1) = source(1)*source(2);
        PosInAnteCart(2) = source(1)*source(3);

        if source(2)^2 + source(3)^2 > source(1)
            PosInAnteCart(3) = 0.0;
        else
            PosInAnteCart(3) = source(1)*sqrt(1 - source(2)^2 - source(3)^2);
        end

        Coord = AnteCart2AntePolar(PosInAnteCart);

        end 
     */

    arma::vec3 PosInAnteCart = arma::zeros<arma::vec>(3);

    PosInAnteCart(0) = source(0) * source(1);
    PosInAnteCart(1) = source(0) * source(2);

    if (source(1) * source(1) + source(2) * source(2) > source(0)) {
        PosInAnteCart(2) = 0.0;
    } else {
        PosInAnteCart(2) = source(0) * std::sqrt(1 - source(1) * source(1) - source(2) * source(2));
    }

    return AnteCart2AntePolar(PosInAnteCart);
}
arma::vec3 CoordTrans::Sine2AntePolar(const arma::vec3 &source)
{
    /**
        function Coord = Sine2AntePolar(source)
        %AntePolar2Sine 进行从正弦空间坐标系到天线阵面球坐标系的转换
        % 输入参数：、**、
        %   source      目标在正弦空间坐标系下的坐标，输入形式为[rt,alpha,beta]'的三维列向量（距离、方位偏差、俯仰偏差），单位分别为m，rad，rad
        % 输出参数：
        %   Coord       目标在天线阵面球坐标系下的坐标，输出形式为[rt,az,el]'的三维列向量（距离、方位角、俯仰角），单位分别为m，rad，rad

        PosInAnteCart = zeros(3,1);
        PosInAnteCart(1) = source(1)*source(2);
        PosInAnteCart(2) = source(1)*source(3);

        if source(2)*source(2) + source(3)*source(3) > source(1)
            PosInAnteCart(3) = 0.0;
        else
            PosInAnteCart(3) = source(1)*sqrt(1 - source(2)*source(2)- source(3)*source(3));
        end

        Coord = AnteCart2AntePolar(PosInAnteCart);

        end 
     */

    arma::vec3 PosInAnteCart = arma::zeros<arma::vec>(3);

    PosInAnteCart(0) = source(0) * source(1);
    PosInAnteCart(1) = source(0) * source(2);

    if (source(1) * source(1) + source(2) * source(2) > source(0)) {
        PosInAnteCart(2) = 0.0;
    } else {
        PosInAnteCart(2) = source(0) * std::sqrt(1 - source(1) * source(1) - source(2) * source(2));
    }

    return AnteCart2AntePolar(PosInAnteCart);
}
arma::vec3 CoordTrans::AnteCart2AntePolar(const arma::vec3 &source)
{
    
    /**
        function Coord = AnteCart2AntePolar(source)
        %AnteCart2AntePolar 进行从天线阵面直角坐标系到天线阵面球坐标系的转换
        % 输入参数：
        %   source      目标在天线阵面直角坐标系下的坐标，输入形式为[x,y,z]'的三维列向量，单位均为m
        % 输出参数：
        %   Coord       目标在天线阵面球坐标系下的坐标，输出形式为[rt,az,el]'的三维列向量（距离、方位角、俯仰角），单位分别为m，rad，rad

        Coord = zeros(3,1);

        if source(1) == 0 && source(2) == 0 && source(3) == 0
            Coord(1) = 0.0;
            Coord(2) = 0.0;
            Coord(3) = 0.0;
        else
            % 首先计算斜距
            Coord(1) = norm(source);
            
            if source(1) == 0 && source(2) ==0
                Coord(2) = 0.0;
            else
                % 注意这里是x^2 + y^2，它是由天线阵面坐标系决定的
                d = source(1) / norm([source(1),source(2)]);
                % 执行门限判决操作
                d = Saturate(d,1.0);
                
                % 求解方位角Phi
                if source(2) >= 0
                    Coord(2) = acos(d);
                else
                    Coord(2) = -acos(d);
                end
            end
            
            % 最后求解俯仰角Theta
            % 注意：这里和一般的俯仰角定义并不一致，是与天线阵面法线的夹角，取值范围为[0,pi]
            d = source(3)/Coord(1);
            d = Saturate(d,1.0);
            Coord(3) = acos(d);
        end

        end
     */

    

    arma::vec3 Coord = arma::zeros<arma::vec>(3);

    if (source(0) == 0 && source(1) == 0 && source(2) == 0) {
        Coord(0) = 0.0;
        Coord(1) = 0.0;
        Coord(2) = 0.0;
    } else {
        // 首先计算斜距
        Coord(0) = arma::norm(source);

        if (source(0) == 0 && source(1) == 0) {
            Coord(1) = 0.0;
        } else {
            // 注意这里是x^2 + y^2，它是由天线阵面坐标系决定的
            double d = source(0) / arma::norm(arma::vec({source(0), source(1)}));
            // 执行门限判决操作
            d = Utilities::Saturate(d, 1.0);

            // 求解方位角Phi
            if (source(1) >= 0) {
                Coord(1) = std::acos(d);
            } else {
                Coord(1) = -std::acos(d);
            }
        }

        // 最后求解俯仰角Theta
        // 注意：这里和一般的俯仰角定义并不一致，是与天线阵面法线的夹角，取值范围为[0,pi]
        double d = source(2) / Coord(0);
        d = Utilities::Saturate(d, 1.0);
        Coord(2) = std::acos(d);
    }

    return Coord;
}
arma::vec3 CoordTrans::AnteCart2BeamCart(const arma::vec3 &source, const double BeamAz, const double BeamEl)
{
    /**
     * function Coord = AnteCart2BeamCart(source, BeamAz, BeamEl)
        %AnteCart2RadarCart 进行从天线阵面直角坐标系到波束指向直角坐标系的转换
        % 输入参数：
        %   source      目标在天线阵面直角坐标系下的坐标，输入形式为[x,y,z]'的三维列向量，单位均为m
        %   BeamAz      波束指向在天线阵面球坐标系内的方位角,rad
        %   BeamEl      波束指向在天线阵面球坐标系内的俯仰角,rad
        % 输出参数：
        %   Coord       在雷达站直角坐标系表示的坐标值，输入形式为[x,y,z]'的三维列向量，单位均为m

        % 经过两次旋转得到，首先绕OZ轴旋转BeamAz，然后绕新的OY轴旋转BeamEl
        % [注意]:上述两个角度已经考虑了正负取值，无需再叠加负号
        CT = Ry(BeamEl)*Rz(BeamAz);

        Coord = CT*source;

        end
    */
    arma::mat33 CT = Ry(BeamEl) * Rz(BeamAz);

    return CT * source;
}
arma::vec3 CoordTrans::AnteCart2RadarCart(const arma::vec3 &source, const double az, const double el)
{
    /**
     * function Coord = AnteCart2RadarCart(source, az, el)
        %AnteCart2RadarCart 进行从天线阵面直角坐标系到雷达站直角坐标系的转换
        % 输入参数：
        %   source      目标在天线阵面直角坐标系下的坐标，输入形式为[x,y,z]'的三维列向量，单位均为m
        %   az          天线阵面方位角,rad
        %   el          天线阵面倾角(俯仰角),rad
        % 输出参数：
        %   Coord       在雷达站直角坐标系表示的坐标值，输入形式为[x,y,z]'的三维列向量，单位均为m

        CT = Rx(-el)*Ry(-(az-pi/2));

        Coord = CT'*source;

        end
    */
    arma::mat33 CT = Rx(-el) * Ry(-(az - arma::datum::pi / 2));
    
    return CT.t() * source;
}

arma::vec3 CoordTrans::AntePolar2AnteCart(const arma::vec3 &source)
{
    /**
     * function Coord = AntePolar2AnteCart(source)
        %AntePolar2RadarPolar 进行从天线阵面球坐标系到天线阵面直角坐标系的转换
        % 输入参数：
        %   source      目标在天线阵面球坐标系下的坐标，输入形式为[rt,az,el]'的三维列向量（距离、方位角、俯仰角），单位分别为m，rad，rad
        % 输出参数：
        %   Coord       目标在天线阵面直角坐标系下的坐标，输出形式为[x,y,z]'的三维列向量，单位均为m

        Coord = zeros(3,1);

        Coord(1) = source(1)*sin(source(3))*cos(source(2));
        Coord(2) = source(1)*sin(source(3))*sin(source(2));
        Coord(3) = source(1)*cos(source(3));

        end
    */
    arma::vec3 Coord = arma::zeros<arma::vec>(3);

    Coord(0) = source(0) * std::sin(source(2)) * std::cos(source(1));
    Coord(1) = source(0) * std::sin(source(2)) * std::sin(source(1));
    Coord(2) = source(0) * std::cos(source(2));

    return Coord;
}

arma::vec2 CoordTrans::AntePolar2Orient(const double BeamAz, const double BeamEl, const double TargetAz, const double TargetEl)
{
    /**
     * function Coord = AntePolar2Orient(BeamAz,BeamEl,TargetAz,TargetEl)
        %AntePolar2Orient   从天线阵面球坐标系到波位方位指向坐标系的转换
        % 输入参数：
        %   BeamAz          雷达波束在天线阵面球坐标系内的方位角，rad
        %   BeamEl          雷达波束在天线阵面球坐标系内的俯仰角，rad
        %   TargetAz        目标在天线阵面球坐标系内的方位角，rad
        %   TargetEl        目标在天线阵面球坐标系内的俯仰角，rad
        % 输出参数：
        %   Coord           目标在波位指向方位坐标系下的坐标，输出形式为[alpha,beta]'的二维列向量（方位偏差、俯仰偏差），单位分别为rad，rad

        % 得到目标在天线阵面球坐标系内的坐标值
        TarInAntePolar = [1.0,TargetAz,TargetEl]';

        % 将其转换回天线阵面直角坐标系内
        TargetInAnteCart = AntePolar2AnteCart(TarInAntePolar);

        % 结合波束指向，转换至波束指向直角坐标系内
        TargetInBeamcart = AnteCart2BeamCart(TargetInAnteCart, BeamAz, BeamEl);

        % 最终转换至指向坐标系内
        Coord = BeamCart2Orient(TargetInBeamcart);

        end
    */
    arma::vec3 TarInAntePolar = {1.0, TargetAz, TargetEl};

    arma::vec3 TargetInAnteCart = AntePolar2AnteCart(TarInAntePolar);

    arma::vec3 TargetInBeamcart = AnteCart2BeamCart(TargetInAnteCart, BeamAz, BeamEl);

    return BeamCart2Orient(TargetInBeamcart);
}

arma::vec2 CoordTrans::AntePolar2Orient_G(const double BeamAz, const double BeamEl)
{
    /**
     *  function Coord = AntePolar2Orient_G(BeamAz,BeamEl)
        %AntePolar2Orient_G 进行从天线阵面球坐标系到方位指向坐标系的转换(这里特指波位！)
        % 输入参数：
        %   BeamAz          阵面球坐标系下的方位角，rad
        %   BeamEl          阵面球坐标系下的俯仰角，rad
        % 输出参数：
        %   Coord           在方位指向坐标系下的坐标，输出形式为[alpha,beta]'的二维列向量（方位偏差、俯仰偏差），单位分别为rad，rad

        Coord = zeros(2,1);

        Coord(1) = atan(tan(BeamEl)*cos(BeamAz)); 
        Coord(2) = atan(tan(BeamEl)*sin(BeamAz));

        end
    */
    arma::vec2 Coord = arma::zeros<arma::vec>(2);

    Coord(0) = std::atan(std::tan(BeamEl) * std::cos(BeamAz));
    Coord(1) = std::atan(std::tan(BeamEl) * std::sin(BeamAz));

    return Coord;

}

arma::vec3 CoordTrans::AntePolar2RadarPolar(const arma::vec3 &source, const double az, const double el)
{
    /**
     * function Coord = AntePolar2RadarPolar(source,az,el)
        %AntePolar2RadarPolar   进行从天线阵面球坐标系到雷达站球坐标系之间的转换
        % 输入参数：
        %   source      目标在天线阵面球坐标系下的坐标，输入形式为[rt,az,el]'的三维列向量（距离、方位角、俯仰角），单位分别为m，rad，rad
        %   az          阵面方位角，rad
        %   el          阵面俯仰角，rad
        % 输出参数：
        %   Coord       在雷达站球坐标系表示的坐标值，输出形式为[rt,az,el]'的三维列向量（距离、方位角、俯仰角），单位分别为m，rad，rad

        PosInAnteCart = AntePolar2AnteCart(source);

        PosInRadarCart = AnteCart2RadarCart(PosInAnteCart, az, el);

        Coord = RadarCart2RadarPolar(PosInRadarCart);

        end
    */
    arma::vec3 PosInAnteCart = AntePolar2AnteCart(source);

    arma::vec3 PosInRadarCart = AnteCart2RadarCart(PosInAnteCart, az, el);

    return RadarCart2RadarPolar(PosInRadarCart);
   
}

arma::vec3 CoordTrans::AntePolar2Sine(const arma::vec3 &source)
{
    /**
     * function Coord = AntePolar2Sine(source)
        %AntePolar2Sine 进行从天线阵面球坐标系到正弦空间坐标系的转换
        % 输入参数：
        %   source      目标在天线阵面球坐标系下的坐标，输入形式为[rt,az,el]'的三维列向量（距离、方位角、俯仰角），单位分别为m，rad，rad
        % 输出参数：
        %   Coord       目标在正弦空间坐标系下的坐标，输出形式为[rt,alpha,beta]'的三维列向量（距离、方位偏差、俯仰偏差），单位分别为m，rad，rad

        Coord = zeros(3,1);

        Coord(1) = source(1);
        Coord(2) = sin(source(3))*cos(source(2));
        Coord(3) = sin(source(3))*sin(source(2));

        end
    */
    arma::vec3 Coord = arma::zeros<arma::vec>(3);

    Coord(0) = source(0);
    Coord(1) = std::sin(source(2)) * std::cos(source(1));
    Coord(2) = std::sin(source(2)) * std::sin(source(1));

    return Coord;
}

arma::vec3 CoordTrans::BeamCart2AnteCart(const arma::vec3 &source, const double BeamAz, const double BeamEl)
{
    /**
     *  function Coord = BeamCart2AnteCart(source,BeamAz,BeamEl)
        %BeamCart2AnteCart 进行从波束指向直角坐标系到天线阵面直角坐标系的转换
        % 输入参数：
        %   source      目标在波束指向直角坐标系下的坐标，输入形式为[x,y,z]'的三维列向量，单位均为m
        %   BeamAz      当前波位在天线阵面球坐标系内的方位角，rad
        %   BeamEl      当前波位在天线阵面球坐标系内的俯仰角，rad
        % 输出参数：
        %   Coord       目标在天线阵面直角坐标系下的坐标，输出形式为[x,y,z]'的三维列向量，单位均为m

        CT = Ry(BeamEl)*Rz(BeamAz);

        Coord = CT'*source;

        end
    */
    arma::mat33 CT = Ry(BeamEl) * Rz(BeamAz);

    return CT.t() * source;


}

arma::vec2 CoordTrans::BeamCart2Orient(const arma::vec3 &source)
{
    /**
     * function Coord = BeamCart2Orient(source)
        %BeamCart2Orient 进行从波束指向直角坐标系到指向方位坐标系的转换
        % 输入参数：
        %   source      目标在波束指向直角坐标系下的坐标，输入形式为[x,y,z]'的三维列向量，单位均为m
        % 输出参数：
        %   Coord       在指向方位坐标系，输入形式为[Alpha,Beta]'的二维列向量，单位均为rad

        Coord = zeros(2,1);

        Coord(1) = atan(source(1)/source(3));
        Coord(2) = atan(source(2)/source(3));

        end
    */
    arma::vec2 Coord = arma::zeros<arma::vec>(2);

    Coord(0) = std::atan(source(0) / source(2));
    Coord(1) = std::atan(source(1) / source(2));

    return Coord;
}

arma::vec3 CoordTrans::Orient2BeamCart(const arma::vec2 &source)
{
    /**
     *  function Coord = Orient2BeamCart(source)
        %Orient2BeamCart 进行从波束指向方位坐标系到波束指向直角坐标系的转换
        % 输入参数：
        %   source      目标在波束指向方位坐标系，输入形式为[Alpha,Beta]'的二维列向量，单位均为rad
        % 输出参数：
        %   Coord       目标在波束指向直角坐标系下的坐标，输入形式为[x,y,z]'的三维列向量，单位均为m

        Coord = zeros(3,1);

        Alpha = source(1);
        Beta = source(2);

        u = sqrt(cos(Alpha)^2 + cos(Beta)^2*sin(Alpha)^2);

        Coord(1) = sin(Alpha)*cos(Beta)/u;
        Coord(2) = cos(Alpha)*sin(Beta)/u;
        Coord(3) = cos(Alpha)*cos(Beta)/u;

        end
    */
    arma::vec3 Coord = arma::zeros<arma::vec>(3);

    double Alpha = source(0);
    double Beta = source(1);

    double u = std::sqrt(std::cos(Alpha) * std::cos(Alpha) + std::cos(Beta) * std::cos(Beta) * std::sin(Alpha) * std::sin(Alpha));

    Coord(0) = std::sin(Alpha) * std::cos(Beta) / u;
    Coord(1) = std::cos(Alpha) * std::sin(Beta) / u;
    Coord(2) = std::cos(Alpha) * std::cos(Beta) / u;

    return Coord;

}

arma::vec3 CoordTrans::Orient2FronPolar(const arma::vec2 &source, const double BeamAz, const double BeamEl)
{
    /**
     *  function Coord = Orient2FronPolar(source,BeamAz,BeamEl)
        %Orient2FronPolar 进行从波束指向方位坐标系到平面阵列球坐标系的转换
        % 输入参数：
        %   source      目标在波束指向方位坐标系下的坐标，输入形式为[Alpha,Beta]'的二维列向量，单位均为rad
        %   BeamAz      雷达波束在天线阵面球坐标系内的方位角，rad
        %   BeamEl      雷达波束在天线阵面球坐标系内的俯仰角，rad
        % 输出参数：
        %   Coord       在平面阵列球坐标系表示的坐标值，输出形式为[rt,az,el]'的三维列向量（距离、方位角、俯仰角），单位分别为m，rad，rad

        % 从波束指向方位坐标系转至波束指向直角坐标系内
        BeamCart = Orient2BeamCart(source);

        % 进一步转换至天线阵面直角坐标系内
        AnteCart = BeamCart2AnteCart(BeamCart,BeamAz,BeamEl);

        % 转化至平面阵列直角系内
        FronCart = AnteCart2FronCart(AnteCart);

        % 最后转换至球坐标系内
        Coord = FronCart2FronPolar(FronCart);

        end
    */

    arma::vec3 BeamCart = Orient2BeamCart(source);

    arma::vec3 AnteCart = BeamCart2AnteCart(BeamCart, BeamAz, BeamEl);

    arma::vec3 FronCart = AnteCart2FronCart(AnteCart);

    return FronCart2FronPolar(FronCart);
}

arma::vec3 CoordTrans::Orient2RadarPolar(const arma::vec2 &source, const double BeamAz, const double BeamEl, const double AntAz, const double AntEl)
{
    /**
     *  function Coord = Orient2RadarPolar(source,BeamAz,BeamEl,AntAz,AntEl)
        %Orient2RadarPolar 进行从波束指向方位坐标系到雷达站球坐标系的转换
        % 输入参数：
        %   source      目标在波束指向方位坐标系下的坐标，输入形式为[Alpha,Beta]'的二维列向量，单位均为rad
        %   BeamAz      雷达波束在天线阵面球坐标系内的方位角，rad
        %   BeamEl      雷达波束在天线阵面球坐标系内的俯仰角，rad
        %   AntAz       天线阵面方位角,rad
        %   AntEl       天线阵面倾角(俯仰角),rad
        % 输出参数：
        %   Coord       在雷达站球坐标系表示的坐标值，输出形式为[rt,az,el]'的三维列向量（距离、方位角、俯仰角），单位分别为m，rad，rad

        % 从波束指向方位坐标系转至波束指向直角坐标系内
        BeamCart = Orient2BeamCart(source);

        % 进一步转换至天线阵面直角坐标系内
        AnteCart = BeamCart2AnteCart(BeamCart,BeamAz,BeamEl);

        % 转至雷达站直角坐标系内
        RadarCart = AnteCart2RadarCart(AnteCart, AntAz, AntEl);

        % 最后转至雷达站球坐标系内
        Coord = RadarCart2RadarPolar(RadarCart);

        end
    */
    arma::vec3 BeamCart = Orient2BeamCart(source);

    arma::vec3 AnteCart = BeamCart2AnteCart(BeamCart, BeamAz, BeamEl);

    arma::vec3 RadarCart = AnteCart2RadarCart(AnteCart, AntAz, AntEl);

    return RadarCart2RadarPolar(RadarCart);

}

arma::vec3 CoordTrans::Orient2Sine(const arma::vec2 &source, const double BeamAz, const double BeamEl)
{
    /**
     * 
        function Coord = Orient2Sine(source,BeamAz,BeamEl)
        %AntePolar2Sine 进行从波束指向方位坐标系到正弦空间坐标系的转换
        % 输入参数：
        %   source      目标在波束指向方位坐标系下的坐标，输入形式为[Alpha,Beta]'的二维列向量，单位均为rad
        %   BeamAz      雷达波束在天线阵面球坐标系内的方位角，rad
        %   BeamEl      雷达波束在天线阵面球坐标系内的俯仰角，rad
        % 输出参数：
        %   Coord       目标在正弦空间坐标系下的坐标，输出形式为[rt,alpha,beta]'的三维列向量（距离、方位偏差、俯仰偏差），单位分别为m，rad，rad

        % 从波束指向方位坐标系转至波束指向直角坐标系内
        BeamCart = Orient2BeamCart(source);

        % 进一步转换至天线阵面直角坐标系内
        AnteCart = BeamCart2AnteCart(BeamCart,BeamAz,BeamEl);

        % 转换至天线阵面球坐标系内
        AntePolar = AnteCart2AntePolar(AnteCart);

        % 最后转至正弦空间坐标系内
        Coord = AntePolar2Sine(AntePolar);

        end
    */
    arma::vec3 BeamCart = Orient2BeamCart(source);

    arma::vec3 AnteCart = BeamCart2AnteCart(BeamCart, BeamAz, BeamEl);

    arma::vec3 AntePolar = AnteCart2AntePolar(AnteCart);

    return AntePolar2Sine(AntePolar);
}

arma::vec3 CoordTrans::Radar2Origin(const arma::vec3 &coord, const arma::vec3 &src, const arma::vec3 &dst, const std::string &Flag)
{
    /**
     * function Result = Radar2Origin(coord,src,dst,Flag)
        %Radar2Origin   进行从雷达站心系到参考坐标系(发射系)的相互转换
        % 输入参数：
        %   coord       目标在源坐标系内的坐标，可以是直角坐标，或者是球坐标
        %   src         源坐标系的位置(直角坐标，参考坐标系内表述)
        %   dst         目标坐标系的位置(直角坐标，参考坐标系内表述)
        %   Flag        坐标系类型，直角坐标('Cart')，或者是球坐标('Polar')
        % 输出参数：
        %   Coord       目标在目的坐标系内的坐标

        if strcmp(Flag,'Cart')
            % 直接进行直角坐标系转换
            Result = RadarCart2RadarPolar(coord + src - dst);
        else
            Cart = RadarPolar2RadarCart(coord);
            Result = RadarCart2RadarPolar(Cart + src - dst);
        end

        end
    */
    if (Flag == "Cart") {
        return RadarCart2RadarPolar(coord + src - dst);
    } else {
        arma::vec3 Cart = RadarPolar2RadarCart(coord);
        return RadarCart2RadarPolar(Cart + src - dst);
    }
}

arma::vec3 CoordTrans::RadarCart2AntePolar(const arma::vec3 &source, const double az, const double el)
{
    /**
     * function Coord = RadarCart2AntePolar(source,az,el)
        %RadarPolar2AntePolar 进行从雷达站球坐标系到天线阵面球坐标系的转换
        % 输入参数：
        %   source      目标在雷达站球坐标系下的坐标，输入形式为[rt,az,el]'的三维列向量（距离、方位角、俯仰角），单位分别为m，rad，rad
        %   az          天线阵面方位角，rad
        %   el          天线阵面俯仰角，rad
        % 输出参数：
        %   Coord       在天线阵面球坐标系表示的坐标值，输出形式为[rt,az,el]'的三维列向量（距离、方位角、俯仰角），单位分别为m，rad，rad

        % 注意绕OY轴旋转的角度方向取值
        CT = Rx(-el)*Ry(-(az-pi/2));

        PosInAnteCart = CT*source;

        % 最后转换为阵面球坐标系
        Coord = AnteCart2AntePolar(PosInAnteCart);

        end
    */
    arma::mat33 CT = Rx(-el) * Ry(-(az - arma::datum::pi / 2));

    arma::vec3 PosInAnteCart = CT * source;

    return AnteCart2AntePolar(PosInAnteCart);
}

arma::vec3 CoordTrans::RadarCart2RadarPolar(const arma::vec3 &source)
{
    /**
     * function Coord = RadarCart2RadarPolar(source)
        %RadarCart2RadarPolar 进行从雷达站直角坐标系到雷达站球坐标系的转换
        % 输入参数：
        %   source      目标在雷达站直角坐标系下的坐标，输入形式为[x,y,z]'的三维列向量，单位均为m
        % 输出参数：
        %   Coord       目标在雷达站球坐标系下的坐标，输出形式为[rt,az,el]'的三维列向量（距离、方位角、俯仰角），单位分别为m，rad，rad

        Coord = zeros(3,1);

        if source(1) == 0 && source(2) == 0 && source(3) == 0
            Coord(1) = 0.0;
            Coord(2) = 0.0;
            Coord(3) = 0.0;
        else
            % 首先计算斜距
            Coord(1) = norm(source);
            
            if source(1) == 0 && source(3) ==0
                Coord(2) = 0.0;
            else
                d = source(1) / norm([source(1),source(3)]);
                % 执行门限判决操作
                d = Saturate(d,1.0);
                
                % 求解方位角Phi
                % [注意]：在这里定义了方位角的正值方向，即北偏东为正值，Phi取值范围为[-pi,pi]
                if source(3) >= 0
                    Coord(2) = acos(d);
                else
                    Coord(2) = -acos(d);
                end
            end
            
            % 最后求解俯仰角Theta
            d = source(2)/Coord(1);
            d = Saturate(d,1.0);
            
            % [注意]：在这里定义了俯仰角的正值方向，即水平面以上为正值，Theta取值范围为[-pi/2,pi/2]
            Coord(3) = asin(d);
        end

        end
    */
    arma::vec3 Coord = arma::zeros<arma::vec>(3);

    if (source(0) == 0 && source(1) == 0 && source(2) == 0) {
        Coord(0) = 0.0;
        Coord(1) = 0.0;
        Coord(2) = 0.0;
    } else {
        Coord(0) = arma::norm(source);

        if (source(0) == 0 && source(2) == 0) {
            Coord(1) = 0.0;
        } else {
            double d = source(0) / arma::norm(arma::vec({source(0), source(2)}));
            d = Utilities::Saturate(d, 1.0);

            if (source(2) >= 0) {
                Coord(1) = std::acos(d);
            } else {
                Coord(1) = -std::acos(d);
            }
        }

        double d = source(1) / Coord(0);
        d = Utilities::Saturate(d, 1.0);

        Coord(2) = std::asin(d);
    }

    return Coord;
}

arma::vec3 CoordTrans::RadarPolar2AntePolar(const arma::vec3 &source, const double az, const double el)
{
    /**
     * function Coord = RadarPolar2AntePolar(source,az,el)
        %RadarPolar2AntePolar 进行从雷达站球坐标系到天线阵面球坐标系的转换
        % 输入参数：
        %   source      目标在雷达站球坐标系下的坐标，输入形式为[rt,az,el]'的三维列向量（距离、方位角、俯仰角），单位分别为m，rad，rad
        %   az          天线阵面方位角，rad
        %   el          天线阵面俯仰角，rad
        % 输出参数：
        %   Coord       在天线阵面球坐标系表示的坐标值，输出形式为[rt,az,el]'的三维列向量（距离、方位角、俯仰角），单位分别为m，rad，rad

        % 从雷达站球坐标系转换至雷达站直角坐标系内
        PosInRadarCart = RadarPolar2RadarCart(source);

        % 注意绕OY轴旋转的角度方向取值
        % 计算旋转矩阵
        CT = Rx(-el)*Ry(-(az-pi/2));

        % 将坐标从雷达站直角坐标系转换至天线直角坐标系内
        PosInAnteCart = CT*PosInRadarCart;

        % 最后转换为阵面球坐标系
        Coord = AnteCart2AntePolar(PosInAnteCart);

        end
    */
    arma::vec3 PosInRadarCart = RadarPolar2RadarCart(source);

    arma::mat33 CT = Rx(-el) * Ry(-(az - arma::datum::pi / 2));

    arma::vec3 PosInAnteCart = CT * PosInRadarCart;

    return AnteCart2AntePolar(PosInAnteCart);
}

arma::vec3 CoordTrans::RadarPolar2RadarCart(const arma::vec3 &source)
{
    /**
     * function Coord = RadarPolar2RadarCart(source)
        %RadarPolar2RadarCart 进行从雷达站球坐标系到雷达站直角坐标系的转换
        % 输入参数：
        %   source      目标在雷达站球坐标系下的坐标，输入形式为[rt,az,el]'的三维列向量（距离、方位角、俯仰角），单位分别为m，rad，rad
        % 输出参数：
        %   Coord       在雷达站直角坐标系表示的坐标值，输出形式为[x,y,z]'的三维列向量（距离分量），单位分别为m，m，m

        Coord = zeros(3,1);

        % 注意方位角、俯仰角的正负定义
        Coord(1) = source(1)*cos(source(3))*cos(source(2));
        Coord(2) = source(1)*sin(source(3));
        Coord(3) = source(1)*cos(source(3))*sin(source(2));

        end
    */
    arma::vec3 Coord = arma::zeros<arma::vec>(3);

    Coord(0) = source(0) * std::cos(source(2)) * std::cos(source(1));
    Coord(1) = source(0) * std::sin(source(2));
    Coord(2) = source(0) * std::cos(source(2)) * std::sin(source(1));

    return Coord;
}

arma::vec3 CoordTrans::FronCart2FronPolar(const arma::vec3 &source)
{
    /**
     * function Coord = FronCart2FronPolar(source)
        %FronCart2FronPolar 进行从平面阵列直角坐标系到平面阵列球坐标系的转换
        % 输入参数：
        %   source      目标在平面阵列直角坐标系下的坐标，输入形式为[x,y,z]'的三维列向量，单位均为m
        % 输出参数：
        %   Coord       目标在平面阵列球坐标系下的坐标，输出形式为[rt,az,el]'的三维列向量（距离、方位角、俯仰角），单位分别为m，rad，rad

        Coord = zeros(3,1);

        if source(1) == 0 && source(2) == 0 && source(3) == 0
            Coord(1) = 0.0;
            Coord(2) = 0.0;
            Coord(3) = 0.0;
        else
            % 首先计算斜距
            Coord(1) = norm(source);
            
            if source(1) == 0 && source(2) ==0
                Coord(2) = 0.0;
            else
                % 注意这里是x^2 + y^2，它是由平面阵列坐标系决定的
                d = source(1) / norm([source(1),source(2)]);
                % 执行门限判决操作
                d = Saturate(d, 1.0);
                
                % 求解方位角Phi
                if source(2) >= 0
                    Coord(2) = acos(d);
                else
                    Coord(2) = -acos(d);
                end
            end
            
            % 最后求解俯仰角Theta，即与OXY平面的夹角
            d = source(3)/Coord(1);
            d = Saturate(d,1.0);
            Coord(3) = asin(d);
        end

        end
    */

    arma::vec3 Coord = arma::zeros<arma::vec>(3);

    if (source(0) == 0 && source(1) == 0 && source(2) == 0) {
        Coord(0) = 0.0;
        Coord(1) = 0.0;
        Coord(2) = 0.0;
    } else {
        Coord(0) = arma::norm(source);

        if (source(0) == 0 && source(1) == 0) {
            Coord(1) = 0.0;
        } else {
            double d = source(0) / arma::norm(arma::vec({source(0), source(1)}));
            d = Utilities::Saturate(d, 1.0);

            if (source(1) >= 0) {
                Coord(1) = std::acos(d);
            } else {
                Coord(1) = -std::acos(d);
            }
        }

        double d = source(2) / Coord(0);
        d = Utilities::Saturate(d, 1.0);

        Coord(2) = std::asin(d);
    }

    return Coord;
}

arma::vec3 CoordTrans::FronCart2RadarCart(const arma::vec3 &source, const double az, const double el)
{
    /**
     * function Coord = FronCart2RadarCart(source,az,el)
        %FronCart2RadarCart 进行从平面阵列直角坐标系到雷达站球坐标系的转换
        % 输入参数：
        %   source      目标在平面阵列直角坐标系下的坐标，输入形式为[x,y,z]'的三维列向量，单位均为m
        %   az          天线阵面方位角，rad
        %   el          天线阵面俯仰角，rad
        % 输出参数：
        %   Coord       目标在雷达站球坐标系下的坐标，输出形式为[x,y,z]'的三维列向量，单位均为m

        % 注意绕OY轴旋转的角度方向取值
        CT = Rx(-pi/2)*Rz(el)*Ry(-az);

        Coord = CT'*source;

        end
    */
    arma::mat33 CT = Rx(-arma::datum::pi / 2) * Rz(el) * Ry(-az);

    return CT.t() * source;

}

arma::vec3 CoordTrans::FronPolar2FronCart(const arma::vec3 &source)
{
    /**
     * function Coord = FronPolar2FronCart(source)
        %FronPolar2FronCart 进行从平面阵列球坐标系到平面阵列直角坐标系的转换
        % 输入参数：
        %   source      目标在平面阵列球坐标系下的坐标，输入形式为[rt,az,el]'的三维列向量（距离、方位角、俯仰角），单位分别为m，rad，rad
        % 输出参数：
        %   Coord       目标在平面阵列直角坐标系下的坐标，输出形式为[x,y,z]'的三维列向量，单位均为m

        Coord = zeros(3,1);

        Coord(1) = source(1)*cos(source(3))*cos(source(2));
        Coord(2) = source(1)*cos(source(3))*sin(source(2));
        Coord(3) = source(1)*sin(source(3));

        end
    */
    arma::vec3 Coord = arma::zeros<arma::vec>(3);

    Coord(0) = source(0) * std::cos(source(2)) * std::cos(source(1));
    Coord(1) = source(0) * std::cos(source(2)) * std::sin(source(1));
    Coord(2) = source(0) * std::sin(source(2));

    return Coord;

}

arma::vec3 CoordTrans::RadarCart2FronCart(const arma::vec3 &source, const double az, const double el)
{
    /**
     * function Coord = RadarCart2FronCart(source,az,el)
        %RadarCart2FronCart 进行从雷达站直角坐标系到平面阵列直角坐标系的转换
        % 输入参数：
        %   source      目标在雷达站直角坐标系下的坐标，输入形式为[x,y,z]'的三维列向量（北向、天向、东向），单位均为m
        %   az          天线阵面方位角，rad
        %   el          天线阵面俯仰角，rad
        % 输出参数：
        %   Coord       在平面阵列直角坐标系表示的坐标值，输出形式为[x,y,z]'的三维列向量（北向、天向、东向），单位均为m

        % 注意绕OY轴旋转的角度方向取值
        CT = Rx(-pi/2)*Rz(el)*Ry(-az);

        Coord = CT*source;

        end
    */
    arma::mat33 CT = Rx(-arma::datum::pi / 2) * Rz(el) * Ry(-az);

    return CT * source;
}

arma::vec3 CoordTrans::RadarCart2FronPolar(const arma::vec3 &source, const double az, const double el)
{
    /**
     * function Coord = RadarCart2FronPolar(source,az,el)
        %RadarCart2FronCart 进行从雷达站直角坐标系到平面阵列球坐标系的转换
        % 输入参数：
        %   source      目标在雷达站直角坐标系下的坐标，输入形式为[x,y,z]'的三维列向量（北向、天向、东向），单位均为m
        %   az          天线阵面方位角，rad
        %   el          天线阵面俯仰角，rad
        % 输出参数：
        %   Coord       在平面阵列球坐标系表示的坐标值，输出形式为[rt,az,el]'的三维列向量（距离、方位角、俯仰角），单位分别为m，rad，rad

        % 注意绕OY轴旋转的角度方向取值
        CT = Rx(-pi/2)*Rz(el)*Ry(-az);

        Coord = CT*source;

        % 最终转换至平面阵列球坐标系内
        Coord = FronCart2FronPolar(Coord);

        end
    */
    arma::mat33 CT = Rx(-arma::datum::pi / 2) * Rz(el) * Ry(-az);

    return FronCart2FronPolar(CT * source);

}

arma::vec3 CoordTrans::AnteCart2FronCart(const arma::vec3 &source)
{
    /**
     * function Coord = AnteCart2FronCart(source)
        %AnteCart2FronCart 进行从天线阵面直角坐标系到平面阵列直角坐标系的转换
        % 输入参数：
        %   source      目标在天线阵面直角坐标系下的坐标，输入形式为[x,y,z]'的三维列向量（北向、天向、东向），单位均为m
        % 输出参数：
        %   Coord       在平面阵列直角坐标系表示的坐标值，输出形式为[x,y,z]'的三维列向量（北向、天向、东向），单位均为m

        % 注意绕OY轴旋转的角度方向取值
        Trans = Rx(-pi/2.0)*Ry(-pi/2.0);

        Coord = Trans*source;

        end
    */
    arma::mat33 Trans = Rx(-arma::datum::pi / 2.0) * Ry(-arma::datum::pi / 2.0);

    return Trans * source;
}

arma::mat33 CoordTrans::Rx(const double phi)
{
    
    /**
        %Rx      绕OX轴正向旋转得到的转移矩阵（注：正向指的是逆向逆时针）
        % 输入参数
        %   phi          绕OX轴正向旋转的角度，单位为rad
        %
        % 输出参数
        %   TranMatrix    转移矩阵，即DCM矩阵，3*3维   
        % 
        % LastModifyDate: 19:00 pm, Mar. 22, 2010
        % 
        TranMatrix = [1       0          0
                    0    cos(phi)   sin(phi)
                    0    -sin(phi)  cos(phi)];
    */
    arma::mat33 TranMatrix = arma::mat33({{1, 0, 0}, {0, std::cos(phi), std::sin(phi)}, {0, -std::sin(phi), std::cos(phi)}});
    return TranMatrix;
}
arma::mat33 CoordTrans::Ry(const double alpha)
{
    /**
     * %Ry      绕OY轴正向旋转得到的转移矩阵（注：正向指的是逆向逆时针）
        % 输入参数
        %   alpha         绕OY轴正向旋转的角度，单位为rad
        %
        % 输出参数
        %   TranMatrix    转移矩阵，即DCM矩阵，3*3维   
        % 
        % LastModifyDate: 19:00 pm, Nov. 21, 2006
        % 

        TranMatrix = [cos(alpha)    0   -sin(alpha)
                        0         1        0
                    sin(alpha)    0    cos(alpha)];
    */
    arma::mat33 TranMatrix = arma::mat33({{std::cos(alpha), 0, -std::sin(alpha)}, {0, 1, 0}, {std::sin(alpha), 0, std::cos(alpha)}});
    return TranMatrix;
}
arma::mat33 CoordTrans::Rz(const double phi)
{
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
        TranMatrix = [cos(phi)    sin(phi)   0
                    -sin(phi)    cos(phi)   0
                        0          0       1];
    */
    arma::mat33 TranMatrix = arma::mat33({{std::cos(phi), std::sin(phi), 0}, {-std::sin(phi), std::cos(phi), 0}, {0, 0, 1}});
    return TranMatrix;
}
}
