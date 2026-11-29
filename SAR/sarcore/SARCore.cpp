#include "SARCore.h"
#include <omp.h> // 包含 OpenMP 头文件
namespace sar {

void dump_cx_mat(const arma::cx_mat& mat){

    std::ofstream logFile("log_cx_mat.txt", std::ios::app);
    if (!logFile.is_open()) {
        return;
    }
    std::string log;
    for(int i = 0, si = mat.n_rows; i < si; i++){
        for(int j = 0, sj = mat.n_cols; j < sj; j++){
            double real = mat(i,j).real();
            double imag = mat(i,j).imag();
            std::string message = std::to_string(real) + "+" + std::to_string(imag);
            log = log + " " + message;
        }
        logFile << log << std::endl;
        log = "";
        break;
    }

    logFile.close();
}

void dump_mat(const arma::mat& mat){

    std::ofstream logFile("log_mat.txt", std::ios::app);
    if (!logFile.is_open()) {
        return;
    }
    std::string log;
    for(int i = 0, si = mat.n_rows; i < si; i++){
        for(int j = 0, sj = mat.n_cols; j < sj; j++){
            double v = mat(i,j);
            std::string message = std::to_string(v);
            log = log + " " + message;
        }
        logFile << log << std::endl;
        log = "";
    }

    logFile.close();
}

SARCore::SARCore()
{

}

SARCore::~SARCore() {}

void SARCore::init() {
    /**
        S=zeros(Na,Nr); %正交解调后的回波复信号     生成全零数组
     */
    this->S = arma::zeros<arma::cx_mat>(this->sarParameters.Na, this->sarParameters.Nr); // %正交解调后的回波复信号     生成全零数组
    this->Srd_rcmc = arma::zeros<arma::cx_mat>(this->sarParameters.Na, this->sarParameters.Nr); // 距离徙动矫正后的回波复信号

}
// 注意修改方位采样率，保持计算结果一致
arma::mat SARCore::update(const double sat_hgt,
                     const std::vector<arma::vec3> &targets, const arma::mat& target_mat)
{
    auto debug_dump = [](const std::string& name, const arma::mat& mat) {
        // dump mat to txt file
        std::ofstream ofs("mat_" + name + ".txt");
        ofs << mat;
        ofs.close();
    };
    
    const auto Na = this->sarParameters.Na;
    const auto Nr = this->sarParameters.Nr;

    // 更新参数
    this->sarParameters.update(sat_hgt);

    /**
        tau=linspace(2*Rc/c-0.5*Nr/Fr,2*Rc/c+0.5*Nr/Fr-1/Fr,Nr); %距离时间   等间距一维数组  个数为Nr-1 
        ftau=linspace(-Fr/2,Fr/2-Fr/Nr,Nr); %距离频率
        eta=linspace(-0.5*Na/Fa,0.5*Na/Fa-1/Fa,Na); %方位时间  坐标 距离单元 单位意思
        feta=linspace(fc-Fa/2,fc+Fa/2-Fa/Na,Na); %方位频率
     */
    this->tau = arma::linspace(2 * this->sarParameters.Rc / this->sarParameters.c - 0.5 * Nr / this->sarParameters.Fr,
                               2 * this->sarParameters.Rc / this->sarParameters.c + 0.5 * Nr / this->sarParameters.Fr - 1 / this->sarParameters.Fr,
                               Nr);     // %距离时间   等间距一维数组  个数为Nr-1

    this->ftau = arma::linspace(-this->sarParameters.Fr / 2,
                                this->sarParameters.Fr / 2 - this->sarParameters.Fr / Nr,
                                Nr);    // %距离频率

    this->eta = arma::linspace(-0.5 * Na / this->sarParameters.Fa,
                               0.5 * Na / this->sarParameters.Fa - 1 / this->sarParameters.Fa,
                               Na);   // %方位时间  坐标 距离单元 单位意思

    this->feta = arma::linspace(this->sarParameters.fc - this->sarParameters.Fa / 2,
                                this->sarParameters.fc + this->sarParameters.Fa / 2 - this->sarParameters.Fa / Na,
                                Na);    // %方位频率

    // Ntar=4; %目标个数
    // Ptar=[R0-50,-50,1;R0-50,50,1;R0+100,100,1; R0, 0, 1]; %点目标（距离向坐标，方位向坐标，后向散射系数）
    std::size_t Ntar;
    arma::mat Ptar;
    if(!targets.empty()){
        Ntar = targets.size(); // 目标个数
        const auto R0 = this->sarParameters.R0;
        Ptar = arma::zeros<arma::mat>(Ntar, 3);
        for (std::size_t i = 0; i < Ntar; ++i) {
            auto& target = targets[i];
            Ptar(i, 0) = R0 + target[0];  // 距离向坐标
            Ptar(i, 1) = target[1];       // 方位向坐标
            Ptar(i, 2) = target[2];       // 后向散射系数

            // std::cout << "Processing Signal Point " << i << "/" << Ntar << std::endl;
        }
    } else {
        Ntar = target_mat.n_rows;
        const auto R0 = this->sarParameters.R0;
        Ptar = arma::zeros<arma::mat>(Ntar, 3);
        for(std::size_t i = 0; i < Ntar; ++i){
            Ptar(i, 0) = target_mat(i, 0) + R0;
            Ptar(i, 1) = target_mat(i, 1);
            Ptar(i, 2) = target_mat(i, 2);
        }
    }
    // std::cout << "Processing Signal Point Done" << std::endl;
    // dump_mat(Ptar);
    /**
        eta_m=eta'*ones(1,Nr); %扩充为矩阵  方位时间矩阵
        tau_m=ones(Na,1)*tau;  %扩充为矩阵   距离时间矩阵
     */
    this->eta_m = this->eta * arma::ones<arma::mat>(1, Nr); // %扩充为矩阵  方位时间矩阵
    this->tau_m = arma::ones<arma::mat>(Na, 1) * this->tau.t();  // %扩充为矩阵   距离时间矩阵

    /**
        for i=1:Ntar           %生成点目标回波信号强度模型  信号强度与方位向波束方向图有关  
            Reta=sqrt(Ptar(i,1)^2+(Vr*eta_m-Ptar(i,1)*tan(thetaC)-Ptar(i,2)).^2); %斜距矩阵,波束前视
            Wa=sinc(0.886*atan((Vr*eta_m-Ptar(i,2))/Ptar(i,1))/betaBW).^2; %双程波束方向图，波束前视
            S=S+Ptar(i,3)*Wa.*exp(1i*(pi*Kr*(tau_m-2*Reta/c).^2-4*pi*Reta/lamda)).*(abs(tau_m-2*Reta/c)<Tr/2);  %点目标信号模型式
        end
     */
    const auto tVr = this->sarParameters.Vr;
    const auto t_eta_m = this->eta_m;
    const auto t_tau_m = this->tau_m;
    const auto t_thetaC = this->sarParameters.thetaC;
    const auto t_betaBW = this->sarParameters.betaBW;

    const auto pi = arma::datum::pi;
    const auto lambda = this->sarParameters.lambda;
    const auto Kr = this->sarParameters.Kr;
    const auto c = this->sarParameters.c;
    const auto Tr = this->sarParameters.Tr;



    // #pragma omp parallel
    // {
    //     arma::cx_mat thread_local_S = arma::zeros<arma::cx_mat>(this->S.n_rows, this->S.n_cols);

    //     #pragma omp parallel for
    //     for (int i = 0; i < Ntar; i++) {
    //         try {
    //             // 计算斜距矩阵
    //             arma::mat Reta = arma::sqrt(std::pow(Ptar(i, 0), 2) + arma::pow(tVr * t_eta_m - Ptar(i, 0) * tan(t_thetaC) - Ptar(i, 1), 2));
    //             // 计算双程波束方向图
    //             arma::mat Wa = arma::pow(arma::sinc(0.886 * arma::atan((tVr * t_eta_m - Ptar(i, 1)) / Ptar(i, 0)) / t_betaBW), 2);
    //             arma::mat index_real = arma::zeros(Na, Nr);

    //             // 计算重复使用的表达式
    //             arma::mat two_Reta_over_c = 2 * Reta / c;
    //             arma::mat term1 = t_tau_m - two_Reta_over_c;
    //             arma::mat term2 = pi * Kr * arma::pow(term1, 2);
    //             arma::mat term3 = 4 * pi * Reta / lambda;

    //             // 计算指数部分
    //             arma::mat index_imag = term2 - term3;
    //             arma::cx_mat index(index_real, index_imag);
    //             arma::cx_mat expo = arma::exp(index);

    //             // 计算选择器
    //             arma::umat selector = abs(tau_m - two_Reta_over_c) < Tr / 2;
    //             arma::cx_mat cx_selector = arma::conv_to<arma::cx_mat>::from(selector);

    //             // 计算每个线程的部分结果
    //             arma::cx_mat temp_S = Ptar(i, 2) * Wa % expo % cx_selector;

    //             #pragma omp atomic
    //             thread_local_S += temp_S;

    //         } catch (const std::exception& e) {
    //             std::cerr << "Error in thread: " << e.what() << std::endl;
    //         }
    //     }

    //     // 合并所有线程的结果
    //     #pragma omp critical
    //     {
    //         this->S += thread_local_S;
    //     }

    // }


    // #pragma omp parallel
    // {
    //     arma::cx_mat local_S = arma::zeros<arma::cx_mat>(Na, Nr);

    //     const double tOc = 2.0 / c;
    //     const double piOLambda = pi / lambda;
    //     const double piKrOC2 = pi * Kr / (c * c);

    //     #pragma omp for
    //     for (int i = 0; i < Ntar; ++i) {
    //         const double R0i = Ptar(i, 0);
    //         const double Xti = Ptar(i, 1);

    //         arma::mat Reta = arma::sqrt(R0i*R0i + arma::pow(tVr * t_eta_m - R0i * tan(t_thetaC) - Xti, 2));
    //         arma::mat Wa = arma::pow(arma::sinc(0.886 * arma::atan((tVr * t_eta_m - Xti) / R0i) / t_betaBW), 2);
    //         arma::mat index_real = arma::zeros(Na, Nr);
    //         arma::mat index_imag = pi * Kr * arma::pow(t_tau_m - 2 * Reta / c, 2) - 4 * pi * Reta / lambda;
    //         arma::cx_mat index(index_real, index_imag);
    //         arma::cx_mat expo = arma::exp(index);
    //         arma::umat selector = abs(tau_m - 2 * Reta / c) < Tr / 2;
    //         arma::cx_mat cx_selector = arma::conv_to<arma::cx_mat>::from(selector);

    //         arma::cx_mat temp_S = Ptar(i, 2) * Wa % expo % cx_selector;
    //         local_S += temp_S;
    //     }

    //     #pragma omp critical
    //     {
    //         this->S += local_S;
    //     }
    // }

    #pragma omp parallel for
    for (int i = 0; i < Ntar; i++) {
        arma::mat Reta = arma::sqrt(std::pow(Ptar(i, 0), 2) + arma::pow(tVr * t_eta_m - Ptar(i, 0) * tan(t_thetaC) - Ptar(i, 1), 2)); // 斜距矩阵,波束前视
        arma::mat Wa = arma::pow(arma::sinc(0.886 * arma::atan((tVr * t_eta_m - Ptar(i, 1)) / Ptar(i, 0)) / t_betaBW), 2); // 双程波束方向图，波束前视
        arma::mat index_real = arma::zeros(Na, Nr);
        arma::mat index_imag = pi*Kr*arma::pow(t_tau_m-2*Reta/c, 2)-4*pi*Reta/lambda;
        arma::cx_mat index(index_real, index_imag);
        arma::cx_mat expo = arma::exp(index);
        arma::umat selector = abs(tau_m-2*Reta/c)<Tr/2;
        arma::cx_mat cx_selector = arma::conv_to<arma::cx_mat>::from(selector);
        // this->S = this->S + Ptar(i, 2) * Wa % expo % cx_selector;  // 点目标信号模型式
        // std::cout << "Signal Adding " << i << "/" << Ntar << std::endl;

        // 使用临时变量来存储每个线程的部分结果
        arma::cx_mat temp_S = Ptar(i, 2) * Wa % expo % cx_selector;

        // 使用 OpenMP 临界区来安全地更新共享变量
        #pragma omp critical
        {
            this->S = this->S + temp_S;  // 点目标信号模型式
        }

        #pragma omp critical
        {
            // std::cout << "Signal Adding " << i << "/" << Ntar << std::endl;
        }
    }
    std::cout << "Signal Addition Done" << std::endl;
    /**
        Smag=abs(S); %回波幅度  取模值  
        sm=max(max(Smag)); 
        sn=min(min(Smag)); 
        Smag=255*(Smag-sn)/(sm-sn);  %归一化  0~255 
     */
    // dump_cx_mat(this->S);
    this->S_mag = arma::abs(this->S); // %回波幅度  取模值
    double sm = arma::max(arma::max(this->S_mag));
    double sn = arma::min(arma::min(this->S_mag));
    this->S_mag = 255.0 * (this->S_mag - sn) / (sm - sn);  // %归一化  0~255

    // debug_dump("matA", this->S_mag);
    /**
        %%--------------------------------------------------------------------------------------------------------------
        %距离压缩
        %conj  求复数的共轭   fftshift 将零频点移到频谱的中间 fft  快速傅里叶变换   
        ht_rc=kaiser(Nr,2.5)'.*exp(1i*pi*Kr*(tau-2*Rc/c).^2).*(abs(tau-2*Rc/c)<Tr/2); %时域加窗的匹配滤波器  三种匹配滤波器实现方式 
        Hf_rc=conj(fftshift(fft(fftshift(ht_rc)))); %转化到频域 并作复共轭变换  fftshift() 默认做行的对换
        Srf=fftshift(fft(fftshift(S,2),[],2),2); % X是个矩阵，则fft(X, 2048,2)是逐行计算fft的  默认情况下，fft(X,2048)是逐列计算fft的
        Src_f=Srf.*(ones(Na,1)*Hf_rc);  %距离方向上的压缩 即行的压缩  时域相卷 频域相乘    
        Src_t=ifftshift(ifft(ifftshift(Src_f,2),[],2),2);  %FFT逆变换 回归到时域  
        %%--------------------------------------------------------------------------------------------------------------

     */
    const auto Rc = this->sarParameters.Rc;

    arma::vec expo2_real = arma::zeros(Nr, 1);
    arma::vec expo2_imag = pi*Kr*arma::pow(tau-2*Rc/c, 2);
    arma::cx_vec expo2(expo2_real, expo2_imag);
    arma::uvec selector2 = arma::abs(tau-2*Rc/c)<Tr/2;
    arma::cx_vec cx_selector2 = arma::conv_to<arma::cx_vec>::from(selector2);

    arma::vec kaiser_v = Utilities::kaiser(Nr, 2.5);
    arma::cx_vec ht_rc = kaiser_v % arma::exp(expo2) % cx_selector2; // %时域加窗的匹配滤波器  三种匹配滤波器实现方式
    arma::cx_vec tmpfft1 = arma::fft(Utilities::fftshift(ht_rc));
    arma::cx_vec Hf_rc = arma::conj(Utilities::fftshift(tmpfft1)); // %转化到频域 并作复共轭变换  fftshift() 默认做行的对换

    // check
    arma::cx_mat shiftS = Utilities::fftshift(this->S, 1);

    // check
     // 转置矩阵后，算是按照行进行傅里叶变换
    arma::cx_mat tmpfft2 =arma::fft(shiftS.st()).st();

    // check
    // 刚才是按行计算傅里叶变换，此时转置回来得到结果 % X是个矩阵，则fft(X, 2048,2)是逐行计算fft的  默认情况下，fft(X,2048)是逐列计算fft的
    arma::cx_mat Srf = Utilities::fftshift(tmpfft2, 1);
    arma::cx_mat Src_f = Srf % (arma::ones(Na,1)*Hf_rc.st());  // %距离方向上的压缩 即行的压缩  时域相卷 频域相乘

    // %FFT逆变换 回归到时域
    arma::cx_mat Src_ft = Src_f.st();
    arma::cx_mat Src_f_iffshift = Utilities::ifftshift(Src_ft);
    Src_f_iffshift = arma::ifft(Src_f_iffshift);
    arma::cx_mat Src_t = Utilities::ifftshift(Src_f_iffshift).st();

    // {
    //     arma::mat matB = arma::abs(Src_t);
    //     double sm = arma::max(arma::max(matB));
    //     double sn = arma::min(arma::min(matB));
    //     matB = 255.0 * (matB - sn) / (sm - sn);  // %归一化  0~255
    //     debug_dump("matB", matB);
    // }
    /**
        %%--------------------------------------------------------------------------------------------------------------
        %距离徙动矫正 
        %fix  朝零方向取整  floor 朝负无穷方向取整  ceil 朝正无穷方向取整  round  四舍五入到最近的整数
        %%--------------------------------------------------------------------------------------------------------------
        Srd=fftshift(fft(fftshift(Src_t,1)),1); %方位fft  列是方位信息 做上下的对换 并作列的傅里叶变换  
        Mamb=round(fc/Fa); %模糊数:Mamb*Fa-Fa/2<fc<Mamb*Fa+Fa/2  模糊数给出了绝对或未折叠多普勒中心在频率轴上的位置 
        feta_fft=linspace(-Fa/2,Fa/2,Na); 
        shiftNum=-sum(feta_fft<fc-Mamb*Fa-Fa/2)+sum(feta_fft>fc-Mamb*Fa+Fa/2); %循环移位  频谱的不连续性：实现频谱左右对换   目的：求出对换个数  
        Srd=circshift(Srd,shiftNum);   % 循环移位  circshift(A,[2 1])  2:表示往下移 1：表示往右移； circshift(A,2)  默认往下移； 往下移和往右移均为正值 
        feta_m=feta'*ones(1,Nr);  % 方位频率矩阵 
        UnitNum_rcm=lamda^2*Fr/8/Vr^2*tau_m.*feta_m.^2;  % 需要校正的RCM
        % UnitNum_rcm=lamda^2*R0/8/Vr^2*feta_m.^2;  % 需要校正的RCM
        IntUnitNum_rcm=ceil(UnitNum_rcm);  %正无穷方向取整
        DecUnitNum_rcm=round((IntUnitNum_rcm-UnitNum_rcm)*16); %四舍五入取整  floor（x）  负无穷方向取整
        UnitNumMax_rcm=max(max(abs(IntUnitNum_rcm)));
        sinc_table=[-0.000 0.000 -0.000 0.000 1.000 -0.000 0.000 -0.000  % 前面插值归一化的范围为0~16    所以共有17行 1~17
            -0.003 0.010 -0.024 0.062 0.993 -0.054 0.021 -0.009;
            -0.007 0.021 -0.049 0.131 0.973 -0.098 0.040 -0.017;
            -0.012 0.032 -0.075 0.207 0.941 -0.134 0.055 -0.023;
            -0.016 0.043 -0.101 0.287 0.896 -0.160 0.066 -0.027;
            -0.020 0.054 -0.125 0.371 0.841 -0.176 0.074 -0.030;
            -0.024 0.063 -0.147 0.457 0.776 -0.185 0.078 -0.031;
            -0.027 0.071 -0.165 0.542 0.703 -0.185 0.079 -0.031;
            -0.030 0.076 -0.178 0.625 0.625 -0.178 0.076 -0.030;
            -0.031 0.079 -0.185 0.703 0.542 -0.165 0.071 -0.027;
            -0.031 0.078 -0.185 0.776 0.457 -0.147 0.063 -0.024;
            -0.030 0.074 -0.176 0.841 0.371 -0.125 0.054 -0.020;
            -0.027 0.066 -0.160 0.896 0.287 -0.101 0.043 -0.016;
            -0.023 0.055 -0.134 0.941 0.207 -0.075 0.032 -0.012;
            -0.017 0.040 -0.098 0.973 0.131 -0.049 0.021 -0.007;
            -0.009 0.021 -0.054 0.993 0.062 -0.024 0.010 -0.003;
            -0.000 0.000 -0.000 1.000 0.000 -0.000 0.000 -0.000;]; 
        Srd_rcmc=zeros(Na,Nr);
        ExpNum=2*UnitNumMax_rcm+10;
        Srd_exp=zeros(Na,Nr+ExpNum);
        Srd_exp(:,ExpNum/2+1:Nr+ExpNum/2)=Srd;
     */




//    auto debug_dump_cx = [](const std::string& name, const arma::cx_mat& mat) {
//        // dump mat to txt file
//        std::ofstream ofs("mat_" + name + ".txt");
//        ofs << mat;
//        ofs.close();
//    };

    // %方位fft  列是方位信息 做上下的对换 并作列的傅里叶变换
    arma::cx_mat Srdfftsh1 = Utilities::fftshift(Src_t);
    arma::cx_mat Srdfft1 = arma::fft(Srdfftsh1);
    arma::cx_mat Srd = Utilities::fftshift(Srdfft1);

    // %模糊数:Mamb*Fa-Fa/2<fc<Mamb*Fa+Fa/2  模糊数给出了绝对或未折叠多普勒中心在频率轴上的位置
    int Mamb = std::round(this->sarParameters.fc / this->sarParameters.Fa);
    arma::vec feta_fft = arma::linspace(-this->sarParameters.Fa / 2, this->sarParameters.Fa / 2, Na);
    arma::uvec feta_fft_lt_fc = feta_fft < (this->sarParameters.fc - Mamb * this->sarParameters.Fa - this->sarParameters.Fa / 2);
    arma::uvec feta_fft_gt_fc = feta_fft > (this->sarParameters.fc - Mamb * this->sarParameters.Fa + this->sarParameters.Fa / 2);
    int shiftNum = -arma::sum(arma::conv_to<arma::ivec>::from(feta_fft_lt_fc))
                   + arma::sum(arma::conv_to<arma::ivec>::from(feta_fft_gt_fc)); // %循环移位  频谱的不连续性：实现频谱左右对换   目的：求出对换个数

    arma::ivec shiftNumVect = {shiftNum + 1};

    // dump_cx_mat(Srd);
   // debug_dump_cx("Srd", Srd);
    // % 循环移位  circshift(A,[2 1])  2:表示往下移 1：表示往右移； circshift(A,2)  默认往下移； 往下移和往右移均为正值
    Srd = Utilities::circshift(Srd, shiftNumVect);
//    debug_dump_cx("Srd_Shift", Srd);
    // {
    //     arma::mat matC = arma::abs(Srd);
    //     double sm = arma::max(arma::max(matC));
    //     double sn = arma::min(arma::min(matC));
    //     matC = 255.0 * (matC - sn) / (sm - sn);  // %归一化  0~255
    //     debug_dump("matC", matC);
    // }


    arma::mat feta_m = this->feta * arma::ones<arma::mat>(1, Nr);  // % 方位频率矩阵
    arma::mat UnitNum_rcm = std::pow(this->sarParameters.lambda, 2)
                            * this->sarParameters.Fr
                            / 8.0
                            / std::pow(this->sarParameters.Vr, 2)
                            * this->tau_m % arma::pow(feta_m, 2);  // % 需要校正的RCM

    arma::imat IntUnitNum_rcm = arma::conv_to<arma::imat>::from(arma::ceil(UnitNum_rcm));  // %正无穷方向取整
    arma::imat DecUnitNum_rcm = arma::conv_to<arma::imat>::from(arma::round((IntUnitNum_rcm - UnitNum_rcm) * 16)); // %四舍五入取整  floor（x）  负无穷方向取整
    double UnitNumMax_rcm = arma::max(arma::max(arma::abs(IntUnitNum_rcm)));

    double ExpNum = 2 * UnitNumMax_rcm + 10;
    arma::cx_mat Srd_exp = arma::zeros<arma::cx_mat>(Na, Nr + ExpNum);
    Srd_exp.cols(ExpNum / 2, Nr + ExpNum / 2 - 1) = Srd;




    /**
     
        for i=1:Na
            for j=1:Nr %sinc()插值进行距离徙动校正  8点插值  
                j_rcmc=j+ExpNum/2+IntUnitNum_rcm(i,j);
                Srd_rcmc(i,j)=Srd_exp(i,j_rcmc-4:j_rcmc+3)*sinc_table(DecUnitNum_rcm(i,j)+1,:)'; %+1 的目的是因为 MATLAB 没有0行  
            end
        end
      
     */
    

    for (int i = 0; i < Na; i++) {
        for (int j = 0; j < Nr; j++) {
            int j_rcmc = j + ExpNum / 2 + IntUnitNum_rcm(i, j);
            arma::cx_rowvec tmp1_srd_exp = Srd_exp.row(i).cols(j_rcmc - 4, j_rcmc + 3);
            auto index_rcmc = DecUnitNum_rcm(i, j);
            arma::vec tmp2_srd_exp = this->sinc_table.row(index_rcmc).t();
            arma::cx_mat tmp00 = tmp1_srd_exp * tmp2_srd_exp;
            Srd_rcmc(i, j) = tmp00(0, 0); // %+1 的目的是因为 MATLAB 没有0行
        }
    }

    // {
    //     arma::mat matD = arma::abs(Srd_rcmc);
    //     double sm = arma::max(arma::max(matD));
    //     double sn = arma::min(arma::min(matD));
    //     matD = 255.0 * (matD - sn) / (sm - sn);  // %归一化  0~255
    //     debug_dump("matD", matD);
    // }

    // arma::cx_mat S_rcmc = Utilities::ifftshift_ifft_ifftshift(this->Srd_rcmc, 0);
    // arma::cx_mat S_rcmc = Utilities::new_ifftshift_ifft_ifftshift(this->Srd_rcmc, 1);
    // {
    //     arma::mat matE = arma::abs(S_rcmc);
    //     double sm = arma::max(arma::max(matE));
    //     double sn = arma::min(arma::min(matE));
    //     matE = 255.0 * (matE - sn) / (sm - sn);  // %归一化  0~255
    //     debug_dump("matE", matE);
    // }

    /**
     * 
     * 
     * 
     
        %方位压缩
        Ka=2*Vr^2/lamda./(tau_m*c/2);   %方位向调频率  方位向频率的变化率  P93(4.38)
        % Ka=2*Vr^2/lamda/R0;
        Hf_ac=exp(-1i*pi*feta_m.^2./Ka+1i*2*pi*tau_m*c/2*tan(thetaC)/Vr.*feta_m); % P161  P157  P166 添加了时域平移傅里叶平移变换的频域匹配滤波器
        % Hf_ac=exp(-1i*pi*(feta_m).^2./Ka); % 方位向频域匹配滤波器
        Sac_f=Srd_rcmc.*Hf_ac; %方位压缩
        Sac_f=circshift(Sac_f,-shiftNum); %循环移位还原
        Sac_t=ifftshift(ifft(ifftshift(Sac_f,1)),1); %方位向IFFT

        Smag=abs(Sac_t); %回波幅度
        sm=max(max(Smag)); 
        sn=min(min(Smag)); 
        Smag=255*(Smag-sn)/(sm-sn);
     * 
     */
    arma::mat Ka = 2 * std::pow(this->sarParameters.Vr, 2) / this->sarParameters.lambda / (this->tau_m * this->sarParameters.c / 2);   // %方位向调频率  方位向频率的变化率  P93(4.38)
    arma::mat Hf_ac_real = arma::zeros(Na, Nr);
    arma::mat Hf_ac_imag1 = arma::datum::pi * arma::pow(feta_m, 2) / Ka;
    arma::mat Hf_ac_imag2 = 2 * arma::datum::pi * this->tau_m * this->sarParameters.c / 2 * tan(this->sarParameters.thetaC) / this->sarParameters.Vr % feta_m;
    // arma::mat Hf_ac_imag = arma::datum::pi * arma::pow(feta_m, 2) / Ka + 2 * arma::datum::pi * this->tau_m * this->sarParameters.c / 2 * tan(this->sarParameters.thetaC) / this->sarParameters.Vr % feta_m;
    arma::cx_mat Hf_ac_expo1(Hf_ac_real, -Hf_ac_imag1);
    arma::cx_mat Hf_ac_expo2(Hf_ac_real, Hf_ac_imag2);
    arma::cx_mat Hf_ac = arma::exp(Hf_ac_expo1 + Hf_ac_expo2); // % P161  P157  P166 添加了时域平移傅里叶平移变换的频域匹配滤波器
    
    // check
    arma::cx_mat Sac_f = Srd_rcmc % Hf_ac; // %方位压缩

    Sac_f = Utilities::circshift(Sac_f, -shiftNumVect); // %循环移位还原

    // arma::cx_mat Sac_t = Utilities::ifftshift_ifft_ifftshift(Sac_f, 0); // %方位向IFFT
    arma::cx_mat Sac_t = Utilities::new_ifftshift_ifft_ifftshift(Sac_f, 1); // %方位向IFFT

    arma::mat Smag = arma::abs(Sac_t); // %回波幅度
    sm = arma::max(arma::max(Smag));
    sn = arma::min(arma::min(Smag));
    Smag = 255 * (Smag - sn) / (sm - sn);

    return Smag;
    // auto debug_dump = [](const std::string& name, const arma::mat& mat) {
    //     // dump mat to txt file
    //     std::ofstream ofs("mat_" + name + ".txt");
    //     ofs << mat;
    //     ofs.close();
    // };

    // debug_dump("matF", Smag);


    // auto debug_modulus_cx_dump = [](const std::string& name, const arma::cx_mat& mat) {

    //     arma::mat Smag = arma::abs(mat); // %回波幅度
    //     auto sm = arma::max(arma::max(Smag));
    //     auto sn = arma::min(arma::min(Smag));
    //     Smag = 255 * (Smag - sn) / (sm - sn);

    //     // dump mat to txt file
    //     std::ofstream ofs("cx_mat_" + name + ".txt");
    //     ofs << Smag;
    //     ofs.close();
    // };

    // debug_modulus_cx_dump("Src_t", Src_t);

    // debug_modulus_cx_dump("Srd_rcmc", this->Srd_rcmc);

    // arma::cx_mat S_rcmc = Utilities::ifftshift_ifft_ifftshift(this->Srd_rcmc, 0);
    // {
    //     arma::mat matE = arma::abs(S_rcmc);
    //     double sm = arma::max(arma::max(matE));
    //     double sn = arma::min(arma::min(matE));
    //     matE = 255.0 * (matE - sn) / (sm - sn);  // %归一化  0~255
    //     debug_dump("matE", matE);
    // }
    // debug_modulus_cx_dump("S_rcmc", S_rcmc);

}

}


