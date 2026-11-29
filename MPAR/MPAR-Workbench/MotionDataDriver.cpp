#include "MotionDataDriver.h"
#include <QApplication>
#include <QFileDialog>
#include "RuntimeObjects/MPARRuntime.h"
#include "UtilitiesEx.h"
#include <QDebug>
#include <iostream>

namespace mpar {

std::default_random_engine MotionDataDriver::rd_generator_(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::system_clock::now().time_since_epoch()).count());

MotionDataDriver::MotionDataDriver(QObject *parent)
    : QObject{parent}
{
    this->mparrt_ = new mpar::MPARRuntime(nullptr);
    this->mparrt_->initialize();
    this->mparrt_->moveToThread(&working_thread_);
    connect(&working_thread_,
            &QThread::started,
            [](){
                //std::cout << "Thread Started." << std::endl;
            });
    connect(&working_thread_,
            &QThread::finished,
            mparrt_,
            &QObject::deleteLater);
    connect(&working_thread_,
            &QThread::finished,
            [](){
                //std::cout << "Thread Finished." << std::endl;
            });

    // drive to step mpar
    connect(this,
            &MotionDataDriver::sig_step_mpar,
            mparrt_,
            &MPARRuntime::slot_step_mpar);
    connect(this->mparrt_,
            &MPARRuntime::sig_mpar_return,
            this,
            &MotionDataDriver::slot_mpar_returned);

    this->working_thread_.start();



    qDebug() << "MotionDataDriver Created.";
    //std::cout << "MotionDataDriver Created." << std::endl;

}

MotionDataDriver::~MotionDataDriver()
{
    this->working_thread_.quit();
    this->working_thread_.wait();
}

void MotionDataDriver::load_motion_data(const QString &file_path)
{
    // open Motion.txt file and load to arma::mat data
    // open the file dialog and browse to Motion.txt file, then load the file to data
    // the default directory is current qApp->applicationDirPath()

    // the file format is:
    // 0   1   2.100978556145173   0.59116212203505425   13245.904240421951   117571.90383525356   12126.824538395012   20710.106810002369   119996.33731457322   0.17435975760024466   0.10123277400254009   1.2858791391047208e-014   0   -210   1.5707963267948966   0   0
    // 0   2   2.1064571402457331   0.586271721868728   6016.699513967149   86461.447939377467   5234.0002764599194   49918.693251639823   99974.260060372399   0.52360010285919223   0.052377423889941759   -223.43455417638518   0   -128.99999999999997   2.6179938779914944   0   0
    // 0   3   2.1060749693244527   0.58654309070547683   6050.7972592329606   88177.674861257954   5260.170210426666   47875.94728153199   100474.26567377546   0.49741337256973633   0.05237735313627552   -223.43455417638518   0   -128.99999999999997   2.6179938779914944   0   0
    // 0   4   2.1113941988034246   0.58272831029552807   7755.6374431820586   64105.445218918467   6976.0508394164863   76398.20847889733   99974.294950326803   0.87266664873487643   0.069835194982232063   -165.83920329912715   0   -197.63946632469631   2.2689280275926285   0   0
    // 0   5   2.1117742346536739   0.58245668159715824   7798.234868068248   62393.581332183181   7010.9308417974462   78440.899417788649   100474.30937406766   0.89885336771059809   0.069835092950554789   -165.83920329912715   0   -197.63946632469631   2.2689280275926285   0   0
    // 0   6   2.0877028597542671   0.58627172186872811   6016.6995139652863   86461.447939378122   5234.0002764580422   -49918.693251638302   99974.260060372122   -0.5236001028591758   0.052377423889923107   -223.43455417638518   0   128.99999999999997   -2.6179938779914944   0   0
    // 0   7   2.0872327817579612   0.58612639148295598   6050.6283605070785   85550.490922626443   5260.1700570649555   -52426.363464820395   100474.27268847029   -0.54978683149852492   0.052377347947685421   -223.43455417638518   0   128.99999999999997   -2.6179938779914944   0   0
    // 0   8   2.0827615866880018   0.58273106437368638   7407.7923247395083   64120.706111485226   6627.7936202137535   -76416.395795529854   99974.287428751792   -0.87266664885330325   0.066343639988771921   -165.83920329912715   0   197.63946632469631   -2.2689280275926285   0   0
    // 0   9   2.0830078081883867   0.58309563634928996   7448.844051961787   66430.174049973444   6660.9325530925416   -75084.932886366922   100474.29120594401   -0.84647992888500323   0.06634355212425852   -165.83920329912715   0   197.63946632469631   -2.2689280275926285   0   0
    // ...
    // 17 列数据意义分别是：
    // 1. 时间
    // 2. 目标ID
    // 3. 经度
    // 4. 纬度
    // 5. 高度
    // 6. 站心系位置X
    // 7. 站心系位置Y
    // 8. 站心系位置Z
    // 9. 站心系斜距
    // 10. 站心系方位角
    // 11. 站心系俯仰角
    // 12. 站心系速度X
    // 13. 站心系速度Y
    // 14. 站心系速度Z
    // 15. 航向角
    // 16. 俯仰角
    // 17. 横滚角

    // load the file to arma::mat data
    // the data is a 2D matrix, the first column is time, the second column is target ID, the rest columns are the data
    this->motion_data_.load(file_path.toStdString(), arma::raw_ascii);
    this->ntargets = static_cast<int>(this->motion_data_.col(1).max());
    this->nframes = static_cast<int>(this->motion_data_.n_rows / this->ntargets);

    emit sig_motion_data_info(QString("Motion Data Loaded: %1x%2")
                                  .arg(this->motion_data_.n_rows)
                                  .arg(this->motion_data_.n_cols));

}

bool MotionDataDriver::is_motion_data_empty()
{
    return this->motion_data_.is_empty();
}

void MotionDataDriver::slot_mpar_returned()
{
    //std::cout << "MPAR compute returned." << std::endl;
    if (this->started()) {
        emit sig_motion_data_draw();
        if(this->by_file()){
            start_motion();
        }
    }
}

bool MotionDataDriver::started() const
{
    return started_;
}

void MotionDataDriver::setStarted(bool started)
{
    started_ = started;
}

bool MotionDataDriver::by_file() const
{
    return by_file_;
}

void MotionDataDriver::set_by_file(bool by_file)
{
    by_file_ = by_file;
}

double MotionDataDriver::update_target_rcs()
{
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

    auto rand_01 = [](){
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
        while (std::abs(residual) > 1e-6) {
            auto derivative = 2 + 1 / (1 + 2 * x);
            x = x - residual / derivative;
            residual = func_SwellingIII(r, x);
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

    static double RCS0 = 1.0;
    static int RCSType = 2;

    return RCS0; //get_rcs_by_type(RCS0, RCSType);

}

void MotionDataDriver::start_motion()
{
    if (this->data_frame_cursor_ + this->ntargets - 1 >= this->motion_data_.n_rows) {
        return;
    }
    // arma::mat midTargetPos = this->motion_data_(arma::span(this->data_frame_cursor_,
    //                                                        this->data_frame_cursor_ + this->ntargets - 1),
    //                                             arma::span(5, 7)
    //                                             ); // 站心系位置XYZ
    // arma::mat midTargetVel = this->motion_data_(arma::span(this->data_frame_cursor_,
    //                                                        this->data_frame_cursor_ + this->ntargets - 1),
    //                                             arma::span(11, 13)
    //                                             ); // 站心系速度XYZ

    arma::mat midTargetPos = this->motion_data_(arma::span(this->data_frame_cursor_,
                                                            this->data_frame_cursor_ + 0),
                                                arma::span(5, 7)
                                                ); // 站心系位置XYZ
    arma::mat midTargetVel = this->motion_data_(arma::span(this->data_frame_cursor_,
                                                           this->data_frame_cursor_ + 0),
                                                arma::span(11, 13)
                                                ); // 站心系速度XYZ
    // midTargetPos(0,0) = 0;
    // midTargetPos(0,2) = 0;

    arma::vec targetrcs = arma::vec(this->ntargets);
    for (auto itgt = 0; itgt < this->ntargets; ++itgt) {
        targetrcs(itgt) = update_target_rcs();
    }

    // arma::mat midTargetPos(1, 3);
    // midTargetPos(0, 0) = 117571.6817853974;
    // midTargetPos(0, 1) = 12127.16892061505;
    // midTargetPos(0, 2) = 20605.10760955185;


    // arma::mat midTargetVel(1, 3);
    // midTargetVel(0, 0) = 0;
    // midTargetVel(0, 1) = 0;
    // midTargetVel(0, 2) = 0;

    // arma::vec targetrcs = arma::vec(1);
    // targetrcs(0) = 1;


    // serial midTargetPos, midTargetVel, targetrcs to QByteArray
    QByteArray tgtpos = UtilitiesEx::matToByteArray(midTargetPos.t());
    QByteArray tgtvel = UtilitiesEx::matToByteArray(midTargetVel.t());
    QByteArray tgtrcs = UtilitiesEx::vecToByteArray(targetrcs);

//    std::cout << "sending: \n" << midTargetPos.t() << std::endl;
//    std::cout << "sending: \n" << midTargetVel.t() << std::endl;
//    std::cout << "sending: \n" << targetrcs.t() << std::endl;

    //std::cout << "sending..." << std::endl;

    emit sig_step_mpar(tgtpos, tgtvel, tgtrcs);

    // this->data_frame_cursor_++;
    this->data_frame_cursor_ += this->ntargets;
}

void MotionDataDriver::step_motion(arma::mat midTargetPos, arma::mat midTargetVel, arma::vec targetrcs)
{
    for (auto itgt = 0; itgt < targetrcs.n_elem; ++itgt) {
        targetrcs(itgt) = update_target_rcs();
    }

    // serial midTargetPos, midTargetVel, targetrcs to QByteArray
    QByteArray tgtpos = UtilitiesEx::matToByteArray(midTargetPos.t());
    QByteArray tgtvel = UtilitiesEx::matToByteArray(midTargetVel.t());
    QByteArray tgtrcs = UtilitiesEx::vecToByteArray(targetrcs);

    emit sig_step_mpar(tgtpos, tgtvel, tgtrcs);
}




}


