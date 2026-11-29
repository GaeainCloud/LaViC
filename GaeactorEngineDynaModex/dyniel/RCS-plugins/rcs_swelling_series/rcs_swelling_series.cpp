#include "rcs_swelling_series.h"

rcs_swelling_series::rcs_swelling_series(QObject *parent)
    : rcsmdl::RCSBase(parent)
{
    load_config_from_json(this->native_plugin_name_);
}

rcs_swelling_series::~rcs_swelling_series()
{
}

rcsmdl::RCSBase *rcs_swelling_series::create_plugin(QObject *parent)
{
    rcs_swelling_series* t(new rcs_swelling_series(parent));
    return t;
}

void rcs_swelling_series::initialize()
{
    rcsmdl::RCSBase::initialize();
    get("RCS0", this->RCS0_, 1.0)
        .get("RCSType", this->RCSType_, 2)
        ;
    rd_generator_ = std::default_random_engine(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::system_clock::now().time_since_epoch()).count());
}

double rcs_swelling_series::get_rcs_simple() {
    /**
        % 采用统计模型来模拟目标RCS变化
        RCS0 = 1.0; % 空中平台平均RCS值，m^2
        RCSType = 2; % 0-随机抖动，1-SwellingI/SwellingII模型，2-SwellingIII/SwellingIV模型

        %TargetRCS  采用统计模型，生成空中平台的散射截面积（RCS）
        % 输入参数
        %  RCSType   RCS起伏类型(0-随机抖动，1-SwellingI/SwellingII模型,2-SwellingIII/SwellingIV模型)
        %  RCS0      目标的平均RCS
        %  phi       空中平台相对雷达视线夹角，即电波入射角
        % 输出参数：
        %  RCS       当前照射时目标RCS值

        % 依据目标RCS起伏类型，执行不同的操作
        switch RCSType
        case  0
        % 随机抖动模型
            ee = 0.1;
            x = rand - 0.5;
            RCS = RCS0*(1 + ee*x);
        case  1
            % Swelling I模型 /  Swelling II模型
            x1 = rand;
            RCS = -RCS0*log(x1);
        case  2
            % Swelling III模型 / Swelling IV模型
            RCS = fzero('2*x+log(rand(1))+log(1+2*x)',0.5);
            RCS = RCS*RCS0;
        otherwise
            % 固定RCS值
            RCS = RCS0;
        end

     *
     */

    auto rand_01 = [this](){
        auto epsilon = std::numeric_limits<double>::min();
        epsilon = fabs(epsilon);
        std::uniform_real_distribution<double> u(epsilon, 1.0 - epsilon);
        return static_cast<double>(u(rd_generator_));
    };


    auto func_SwellingIII = [](double r, double x){
        // saturate in 0~1
        r = std::min(1.0, std::max(0.0, r));
        return 2 * x + log(r) + log(1 + 2 * x);
    };

    // root finding of func_SwellingIII
    // search root by Newton-Raphson method
    auto fzero = [&func_SwellingIII, &rand_01](double x0){
        double x = x0;
        double r = rand_01();
        double residual = func_SwellingIII(r, x);
        auto iter = 0;
        while (std::abs(residual) > 1e-6) {
            auto derivative = 2 + 1 / (1 + 2 * x);
            x = x - residual / derivative;
            residual = func_SwellingIII(r, x);
            iter++;
            if (iter < 100) {
                break;
            }
        }
        return x;
    };

    auto get_rcs_by_type = [&fzero, &rand_01](double RCS0, int RCSType){
        double RCS = 0.0;
        switch (RCSType) {
        case 0:
        {
            // 随机抖动模型
            double ee = 0.1;
            double x = rand_01() - 0.5;
            RCS = RCS0 * (1 + ee * x);
            break;
        }
        case 1:
        {
            // Swelling I模型 /  Swelling II模型
            double x1 = rand_01();
            RCS = -RCS0 * log(x1);
            break;
        }
        case 2:
        {
            // Swelling III模型 / Swelling IV模型
            // RCS = fzero("2*x+log(rand(1))+log(1+2*x)", 0.5);
            RCS = fzero(0.001);
            RCS = RCS * RCS0;
            break;
        }
        default:
        {
            // 固定RCS值
            RCS = RCS0;
            break;
        }
        }
        return RCS;
    };


    return get_rcs_by_type(RCS0_, RCSType_);

}

