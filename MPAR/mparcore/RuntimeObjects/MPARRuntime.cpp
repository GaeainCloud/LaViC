#include "MPARRuntime.h"
#include "ParameterSettings/MPARParam.h"
#include "RuntimeObjects/ScheduleEventSingleton.h"
#include "RuntimeObjects/BeamEventSingleton.h"
#include "RuntimeObjects/RouteFusionSingleton.h"
#include "RuntimeObjects/RadarExecutionResultSingleton.h"
#include "Utilities/CoordTrans.h"
#include "Utilities/Utilities.h"
#include "Utilities/RadarEquations.h"
#include "RadarExecutionResult.h"
#include <complex>
#include <cmath>
#include <algorithm>
#include <cstdlib>
#include "loghelper.h"

namespace {
bool lavic_runtime_mpar_trace_log_enabled()
{
    const char* value = std::getenv("LAVIC_RUNTIME_MPAR_TRACE_LOG");
    return value && value[0] != '\0' && !(value[0] == '0' && value[1] == '\0');
}

int lavic_runtime_mpar_route_history_limit()
{
    const char* value = std::getenv("LAVIC_RUNTIME_MPAR_ROUTE_HISTORY_LIMIT");
    if(value && value[0] != '\0')
    {
        char* end = nullptr;
        const long parsed = std::strtol(value, &end, 10);
        if(end != value)
        {
            if(parsed <= 0)
            {
                return 0;
            }
            return static_cast<int>(std::min<long>(parsed, 4096));
        }
    }
    return 256;
}
}

namespace mpar {

MPARRuntime::MPARRuntime(QObject *parent)
    : QObject{parent}
    , mparparam_(new MPARParam(this))
    , MajorEchoParams_(new EchoParams(this))
    , JamParams_(new JamParams(this))
    , RRPEchoParams_(new EchoParams(this))
{
    int MaxEventNum = this->mparparam_->getMaxEventNum();
}

void MPARRuntime::schedule(double simTime)
{
    // % 雷达工作模式设置，1-扫描加跟踪(TAS),2-边扫描边跟踪(TWS),3-多目标跟踪(MTT),4-单目标跟踪(STT)
    // WorkMode = MPARParam.WorkMode;
    auto WorkMode = this->mparparam_->WorkMode;

    /**
     *  %********************************************
        % 1.依据工作模式，确定各类型雷达事件数量
        %********************************************
        % 每个调度周期内的最大事件数目
        MaxEventNum = round(MPARParam.SchedulePeriod/MPARParam.DwellTime);
        % 每个调度周期内需要安排例行搜索的平均数
        ASBeamNum = ceil(MPARParam.SchedulePeriod/(MPARParam.ScanPeriod/MPARParam.BeamArrangeNum));
     *
     */
    int MaxEventNum = this->mparparam_->getMaxEventNum();
    int ASBeamNum   = ceil(this->mparparam_->SchedulePeriod/(this->mparparam_->ScanPeriod/this->mparparam_->BeamArrangeNum_));

    // % 确定各类型雷达事件数量(算法可根据实际需要修改)
    const auto benums = mpar::BeamEventSingleton::instance().updateAndGetBeamEventNums(ASBeamNum, MaxEventNum);

    /**
     *
     * % 安排空闲事件(实际过程中为了补全整个调度周期时执行该操作)
        IENum = 0;
     *
     */
    int IENum = 0;

    // %**********************************************
    // % 2.按照统一结构生成雷达事件(预设优先级模板)
    // %**********************************************
    // EventList = [];
    // CurTime = SimTime + MPARParam.SchedulePeriod; % 当前周期起始调度的时间，s

    // 清理调度事件列表
    mpar::ScheduleEventSingleton::instance().purgeScheduleEvents();
    double CurTime = simTime + this->mparparam_->SchedulePeriod;

    static BeamRequestOptionHelper beamReqOptHelper;

    auto RadarEventGenerate = [this, &CurTime](BeamRequestOptions option, int eventNum){
        auto optstr = beamReqOptHelper[option];
        auto& BRLst = mpar::BeamEventSingleton::instance().getBeamEventStorageRef(option);

        /**
         * for i = 1:ENum
                event.EventType = Type; % 与传入的标识一致
                event.BeamAzAngle = BRLst(i).BeamAzAngle;
                event.BeamElAngle = BRLst(i).BeamElAngle;
                event.TransmiteTime = CurTime;
                event.DwellTime = MPARParam.DwellTime;
                event.RouteID = BRLst(i).RouteID; % 距离像处理对应的目标/航迹ID

                Events = [Events,event];

                if strcmp(Type,'SRB')
                        PadBeamLst = [PadBeamLst,BRLst(i)];
                end

                CurTime = CurTime + MPARParam.DwellTime;
            end
         *
         */
        for (auto ibr = 0, nbr1 = eventNum, nbr2 = BRLst.size(); ibr < nbr1 && ibr < nbr2; ++ibr) {
            const auto& brref = BRLst[ibr];
            mpar::ScheduleEventSingleton::instance().appendScheduleEvent(optstr,
                                                                         brref->BeamAzAngle_,
                                                                         brref->BeamElAngle_,
                                                                         CurTime,
                                                                         this->mparparam_->DwellTime,
                                                                         brref->RouteID_,
                                                                         this);
            // 累加时间
            CurTime = CurTime + this->mparparam_->DwellTime;
        }

        /**
         *
         *  % 删除已经安排的波束照射请求
            BRLst(1:ENum) = [];

            % 将搜索波束请求列表补充完整，形成循环调用的效果
            if strcmp(Type,'SRB')
                BRLst = [BRLst,PadBeamLst];
            end
         *
         *
         * 请求波束列表被清空，但是搜索波束在清空后又加回来到列表中，表示搜索波束会被保持触发搜索
         */
        if (option != BEAM_REQ_SRB) {
//            auto beamEventSize = mpar::BeamEventSingleton::instance().getBeamEventStorageRef(option).size();
            mpar::BeamEventSingleton::instance().purgeBeamEvents(option, eventNum);
        } else {
            mpar::BeamEventSingleton::instance().circleShiftBeamEvents(option, eventNum);
        }
    };


    /**
        % 安排距离像处理事件
        [Events,RRPLst,CurTime] = RadarEventGenerate('RRB',RRPLst,RENum,CurTime,MPARParam);
        EventList = [EventList,Events];

        % 安排速度跟踪处理事件
                [Events,VTrackLst,CurTime] = RadarEventGenerate('VRB',VTrackLst,VENum,CurTime,MPARParam);
        EventList = [EventList,Events];

        % 安排目标跟踪事件
                [Events,TrackLst,CurTime] = RadarEventGenerate('TRB',TrackLst,TENum,CurTime,MPARParam);
        EventList = [EventList,Events];

        % 安排确认(搜索转跟踪)事件
                [Events,ConfirmLst,CurTime] = RadarEventGenerate('CRB',ConfirmLst,CENum,CurTime,MPARParam);
        EventList = [EventList,Events];

        % 安排补充搜索事件
                [Events,LostLst,CurTime] = RadarEventGenerate('LRB',LostLst,LENum,CurTime,MPARParam);
        EventList = [EventList,Events];

        % 安排例行搜索事件
                [Events,SearchLst,CurTime] = RadarEventGenerate('SRB',SearchLst,SENum,CurTime,MPARParam);
        EventList = [EventList,Events];

        % 安排空闲雷达事件
                [Events,IdleLst,~] = RadarEventGenerate('IRB',IdleLst,IENum,CurTime,MPARParam);
        EventList = [EventList,Events];
     */
//    for (auto option : benums.keys()) {
//        auto benum = benums.value(option);
//        RadarEventGenerate(option, benum);
//    }
    RadarEventGenerate(BEAM_REQ_VRB, benums.value(BEAM_REQ_VRB));
    RadarEventGenerate(BEAM_REQ_TRB, benums.value(BEAM_REQ_TRB));
    RadarEventGenerate(BEAM_REQ_CRB, benums.value(BEAM_REQ_CRB));
    RadarEventGenerate(BEAM_REQ_LRB, benums.value(BEAM_REQ_LRB));
    RadarEventGenerate(BEAM_REQ_SRB, benums.value(BEAM_REQ_SRB));

    RadarEventGenerate(BEAM_REQ_IRB, IENum);

    {
        // enqueue result to concurrentqueue
        mpar::ScheduleEventSingleton::instance().enqueueRadarEvents();
    }

}

double MPARRuntime::getSimTime()
{
    return this->gValues_.gSimTime();
}


void MPARRuntime::initialize()
{
    mparparam_->initialize();

    // % 初始化雷达参数
    MajorEchoParams_->initialize(mparparam_);
    RRPEchoParams_->initialize(mparparam_);
    JamParams_->initialize(mparparam_);

    this->gValues_.initSimTime(0.0,
                               this->mparparam_->SimEnv.AdvancePeriod);

    schedule(this->gValues_.gSimTime());


}

void MPARRuntime::slot_step_mpar(QByteArray tgtPos,
                                 QByteArray tgtVel,
                                 QByteArray tgtRCS)
{
    arma::mat TargetPos = Utilities::byteArrayToMat(tgtPos);
    arma::mat TargetVel = Utilities::byteArrayToMat(tgtVel);
    arma::vec TargetRCS = Utilities::byteArrayToVec(tgtRCS);

//    std::cout << "receiving: \n" << TargetPos << std::endl;
//    std::cout << "receiving: \n" << TargetVel << std::endl;
//    std::cout << "receiving: \n" << TargetRCS << std::endl;
    //std::cout << "receiving..." << std::endl;

    // metrics
    // start time in milliseconds
    auto start = std::chrono::high_resolution_clock::now();
    stepAdvance(TargetPos, TargetVel, TargetRCS);
    // end time in milliseconds
    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);

    //std::cout << "duration: " << duration.count() << "ms" << std::endl;

    /**
        %-----------------------------------
        % 5.5 生成下一周期内的雷达事件列表
        %-----------------------------------
        [gEventLst,SearchLst,ConfirmLst,TrackLst,RRPLst,VTrackLst,LostLst,IdleLst] = ...
            Schedule(SimTime,SearchLst,ConfirmLst,TrackLst,RRPLst,VTrackLst,LostLst,IdleLst,MPARParam);

     */
    schedule(this->gValues_.gSimTime()); // generate core

    /**
        %--------------------------------
        % 5.6 对波束请求列表执行清理
        %--------------------------------
        % 依据波束请求的寿命进行判决，执行清除操作
        [SearchLst,ConfirmLst,TrackLst,RRPLst,VTrackLst,LostLst,IdleLst] = ...
            BeamRequestClear(SearchLst,ConfirmLst,TrackLst,RRPLst,VTrackLst,LostLst,IdleLst,RMParam,CurSimFrame);

     */
    BeamRequestClear(this->gValues_.gCurSimFrame());

}

void MPARRuntime::stepAdvance(const arma::mat &TargetPos,
                              const arma::mat &TargetVel,
                              const arma::vec &TargetRCS)
{
    this->gValues_.incCurSimFrame();
    {
        // test
        this->mparparam_->jammerParam.TargetID = this->mparparam_->SimEnv.SelectTarID;
    }
    /**
        UUID = 1; % 点迹的唯一标识号(在每个调度帧周期后将进行重置)
        CurFramePtLst = [];
        Usage = zeros(6,1); % 对应于六类事件，分别为跟踪、成像、确认、失跟、例行搜索和速度跟踪事件
        Envelop = []; % 信号处理环节输出的关键节点波形数据
        RadarEva = [];
     */
    arma::ivec6 Usage = arma::zeros<arma::ivec>(6);

    // 确认航迹处理函数
    auto ProcessConfirmRouteLst = [this](){
        /**
         for i = 1:length(ConfirmRouteLst)
            ConfirmRouteLst(i) = RouteTrack(ConfirmRouteLst(i),'PREDICT',RMParam); % 执行航迹外推操作

            % 将所有的成像处理标识位修改为false，后续需要进行显示操作
            ConfirmRouteLst(i).RRPFlag = 0;

            % 将所有的速度跟踪处理标识位修改为false，后续需要进行显示操作
            ConfirmRouteLst(i).MTDFlag = 0;
        end
         */
        auto& ConfirmRouteLst = RouteFusionSingleton::instance().getConfirmRouteLst();
        if(lavic_runtime_mpar_trace_log_enabled())
        {
            std::stringstream ss;
            ss << "length(ConfirmRouteLst): " << ConfirmRouteLst.getRouteIDs().size() << "\n";
            TRACE_LOG_PRINT_EX2(ss);
        }
        for (auto rid : ConfirmRouteLst.getRouteIDs()) {
            auto rf = ConfirmRouteLst.getRouteFusionOrNull(rid);
            if (!rf) {
                continue;
            } 
            auto poscov = arma::norm(arma::vec({rf->EstCov(0), rf->EstCov(1), rf->EstCov(2)}), 2);
            auto velcov = arma::norm(arma::vec({rf->EstCov(3), rf->EstCov(4), rf->EstCov(5)}), 2);
//            std::cout << "poscov: " << poscov << std::endl;
//            std::cout << "velcov: " << velcov << std::endl;

            RouteTrack(rf, "PREDICT");
            // % 将所有的成像处理标识位修改为false，后续需要进行显示操作
            rf->RRPFlag = 0;
            // % 将所有的速度跟踪处理标识位修改为false，后续需要进行显示操作
            rf->MTDFlag = 0;
        }

    };

    // 临时航迹处理函数
    auto ProcessTemporaryRouteLst = [this](){
        /**
            % 对所有临时航迹进行外推处理
            for i = 1:length(TemporaryRouteLst)
                TemporaryRouteLst(i) = RouteTrack(TemporaryRouteLst(i),'PREDICT',RMParam);
            end
         */
        auto& TemporaryRouteLst = RouteFusionSingleton::instance().getTemporaryRouteLst();
        if(lavic_runtime_mpar_trace_log_enabled())
        {
            std::stringstream ss;
            ss << "length(TemporaryRouteLst): " << TemporaryRouteLst.getRouteIDs().size() << "\n";
            TRACE_LOG_PRINT_EX2(ss);
        }
        for (auto rid : TemporaryRouteLst.getRouteIDs()) {
            auto rf = TemporaryRouteLst.getRouteFusionOrNull(rid);
            if (!rf) {
                continue;
            }            
            RouteTrack(rf, "PREDICT");
            // % 将所有的成像处理标识位修改为false，后续需要进行显示操作
            //rf->RRPFlag = 0;
            // % 将所有的速度跟踪处理标识位修改为false，后续需要进行显示操作
            //rf->MTDFlag = 0;
        }
    };

    auto ProcessScheduleEvents = [this, &TargetPos, &TargetVel, &TargetRCS](){

        static BeamRequestOptionHelper2 optionName2Enum;
        auto gEventLst = ScheduleEventSingleton::instance().getScheduleEvents();
        for (auto& event : gEventLst) {
            auto option = optionName2Enum[event->EventType_];

            // 雷达处理，返回处理目标点列表
            RadarExecution(option, event, TargetPos, TargetVel, TargetRCS);


            switch (option) {
            case BEAM_REQ_SRB: {
//                std::cout << "Processing..." << event->EventType_ << std::endl;
                PostProcessSRB();
                break;
            }
            case BEAM_REQ_CRB: {
//                std::cout << "Processing..." << event->EventType_ << std::endl;
                PostProcessCRB(event);
                break;
            }
            case BEAM_REQ_TRB: {
                //std::cout << "Processing..." << event->EventType_ << std::endl;
                PostProcessTRB(event);
                break;
            }
            case BEAM_REQ_LRB: {
//                std::cout << "Processing..." << event->EventType_ << std::endl;
                PostProcessLRB(event);
                break;
            }
            case BEAM_REQ_RRB: {
//                std::cout << "Processing..." << event->EventType_ << std::endl;
                PostProcessRRB(event, TargetPos, TargetVel, TargetRCS);
                break;
            }
            case BEAM_REQ_VRB: {
//                std::cout << "Processing..." << event->EventType_ << std::endl;
                PostProcessVRB(event, TargetPos, TargetVel, TargetRCS);
                break;
            }
            case BEAM_REQ_IRB: {
//                std::cout << "Processing..." << event->EventType_ << std::endl;
                PostProcessIRB();
                break;
            }
            default:{
                break;
            }
            }
        }
    };

    {
        // auto result = mpar::RadarExecutionResultSingleton::instance().getRadarExecutionResult(BEAM_REQ_CRB);
        // mpar::RadarExecutionResultSingleton::instance().enqueueSigEnvelope();
        // mpar::RouteFusionSingleton::instance().enqueueParameters(this->gValues_.gSimTime(), result->Usage);
    }

    auto OutputDetectionPoints = [](){

    };

    //std::cout << "# " << this->gValues_.gCurSimFrame()
     //         << "@ " << this->gValues_.gSimTime() << std::endl;


    /**
     *  %*********************************
     *  % 1. 执行航迹外推解算
     *  %*********************************
     *  % 对所有的确认航迹进行外推处理
     */
    ProcessConfirmRouteLst();

    /**
     *   % 对所有临时航迹进行外推处理
     */
    ProcessTemporaryRouteLst();

    /**
     *
     *  %*******************************************
     *  % 2. 逐一执行当前调度周期内的所有事件
     *  %*******************************************
     */
    ProcessScheduleEvents();



    // increment SimTime after all processes
    this->gValues_.incSimTime();

    emit sig_mpar_return();

}


int MPARRuntime::buildTargetSignals(const arma::mat &TargetPos,
                                    const arma::mat &TargetVel,
                                    const arma::vec &TargetRCS)
{
    return 0;
}

void MPARRuntime::stepAdvanceSignals()
{

}

void MPARRuntime::BeamRequestClear(int CurSimFrame)
{
    auto RequestExpire = [this](BeamRequestOptions option, int CurSimFrame){

        /**
         *  %RequestExpire  执行波束请求消亡(删除)判决
         *  % 输入参数：
         *  %   ReqLst          输入的波束请求列表
         *  %   SCParam         与MPAR事件调度相关的参数列表
         *  %   CurSimFrame     当前仿真执行帧数
         *  % 输出参数：
         *  %   ReqLst          经过调整的波束请求列表
         *
         *  ExpireInd = [];
         *
         *  for i = 1:length(ReqLst)
         *      if ReqLst(i).ProdFrame > CurSimFrame - SCParam.MaxEventLastFrame
         *          ExpireInd = [ExpireInd,i];
         *      end
         *  end
         *
         *  % 删除所有的消亡列表
         *  if ~isempty(ExpireInd)
         *      ReqLst(ExpireInd) = [];
         *  end
         */
        const auto max_event_last_frame = this->mparparam_->RMParam_.MaxEventLastFrame;
        auto& beampool = BeamEventSingleton::instance();
        auto& beamreq = beampool.getBeamEventStorageRef(option);

        // use iterator to remove element by erase
        for (auto iter = beamreq.begin(); iter != beamreq.end();) {
            if ((*iter)->ProdFrame_ > CurSimFrame - max_event_last_frame) {
                delete *iter;
                iter = beamreq.erase(iter);
                if(option == BEAM_REQ_TRB && lavic_runtime_mpar_trace_log_enabled()) {
                    std::cout << "---------------------------Expired" << std::endl;
                }
            } else {
                ++iter;
            }
        }

        // auto index = 0;
        // for (auto beamu : beamreq) {
        //     if(option == BEAM_REQ_TRB) {
        //         std::cout << "length(beamreq): " << beamreq.size() << std::endl;
        //     }
        //     if (beamu->ProdFrame_ > CurSimFrame - max_event_last_frame) {
        //         beampool.removeBeamEvent(option, index);
        //         if(option == BEAM_REQ_TRB) {
        //             std::cout << "---------------------------Expired" << std::endl;
        //         }
        //     }
        //     else {
        //         std::cout << "---------------------------Did not expire" << std::endl;
        //     }
        //     index++;
        // }
    };

    RequestExpire(BEAM_REQ_CRB, CurSimFrame);
    RequestExpire(BEAM_REQ_TRB, CurSimFrame);
    RequestExpire(BEAM_REQ_RRB, CurSimFrame);
    RequestExpire(BEAM_REQ_VRB, CurSimFrame);
    RequestExpire(BEAM_REQ_LRB, CurSimFrame);
    RequestExpire(BEAM_REQ_IRB, CurSimFrame);
}

void MPARRuntime::RouteTrack(RouteFusion *rf, const QString &Flag)
{
    /**
        取出当前航迹对应的跟踪滤波器状态
        STTFilter = Route.Filter;
     */
    auto& STTFilter = rf->Filter_;

    /**
        % 采用当前统计模型，执行航迹滤波器预测、更新处理
        % M变量在滤波器内部已经更新
        if length(Route.OriginalPointLst) > 3
            if strcmp(Flag,'PREDICT')
                % 此时执行滤波器预测操作
                STTFilter = CurrentFilterExecution(STTFilter,Param,Pt,'PREDICT');
            else
                STTFilter = CurrentFilterExecution(STTFilter,Param,Pt,'UPDATE');
            end
        end
      
     */
    if (rf->OriginalPointList_->getOriginalPointListSize() > 3) {
        /**
            %  直接取出需要处理的点迹
            Pt = Route.OriginalPointLst(end);
         */
        auto Pt = rf->OriginalPointList_->getOriginalPointListBackOrNull();
        if (Flag == "PREDICT") {
            CurrentFilterExecution(&STTFilter, Pt, "PREDICT");
        } else {
            CurrentFilterExecution(&STTFilter, Pt, "UPDATE");
        }
    }

    /**
     % 更新航迹相关状态值
        Point = [STTFilter.M(1);STTFilter.M(3);STTFilter.M(5)]; % 对应的是目标的位置估计值，即[X,Y,Z]
        Route.PredictCenter = Point; % 预测目标位置[Xt,Yt]中心值
        Route.Threshold = 100.0; % 波门门限值，可以考虑针对临时/确认航迹有一定的差异
        Route.TargetSpeed = norm([STTFilter.M(2),STTFilter.M(4),STTFilter.M(6)]); % 估计目标飞行速度大小(m/s)
        Route.VelocityDirection = atan2(STTFilter.M(6),STTFilter.M(2)); % 估计目标速度方向(rad)
        % Route.RadicalSpeed = 0.0; % 径向速度信息在后续MTD处理中获取
     * 
     */
    auto Point = arma::vec{STTFilter.M(0), STTFilter.M(2), STTFilter.M(4)};
    rf->PredictCenter_ = Point;
    rf->Threshold_ = 100.0;
    rf->TargetSpeed_ = arma::norm(arma::vec{STTFilter.M(1), STTFilter.M(3), STTFilter.M(5)});
    rf->VelocityDirection_ = std::atan2(STTFilter.M(5), STTFilter.M(1));

    /**
     if length(Route.OriginalPointLst) > 3
        % 通过比较得到当前滤波误差
        Route.PosEstErr = Point - Pt.RealPos;
        Polar = RadarCart2RadarPolar(Point);
        Route.PolarEstErr = Polar - Pt.RealPolar;
        Route.VelEstErr = [STTFilter.M(2),STTFilter.M(4),STTFilter.M(6)]' - Pt.RealVel;
        EstCov = [STTFilter.PX0(1,1),STTFilter.PY0(1,1),STTFilter.PZ0(1,1),STTFilter.PX0(2,2),STTFilter.PY0(2,2),STTFilter.PZ0(2,2)]';
        Route.EstCov = sqrt(abs(EstCov));
    end
     * 
     */
    if (rf->OriginalPointList_->getOriginalPointListSize() > 3) {
        auto Pt = rf->OriginalPointList_->getOriginalPointListBackOrNull();
        rf->PosEstErr = Point - Pt->RealPos;
        auto Polar = mpar::CoordTrans::RadarCart2RadarPolar(Point);
        rf->PolarEstErr = Polar - Pt->RealPolar;
        rf->VelEstErr = arma::vec{STTFilter.M(1), STTFilter.M(3), STTFilter.M(5)} - Pt->RealVel;
        arma::vec EstCov = arma::vec{STTFilter.PX0(0, 0), STTFilter.PY0(0, 0), STTFilter.PZ0(0, 0),
                                STTFilter.PX0(1, 1), STTFilter.PY0(1, 1), STTFilter.PZ0(1, 1)};
        rf->EstCov = arma::sqrt(arma::abs(EstCov));
    }

    /**
     % 将预测中心转换至天线阵面坐标系内
        % [注意]:这里实现了闭环操作，因为Point位置已经根据滤波结果进行了修正(预测/更新)
        % [修改]:因为Point是在参考系内表述，需要转至雷达站心系内
        BeamPos = RadarCart2AntePolar(Point, Param.AzCoverCenter, Param.FrontInclineAngle);
        Route.az = BeamPos(2);
        Route.el = BeamPos(3);
     * 
     */
    arma::vec3 BeamPos = mpar::CoordTrans::RadarCart2AntePolar(Point, this->mparparam_->AzCoverCenter, this->mparparam_->FrontInclineAngle);
    rf->az = BeamPos(1);
    rf->el = BeamPos(2);

    /**
     % 只有进行更新操作后，才更新滤波点迹列表
        if strcmp(Flag,'UPDATE')
            Route.FilterdPointLst = [Route.FilterdPointLst,Point];
        end
     * 
     */
    if (Flag == "UPDATE") {
        rf->FilteredPointLst_.push_back(Point);
        rf->trimRuntimeHistory(lavic_runtime_mpar_route_history_limit());
    }

    /**
     % 更新航迹滤波器状态
        Route.Filter = STTFilter;
     * 
     */
    // STTFilter本身就是提取的引用进行的操作，因而不需要回写

    /**
     % 处理完成后，更新航迹质量
        Route.QualityIndex = RouteQuality(Route);
     * 
     */
    rf->QualityIndex_ = RouteQuality(rf);

}

void MPARRuntime::CurrentFilterInitialize(Filter *filter, double AntAz, double AntEl, double q, double r)
{
    filter->q = q; // % 状态方程建模误差
    filter->r = r; // % 量测误差值

    // % 用于后续处理的设置参数
    filter->AntAz = AntAz;
    filter->AntEl = AntEl;
}

void MPARRuntime::CurrentFilterExecution(Filter *filter, OriginalPoint *opnt, const QString &Flag)
{
    /**
        % 首先进行时间判决
        if Point.Time < Filter.CurTime
            return;
        end
     */
    if (opnt->Time < filter->CurTime) {
        return;
    }

    /**
     
        scale = 1.0;
        a = 1.0/60.0;
        % 获取时间间隔(预测、更新均需要使用)
        T = Param.Period; % Point.Time - Filter.CurTime
     * 
     */
    auto scale = 1.0;
    auto a = 1.0/60.0;
    auto T = this->mparparam_->RMParam_.Period;

    /**
     % 计算状态转移矩阵
        Phi = [1, T, T*T / 2
            0, 1, T
            0, 0, 1];
     * 
     */
    arma::mat33 Phi = {
        {1, T, T*T / 2},
        {0, 1, T},
        {0, 0, 1}
    };

    /**
     % 观测矩阵
        H = [1,0,0];
        Trans = [1, T, (-1 + a*T + exp(-a*T)) / (a*a)
                0, 1, (1 - exp(-a*T)) / a
                0, 0, exp(-a*T)];
     *  
     */
    arma::rowvec H = {1, 0, 0};
    arma::mat33 Trans = {
        {1, T, (-1 + a*T + exp(-a*T)) / (a*a)},
        {0, 1, (1 - exp(-a*T)) / a},
        {0, 0, exp(-a*T)}
    };

    /**
        a2 = a*a; a3 = a2*a; a4 = a3*a;
        T2 = T^2; T3 = T^3;
        U = [(-T + a*T2 / 2 + (1 - exp(-a *T)) / a) / a, T - (1 - exp(-a*T)) / a, 1 - exp(-a*T)];

        q11 = (1 - exp(-2 * a*T) + 2 * a*T + 2 * a3*T3 / 3 - 2 * a2*T2 - 4 * a*T*exp(-a*T)) / a4;
        q12 = (exp(-2 * a*T) + 1 - 2 * exp(-a*T) + 2 * a*T*exp(-a*T) - 2 * a*T + a2*T2) / a3;
        q13 = (1 - exp(-2 * a*T) - 2 * a*T*exp(-a*T)) / a2;
        q22 = (4 * exp(-a*T) - 3 - exp(-2 * a*T) + 2 * a*T) / a2;
        q23 = (exp(-2 * a*T) + 1 - 2 * exp(-a*T)) / a;
        q33 = (1 - exp(-2 * a*T));
        q21 = q12;
        q31 = q13;
        q32 = q23;

        % 状态方程建模误差协方差矩阵
        Q2 = [q11,q12,q13;q21,q22,q23;q31,q32,q33];

        % 测量协方差矩阵
        R = Filter.r^2;
        Z = 0.0; % 预测操作时，无需考虑实际量测值
     * 
     */
    auto a2 = a*a; auto a3 = a2*a; auto a4 = a3*a;
    auto T2 = T*T; auto T3 = T2*T;
    arma::vec3 U = {
        (-T + a*T2 / 2 + (1 - exp(-a *T)) / a) / a,
        T - (1 - exp(-a*T)) / a,
        1 - exp(-a*T)
    };

    auto q11 = (1 - exp(-2 * a*T) + 2 * a*T + 2 * a3*T3 / 3 - 2 * a2*T2 - 4 * a*T*exp(-a*T)) / a4;
    auto q12 = (exp(-2 * a*T) + 1 - 2 * exp(-a*T) + 2 * a*T*exp(-a*T) - 2 * a*T + a2*T2) / a3;
    auto q13 = (1 - exp(-2 * a*T) - 2 * a*T*exp(-a*T)) / a2;
    auto q22 = (4 * exp(-a*T) - 3 - exp(-2 * a*T) + 2 * a*T) / a2;
    auto q23 = (exp(-2 * a*T) + 1 - 2 * exp(-a*T)) / a;
    auto q33 = (1 - exp(-2 * a*T));
    arma::mat33 Q2 = {
        {q11,q12,q13},
        {q12,q22,q23},
        {q13,q23,q33}
    };

    auto R = filter->r * filter->r;
    auto Z = 0.0;

    /**
         if strcmp(Flag,'PREDICT')
            [Filter.X0,Filter.PX0] = CurrentFilterCore(Filter.X0, Filter.PX0, Z, Trans, Phi, U, H, Q2, R, scale, Flag);
            [Filter.Y0,Filter.PY0] = CurrentFilterCore(Filter.Y0, Filter.PY0, Z, Trans, Phi, U, H, Q2, R, scale, Flag);
            [Filter.Z0,Filter.PZ0] = CurrentFilterCore(Filter.Z0, Filter.PZ0, Z, Trans, Phi, U, H, Q2, R, scale, Flag);
        elseif strcmp(Flag,'UPDATE')
            % 将测量值从球坐标系转换至直角系内
            Coord = RadarPolar2RadarCart([Point.r, Point.RadarAz, Point.RadarEl]');
            
            % 对X轴(正北向)坐标分量进行处理
            Z = Coord(1);
            [Filter.X0,Filter.PX0] = CurrentFilterCore(Filter.X0, Filter.PX0, Z, Trans, Phi, U, H, Q2, R, scale, Flag);
            
            % 对Y轴(天顶向)坐标分量
            Z = Coord(2);
            [Filter.Y0,Filter.PY0] = CurrentFilterCore(Filter.Y0, Filter.PY0, Z, Trans, Phi, U, H, Q2, R, scale, Flag);
            
            % 对Z轴(正东向)坐标分量
            Z = Coord(3);
            [Filter.Z0,Filter.PZ0] = CurrentFilterCore(Filter.Z0, Filter.PZ0, Z, Trans, Phi, U, H, Q2, R, scale, Flag);
        end
     * 
     */
    //std::cout << "Flag: " << Flag.toStdString() << std::endl;
    if (Flag == "PREDICT") {
        auto X0 = filter->X0;
        auto PX0 = filter->PX0;
        auto Y0 = filter->Y0;
        auto PY0 = filter->PY0;
        auto Z0 = filter->Z0;
        auto PZ0 = filter->PZ0;

        CurrentFilterCore(filter->X0, filter->PX0, Z, Trans, Phi, H, Q2, R, scale, Flag, filter->X0, filter->PX0);
        CurrentFilterCore(filter->Y0, filter->PY0, Z, Trans, Phi, H, Q2, R, scale, Flag, filter->Y0, filter->PY0);
        CurrentFilterCore(filter->Z0, filter->PZ0, Z, Trans, Phi, H, Q2, R, scale, Flag, filter->Z0, filter->PZ0);
    } else if (Flag == "UPDATE") {
        auto Coord = mpar::CoordTrans::RadarPolar2RadarCart({opnt->r, opnt->RadarAz, opnt->RadarEl});
        
        Z = Coord(0);
        CurrentFilterCore(filter->X0, filter->PX0, Z, Trans, Phi, H, Q2, R, scale, Flag, filter->X0, filter->PX0);

        Z = Coord(1);
        CurrentFilterCore(filter->Y0, filter->PY0, Z, Trans, Phi, H, Q2, R, scale, Flag, filter->Y0, filter->PY0);

        Z = Coord(2);
        CurrentFilterCore(filter->Z0, filter->PZ0, Z, Trans, Phi, H, Q2, R, scale, Flag, filter->Z0, filter->PZ0);

    }

    /**
     % 更新状态值
        M = [Filter.X0(1),Filter.X0(2),Filter.Y0(1),Filter.Y0(2),Filter.Z0(1),Filter.Z0(2)]';
        Filter.M = M;
     * 
     */
    arma::vec M = {
        filter->X0(0),
        filter->X0(1),
        filter->Y0(0),
        filter->Y0(1),
        filter->Z0(0),
        filter->Z0(1)
    };
    filter->M = M;

    /**
     %  协方差矩阵无需更改

        % 仅更新操作后，才执行时间更新操作
        if strcmp(Flag,'UPDATE')
            Filter.PreTime = Filter.CurTime;
            Filter.CurTime = Point.Time; % 更新当前滤波时间
        end
     * 
     */
    if (Flag == "UPDATE") {
        filter->PreTime = filter->CurTime;
        filter->CurTime = opnt->Time;
    }

}

void MPARRuntime::CurrentFilterCore(const arma::vec3& X,
                                    const arma::mat33& PX,
                                    const double Z,
                                    const arma::mat33& Trans,
                                    const arma::mat33& Phi,
                                    const arma::rowvec& H,
                                    const arma::mat33& Q2,
                                    const double R,
                                    const double scale,
                                    const QString& Flag,
                                    arma::vec3& rX,
                                    arma::mat33& rPX)
{
    /**
     *  % 预设的目标加速度限制值(m/s^2)
     *  a_max1 = 50.0;
     *  a_max2 = -50.0;
     */
    auto a_max1 = 50.0;
    auto a_max2 = -50.0;

    /**
     *  if strcmp(Flag,'PREDICT')
     *      % 1.执行预测操作
     *      X = Phi*X; % + U*X0(3)
     *
     *      % 2.实时计算加速度方差
     *              if X(3) > 0.0
     *          a = (4-pi)/pi * (a_max1 - X(3))^2;
     *      else
     *          a = (4-pi)/pi * (a_max2 + X(3))^2;
     *      end
     *      % 对建模协方差矩阵进行修正
     *      QQ = Q*scale*a;
     *
     *      % 3.预测斜方差
     *      P = Trans*P*Trans' + QQ;
     *  end
     *
     */
    if (Flag == "PREDICT") {
        rX = Phi * X;
        double a = 0.0;
        if (X(2) > 0.0) {
            a = (4 - arma::datum::pi) / arma::datum::pi * std::pow(a_max1 - X(2), 2);
        } else {
            a = (4 - arma::datum::pi) / arma::datum::pi * std::pow(a_max2 + X(2), 2);
        }
        arma::mat33 QQ = Q2 * scale * a;

        rX = X;
        // 33   33    33     33        33
        rPX = Trans * PX * Trans.t() + QQ;
    }

    /**
     *
     * if strcmp(Flag,'UPDATE')
     *    % 4.对测量值进行预测
     *    Z1 = H*X;
     *
     *    % 5.量测预测协方差
     *    SS = H*P*H' + R;
     *
     *    % 6.求解滤波器增益值
     *    K = P*H'/SS;
     *
     *    % 7.求解滤波值和协方差
     *    X = X + K*(Z-Z1);
     *    P = P - K*SS*K';
     * end
     *
     */
    if (Flag == "UPDATE") {
        arma::mat Z1 = H * rX;
        arma::mat SS = H * PX * H.t() + R;
        arma::vec3 K = PX * H.t() / SS(0, 0);
        rX = X + K * (Z - Z1(0, 0));
        // 33 33   31   11        13
        rPX = PX - K * SS(0, 0) * K.t();
    }
}

void MPARRuntime::CurrentFilterStart(RouteFusion *route, OriginalPointList *pointLst)
{
    // IsStart = 0; % 航迹滤波起始成功标志位
    auto IsStart = 0;

    // % 取出原始点迹(此时列表中已经有两个点)
    // Origin = route.OriginalPointLst(end);
    auto Origin = route->OriginalPointList_->getOriginalPointListBackOrNull();

    // % 由于PointLst长度可能不为1，需要循环执行
    auto points = pointLst->getOriginalPoints();
    for (auto point : points) {
        /**
         % 此时计算两点之间的欧式距离
            Dis = DistanceBetweenPoints(PointLst(i),Origin);
            
            % 计算两点之间的速度大小
            DeltaTime = PointLst(i).Time - Origin.Time;
            Vel = Dis/DeltaTime;
            
            % 修改为采用速度准则来起始航迹
            if Vel <= RMParam.Vmax && Vel >= RMParam.Vmin
                % 已经找到与该临时航迹匹配的探测点迹
                % 点迹已经按照SNR大小进行排列，无需执行后续点迹遍历操作
                IsStart = 1;
                break;
            end 
         */
        auto Dis = DistanceBetweenPoints(point, Origin);
        auto DeltaTime = point->Time - Origin->Time;
        if (fabs(DeltaTime) <= 1e-20) {
            continue;
        }
        auto Vel = Dis / DeltaTime;
        if (Vel <= this->mparparam_->RMParam_.Vmax && Vel >= this->mparparam_->RMParam_.Vmin) {
            IsStart = 1;
            break;
        }
    }

    /**
     * 
     % 当无法通过上述速度判决时，修改其关联状态，并执行航迹终止判决
        if ~IsStart
            route.AssoState = [route.AssoState,0];
            route.AssoState(1) = []; % 删除第一个状态，确保序列长度固定
            
            % 更新航迹状态，直接退出
            RouteLst(ind) = route;
            return;
        end 
     */
    if (!IsStart) {
        route->AssoState_.push_back(0);
        route->AssoState_.pop_front();
        // route天然是指针操作，不用回写
        return;
    }

    /**
     *
        % 已经成功地积累三个点，需要执行航迹滤波器起始操作
        pt1 = route.OriginalPointLst(end-1);
        pt2 = route.OriginalPointLst(end);
        pt3 = PointLst(i);
     */

    auto pt1 = route->OriginalPointList_->getOriginalPointListBackOrNull(1);
    auto pt2 = route->OriginalPointList_->getOriginalPointListBackOrNull();
    auto pt3 = points.back();

    /**
     % 取出点迹对应的时刻，计算时间差
        t1 = pt2.Time - pt1.Time;
        t2 = pt3.Time - pt2.Time;
        T = 0.5*(t1 + t2); % 求取平均时间
     */
    auto t1 = pt2->Time - pt1->Time;
    auto t2 = pt3->Time - pt2->Time;
    auto T = 0.5 * (t1 + t2);

    /**
     % 更新滤波器中的时间标识
        route.Filter.PreTime = pt3.Time; % 上一次滤波处理时间
        route.Filter.CurTime = pt3.Time; % 当前滤波处理时间
    */
    route->Filter_.PreTime = pt3->Time;
    route->Filter_.CurTime = pt3->Time;

    /**
     StartPt = zeros(3,3); % 雷达站心系内的坐标值，一共3个点
        StartPt(:,1) = [pt1.r, pt1.RadarAz, pt1.RadarEl]';
        StartPt(:,2) = [pt2.r, pt2.RadarAz, pt2.RadarEl]';
        StartPt(:,3) = [pt3.r, pt3.RadarAz, pt3.RadarEl]';
    */
    arma::mat33 StartPt;
    StartPt.col(0) = arma::vec{pt1->r, pt1->RadarAz, pt1->RadarEl};
    StartPt.col(1) = arma::vec{pt2->r, pt2->RadarAz, pt2->RadarEl};
    StartPt.col(2) = arma::vec{pt3->r, pt3->RadarAz, pt3->RadarEl};

    /**
     % 将坐标转换至雷达站直角坐标系内
        for j = 1:3
            StartPt(:,j) = RadarPolar2RadarCart(StartPt(:,j));
        end
    */
    for (int j = 0; j < 3; ++j) {
        arma::vec3 spcol = StartPt.col(j);
        StartPt.col(j) = mpar::CoordTrans::RadarPolar2RadarCart(spcol);
    }

    /**
        %-----------------------------
        % 三个点对应的X向位置分量
        %-----------------------------
        x0 = StartPt(1,1); x1 = StartPt(1,2); x2 = StartPt(1,3);
        p0 = (x0 + x1 + x2)/3.0;
        v0 = ((x2-x1)/t2 + (x1-x0)/t1)/2.0;
        a0 = 20.0;
        X0 = [p0,v0,a0]';

        sigx2 = route.Filter.r^2;
        PX0 = [sigx2, sigx2 / T, sigx2 / (T*T)
        sigx2 / T, 2 * sigx2 / (T*T), 3 * sigx2 / (T*T*T)
        sigx2 / (T*T), 3 * sigx2 / (T*T*T), 6 * sigx2 / (T*T*T*T)];
    */
    auto x0 = StartPt(0, 0); auto x1 = StartPt(0, 1); auto x2 = StartPt(0, 2);
    auto p0 = (x0 + x1 + x2) / 3.0;
    auto v0 = ((x2 - x1) / t2 + (x1 - x0) / t1) / 2.0;
    auto a0 = 20.0;
    arma::vec3 X0 = {p0, v0, a0};

    auto sigx2 = route->Filter_.r * route->Filter_.r;
    arma::mat33 PX0 = {
        {sigx2, sigx2 / T, sigx2 / (T*T)},
        {sigx2 / T, 2 * sigx2 / (T*T), 3 * sigx2 / (T*T*T)},
        {sigx2 / (T*T), 3 * sigx2 / (T*T*T), 6 * sigx2 / (T*T*T*T)}
    };

    /**
        %-----------------------------
        % 三个点对应的Y向位置分量
        %-----------------------------
        y0 = StartPt(2,1); y1 = StartPt(2,2); y2 = StartPt(2,3);
        p0 = (y0 + y1 + y2)/3.0;
        v0 = ((y2-y1)/t2 + (y1-y0)/t1)/2.0;
        Y0 = [p0,v0,a0]';
    */
    auto y0 = StartPt(1, 0); auto y1 = StartPt(1, 1); auto y2 = StartPt(1, 2);
    p0 = (y0 + y1 + y2) / 3.0;
    v0 = ((y2 - y1) / t2 + (y1 - y0) / t1) / 2.0;
    arma::vec3 Y0 = {p0, v0, a0};

    /**
        %-----------------------------
        % 三个点对应的Z向位置分量
        %-----------------------------
        z0 = StartPt(3,1); z1 = StartPt(3,2); z2 = StartPt(3,3);
        p0 = (z0 + z1 + z2)/3.0;
        v0 = ((z2-z1)/t2 + (z1-z0)/t1)/2.0;
        Z0 = [p0,v0,a0]';
    */
    auto z0 = StartPt(2, 0); auto z1 = StartPt(2, 1); auto z2 = StartPt(2, 2);
    p0 = (z0 + z1 + z2) / 3.0;
    v0 = ((z2 - z1) / t2 + (z1 - z0) / t1) / 2.0;
    arma::vec3 Z0 = {p0, v0, a0};

    /**
     % 完成航迹滤波器状态赋值
        route.Filter.X0 = X0;
        route.Filter.Y0 = Y0;
        route.Filter.Z0 = Z0;

        % 协方差矩阵形式一样，无需进行单独赋值操作
        route.Filter.PX0 = PX0;
        route.Filter.PY0 = PX0;
        route.Filter.PZ0 = PX0;
    */

    route->Filter_.X0 = X0;
    route->Filter_.Y0 = Y0;
    route->Filter_.Z0 = Z0;

    route->Filter_.PX0 = PX0;
    route->Filter_.PY0 = PX0;
    route->Filter_.PZ0 = PX0;

    /**
     % 更新状态值
        M = [X0(1),X0(2),Y0(1),Y0(2),Z0(1),Z0(2)]';
        route.Filter.M = M;
    */
    arma::vec M = {
        X0(0), X0(1),
        Y0(0), Y0(1),
        Z0(0), Z0(1)
    };
    route->Filter_.M = M;

    /**
     % 协方差矩阵无需更改

        % 进一步更新其它状态值，扩充至三个点了
        route.OriginalPointLst = [route.OriginalPointLst,pt3];
    */
    route->OriginalPointList_->createAndAppendOriginalPoint(pt3);
    const double d2r = arma::datum::pi / 180.0;
    //std::cout << "point aerr 1046: " << pt3->AErr.real() / d2r << "\n";

    /**
     FilterdPoint = [M(1);M(3);M(5)];

     % 补充航迹其它参数
        route.PredictCenter = FilterdPoint; % 预测目标位置[Xt,Yt,Zt]中心值
        route.TargetSpeed = norm([M(2),M(4),M(6)]); % 目标飞行速度大小
        route.VelocityDirection = atan2(M(6),M(2)); % 目标速度方向(实际上是在XOZ平面内的投影分量)
        route.FilterdPointLst = [route.FilterdPointLst,FilterdPoint];
        route.QualityIndex = 0.0;

        % 波束照射使用
        route.az = pt3.az;
        route.el = pt3.el;

        % 最后更新关联状态取值
        route.AssoState = [route.AssoState,1]; % 最后一位置为1，表示已经关联成功
        route.AssoState(1) = []; % 删除第一个状态，确保序列长度固定

        % 最后更新航迹状态，完成整个航迹滤波器起始操作
        RouteLst(ind) = route;
    */
    arma::vec3 FilterdPoint = {M(0), M(2), M(4)};

    route->PredictCenter_ = FilterdPoint;
    route->TargetSpeed_ = arma::norm(arma::vec{M(1), M(3), M(5)});
    route->VelocityDirection_ = std::atan2(M(5), M(1));
    route->FilteredPointLst_.push_back(FilterdPoint);
    route->trimRuntimeHistory(lavic_runtime_mpar_route_history_limit());
    route->QualityIndex_ = 0.0;

    route->az = pt3->az;
    route->el = pt3->el;

    route->AssoState_.push_back(1);
    route->AssoState_.pop_front();

    // route天然是指针操作，不用回写

}

void MPARRuntime::RouteStart(RouteFusion *route, OriginalPointList *PointLst)
{
    // IsStart = 0; % 航迹滤波起始成功标志位
    auto IsStart = 0;

    // % 取出原始点迹(此时列表中已经有两个点)
    // Origin = route.OriginalPointLst(end);
    auto Origin = route->OriginalPointList_->getOriginalPointListBackOrNull();

    // % 由于PointLst长度可能不为1，需要循环执行
    auto points = PointLst->getOriginalPoints();
    for (auto point : points) {
        /**
         % 此时计算两点之间的欧式距离
            Dis = DistanceBetweenPoints(PointLst(i),Origin);

            % 计算两点之间的速度大小
            DeltaTime = PointLst(i).Time - Origin.Time;
            Vel = Dis/DeltaTime;

            % 修改为采用速度准则来起始航迹
            if Vel <= RMParam.Vmax && Vel >= RMParam.Vmin
                % 已经找到与该临时航迹匹配的探测点迹
                % 点迹已经按照SNR大小进行排列，无需执行后续点迹遍历操作
                IsStart = 1;
                break;
            end
         */
        auto Dis = DistanceBetweenPoints(point, Origin);
        auto DeltaTime = point->Time - Origin->Time;
        if (fabs(DeltaTime) <= 1e-20) {
            continue;
        }
        auto Vel = Dis / DeltaTime;
        if (Vel <= this->mparparam_->RMParam_.Vmax && Vel >= this->mparparam_->RMParam_.Vmin) {
            this->TrackFilterGen(route, point);
            IsStart = 1;
            break;
        }
    }

    /**
     *
        % 当无法通过上述速度判决时，采用SNR最大值点进行起始的策略，修改其关联状态，并执行航迹终止判决
        if ~IsStart
            % route = TrackFilterGen(route,PointLst(1),RMParam); % 已经把SNR最大的点放在了序列的起始位置处
            route.AssoState = [route.AssoState,0];
            route.AssoState(1) = []; % 删除第一个状态，确保序列长度固定
        end

        % 完成更新
        RouteLst(ind) = route;
     */

    if (!IsStart) {
        route->AssoState_.push_back(0);
        route->AssoState_.pop_front();
        // route天然是指针操作，不用回写
        return;
    }

}

bool MPARRuntime::RouteEnd(RouteFusion *route, const QString &Flag)
{
    /**
        IsEnd = 0;
        if strcmp(Flag,'Confirm')
            Dec = sum(Route.AssoState);
            if Dec <= Para.Confirm2ReserveThreshold
                IsEnd = 1;
            end
        elseif  strcmp(Flag,'Temporary')
            Dec = sum(Route.AssoState(end-Para.TempDeleteWindow+1:end));

            if Dec < Para.TempDeleteThreshold && Route.DwellCount >= Para.TempDeleteWindow
                IsEnd = 1;
            end

            if Route.DwellCount == Para.TempDeleteThreshold && Dec == 1
                IsEnd = 1;
            end
        end
     *
     */
    auto IsEnd = false;

    if (Flag == "Confirm") {
        auto Dec = route->AssoStatePartialSumToTail(); //arma::sum(route->AssoState_);
        if (Dec <= this->mparparam_->RMParam_.Confirm2ReserveThreshold) {
            IsEnd = true;
        }
    } else if (Flag == "Temporary") {
        auto Dec = route->AssoStatePartialSumToTail(this->mparparam_->RMParam_.TempDeleteWindow); //arma::sum(route->AssoState_.tail(this->mparparam_->RMParam_.TempDeleteWindow));
        if (Dec < this->mparparam_->RMParam_.TempDeleteThreshold
            &&
            route->DwellCount >= this->mparparam_->RMParam_.TempDeleteWindow) {
            IsEnd = true;
        }
        if (route->DwellCount == this->mparparam_->RMParam_.TempDeleteThreshold && Dec == 1) {
            IsEnd = true;
        }
    }

    return IsEnd;
}

bool MPARRuntime::RouteAssociation(RouteFusion *route, OriginalPointList *pointLst)
{
    /**
     * IsAssociated = 0;
        route = RouteLst(ind); % 取出待操作的航迹(临时、确认)
    */
    auto IsAssociated = false;

    /**
     * % 修改关联状态，并保证长度固定
        route.AssoState = [route.AssoState,0];
        route.AssoState(1) = []; % 删除第一个状态，确保序列长度固定，这是一种滑窗的方法
    */
    route->AssoState_.push_back(0);
    route->AssoState_.pop_front();

    /**
     if isempty(PointLst)
        RouteLst(ind) = route; % 对航迹不做任何的更新操作，直接返回
        return;
    end
     * 
    */
    if (pointLst->getOriginalPointListSize() == 0) {
        // route天然是指针操作，不用回写
        return IsAssociated;
    }

    /**
     % 生成并初始化距离矩阵
        DistanceMat = zeros(1,length(PointLst)); % 统计距离矩阵

        for i = 1:length(PointLst)
            DistanceMat(i) = RouteDistance(PointLst(i), route, Param);
        end

        % 寻找距离矩阵中的最小值
        [Dis,index] = min(DistanceMat);
    */
    auto pointSize = pointLst->getOriginalPointListSize();
    arma::vec DistanceMat(pointSize, arma::fill::zeros);

    for (int i = 0; i < pointSize; ++i) {
        DistanceMat(i) = RouteDistance(pointLst->getOriginalPoints().at(i), route);
    }

    auto Dis = arma::min(DistanceMat);
    auto iDis = arma::index_min(DistanceMat);

    /**
     if Dis <= 1.0*Param.G0
        IsAssociated = 1;
        
        % 将当前点添加至原始点迹列表中
        route.OriginalPointLst = [route.OriginalPointLst,PointLst(index)];
        
        % 修改关联状态
        route.AssoState(end) = 1;
    end
    */
    if (Dis <= 1.0 * this->mparparam_->RMParam_.G0) {
        IsAssociated = true;
        route->OriginalPointList_->createAndAppendOriginalPoint(pointLst->getOriginalPoints().at(iDis));
        const double d2r = arma::datum::pi / 180.0;
        //std::cout << "point aerr 1258: "<<std::endl;// << pointLst->getOriginalPoints().at(iDis)->AErr.real() / d2r << "\n";
        route->AssoState_.back() = 1;
    }

    // route天然是指针操作，不用回写

    return IsAssociated;

}

bool MPARRuntime::RouteConfirm(RouteFusion *route)
{
    /**
        % 获取航迹质量
        %QualityIndex = Route.QualityIndex;
        IsConfirm = 0;
        % 获取临时航迹点数
        %PointNum = size(Route.OriginalPointLst,2);
        Dec = sum(Route.AssoState);
        if Dec >= Param.Temp2ConfirmThreshold %&& QualityIndex >= Param.Gmin
            IsConfirm = 1;
        end
     *
     */

    auto IsConfirm = false;
    auto Dec = route->AssoStatePartialSumToTail(); //arma::sum(route->AssoState_);
    if (Dec >= this->mparparam_->RMParam_.Temp2ConfirmThreshold) {
        IsConfirm = true;
    }

    return IsConfirm;

}

bool MPARRuntime::LostTrackDecision(RouteFusion *route)
{
    /**
        IsLost = 0;

        Dec = sum(Route.AssoState(end-Para.TempDeleteWindow+1:end));

        if Dec < Para.TempDeleteThreshold
            IsLost = 1;
        end 
     * 
    */
    auto IsLost = false;
    auto Dec = route->AssoStatePartialSumToTail(this->mparparam_->RMParam_.TempDeleteWindow);
    if (Dec < this->mparparam_->RMParam_.TempDeleteThreshold) {
        IsLost = true;
    }

    return IsLost;
}

void MPARRuntime::TrackFilterGen(RouteFusion *route, OriginalPoint *point)
{
    /*
    %TrackFilterGen     建立航迹跟踪滤波器，并更新相关状态
    % 输入参数：
    %   route       对应的临时航迹
    %   Point       最新的探测点迹
    %   RMParam     航迹管理相关参数
    % 输出参数：
    %   route       更新后的临时航迹

    % 取出原始点迹
    Origin = route.OriginalPointLst(end);
    Ogn = [Origin.r, Origin.RadarAz, Origin.RadarEl]'; % 雷达站球坐标系内表述的位置分量

    % 取出该点迹对应的距离和角度测量值
    CoordPt1 = [Point.r, Point.RadarAz, Point.RadarEl]';

    % 将其转换至雷达站直角坐标系内
    Coord1 = zeros(3,1);
    Coord1(1) = CoordPt1(1)*cos(CoordPt1(3))*cos(CoordPt1(2));
    Coord1(2) = CoordPt1(1)*sin(CoordPt1(3));
    Coord1(3) = CoordPt1(1)*cos(CoordPt1(3))*sin(CoordPt1(2));

    CoordOgn = zeros(3,1);
    CoordOgn(1) = Ogn(1)*cos(Ogn(3))*cos(Ogn(2));
    CoordOgn(2) = Ogn(1)*sin(Ogn(3));
    CoordOgn(3) = Ogn(1)*cos(Ogn(3))*sin(Ogn(2));

    */
    auto Origin = route->OriginalPointList_->getOriginalPointListBackOrNull();
    arma::vec3 Ogn = arma::vec3{Origin->r, Origin->RadarAz, Origin->RadarEl};

    arma::vec3 CoordPt1 = arma::vec3{point->r, point->RadarAz, point->RadarEl};

    arma::vec3 Coord1 = mpar::CoordTrans::RadarPolar2RadarCart(CoordPt1);
    arma::vec3 CoordOgn = mpar::CoordTrans::RadarPolar2RadarCart(Ogn);


    /*
    % 计算相应的速度分量，扩充至状态变量中
    % [注意]：这里直接除以调度周期，是否正确，最好是采用点迹的时间戳来表示
    DeltaTime = Point.Time - Origin.Time;
    Vel = (Coord1-CoordOgn)/DeltaTime; % RMParam.Period

    % 更新状态值
    M = [Coord1(1),Vel(1),Coord1(2),Vel(2),Coord1(3),Vel(3)]';
    route.Filter.M = M;

    % 协方差矩阵无需更改

    % 进一步更新其它状态值，扩充至两个点了
    route.OriginalPointLst = [route.OriginalPointLst,Point];

    FilterdPoint = [M(1);M(3);M(5)];

    */
    auto DeltaTime = point->Time - Origin->Time;
    arma::vec3 Vel = (Coord1 - CoordOgn) / DeltaTime;

    arma::vec M = {
        Coord1(0), Vel(0),
        Coord1(1), Vel(1),
        Coord1(2), Vel(2)
    };
    route->Filter_.M = M;

    route->OriginalPointList_->createAndAppendOriginalPoint(point);
    const double d2r = arma::datum::pi / 180.0;
    //std::cout << "point aerr 1383: "<<std::endl;// << point->AErr.real() / d2r << "\n";

    arma::vec3 FilterdPoint = {M(0), M(2), M(4)};

   /*

    % 补充航迹其它参数
    route.PredictCenter = FilterdPoint; % 预测目标位置[Xt,Yt,Zt]中心值
    route.TargetSpeed = norm([M(2),M(4),M(6)]); % 目标飞行速度大小
    route.VelocityDirection = atan2(M(6),M(2)); % 目标速度方向(实际上是在XOZ平面内的投影分量)
    route.FilterdPointLst = [route.FilterdPointLst,FilterdPoint];
    route.QualityIndex = 0.0;

    % 波束照射使用
    route.az = Point.az;
    route.el = Point.el;

    % 最后更新关联状态取值
    route.AssoState = [route.AssoState,1]; % 最后一位置为1，表示已经关联成功
    route.AssoState(1) = []; % 删除第一个状态，确保序列长度固定

    */
    route->PredictCenter_ = FilterdPoint;
    route->TargetSpeed_ = arma::norm(arma::vec{M(1), M(3), M(5)});
    route->VelocityDirection_ = std::atan2(M(5), M(1));
    route->FilteredPointLst_.push_back(FilterdPoint);
    route->trimRuntimeHistory(lavic_runtime_mpar_route_history_limit());
    route->QualityIndex_ = 0.0;

    route->az = point->az;
    route->el = point->el;

    route->AssoState_.push_back(1);
    route->AssoState_.pop_front();
    



}

double MPARRuntime::RouteQuality(RouteFusion *rf)
{
    /**
     % 取出目标跟踪滤波器相关状态
        STTFilter = Route.Filter;

        % 依据滤波协方差矩阵，计算航迹质量
        % [注意]：这里对航迹质量的计算进行了较大程度简化，实际中需要考虑多种因素
        QualityIndex = min(min(STTFilter.P));
     */
    auto& STTFilter = rf->Filter_;
    return arma::min(arma::min(STTFilter.P));
}

void MPARRuntime::RRPProcess(RouteFusion *route,
                             ScheduleEvent *event,
                             const arma::vec3 &TargetPos,
                             const arma::vec3 &TargetVel,
                             const double &TargetRCS)
{

    /**
     *

        BOLTZMANN = 1.38e-23; % 玻尔兹曼常数
        Thermal = 300.0; % 接收机温度，K
        eps = 1.0e-15;
        RRPParam = MPARParam.RRPParam; % 成像操作初始化参数
    *
    */
    auto BOLTZMANN = 1.38e-23;
    auto Thermal = 300.0;
    auto eps = 1.0e-15;

    auto& RRPParam = mparparam_->RRPParam_;

    /**
     *
     * % 取出天线阵面球坐标系内的波束指向
        BeamPos = [1.0,Event.BeamAzAngle,Event.BeamElAngle]';

    % 转换为球坐标系，便于后续执行测量解算操作
        TarPos = RadarCart2RadarPolar(TargetPos);
        TarAntPolar = RadarPolar2AntePolar(TarPos, MPARParam.AzCoverCenter, MPARParam.FrontInclineAngle);

    % 根据当前目标距离和推进时间，设置恰当的探测信号样式
        TxSig = WaveformSelection(TarPos(1),MPARParam.DwellTime);
        BW = TxSig.BW; % 调制带宽，Hz
        PW = TxSig.PW; % 脉冲宽度，s
     */
    auto BeamPos = arma::vec{1.0, event->BeamAzAngle_, event->BeamElAngle_};

    auto TarPos = mpar::CoordTrans::RadarCart2RadarPolar(TargetPos);
    auto TarAntPolar = mpar::CoordTrans::RadarPolar2AntePolar(TarPos,
                                                              mparparam_->AzCoverCenter,
                                                              mparparam_->FrontInclineAngle);

    //    auto TxSig = WaveformSelection(TarPos(0), mparparam->DwellTime);
    mparparam_->WaveformSelection();
    auto BW = mparparam_->TxSigPattern_->BW;
    auto PW = mparparam_->TxSigPattern_->PW;

    /**
        % 初始化雷达天线
        [SubBeamPattern, BeamShift, FitCoeff] = RadarAntennaInitialize(MPARParam.Antenna);
     */
    mparparam_->RadarAntennaInitialize();

    /**

        % 依据当前目标所在位置，以及波束指向，求取雷达增益值
        Gain = RadarGainCalculate(BeamPos(2),BeamPos(3),TarAntPolar(2),TarAntPolar(3),SubBeamPattern,BeamShift,FitCoeff,MPARParam.MaxGain,0);
    *
    */
        arma::vec3 Gain = RadarGainCalculate(BeamPos(1), BeamPos(2), TarAntPolar(1), TarAntPolar(2), mparparam_->MaxGain, 0);


    /**

    % 设置用于计算雷达回波功率值的参数
        EchoParam.TransPower = MPARParam.TransPower; % 发射功率，W
        EchoParam.Carrier = MPARParam.Carrier; % 载波频率，Hz
        EchoParam.Range = TarPos(1); % 当前时刻目标距离，m
        EchoParam.ObjectRCS = TargetRCS; % 目标的RCS取值，m^2
                     EchoParam.Gain = Gain; % [注意]：这里的增益值是一个三维的列向量(代表三通道增益值，而且有正负号！)，而不是一个值！
        EchoParam.RadarLoss = MPARParam.TransLoss + MPARParam.RecLoss + MPARParam.PropLoss; % 综合损耗值，dB
    *
    */
    this->RRPEchoParams_->TransPower = mparparam_->signalParam.TransPower;
    this->RRPEchoParams_->Carrier = mparparam_->signalParam.Carrier;
    this->RRPEchoParams_->Range = TarPos(0);
    this->RRPEchoParams_->ObjectRCS = TargetRCS;
    this->RRPEchoParams_->Gain = Gain;
    this->RRPEchoParams_->RadarLoss = mparparam_->signalParam.TransLoss
                                     + mparparam_->signalParam.RecLoss
                                     + mparparam_->signalParam.PropLoss;


    /**
     *
        % 计算目标三通道回波功率值
        % 注意：为了确定信号正负号，同时返回了三通道的接收增益取值(有正负号)
        [Power,~] = ReceiveEchoPowerCalculate(EchoParam);
     */
    arma::vec3 Power;
    arma::vec3 GainDummy;
    RadarEquations::ReceiveEchoPowerCalculate(this->RRPEchoParams_, Power, GainDummy);

    /**
     % 计算接收机热噪声功率
        NoisePower = BOLTZMANN*Thermal*2.0*BW*10^(0.1*MPARParam.NoiseFactor);

    % 计算信噪比
        SNR = 10.0*log10(Power(1)/NoisePower + eps);

    % 执行成像参数赋值操作
        nscat = RRPParam.Nscat;
        taup = PW;
        f0 = MPARParam.Carrier;
        b = RRPParam.BW; % [注意]:这里采用了宽带形式，不同于上面的信号带宽
        rrec = 200.0; % 距离接收窗宽度，m，这个值的选取非常重要
        WLen = RRPParam.WLen; % 空中平台真实长度值
        winid = 1; % 加窗处理类型

    % 这里考虑的是针对一维像干扰的情况，待后续添加
        Njam = 0;
        Tjam = 0;

        scat_range = RRPParam.ScatRange;
        scat_range = scat_range./(scat_range(end)-scat_range(1))*WLen;
        scat_rcs = RRPParam.ScatRCS; % 注意这里是相对幅度值
        scat_rcs = scat_rcs./sum(scat_rcs)*TargetRCS;
    *
    */
    auto NoisePower = BOLTZMANN * Thermal * 2.0 * BW * std::pow(10, 0.1 * mparparam_->signalParam.NoiseFactor);
    auto SNR = 10.0 * std::log10(Power(0) / NoisePower + eps);

    auto nscat = RRPParam.Nscat;
    auto taup = PW;
    auto f0 = mparparam_->signalParam.Carrier;
    auto b = RRPParam.BW;
    auto rrec = 200.0;
    auto WLen = RRPParam.WLen;
    auto winid = 1;
    auto Njam = 0;
    auto Tjam = 0;

    arma::vec scat_range = RRPParam.ScatRange;
    scat_range = scat_range / (scat_range(scat_range.size() - 1) - scat_range(0)) * WLen;

    arma::vec scat_rcs = RRPParam.ScatRCS;
    scat_rcs = scat_rcs / arma::sum(scat_rcs) * TargetRCS;

    /**
     *
     % 执行一维距离像提取处理
        [RRes,RRP,RRPTem] = StretchProcess(nscat,taup,f0,b,rrec,scat_range,scat_rcs,winid,SNR,Njam,Tjam);
     *
     */
    arma::vec RRes;
    arma::vec RRP;
    arma::vec RRPTem;
    StretchProcess(nscat, taup, f0, b, rrec, scat_range, scat_rcs, winid, SNR, Njam, Tjam, RRes, RRP, RRPTem);

    /**
        % 执行距离像特征提取操作
        ScaTh = RRPParam.ScatTh;
        RLenTh = RRPParam.RLenTh;
        [Nscatter,RLen] = RRPExtraction(RRP,RRPTem,ScaTh,RLenTh,rrec);

        % 依据上述特征，执行综合识别
        Coeff = RRPRecognition(Nscatter,RLen,RRP,RRPTem);

        % 最后完成距离像特性的存储
        HRRP = Route.RRP; % 注意它的结构定义
        HRRP.rres = RRes;
        HRRP.rrp = [RRP;RRPTem]; % 共两行
        HRRP.Nscatter = [HRRP.Nscatter,Nscatter]; % 记录所有提取的序列
        HRRP.Length = [HRRP.Length,RLen]; % 记录所有提取的序列
        HRRP.Tind = [HRRP.Tind,Event.TransmiteTime]; % 时间序列
        HRRP.Coeff = [HRRP.Coeff,Coeff]; % 关联概率矩阵

        % 完成航迹状态保存
        Route.RRP = HRRP;

        % 更新标志位，表明对应的成像结果已经更新了
        Route.RRPFlag = 1;
     * 
     */
    auto ScaTh = RRPParam.ScatTh;
    auto RLenTh = RRPParam.RLenTh;

    arma::vec2 Nscatter;
    arma::vec2 RLen;
    RRPExtraction(RRP, RRPTem, ScaTh, RLenTh, rrec, Nscatter, RLen);

    arma::vec4 Coeff;
    RRPRecognition(Nscatter, RLen, RRP, RRPTem, Coeff);

    auto& HRRP = route->RRP;

    HRRP.rres = RRes;
    HRRP.rrp = arma::join_vert(RRP, RRPTem);
    HRRP.Nscatter = arma::join_horiz(HRRP.Nscatter, Nscatter);
    HRRP.Length = arma::join_horiz(HRRP.Length, RLen);
    HRRP.Tind.push_back(event->TransmiteTime_);
    HRRP.Coeff = arma::join_horiz(HRRP.Coeff, Coeff);
    route->trimRuntimeHistory(lavic_runtime_mpar_route_history_limit());

    route->RRPFlag = 1;

}

void MPARRuntime::StretchProcess(const int nscat, const double taup,
                                 const double f0, const double b,
                                 const double rrec, const arma::vec &scat_range,
                                 const arma::vec &scat_rcs, const int winid,
                                 const double SNR, const int Njam,
                                 const double Tdelay, arma::vec &rres,
                                 arma::vec &rrp, arma::vec &rrpt) {


    /***
        c = 3.e8; % 电波传输速度
        trec = 2.0*rrec/c; % 距离接收窗对应的接收时间窗口，s
        n = round(2.0*trec*b); % 采样点数
        m = nextpow2(n);
        nfft = 2^m; % 执行FFT处理点数
        x = zeros(nscat,n); % 各散射点对应的原始回波
        y = zeros(1,n); % 经过STRETCH处理后的波形
        yt = zeros(1,n); % 经过STRETCH处理后的波形，这里的处理是为了提取一维距离像模板
        Rjam = 0.5*c*Tdelay; % 每次延时转发对应的距离
     * 
     */
    const auto c = 3.e8;
    const auto trec = 2.0 * rrec / c;
    const auto n = static_cast<int>(std::round(2.0 * trec * b));
    const auto m = static_cast<int>(std::pow(2, std::ceil(std::log2(n))));
    const auto nfft = static_cast<int>(std::pow(2, m));
    arma::cx_mat x(nscat, n, arma::fill::zeros);
    arma::cx_vec y(n, arma::fill::zeros);
    arma::cx_vec yt(n, arma::fill::zeros);
    const auto Rjam = 0.5 * c * Tdelay;

    /**
     * 
        if winid == 0
            win = ones(1,n);
            win = win';
        else
            if winid == 1
                % Hamming窗
                win = hamming(n);
            elseif winid == 2
                % Kaiser窗
                win = kaiser(n,pi);
            elseif winid == 3
                % 切比雪夫窗
                win = chebwin(n,60);
            else
                % 默认不进行加窗操作
                win = ones(n,1);
            end
        end
     * 
     */
    arma::vec win(n);
    if (winid == 0) {
        win.ones();
    } else {

        if (winid == 1) {
            win = sp::hamming(n);
        } else if (winid == 2) {
            win = sp::kaiser(n, arma::datum::pi);
        } else if (winid == 3) {
            //            win = arma::chebwin(n, 60);
            win = sp::hanning(n);
        } else {
            win.ones();
        }
    }

    /**
        deltar = c/2.0/b; % 距离分辨率，对于1GHz带宽信号，距离分辨率为0.15m
        max_rrec = deltar*nfft/2.0; % 最大接收窗长度(由FFT点数确定)
        maxr = max(max(scat_range)); % 多散射点中的最远距离，考虑了多个模板后需要着重考虑

        if rrec > max_rrec || maxr >= rrec
        disp('Error. Receive window is too large; or scatterers fall outside window');
        return;
        end

        t = linspace(0,taup,n); % 注意这里的时间选取！

        for k = 1:Njam+1
            for j = 1:nscat
                range = scat_range(k,j) + (k-1)*Rjam;
                psi1 = 4.0*pi*range*f0/c - 4.0*pi*b*range^2/c^2/taup;
                psi2 = (2*4.0*pi*b*range/c/taup)*t;
                x(j,:) = scat_rcs(k,j).*exp(1i*psi1 + 1i*psi2);
            end
            y = y + sum(x);
            
            if k == 1
                yt = y; % 生成对应的距离像模板
            end
        end
     * 
     * 
     */
    const auto deltar = c / 2.0 / b;
    const auto max_rrec = deltar * nfft / 2.0;
    const auto maxr = arma::max(arma::max(scat_range));

    if (rrec > max_rrec || maxr >= rrec) {
        return;
    }

    arma::vec t = arma::linspace(0, taup, n);

    for (int k = 0; k < Njam + 1; ++k) {
        for (int j = 0; j < nscat; ++j) {
            auto range = scat_range(k, j) + (k - 1) * Rjam;
            auto psi1 = 4.0 * arma::datum::pi * range * f0 / c - 4.0 * arma::datum::pi * b * range * range / c / c / taup;
            arma::vec psi2 = (2 * 4.0 * arma::datum::pi * b * range / c / taup) * t;
            arma::cx_vec xpnt{arma::vec(n).ones() * psi1, psi2};
            x.row(j) = scat_rcs(k, j) * arma::exp(xpnt);
        }
        y += arma::sum(x);
        if (k == 0) {
            yt = y;
        }
    }

    /**
        % 叠加接收机热噪声(给定信噪比)
        y = awgn(y,SNR);
        % yt = awgn(yt,SNR); % 距离像模板暂不考虑噪声的影响

        rres = linspace(-rrec/2, rrec/2,n); % 按照预设的距离接收窗，进行离散后的取值序列
        ywin = y.* win';
        yfft = fft(ywin,n)./n;
        rrp = fftshift(abs(yfft)); % 生成最终的一维距离像

        ytwin = yt.* win';
        ytfft = fft(ytwin,n)./n;
        rrpt = fftshift(abs(ytfft)); % 生成最终的一维距离像
     * 
     */
    y = Utilities::awgn(y, SNR);

    rres = arma::linspace(-rrec / 2, rrec / 2, n);
    arma::cx_vec ywin = y % win.t();
    arma::cx_vec yfft = arma::fft(ywin, n) / n;

    rrp = Utilities::fftshift(arma::vec(arma::abs(yfft)));

    arma::cx_vec ytwin = yt % win.t();
    arma::cx_vec ytfft = arma::fft(ytwin, n) / n;
    rrpt = Utilities::fftshift(arma::vec(arma::abs(ytfft)));

}

void MPARRuntime::RRPExtraction(const arma::vec &rrp,
                                const arma::vec &rrpt,
                                const double ScaTh,
                                const double RLenTh,
                                const double rrec,
                                arma::vec2& Nscatter,
                                arma::vec2& RLen)
{
    /**

        Nscatter = zeros(2,1); % 分别为真实的散射点个数、距离像模板散射点个数
        RLen = zeros(2,1); % 分别为真实的距离像长度、距离像模板的长度

        % 对原始序列执行归一化操作
        RRPn = RRP./max(RRP);
        RRPTemn = RRPTem./max(RRPTem);

        % 首先对真实距离像进行操作
        ind = find(RRPn >= RLenTh);
        RLen(1) = (max(ind)-min(ind))/length(RRP)*Rwid;

        ind = find(RRPn >= ScaTh);
        Nscatter(1) = length(ind);

        % 接下来针对距离像模板进行操作
        ind = find(RRPTemn >= RLenTh);
        RLen(2) = (max(ind)-min(ind))/length(RRP)*Rwid;

        ind = find(RRPTemn >= ScaTh);
        Nscatter(2) = length(ind);
     */

    Nscatter.zeros();
    RLen.zeros();

    arma::vec RRPn = rrp / arma::max(rrp);
    arma::vec RRPTemn = rrpt / arma::max(rrpt);

    arma::uvec ind = arma::find(RRPn >= RLenTh);
    RLen(0) = (arma::max(ind) - arma::min(ind)) / rrp.size() * RLenTh;

    ind = arma::find(RRPn >= ScaTh);
    Nscatter(0) = ind.size();

    ind = arma::find(RRPTemn >= RLenTh);
    RLen(1) = (arma::max(ind) - arma::min(ind)) / rrpt.size() * RLenTh;

    ind = arma::find(RRPTemn >= ScaTh);
    Nscatter(1) = ind.size();

}

void MPARRuntime::RRPRecognition(const arma::vec2 &Nscatter,
                                 const arma::vec2 &RLen,
                                 const arma::vec &rrp,
                                 const arma::vec &rrpt,
                                 arma::vec4 &Coeff)
{
    /**
        Coeff = zeros(4,1);

        % 首先提取散射点个数特征
        ratio = abs(Nscatter(1) - Nscatter(2))/Nscatter(2);
        Coeff(1) = 1.0 - Saturate(ratio,0.2);

        % 接下来提取径向长度特征
        ratio = abs(RLen(1) - RLen(2))/RLen(2);
        Coeff(2) = 1.0 - Saturate(ratio,0.2);

        % 计算两个序列的匹配程度
        % 针对距离像模板，提取出相应的特征
        RRPtn = RRPTem./max(RRPTem);

        % 找到对应的距离像峰值点
        [~,indm] = max(RRPtn);
        ind = find(RRPtn >= 0.1);

        % 挑选出对应的距离范围，作为对应的距离像选择依据
        RRPtga = RRPTem(ind(1):ind(end));
        inds = indm - ind(1); % 起始序号
        inde = ind(end) - indm; % 结束序号

        % 依照距离像模板，提取真实距离像中对应的接收窗序列
        % [~,indm] = max(RRP);
        % 直接按照相同的距离进行截取
        ind = indm-inds:indm+inde;
        RRPga = RRP(ind);

        % 已经完整地找出两个序列，计算对应的相似度系数
        relv = corrcoef(RRPga,RRPtga); % 注意这是矩阵形式
        Coeff(3) = relv(1,2);

        % 最后进行统计平均操作
        % 这里的权重系数可以根据实际需要修改，仅给出示例
        Coeff(4) = 0.15*Coeff(1) + 0.25*Coeff(2) + 0.6*Coeff(3);
     */

    Coeff.zeros();

    auto ratio = std::abs(Nscatter(0) - Nscatter(1)) / Nscatter(1);
    Coeff(0) = 1.0 - Utilities::Saturate(ratio, 0.2);

    ratio = std::abs(RLen(0) - RLen(1)) / RLen(1);
    Coeff(1) = 1.0 - Utilities::Saturate(ratio, 0.2);

    arma::vec RRPtn = rrpt / arma::max(rrpt);
    auto indm = arma::index_max(RRPtn);
    arma::uvec ind = arma::find(RRPtn >= 0.1);

    arma::vec RRPtga = rrpt(arma::span(ind(0), ind(ind.size() - 1)));
    auto inds = indm - ind(0);
    auto inde = ind(ind.size() - 1) - indm;

    arma::vec RRPga = rrp(arma::span(indm - inds, indm + inde));

    arma::mat relv = arma::cor(RRPga, RRPtga);
    Coeff(2) = relv(0, 1);

    Coeff(3) = 0.15 * Coeff(0) + 0.25 * Coeff(1) + 0.6 * Coeff(2);
}

void MPARRuntime::MTDProcess(RouteFusion *route,
                             ScheduleEvent *event,
                             const arma::vec3 &TargetPos,
                             const arma::vec3 &TargetVel,
                             const double &TargetRCS)
{
    /**
     *
     *BOLTZMANN = 1.38e-23; % 玻尔兹曼常数
     *Thermal = 300.0; % 接收机温度，K
     *eps = 1.0e-15;
     *RRPParam = MPARParam.RRPParam; % 成像操作初始化参数
     **
     **/

    auto C = 300000000.0; // arma::datum::c_0
    auto BOLTZMANN = 1.38e-23;
    auto Thermal = 300.0;
    auto eps = 1.0e-15;

    /**
        % 取出天线阵面球坐标系内的波束指向
        BeamPos = [1.0,Event.BeamAzAngle,Event.BeamElAngle]';

        % 转换为球坐标系，便于后续执行测量解算操作
        TarPos = RadarCart2RadarPolar(TargetPos);
        TarAntPolar = RadarPolar2AntePolar(TarPos, MPARParam.AzCoverCenter, MPARParam.FrontInclineAngle);

        % 根据当前目标距离和推进时间，设置恰当的探测信号样式
        TxSig = WaveformSelection(Event.EventType,TarPos(1),MPARParam.DwellTime);
        BW = TxSig.BW; % 调制带宽，Hz
        PW = TxSig.PW; % 脉冲宽度，s
        PRT = TxSig.PRT; % 脉冲重复周期，s
        Np = TxSig.Np; % 相参子脉冲数目
        Ru = 0.5*C*PRT; % 该重复频率对应的不模糊距离
        PRF = 1.0/PRT; % 脉冲重频频率，Hz

        %*********************************
        % 1. 计算信噪比
        %*********************************
        % 初始化雷达天线
        [SubBeamPattern, BeamShift, FitCoeff] = RadarAntennaInitialize(MPARParam.Antenna);

        % 依据当前目标所在位置，以及波束指向，求取雷达增益值
        Gain = RadarGainCalculate(BeamPos(2),BeamPos(3),TarAntPolar(2),TarAntPolar(3),SubBeamPattern,BeamShift,FitCoeff,MPARParam.MaxGain,0);

     * 
     */
    auto BeamPos = arma::vec{1.0, event->BeamAzAngle_, event->BeamElAngle_};

    auto TarPos = mpar::CoordTrans::RadarCart2RadarPolar(TargetPos);
    auto TarAntPolar = mpar::CoordTrans::RadarPolar2AntePolar(TarPos,
                                                              mparparam_->AzCoverCenter,
                                                              mparparam_->FrontInclineAngle);

    mparparam_->WaveformSelection();

    auto BW = mparparam_->TxSigPattern_->BW;
    auto PW = mparparam_->TxSigPattern_->PW;
    auto PRT = mparparam_->TxSigPattern_->PRT;
    auto Np = mparparam_->TxSigPattern_->Np;
    auto Ru = 0.5 * C * PRT;
    auto PRF = 1.0 / PRT;

    mparparam_->RadarAntennaInitialize();

    arma::vec3 Gain = RadarGainCalculate(BeamPos(1), BeamPos(2), TarAntPolar(1), TarAntPolar(2), mparparam_->MaxGain, 0);

    /**
        % 设置用于计算雷达回波功率值的参数
        EchoParam.TransPower = MPARParam.TransPower; % 发射功率，W
        EchoParam.Carrier = MPARParam.Carrier; % 载波频率，Hz
        EchoParam.Range = TarPos(1); % 当前时刻目标距离，m
        EchoParam.ObjectRCS = TargetRCS; % 目标的RCS取值，m^2
        EchoParam.Gain = Gain; % [注意]：这里的增益值是一个三维的列向量(代表三通道增益值，而且有正负号！)，而不是一个值！
        EchoParam.RadarLoss = MPARParam.TransLoss + MPARParam.RecLoss + MPARParam.PropLoss; % 综合损耗值，dB

        % 计算目标三通道回波功率值
        % 注意：为了确定信号正负号，同时返回了三通道的接收增益取值(有正负号)
        [Power,~] = ReceiveEchoPowerCalculate(EchoParam);

        % 计算接收机热噪声功率
        NoisePower = BOLTZMANN*Thermal*2.0*BW*10^(0.1*MPARParam.NoiseFactor);

        % 计算信噪比
        SNR = 10.0*log10(Power(1)/NoisePower + eps);

        %*********************************
        % 2. 执行MTD处理参数赋值操作
        %*********************************
        lambda = C/MPARParam.Carrier; % 雷达工作波长

        Kfm = BW/PW; % LFM信号的调频斜率
        Rmin = 0.0; % 不再设置距离接收选择窗
        Rmax = Ru;
        Rwid = Rmax - Rmin; % 接收窗宽度，m
        Twid = 2*Rwid/C; % 用时间表示的接收窗，s
        fs = 4.0*BW;
        Ts = 1.0/fs;
        Npw = round(PW*fs); % 脉宽内的采样点数
        Nwid = ceil(Twid/Ts); % 整个接收窗中对应的采样点数

        % 计算该目标对应的Doppler频移值
        rdot = dot(TargetPos,TargetVel)/norm(TargetPos);
        fd = -2*rdot/lambda;

     * 
     */
    this->RRPEchoParams_->TransPower = mparparam_->signalParam.TransPower;
    this->RRPEchoParams_->Carrier = mparparam_->signalParam.Carrier;
    this->RRPEchoParams_->Range = TarPos(0);
    this->RRPEchoParams_->ObjectRCS = TargetRCS;
    this->RRPEchoParams_->Gain = Gain;
    this->RRPEchoParams_->RadarLoss = mparparam_->signalParam.TransLoss
                                     + mparparam_->signalParam.RecLoss
                                     + mparparam_->signalParam.PropLoss;

    arma::vec3 Power;
    arma::vec3 GainDummy;
    RadarEquations::ReceiveEchoPowerCalculate(this->RRPEchoParams_, Power, GainDummy);

    auto NoisePower = BOLTZMANN * Thermal * 2.0 * BW * std::pow(10, 0.1 * mparparam_->signalParam.NoiseFactor);

    auto SNR = 10.0 * std::log10(Power(0) / NoisePower + eps);

    auto lambda = C / mparparam_->signalParam.Carrier;
    auto Kfm = BW / PW;
    auto Rmin = 0.0;
    auto Rmax = Ru;
    auto Rwid = Rmax - Rmin;
    auto Twid = 2 * Rwid / C;
    auto fs = 4.0 * BW;
    auto Ts = 1.0 / fs;
    auto Npw = static_cast<int>(PW * fs);
    auto Nwid = static_cast<int>(std::ceil(Twid / Ts));

    auto rdot = arma::dot(TargetPos, TargetVel) / arma::norm(TargetPos);
    auto fd = -2 * rdot / lambda;

    /**
        % 接收时间序列(单个脉冲重复周期内的)
        t0 = linspace(2*Rmin/C,2*Rmax/C,Nwid); % 基准时间序列

        % 求解不模糊距离
        Rt = mod(TarPos(1),Ru);
        M = length(Rt); % 预设了多个目标的情形
        Srti = zeros(M,Nwid) + 1i*zeros(M,Nwid);
        Srt = zeros(Np,Nwid) + 1i*zeros(Np,Nwid);
        Srpc = zeros(Np,Nwid) + 1i*zeros(Np,Nwid);

        % 整个脉冲宽度所对应的采样点数
        Nfft = Nwid + Npw - 1;
        % 基准时间序列
        tref = linspace(-PW/2,PW/2,Npw); 
        St = exp(1i*pi*Kfm*tref.^2); % 发射信号本地复制（样本）
        Sw = fft(St,Nfft);

        % 开始生成雷达回波序列
        for n = 1:Np
            % 得到时间序列
            t = t0 + (n-1)*PRT;
            
            % 按照单个散射点逐一生成
            for j = 1:M
                % 注意这里的多普勒效应，它是后续进行处理的关键！
                Phi = 2*pi*fd(j)*(t-2*Rt(j)/C);
                Srti(j,:) = TargetRCS(j)*exp(1i*Phi).*exp(1i*pi*Kfm*(t0-2*Rt(j)/C).^2).*(abs(t0-2*Rt(j)/C)<PW/2);
            end
            
            % 对各个散射点进行叠加处理
            Srt(n,:) = Srti;
            
            % 叠加接收机热噪声
            Srt(n,:) = awgn(Srt(n,:),SNR);
            
            % 执行脉冲压缩处理
            Srw = fft(Srt(n,:),Nfft);  
            Sot = ifft(Srw.*conj(Sw));
            Sot = circshift(Sot,[0, Npw/2]);
            
            Srpc(n,:) = Sot(1:Nwid);
        end 
     * 
     */
    arma::vec t0 = arma::linspace(2 * Rmin / C,
                                  2 * Rmax / C,
                                  Nwid);

    auto Rt = fmod(TarPos(0), Ru);
    auto M = 1; //Rt.size();
    arma::cx_mat Srti(M, Nwid, arma::fill::zeros);
    arma::cx_mat Srt(Np, Nwid, arma::fill::zeros);
    arma::cx_mat Srpc(Np, Nwid, arma::fill::zeros);

    auto Nfft = Nwid + Npw - 1;

    arma::vec tref = arma::linspace(-PW / 2, PW / 2, Npw);
    arma::cx_vec St = arma::exp(arma::cx_double(0, arma::datum::pi) * Kfm * arma::pow(tref, 2));
    arma::cx_vec Sw = arma::fft(St, Nfft);

    for (int n = 0; n < Np; ++n) {
        arma::vec t = t0 + n * PRT;

        for (int j = 0; j < M; ++j) {
            const auto Rtc = Rt / C;
            arma::vec Phi = 2 * arma::datum::pi * fd * (t - 2 * Rtc);
            arma::cx_vec xpnt = arma::cx_vec(arma::vec(Nwid).zeros(), Phi);
            arma::cx_vec tsrti = TargetRCS * arma::exp(xpnt) % arma::exp(arma::cx_double(0, arma::datum::pi) * Kfm * arma::pow(t0 - 2 * Rtc, 2)) % (arma::abs(t0 - 2 * Rtc) < PW / 2);
            Srti.row(j) = tsrti.t();
        }

        Srt.row(n) = arma::sum(Srti, 0);
        Srt.row(n) = Utilities::awgn(arma::cx_rowvec(Srt.row(n)), SNR);

        arma::cx_vec Srw = arma::fft(Srt.row(n).t(), Nfft);
        arma::cx_vec Sot = arma::ifft(Srw % arma::conj(Sw));
        //                   dim=0, dim=1
        //                   shft=0,shft=Npw/2
        // Sot = circshift(Sot,[0, Npw/2]); // in Matlab
        // but Sot is a vector, Npw / 2 should be row dimension
        Sot = arma::shift(Sot, Npw / 2);

        Srpc.row(n) = Sot(arma::span(0, Nwid - 1)).t();
    }


    /**
        % 执行Doppler处理
        % 注意这里的处理方法(按列进行选择，即同一个距离分辨单元)
        for n = 1:Nwid
            Srpc(:,n) = fftshift(abs(fft(Srpc(:,n))));
        end

        % 直接通过最大值判决，提取该目标对应的Doppler频移值
        Srpc = Srpc./max(max(Srpc));
        % Srpc = 20.0*log10(Srpc + eps);

        [~,Ind] = max(Srpc(:));
        [Irow, ~] = ind2sub(size(Srpc),Ind);
        Route.RadicalSpeed = -0.5*lambda*Irow*PRF/Np;

        % 保存对应的R-D图，以便进行后续显示
        RDMap = Route.RDMap;
        RDMap.rres = linspace(Rmin,Rmax,Nwid); % 单位为m
        DCell = linspace(-PRF/2,PRF/2,Np); % 单位为Hz，仅有正频率分量
        RDMap.fres = -lambda*DCell/2; % 单位为m/s
        RDMap.RDData = Srpc;

        % 更新标志位，表明对应的成像结果已经更新了
        Route.MTDFlag = 1;
     * 
     */
    for (int n = 0; n < Nwid; ++n) {
        arma::vec toShift = arma::abs(arma::fft(Srpc.col(n)));
        Srpc.col(n) = arma::cx_vec{Utilities::fftshift(toShift), arma::vec(Np).zeros()};
    }

    Srpc = Srpc / arma::max(arma::max(Srpc));

    arma::urowvec Ind = arma::index_max(Srpc);
    auto Irow = Ind(0);
    route->RadicalSpeed_ = -0.5 * lambda * Irow * PRF / Np;

    auto RDMap = route->RDMap;
    RDMap.rres = arma::linspace(Rmin, Rmax, Nwid);
    auto DCell = arma::linspace(-PRF / 2, PRF / 2, Np);
    RDMap.fres = -lambda * DCell / 2;
    RDMap.RDData = Srpc;

    route->MTDFlag = 1;
}

void MPARRuntime::CFARDecision(const arma::uvec &Dec, bool &IsDetect,
                               QVector<int> &CFARInd) {

    /**
        IsDetect = 0;
        CFARInd = [];

        % 采用简便算法来执行CFAR检测判决，即快速找出Dec中非0数据段，然后执行聚心操作
        NZind = find(Dec > 0); % 找到判决序列中所有非零数据

        if ~isempty(NZind) && length(NZind) > 2
            % 执行逐元素相减操作
            Sub = NZind(2:end) - NZind(1:end-1);
            % 找到其中大于1的元素，意味着存在多个数据段
            SubInd = find(Sub > 1);
            
            % 接下来依据SubInd，执行分段操作
            DecArray = [];
            if ~isempty(SubInd)
                % 大于1的元素不为零，意味着存在多个报告检测判决的数据段，产生了多个目标
                for n = 1:length(SubInd)
                    if n == 1
                        DecArray{n} = NZind(1:SubInd(n));
                    else
                        DecArray{n} = NZind(SubInd(n-1)+1:SubInd(n));
                    end
                end
                DecArray{n+1} = NZind(SubInd(end)+1:end);
            else
                % 不存在大于1的元素，意味着整个检测判决为1段，直接记录即可
                DecArray{1} = NZind;
            end
            
            % 已经完整地取出数据段，进行聚心操作
            for n = 1:length(DecArray)
                CFARInd(n) = round(mean(DecArray{n}));
            end
            
            % 已经成功地完成判决
            IsDetect = 1;
        end
    * 
    */
    IsDetect = false;
    CFARInd.clear();

    arma::uvec NZind = arma::find(Dec > 0);

    if (!NZind.is_empty() && NZind.size() > 2) {
        arma::uvec Sub = NZind(arma::span(1, NZind.size() - 1)) - NZind(arma::span(0, NZind.size() - 2));
        arma::uvec SubInd = arma::find(Sub > 1);

        QMap<int, arma::uvec> DecArray;
//        std::vector<arma::uvec> DecArray;
        if (!SubInd.is_empty()) {
            for (int n = 0; n < SubInd.size(); ++n) {
                if (n == 0) {
                    // DecArray.push_back(NZind(arma::span(0, SubInd(n))));
                    DecArray.insert(n, NZind(arma::span(0, SubInd(n))));
                } else {
                    // DecArray.push_back(NZind(arma::span(SubInd(n - 1) + 1, SubInd(n))));
                    DecArray.insert(n, NZind(arma::span(SubInd(n - 1) + 1, SubInd(n))));
                }
            }
            // DecArray.push_back(NZind(arma::span(SubInd(SubInd.size() - 1) + 1, NZind.size())));
            DecArray.insert(SubInd.size(), NZind(arma::span(SubInd(SubInd.size() - 1) + 1, NZind.size() - 1)));
        } else {
            // DecArray.push_back(NZind);
            DecArray.insert(0, NZind);
        }

        for (int n = 0; n < DecArray.size(); ++n) {
            CFARInd.push_back(std::round(arma::mean(DecArray[n])));
        }

        IsDetect = true;
    }

}

void MPARRuntime::CFARDetector(const arma::vec &x, const int CFARType, const int RadarState,
                               arma::uvec &y, arma::vec &Th) {

    /**
    % 输入信号长度，CFAR判决结果、动态门限长度相同
        N = length(x);
        y = zeros(1,N);
        Th = zeros(1,N);

        switch RadarState
            case  0   % 搜索任务
                K = 4; % 为避免主瓣的影响，在被测点两侧隔 K 个点作CFAR
                ConsultNumber = 32; % 即为 nCFARRefLength  已固定
                Kt = 4.0; % 为快门限系数
            case  1   %跟踪、确认任务
                K = 3;
                ConsultNumber = 128;
                Kt = 7;
            case 2
                K = 3;
                ConsultNumber = 64;
                Kt = 5;
            case 3
                K = 4; % 为避免主瓣的影响，在被测点两侧隔 K 个点作CFAR
                ConsultNumber = 128; % 即为 nCFARRefLength  已固定
                Kt = 9; % 为快门限系数
        end
    * 
    */
    auto N = x.size();
    y.zeros();
    Th.zeros();

    int K = 0;
    int ConsultNumber = 0;
    double Kt = 0;

    switch (RadarState) {
        case 0:
            K = 4;
            ConsultNumber = 32;
            Kt = 4.0;
            break;
        case 1:
            K = 3;
            ConsultNumber = 128;
            Kt = 7;
            break;
        case 2:
            K = 3;
            ConsultNumber = 64;
            Kt = 5;
            break;
        case 3:
            K = 4;
            ConsultNumber = 128;
            Kt = 9;
            break;
    }

    /**
             switch CFARType
                case  0
                    for n = 1:N
                        if  n < ConsultNumber+K+1
                            yp = x(n+K:n+K+ConsultNumber-1);
                            Tkh = Kt*mean(yp); % 判决门限
                            Th(n) = Tkh;
                            if x(n) >= Tkh
                                y(n) = 1;
                            end
                        elseif  n > N-K-ConsultNumber+1
                            yp = x(n-K-ConsultNumber:n-K-1);
                            Tkh = Kt*mean(yp); % 判决门限
                            Th(n) = Tkh;
                            if  x(n)>=Tkh
                                y(n) = 1;
                            end
                        else
                            xp1 = x(n+K:n+K+ConsultNumber-1);
                            xp2 = x(n-K-ConsultNumber:n-K-1);
                            Tkh = Kt*(mean(xp1)+mean(xp2))/2.0; % 单元平均
                            Th(n) = Tkh;
                            if  x(n)>=Tkh
                                y(n) = 1;
                            end
                        end
                    end
                case 1
                    for n = 1:N
                        if  (n < ConsultNumber+K+1) && (2*(ConsultNumber+K+1)<N)
                            yp = x(n+K:n+K+ConsultNumber-1);
                            Tkh = Kt*mean(yp);
                            Th(n) = Tkh;
                            if x(n) >= Tkh
                                y(n) = 1;
                            end
                        elseif  n > N-K-ConsultNumber+1
                            yp = x(n-K-ConsultNumber:N-K-1);
                            Tkh = Kt*mean(yp);
                            Th(n) = Tkh;
                            if  x(n) >= Tkh
                                y(n) = 1;
                            end
                        else
                            xp1 = x(n+K:n+K+ConsultNumber-1);
                            xp2 = x(n-K-ConsultNumber:n-K-1);
                            Tkh = Kt*max(mean(xp1),mean(xp2));
                            if  x(n) >= Tkh
                                y(n) = 1;
                            end
                        end
                    end    
                case 2
                    for n = 1:N
                        if  n < ConsultNumber+K+1
                            yp = x(n+K:n+K+ConsultNumber-1);
                            Tkh = Kt*mean(yp);
                            Th(n) = Tkh;
                            if x(n) >= Tkh
                                y(n) = 1;
                            end
                        elseif  n>N-K-ConsultNumber+1
                            yp=x(((n-K-ConsultNumber):(N-K-1)));
                            Tkh=Kt*mean(yp);
                            Th(n) = Tkh;
                            if  x(n) >= Tkh
                                y(n) = 1;
                            end
                        else
                            xp1 = x(n+K:n+K+ConsultNumber-1);
                            xp2 = x(n-K-ConsultNumber:n-K-1);
                            Tkh = Kt*min(mean(xp1),mean(xp2));
                            Th(n) = Tkh;
                            if  x(n) >= Tkh
                                y(n) = 1;
                            end
                        end
                    end
            end
     * 
     */
    switch (CFARType) {
        case 0:
            for (int n = 0; n < N; ++n) {
                if (n < ConsultNumber + K) {
                    arma::vec yp = x(arma::span(n + K, n + K + ConsultNumber - 1));
                    double Tkh = Kt * arma::mean(yp);
                    Th(n) = Tkh;
                    if (x(n) >= Tkh) {
                        y(n) = 1;
                    }
                } else if (n > N - K - ConsultNumber) {
                    arma::vec yp = x(arma::span(n - K - ConsultNumber, n - K - 1));
                    double Tkh = Kt * arma::mean(yp);
                    Th(n) = Tkh;
                    if (x(n) >= Tkh) {
                        y(n) = 1;
                    }
                } else {
                    arma::vec xp1 = x(arma::span(n + K, n + K + ConsultNumber - 1));
                    arma::vec xp2 = x(arma::span(n - K - ConsultNumber, n - K - 1));
                    double Tkh = Kt * (arma::mean(xp1) + arma::mean(xp2)) / 2.0;
                    Th(n) = Tkh;
                    double xn = x(n);
                    if (x(n) >= Tkh) {
                        y(n) = 1;
                    }
                }
            }
            break;
        case 1:
            for (int n = 0; n < N; ++n) {
                if ((n < ConsultNumber + K + 1) && (2 * (ConsultNumber + K + 1) < N)) {
                    arma::vec yp = x(arma::span(n + K, n + K + ConsultNumber - 1));
                    double Tkh = Kt * arma::mean(yp);
                    Th(n) = Tkh;
                    if (x(n) >= Tkh) {
                        y(n) = 1;
                    }
                } else if (n > N - K - ConsultNumber + 1) {
                    arma::vec yp = x(arma::span(n - K - ConsultNumber, N - K - 1));
                    double Tkh = Kt * arma::mean(yp);
                    Th(n) = Tkh;
                    if (x(n) >= Tkh) {
                        y(n) = 1;
                    }
                } else {
                    arma::vec xp1 = x(arma::span(n + K, n + K + ConsultNumber - 1));
                    arma::vec xp2 = x(arma::span(n - K - ConsultNumber, n - K - 1));
                    double Tkh = Kt * std::max(arma::mean(xp1), arma::mean(xp2));
                    if (x(n) >= Tkh) {
                        y(n) = 1;
                    }
                }
            }
            break;
        case 2:
            for (int n = 0; n < N; ++n) {
                if (n < ConsultNumber + K + 1) {
                    arma::vec yp = x(arma::span(n + K, n + K + ConsultNumber - 1));
                    double Tkh = Kt * arma::mean(yp);
                    Th(n) = Tkh;
                    if (x(n) >= Tkh) {
                        y(n) = 1;
                    }
                } else if (n > N - K - ConsultNumber + 1) {
                    arma::vec yp = x(arma::span(n - K - ConsultNumber, N - K - 1));
                    double Tkh = Kt * arma::mean(yp);
                    Th(n) = Tkh;
                    if (x(n) >= Tkh) {
                        y(n) = 1;
                    }
                } else {
                    arma::vec xp1 = x(arma::span(n + K, n + K + ConsultNumber - 1));
                    arma::vec xp2 = x(arma::span(n - K - ConsultNumber, n - K - 1));
                    double Tkh = Kt * std::min(arma::mean(xp1), arma::mean(xp2));
                    Th(n) = Tkh;
                    if (x(n) >= Tkh) {
                        y(n) = 1;
                    }
                }
            }
            break;
    }






}

void MPARRuntime::RadarAntennaInitialize() {
    this->mparparam_->RadarAntennaInitialize();
}

void MPARRuntime::RadarAngleDiffSlope(const double BeamAz,
                                      const double BeamEl,
                                      const double MaxGain,
                                      arma::vec2& AngleDiff)
{
    /**
        AngleDiff = zeros(2,1);
        d2r = pi/180.0;

        % 设置的角度偏角
        Delta = 0.5*d2r;

        % 转换至波束指向方位系内
        % Orient = AntePolar2Orient(BeamAz,BeamEl);

        % 求解方位斜差率
        AzGain1 = RadarGainCalculate(BeamAz,BeamEl,Delta,0,SubBeamPattern,BeamShift,FitCoeff,MaxGain,1);
        AzGain2 = RadarGainCalculate(BeamAz,BeamEl,-Delta,0,SubBeamPattern,BeamShift,FitCoeff,MaxGain,1);
        AngleDiff(1) = (AzGain1(2)-AzGain2(2))/Delta/2.0;

        % 求解俯仰斜差率
        ElGain1 = RadarGainCalculate(BeamAz,BeamEl,0,Delta,SubBeamPattern,BeamShift,FitCoeff,MaxGain,1);
        ElGain2 = RadarGainCalculate(BeamAz,BeamEl,0,-Delta,SubBeamPattern,BeamShift,FitCoeff,MaxGain,1);
        AngleDiff(2) = (ElGain1(3)-ElGain2(3))/Delta/2.0;

        % 求解最大和增益值(dB形式)
        SumGain = RadarGainCalculate(BeamAz,BeamEl,BeamAz,BeamEl,SubBeamPattern,BeamShift,FitCoeff,MaxGain,0);

        AngleDiff = AngleDiff./SumGain(1);
     */

    auto d2r = this->mparparam_->SimEnv.d2r;

    auto Delta = 0.5 * d2r;

    auto AzGain1 = RadarGainCalculate(BeamAz, BeamEl, Delta, 0, MaxGain, 1);
    auto AzGain2 = RadarGainCalculate(BeamAz, BeamEl, -Delta, 0, MaxGain, 1);
    AngleDiff(0) = (AzGain1(1) - AzGain2(1)) / Delta / 2.0;

    auto ElGain1 = RadarGainCalculate(BeamAz, BeamEl, 0, Delta, MaxGain, 1);
    auto ElGain2 = RadarGainCalculate(BeamAz, BeamEl, 0, -Delta, MaxGain, 1);
    AngleDiff(1) = (ElGain1(2) - ElGain2(2)) / Delta / 2.0;

    auto SumGain = RadarGainCalculate(BeamAz, BeamEl, BeamAz, BeamEl, MaxGain, 0);

    AngleDiff = AngleDiff / SumGain(0);
}

arma::vec3 MPARRuntime::RadarGainCalculate(
    double BeamAz, double BeamEl, double TargetAz,
    double TargetEl, const double MaxGain,
    const int nFlag) {

    /**

        Gain = zeros(3,1);
        d2r = pi/180.0;

        % 限定波束俯仰角的范围，以出现解算异常值
        BeamEl = Saturate(BeamEl, 80.0*d2r);
        TargetEl = Saturate(TargetEl, 80.0*d2r);

        % 求取偏差角
        dSumShiftAlpha = BeamShift.SHIFTERSUM;
        dSumShiftBeta = BeamShift.SHIFTERSUM / (cos(BeamEl) / sqrt(cos(BeamAz)*cos(BeamAz) + cos(BeamEl)*cos(BeamEl)*sin(BeamAz)*sin(BeamAz)));
        dDiffShiftAlpha = BeamShift.SHIFTERCHA;
        dDiffShiftBeta = BeamShift.SHIFTERCHA / (cos(BeamEl) / sqrt(cos(BeamAz)*cos(BeamAz) + cos(BeamEl)*cos(BeamEl)*sin(BeamAz)*sin(BeamAz)));

        % 将天线阵面球坐标系下的目标位置转换到指向方位坐标下
        TarPos = zeros(2,1);
        if nFlag == 0
            % 采用修正后的坐标转换程序
            TarPos = AntePolar2Orient(BeamAz,BeamEl,TargetAz,TargetEl);
        elseif nFlag == 1
            TarPos(1) = TargetAz;
            TarPos(2) = TargetEl;
        end

        % 将阵面球坐标系下的波束中心位置转换到阵面方位坐标下
        BeamPos = AntePolar2Orient_G(BeamAz, BeamEl);
    */
    auto Gain = arma::vec3();
    auto d2r = arma::datum::pi / 180.0;

    BeamEl = Utilities::Saturate(BeamEl, 80.0 * d2r);
    TargetEl = Utilities::Saturate(TargetEl, 80.0 * d2r);

    auto RadarAntennaData = this->mparparam_->getRadarAntennaData();

    auto dSumShiftAlpha = RadarAntennaData->BeamShift_->SHIFTERSUM;
    auto dSumShiftBeta = RadarAntennaData->BeamShift_->SHIFTERSUM / (cos(BeamEl) / sqrt(cos(BeamAz) * cos(BeamAz) + cos(BeamEl) * cos(BeamEl) * sin(BeamAz) * sin(BeamAz)));

    auto dDiffShiftAlpha = RadarAntennaData->BeamShift_->SHIFTERCHA;
    auto dDiffShiftBeta = RadarAntennaData->BeamShift_->SHIFTERCHA / (cos(BeamEl) / sqrt(cos(BeamAz) * cos(BeamAz) + cos(BeamEl) * cos(BeamEl) * sin(BeamAz) * sin(BeamAz)));

    arma::vec2 TarPos;
    if (nFlag == 0) {
        TarPos = mpar::CoordTrans::AntePolar2Orient(BeamAz, BeamEl, TargetAz, TargetEl);
    } else if (nFlag == 1) {
        TarPos(0) = TargetAz;
        TarPos(1) = TargetEl;
    }

    auto BeamPos = mpar::CoordTrans::AntePolar2Orient_G(BeamAz, BeamEl);

    /**
        % 求和波束时用到的四波束和差增益；
        dSumGain1 = SubBeamGainCalculate(-dSumShiftAlpha, -dSumShiftBeta, TarPos(1), TarPos(2), BeamPos(1), BeamPos(2), SubBeamPattern, FitCoeff);
        dSumGain2 = SubBeamGainCalculate(dSumShiftAlpha, -dSumShiftBeta, TarPos(1), TarPos(2), BeamPos(1), BeamPos(2), SubBeamPattern, FitCoeff);
        dSumGain3 = SubBeamGainCalculate(dSumShiftAlpha, dSumShiftBeta, TarPos(1), TarPos(2), BeamPos(1), BeamPos(2), SubBeamPattern, FitCoeff);
        dSumGain4 = SubBeamGainCalculate(-dSumShiftAlpha, dSumShiftBeta, TarPos(1), TarPos(2), BeamPos(1), BeamPos(2), SubBeamPattern, FitCoeff);

        % 求差波束时用到的四波束和差增益；
        dDiffGain1 = SubBeamGainCalculate(-dDiffShiftAlpha, -dDiffShiftBeta, TarPos(1), TarPos(2), BeamPos(1), BeamPos(2), SubBeamPattern, FitCoeff);
        dDiffGain2 = SubBeamGainCalculate(dDiffShiftAlpha, -dDiffShiftBeta, TarPos(1), TarPos(2), BeamPos(1), BeamPos(2), SubBeamPattern, FitCoeff);
        dDiffGain3 = SubBeamGainCalculate(dDiffShiftAlpha, dDiffShiftBeta, TarPos(1), TarPos(2), BeamPos(1), BeamPos(2), SubBeamPattern, FitCoeff);
        dDiffGain4 = SubBeamGainCalculate(-dDiffShiftAlpha, dDiffShiftBeta, TarPos(1), TarPos(2), BeamPos(1), BeamPos(2), SubBeamPattern, FitCoeff);

        % 归一化增益
        % 和波束增益；
        dSumGain = dSumGain1 + dSumGain2 + dSumGain3 + dSumGain4;
        % 方位差增益；
        dAziGain = (dDiffGain2 + dDiffGain3) - (dDiffGain1 + dDiffGain4);
        % 俯仰差增益；
        dEleGain = (dDiffGain3 + dDiffGain4) - (dDiffGain1 + dDiffGain2);

        % 增益
        Gain(1) = dSumGain * 10^(MaxGain/20.0);
        Gain(2) = 4.0 * dAziGain * 10^(MaxGain/20.0);
        Gain(3) = 2.0 * dEleGain * 10^(MaxGain/20.0);

    */
    auto dSumGain1 = SubBeamGainCalculate(-dSumShiftAlpha, -dSumShiftBeta, TarPos(0), TarPos(1), BeamPos(0), BeamPos(1));
    auto dSumGain2 = SubBeamGainCalculate(dSumShiftAlpha,  -dSumShiftBeta, TarPos(0), TarPos(1), BeamPos(0), BeamPos(1));
    auto dSumGain3 = SubBeamGainCalculate(dSumShiftAlpha,   dSumShiftBeta, TarPos(0), TarPos(1), BeamPos(0), BeamPos(1));
    auto dSumGain4 = SubBeamGainCalculate(-dSumShiftAlpha,  dSumShiftBeta, TarPos(0), TarPos(1), BeamPos(0), BeamPos(1));

    auto dDiffGain1 = SubBeamGainCalculate(-dDiffShiftAlpha, -dDiffShiftBeta, TarPos(0), TarPos(1), BeamPos(0), BeamPos(1));
    auto dDiffGain2 = SubBeamGainCalculate(dDiffShiftAlpha,  -dDiffShiftBeta, TarPos(0), TarPos(1), BeamPos(0), BeamPos(1));
    auto dDiffGain3 = SubBeamGainCalculate(dDiffShiftAlpha,   dDiffShiftBeta, TarPos(0), TarPos(1), BeamPos(0), BeamPos(1));
    auto dDiffGain4 = SubBeamGainCalculate(-dDiffShiftAlpha,  dDiffShiftBeta, TarPos(0), TarPos(1), BeamPos(0), BeamPos(1));

    auto dSumGain = dSumGain1 + dSumGain2 + dSumGain3 + dSumGain4;
    auto dAziGain = (dDiffGain2 + dDiffGain3) - (dDiffGain1 + dDiffGain4);
    auto dEleGain = (dDiffGain3 + dDiffGain4) - (dDiffGain1 + dDiffGain2);

    Gain(0) = dSumGain * std::pow(10, MaxGain / 20.0);
    Gain(1) = 4.0 * dAziGain * std::pow(10, MaxGain / 20.0);
    Gain(2) = 2.0 * dEleGain * std::pow(10, MaxGain / 20.0);

    return Gain;
}

double MPARRuntime::SubBeamGainCalculate(
    const double SubAlpha, const double SubBeta, const double TargetAlpha,
    const double TargetBeta, const double BeamAlpha, const double BeamBeta) {

    /**
        % 天线方向图函数分段节点
        NodePos1 = SolveSincFunction(FitCoeff.A0);
        NodePos2 = SolveSincFunction(FitCoeff.A1);
        NodePos3 = SolveSincFunction(FitCoeff.A2);
        NodePos4 = SolveSincFunction(FitCoeff.A3);

        % 天线初始化参数
        m_dMaxGain = SubBeamPattern.MaxGain;
        m_dHalfMaxGainPos = SubBeamPattern.HalfBeamWidthPos;
        m_dFirstZeroPos = SubBeamPattern.FirstZeroPos;
        m_dFirstSideLobePos = SubBeamPattern.FirstSideLobePos;
        m_dFirstSideLobeGain = SubBeamPattern.FirstSideLobeGain;
        m_dSecondZeroPos = SubBeamPattern.SecondZeroPos;

        % 天线波束增益随扫描角变化的控制因子；
        GainFactor = cos(BeamAlpha)*cos(BeamBeta)/sqrt(cos(BeamAlpha)^2 + cos(BeamBeta)^2*sin(BeamAlpha)^2);

    */

    auto RadarAntennaData = this->mparparam_->getRadarAntennaData();

    auto NodePos1 = Utilities::SolveSincFunction(RadarAntennaData->FitCoeff_->A0);
    auto NodePos2 = Utilities::SolveSincFunction(RadarAntennaData->FitCoeff_->A1);
    auto NodePos3 = Utilities::SolveSincFunction(RadarAntennaData->FitCoeff_->A2);
    auto NodePos4 = Utilities::SolveSincFunction(RadarAntennaData->FitCoeff_->A3);

    auto m_dMaxGain             = RadarAntennaData->SubBeamPattern_->MaxGain;
    auto m_dHalfMaxGainPos      = RadarAntennaData->SubBeamPattern_->HalfBeamWidthPos;
    auto m_dFirstZeroPos        = RadarAntennaData->SubBeamPattern_->FirstZeroPos;
    auto m_dFirstSideLobePos    = RadarAntennaData->SubBeamPattern_->FirstSideLobePos;
    auto m_dFirstSideLobeGain   = RadarAntennaData->SubBeamPattern_->FirstSideLobeGain;
    auto m_dSecondZeroPos       = RadarAntennaData->SubBeamPattern_->SecondZeroPos;

    auto GainFactor = cos(BeamAlpha) * cos(BeamBeta) / sqrt(cos(BeamAlpha) * cos(BeamAlpha) + cos(BeamBeta) * cos(BeamBeta) * sin(BeamAlpha) * sin(BeamAlpha));

    /**
        if (abs(TargetBeta-SubBeta) < m_dHalfMaxGainPos)
            Temp = 0.3*(1 - GainFactor)/(m_dHalfMaxGainPos*m_dHalfMaxGainPos);
            % 天线波束随扫描角展宽控制因子
            SpreadFactor = Temp*(TargetBeta-SubBeta)*(TargetBeta-SubBeta) + abs(TargetBeta-SubBeta)...
                *((1-GainFactor-Temp*m_dHalfMaxGainPos*m_dHalfMaxGainPos)/m_dHalfMaxGainPos) + GainFactor;
        else
            SpreadFactor = 1.0;
        end
     */
    double SpreadFactor = 1.0;
    if (std::abs(TargetBeta - SubBeta) < m_dHalfMaxGainPos) {
        auto Temp = 0.3 * (1 - GainFactor) / (m_dHalfMaxGainPos * m_dHalfMaxGainPos);
        SpreadFactor = Temp * (TargetBeta - SubBeta) * (TargetBeta - SubBeta) + std::abs(TargetBeta - SubBeta) *
            ((1 - GainFactor - Temp * m_dHalfMaxGainPos * m_dHalfMaxGainPos) / m_dHalfMaxGainPos) + GainFactor;
    } else {
        SpreadFactor = 1.0;
    }

    /**
     
        % 计算偏差角
        Deta = acos((sin(SubAlpha)*cos(SubBeta)*sin(TargetAlpha)*cos(TargetBeta)+cos(SubAlpha)...
            *cos(TargetAlpha)*cos(TargetBeta-SubBeta))/sqrt((cos(SubAlpha)*cos(SubAlpha)...
            +cos(SubBeta)*cos(SubBeta)*sin(SubAlpha)*sin(SubAlpha))*(cos(TargetAlpha)*cos(TargetAlpha)...
            +sin(TargetAlpha)*sin(TargetAlpha)*cos(TargetBeta)*cos(TargetBeta))));
            
        if (Deta <= m_dHalfMaxGainPos/SpreadFactor)
            At = NodePos1 * Deta / (m_dHalfMaxGainPos/SpreadFactor);
            Gain = abs(m_dMaxGain * (sin(At)/At) * sqrt(GainFactor));
        elseif (Deta <= m_dFirstZeroPos/SpreadFactor)
            Bt = NodePos2 * (Deta - m_dHalfMaxGainPos/SpreadFactor) / ((m_dFirstZeroPos - m_dHalfMaxGainPos)/SpreadFactor) ;
            Gain = abs(FitCoeff.A0 * m_dMaxGain * (sin(Bt)/Bt) * sqrt(GainFactor));
        elseif (Deta <= m_dFirstSideLobePos/SpreadFactor)
            Ct = NodePos3 * SpreadFactor / (m_dFirstSideLobePos - m_dFirstZeroPos) * (m_dFirstSideLobePos/SpreadFactor - Deta);
            Gain = abs(m_dFirstSideLobeGain*(sin(Ct)/Ct)*sqrt(GainFactor));
        else
            Dt = NodePos4 * SpreadFactor/(m_dSecondZeroPos - m_dFirstSideLobePos)*(Deta - m_dFirstSideLobePos/SpreadFactor);
            Gain = abs(m_dFirstSideLobeGain * (sin(Dt)/Dt) * sqrt(GainFactor));
        end
     */
    auto Deta = std::acos((std::sin(SubAlpha) * std::cos(SubBeta) * std::sin(TargetAlpha) * std::cos(TargetBeta) + std::cos(SubAlpha) *
                           std::cos(TargetAlpha) * std::cos(TargetBeta - SubBeta)) /
                          std::sqrt((std::cos(SubAlpha) * std::cos(SubAlpha) +
                                     std::cos(SubBeta) * std::cos(SubBeta) * std::sin(SubAlpha) * std::sin(SubAlpha)) *
                                    (std::cos(TargetAlpha) * std::cos(TargetAlpha) +
                                     std::sin(TargetAlpha) * std::sin(TargetAlpha) * std::cos(TargetBeta) * std::cos(TargetBeta))));

    double Gain = 0.0;
    if (Deta <= m_dHalfMaxGainPos / SpreadFactor) {
        auto At = NodePos1 * Deta / (m_dHalfMaxGainPos / SpreadFactor);
        Gain = std::abs(m_dMaxGain * (std::sin(At) / At) * std::sqrt(GainFactor));
    } else if (Deta <= m_dFirstZeroPos / SpreadFactor) {
        auto Bt = NodePos2 * (Deta - m_dHalfMaxGainPos / SpreadFactor) / ((m_dFirstZeroPos - m_dHalfMaxGainPos) / SpreadFactor);
        Gain = std::abs(RadarAntennaData->FitCoeff_->A0 * m_dMaxGain * (std::sin(Bt) / Bt) * std::sqrt(GainFactor));
    } else if (Deta <= m_dFirstSideLobePos / SpreadFactor) {
        auto Ct = NodePos3 * SpreadFactor / (m_dFirstSideLobePos - m_dFirstZeroPos) * (m_dFirstSideLobePos / SpreadFactor - Deta);
        Gain = std::abs(m_dFirstSideLobeGain * (std::sin(Ct) / Ct) * std::sqrt(GainFactor));
    } else {
        auto Dt = NodePos4 * SpreadFactor / (m_dSecondZeroPos - m_dFirstSideLobePos) * (Deta - m_dFirstSideLobePos / SpreadFactor);
        Gain = std::abs(m_dFirstSideLobeGain * (std::sin(Dt) / Dt) * std::sqrt(GainFactor));
    }

    return Gain;
}

void MPARRuntime::RadarExecution(BeamRequestOptions option,
                                 ScheduleEvent     *event,
                                 const arma::mat   &TargetPos,
                                 const arma::mat   &TargetVel,
                                 const arma::vec   &TargetRCS) {
    /**
     % 当前场景中目标数目
        TargetNum = size(TargetPos,2);
     * 
     */
    auto TargetNum = TargetPos.n_cols;

    // get measurement result
    auto MeasurementResult = mpar::RadarExecutionResultSingleton::instance().getRadarExecutionResult(option);
    MeasurementResult->reset();

    /**
     % 取出天线阵面球坐标系内的波束指向
        BeamPos = [1.0,Event.BeamAzAngle,Event.BeamElAngle]';

        % 以雷达站心为参考坐标系
        BeamInRadarPolar = AntePolar2RadarPolar(BeamPos, MPARParam.AzCoverCenter, MPARParam.FrontInclineAngle);
        Flag1 = BeamInRadarPolar(2) >= MPARParam.AzCoverCenter - 1.0*MPARParam.AzCoverRange && BeamInRadarPolar(2) <= MPARParam.AzCoverCenter + 1.0*MPARParam.AzCoverRange; % 落入方位监视区内标识位
        Flag2 = BeamInRadarPolar(3) >= MPARParam.MinElCoverAngle && BeamInRadarPolar(3) <= MPARParam.MaxElCoverAngle; % 落入俯仰监视区内标识位

        if ~and(Flag1,Flag2)
            % 直接返回，不再进行操作
            return;
        end
     * 
     */
    // arma::rowvec BeamPos = arma::rowvec{1.0, -2.384594037344185, 0.2672875120509186/*event->BeamAzAngle_, event->BeamElAngle_*/};
    arma::rowvec BeamPos = arma::rowvec{1.0, event->BeamAzAngle_, event->BeamElAngle_};

    arma::vec3 BeamInRadarPolar = mpar::CoordTrans::AntePolar2RadarPolar(mpar::Utilities::rowvecToVec3(BeamPos),
                                                                   this->mparparam_->AzCoverCenter,
                                                                   this->mparparam_->FrontInclineAngle);
    auto Flag1 = BeamInRadarPolar(1) >= this->mparparam_->AzCoverCenter - 1.0 * this->mparparam_->AzCoverRange && BeamInRadarPolar(1) <= this->mparparam_->AzCoverCenter + 1.0 * this->mparparam_->AzCoverRange;
    auto Flag2 = BeamInRadarPolar(2) >= this->mparparam_->MinElCoverAngle && BeamInRadarPolar(2) <= this->mparparam_->MaxElCoverAngle;

    if (!Flag1 && !Flag2) {
        return;
    }

    // % 针对场景中的每一个目标，均执行后续检测操作
    for (int i = 0; i < TargetNum; ++i) {

        // PosInRadar = TargetPos(:,i);
        arma::vec3 PosInRadar = mpar::Utilities::vecTovec3(TargetPos.col(i));

        //  % 计算目标至雷达的距离
        // r = norm(PosInRadar);
        auto r = arma::norm(PosInRadar);

        // % 当前目标平台是否搭载干扰机装备标识位
        // IsJam = 0;
        auto IsJam = 0;

        /**
         % 判决目标是否处于雷达威力范围之内
            if r <= MPARParam.MaxDetectRange
         * 
         */
        if (r <= this->mparparam_->MaxDetectRange) {

            // % 转换为球坐标系，便于后续执行测量解算操作
            // TarPos = RadarCart2RadarPolar(TargetPos(:,i));
            // TarVel = TargetVel(:,i);

            arma::vec3 TarPos = mpar::CoordTrans::RadarCart2RadarPolar(PosInRadar);
            arma::vec3 TarVel = mpar::Utilities::vecTovec3(TargetVel.col(i));

            /**
                Flag1 = abs(TarPos(2) - BeamInRadarPolar(2)) <= 0.68*MPARParam.BeamWidthAz; % 落入方位波束范围内
                Flag2 = abs(TarPos(3) - BeamInRadarPolar(3)) <= 0.68*MPARParam.BeamWidthEl; % 落入俯仰波束范围内
        
             *
             */
            auto Flag1 = std::abs(TarPos(1) - BeamInRadarPolar(1)) <= 0.68 * this->mparparam_->BeamWidthAz;
            auto Flag2 = std::abs(TarPos(2) - BeamInRadarPolar(2)) <= 0.68 * this->mparparam_->BeamWidthEl;

            /**
              if and(Flag1,Flag2)
                % 当前目标处于雷达搜索波束内
                % 采用传统的模拟和差接收天线模型，同时采用真实的信号处理流程，执行目标检测操作
             * 
             */
            // std::cout << "matched beam: " << BeamInRadarPolar(1) << " " << BeamInRadarPolar(2) << "\n";
            if (Flag1 && Flag2) {
                
                /**
                 % 判决当前目标上是否搭载自卫式干扰机
                    if MPARParam.JamParam.TargetID == i
                        if Event.TransmiteTime >= MPARParam.JamParam.OnTime && Event.TransmiteTime < MPARParam.JamParam.OffTime
                            IsJam = 1;
                        end
                    end
                 * 
                 */
                if (this->mparparam_->jammerParam.TargetID == i) {
                    if (event->TransmiteTime_ >= this->mparparam_->jammerParam.OnTime && event->TransmiteTime_ < this->mparparam_->jammerParam.OffTime) {
                        IsJam = 1;
                    }
                }

                bool IsDetected = false;
                arma::vec snr;
                arma::mat MeasPos;
                arma::cx_mat AErr;
                // % 这里传入的TarPos是目标在雷达站心系内的位置，而不是参考系内位置
                RadarSignalProcess(TarPos,
                                   TargetRCS(i),
                                   BeamPos,
                                   this->mparparam_->DwellTime,
                                   IsJam,
                                   event->TransmiteTime_,
                                   IsDetected,
                                   snr,
                                   MeasPos,
                                   AErr,
                                   MeasurementResult->Sig,
                                   MeasurementResult->Eva);

                /**
                % 生成相应的探测点迹，执行后续操作
                if IsDetected
                    % 检测判决目标数目
                    % [注意]:因为CFAR检测器的加入，有可能会产生多个检测成功判决
                    DetNum = size(MeasPos,2);
                */
               if (IsDetected) {

                     auto DetNum = MeasPos.n_cols;

                     for (auto n = 0; n < DetNum; ++n) {

                        /**
                         % 采用真实的测量结果，生成相应点迹
                            Point.Time = Event.TransmiteTime;
                            Point.ID = UUID; % 属于该点迹的唯一编号
                            Point.TargetID = i; % 隶属于真实目标的标识号
                            Point.SNR = snr(n);
                            Point.r = MeasPos(1,n);
                            
                            % [注意]:经验证，测角精度对雷达操作有着较大影响，因为后续数据处理模型较为简单，需要进行修正
                            % 尤其是存在质心干扰时，测角值要特别注意
                            Point.RadarAz = TarPos(2) + MPARParam.AngleError*randn;
                            Point.RadarEl = TarPos(3) + MPARParam.AngleError*randn;
                            
                            % 进一步将雷达站心系内测量值转换至天线坐标系内
                            MeasPos(1,n) = 1.0;
                            AntePolar = RadarPolar2AntePolar(MeasPos(:,n),MPARParam.AzCoverCenter, MPARParam.FrontInclineAngle);
                            Point.az = AntePolar(2);
                            Point.el = AntePolar(3);
                            
                            % 在原始点迹列表中增加了测量误差，以便执行后续统计分析
                            Point.RErr = Point.r - TarPos(1); % 距离误差，单位为m
                            Point.AErr = AErr(1,n); % 方位角误差，rad
                            Point.EErr = AErr(2,n); % 俯仰角误差，rad
                            
                            % 记录真实的目标位置与速度，便于后续执行滤波统计处理
                            Point.RealPos = TargetPos(:,i); % 记录直角坐标系内的真实位置(雷达站心直角系内)
                            Point.RealPolar = TarPos; % 记录球坐标系内的真实位置(球坐标系内)
                            Point.RealVel = TarVel; % 记录雷达站心系内的真实速度值
                            
                            % 存入当前探测点迹列表中
                            PointLst = [PointLst,Point];
                            
                            UUID = UUID + 1;
                         * 
                         */

                        OriginalPoint point(MeasurementResult->OriginalPointList_);
                        point.Time = event->TransmiteTime_;
                        point.ID = this->gValues_.gUUID();
                        point.TargetID = i;
                        point.SNR = snr(n);
                        point.r = MeasPos(0, n);
                        
                        point.RadarAz = TarPos(1) + this->mparparam_->AngleError * Utilities::randn();
                        point.RadarEl = TarPos(2) + this->mparparam_->AngleError * Utilities::randn();

                        MeasPos(0, n) = 1.0;
                        auto AntePolar = mpar::CoordTrans::RadarPolar2AntePolar(MeasPos.col(n), this->mparparam_->AzCoverCenter, this->mparparam_->FrontInclineAngle);
                        point.az = AntePolar(1);
                        point.el = AntePolar(2);

                        point.RErr = point.r - TarPos(0);
                        point.AErr = AErr(0, n);
                        point.EErr = AErr(1, n);

                        point.RealPos = TargetPos.col(i);
                        point.RealPolar = TarPos;
                        point.RealVel = TarVel;

                        MeasurementResult->OriginalPointList_->createAndAppendOriginalPoint(&point);
                        const double d2r = arma::datum::pi / 180.0;
                        //std::cout << "point aerr 2949: "<<std::endl;// << point.AErr.real() / d2r << "\n";
                        this->gValues_.incUUID();

                     } // end DetNum
                     // if(option == mpar::BeamRequestOptions::BEAM_REQ_CRB){
                     //     mpar::RadarExecutionResultSingleton::instance().enqueueSigEnvelope();
                     // }
               } // end IsDetected

            } // end enclosed by azimuth and elevation wave scope
        
        }  // end less than MaxDetectionRange

    }  // end for TargetNum

    MeasurementResult->OriginalPointList_->sortAllOriginalPointsBySNR();

}

void MPARRuntime::RadarSignalProcess(const arma::vec3& TarPos,
                                     const double TargetRCS,
                                     const arma::rowvec& beamPos,
                                     const double dwelltime,
                                     const int IsJam,
                                     const double TransmiteTime,
                                     bool& IsDetected,
                                     arma::vec& SNRLst,
                                     arma::mat& MeasPos,
                                     arma::cx_mat& AErr,
                                     arma::mat& Sig,
                                     arma::vec& Eva)
{
    /**
        C = 3.0e8; % 光速，m/s
        BOLTZMANN = 1.38e-23; % 玻尔兹曼常数
        Thermal = 300.0; % 接收机温度，K
        eps = 1.0e-15;

        IsDetect = 0; % 雷达检测判决标识位,0-未检测到目标，1-检测到目标
    * 
    */
    auto C = 300000000.0; // arma::datum::c_0;
    auto BOLTZMANN = 1.38e-23;
    auto Thermal = 300.0;
    auto eps = 1.0e-15;

    IsDetected = false;

    /**

        % 根据当前目标距离和推进时间，设置恰当的探测信号样式
        % [注意]:该函数进行了较大程度的简化，仅做仿真示例使用，参数选取无实际意义
        % 返回结构体包括脉冲重复周期、脉冲宽度、调制带宽和处理脉冲数目
        TxSig = WaveformSelection(TargetPos(1),DwellTime);

        TarAntPolar = RadarPolar2AntePolar(TargetPos, RadarParam.AzCoverCenter, RadarParam.FrontInclineAngle);
        % 记录当前波束指向，以执行后续操作(天线阵面球坐标系内的波束指向)
        BeamAntPolar = BeamPos;

        % 初始化雷达天线
        [SubBeamPattern, BeamShift, FitCoeff] = RadarAntennaInitialize(RadarParam.Antenna);
    * 
    */
    this->mparparam_->WaveformSelection();

    auto TarAntPolar = mpar::CoordTrans::RadarPolar2AntePolar(TarPos, this->mparparam_->AzCoverCenter, this->mparparam_->FrontInclineAngle);
    arma::rowvec BeamAntPolar = beamPos;
    
    mparparam_->RadarAntennaInitialize();

    /**
        % 根据当前时刻的波束指向，计算对应的测角斜差率
        AngleDiff = RadarAngleDiffSlope(BeamAntPolar(2),BeamAntPolar(3),SubBeamPattern,BeamShift,FitCoeff,RadarParam.MaxGain);

        % 依据当前目标所在位置，以及波束指向，求取雷达增益值
        % 当标志取为0时，直接根据当前目标位置和波束指向计算
        Gain = RadarGainCalculate(BeamAntPolar(2),BeamAntPolar(3),TarAntPolar(2),TarAntPolar(3),...
            SubBeamPattern,BeamShift,FitCoeff,RadarParam.MaxGain,0);
     * 
     */
    arma::vec2 AngleDiff;
    RadarAngleDiffSlope(BeamAntPolar(1), BeamAntPolar(2), mparparam_->MaxGain, AngleDiff);
    arma::vec3 Gain = RadarGainCalculate(BeamAntPolar(1), BeamAntPolar(2), TarAntPolar(1), TarAntPolar(2), mparparam_->MaxGain, 0);

    /**
        % 设置用于计算雷达回波功率值的参数
        EchoParam.TransPower = RadarParam.TransPower; % 发射功率，W
        EchoParam.Carrier = RadarParam.Carrier; % 载波频率，Hz
        EchoParam.Range = TargetPos(1); % 当前时刻目标距离，m
        EchoParam.ObjectRCS = TargetRCS; % 目标的RCS取值，m^2
        EchoParam.Gain = Gain; % [注意]：这里的增益值是一个三维的列向量(代表三通道增益值，而且有正负号！)，而不是一个值！
        EchoParam.RadarLoss = RadarParam.TransLoss + RadarParam.RecLoss + RadarParam.PropLoss; % 综合损耗值，dB

        % 计算目标三通道回波功率值
        % 注意：为了确定信号正负号，同时返回了三通道的接收增益取值(有正负号)
        [Power,RxEchoGain] = ReceiveEchoPowerCalculate(EchoParam);
    * 
    */
    this->MajorEchoParams_->TransPower = this->mparparam_->signalParam.TransPower;
    this->MajorEchoParams_->Carrier = this->mparparam_->signalParam.Carrier;
    this->MajorEchoParams_->Range = TarPos(0);
    this->MajorEchoParams_->ObjectRCS = TargetRCS;
    this->MajorEchoParams_->Gain = Gain;
    this->MajorEchoParams_->RadarLoss = this->mparparam_->signalParam.TransLoss + this->mparparam_->signalParam.RecLoss + this->mparparam_->signalParam.PropLoss;

    arma::vec3 Power;
    arma::vec3 RxEchoGain;
    RadarEquations::ReceiveEchoPowerCalculate(this->MajorEchoParams_, Power, RxEchoGain);

    /**
        % [新增]:计算三通道接收干扰信号功率值
        JamParam = RadarParam.JamParam;
        if IsJam
            JamCalc.TransPower = JamParam.TransPower; % 发射功率，W
            JamCalc.Carrier = JamParam.JammerRF; % 载波频率，Hz
            JamCalc.Range = TargetPos(1); % 当前时刻目标(自卫式干扰)距离，m
            JamCalc.TxGain = JamParam.TransGain; % 干扰机天线发射增益值，dB
            JamCalc.Gain = Gain; % [注意]：这里的增益值是一个三维的列向量，因为考虑的是自卫式干扰，增益值可以直接使用
            JamCalc.Br = TxSig.BW/JamParam.FMBandwidth; % 干扰带宽失配因子
            JamCalc.JamLoss = JamParam.TransLoss + RadarParam.RecLoss + JamParam.PropLoss; % 综合损耗值，叠加了雷达接收损耗
            
            % 计算三通道接收到的干扰信号功率值
            [JamPower,RxJamGain] = JamPowerCalculate(JamCalc);
        end
     * 
     */

    arma::vec3 JamPower;
    arma::vec3 RxJamGain;
    if (IsJam) {

        this->JamParams_->TransPower = this->mparparam_->jammerParam.TransPower;
        this->JamParams_->Carrier = this->mparparam_->jammerParam.JammerRF;
        this->JamParams_->Range = TarPos(0);
        this->JamParams_->TxGain = this->mparparam_->jammerParam.TransGain;
        this->JamParams_->Gain = Gain;
        this->JamParams_->Br = this->mparparam_->TxSigPattern_->BW / this->mparparam_->jammerParam.FMBandwidth;
        this->JamParams_->JamLoss = this->mparparam_->jammerParam.TransLoss
                                    + this->mparparam_->signalParam.RecLoss
                                    + this->mparparam_->jammerParam.PropLoss;
        JamPowerCalculate(JamPower, RxJamGain);

    } else {
        JamPower.zeros();
        RxJamGain.zeros();
    }


    /**
        % 根据回波功率值和信号正负值，生成相应的回波信号
        % 为便于分析，仅考虑雷达采用线性调频(LFM)信号样式
        BW = TxSig.BW; % 调制带宽，Hz
        PW = TxSig.PW; % 脉冲宽度，s
        K = BW/PW; % 调制斜率，Hz/s

        % 计算接收机热噪声功率
        NoisePower = BOLTZMANN*Thermal*2.0*BW*10^(0.1*RadarParam.NoiseFactor);
        RefNum = 5; % 质心法求解距离对应的参考点数(左右对称取值)

        % 计算理想信噪比，采用功能级模拟完成初始的检测判决以提高运算速度
        SNR = 10.0*log10(Power(1)/NoisePower + eps);

        if SNR <= 10.0
            % 信噪比不满足检测要求，不再执行后续信号处理操作
            Meas = zeros(3,1);
            AErr = zeros(2,1);
            SNRLst = [];
            Sig = [];
            Eva = [];
            return;
        end

        Eva = zeros(8,1); % 评估结果，一共六维
        SNRRev = SNR; % 经过修正后的综合信噪比，考虑了干扰影响效应

        if IsJam
            SNRRev = 10.0*log10(Power(1)/(NoisePower + JamPower(1)) + eps);
        end

        Eva(1) = SNR;
        Eva(2) = SNRRev; % 这里应该是真实信噪比
        Eva(3) = Marcumsq(SNR,RadarParam.nfa); % 计算出检测概率
        Eva(4) = Marcumsq(SNRRev,RadarParam.nfa);

        % 计算测距精度值
        Eva(5) = 50.0/(10^(0.1*SNR) + eps);
        Eva(6) = 50.0/(10^(0.1*SNRRev) + eps);

        % 计算测角精度值
        Eva(7) = RadarParam.BeamWidthAz/1.61/(10^(0.1*SNR) + eps);
        Eva(8) = RadarParam.BeamWidthAz/1.61/(10^(0.1*SNRRev) + eps);

        % 计算其它信号处理相关参数
        Tpc = 1/BW; % 经过脉压后的信号宽度，对应于时域分辨单元宽度，s
        NumBin = 100; % 截取的距离波门宽度，直接用绝对值来表示
        Tmin = 2*TargetPos(1)/C - NumBin*Tpc;
        Tmax = 2*TargetPos(1)/C + NumBin*Tpc;

        Rmax = 0.5*C*Tmax;
        Rmin = 0.5*C*Tmin;
        Twid = Tmax - Tmin; % 用时间表示的接收窗，s
        Fs = 2.0*BW; % 采样频率
        ts = 1.0/Fs; % 采样时间间隔
        Nwid = ceil(Twid/ts); % 整个接收窗中对应的采样点数

        % 最终输出的信号(均为实信号序列)
        Sig = zeros(7,Nwid); % 一共有七行，详见下面的数据说明

        % 计算三通道的信号幅度值
        Amp = sqrt(2.0*Power).*sign(RxEchoGain); % 列向量([注意]:这里考虑了正负号)
        Srt = zeros(3,Nwid) + 1i*zeros(3,Nwid); % 三通道接收信号
        Spc = zeros(3,Nwid) + 1i*zeros(3,Nwid); % 三通道经过脉冲压缩后的信号序列
        Envelop = zeros(1,Nwid); % 和通道包络检波值，实数序列

        % 接收时间序列
        t = linspace(2*Rmin/C,2*Rmax/C,Nwid);
        Sig(1,:) = t; % 第一列记录时间信息，单位为s，后续需要转换为距离刻度

        % 整个脉冲宽度所对应的采样点数
        Nchirp = round(PW/ts);
        Nfft = Nwid + Nchirp - 1;
        % 基准时间序列
        t0 = linspace(-PW/2,PW/2,Nchirp); % [注意]:这里的时间选取方式！
        St = exp(1i*pi*K*t0.^2); % 发射信号本地复制（样本）

        % 经过CFAR判决、聚心处理后的目标中心序列(可能有多个)
        CFARInd = [];
    * 
    */
    auto BW = this->mparparam_->TxSigPattern_->BW;
    auto PW = this->mparparam_->TxSigPattern_->PW;
    auto K = BW / PW;

    auto NoisePower = BOLTZMANN * Thermal * 2.0 * BW * std::pow(10, 0.1 * this->mparparam_->signalParam.NoiseFactor);
    auto RefNum = 5;

    auto SNR = 10.0 * std::log10(Power(0) / NoisePower + eps);
    if (SNR <= 10.0) {
        MeasPos = arma::mat(3, 1, arma::fill::zeros);
        AErr = arma::cx_mat(2, 1, arma::fill::zeros);
        SNRLst.clear();
        Sig.clear();
        Eva.clear();
        return;
    }

    Eva = arma::vec(8, arma::fill::zeros);
    auto SNRRev = SNR;

    if (IsJam) {
        SNRRev = 10.0 * std::log10(Power(0) / (NoisePower + JamPower(0)) + eps);
    }

    Eva(0) = SNR;
    Eva(1) = SNRRev;
    Eva(2) = RadarEquations::Marcumsq(SNR, this->mparparam_->nfa);
    Eva(3) = RadarEquations::Marcumsq(SNRRev, this->mparparam_->nfa);

    Eva(4) = 50.0 / (std::pow(10, 0.1 * SNR) + eps);
    Eva(5) = 50.0 / (std::pow(10, 0.1 * SNRRev) + eps);

    Eva(6) = this->mparparam_->BeamWidthAz / 1.61 / (std::pow(10, 0.1 * SNR) + eps);
    Eva(7) = this->mparparam_->BeamWidthAz / 1.61 / (std::pow(10, 0.1 * SNRRev) + eps);

    auto Tpc = 1 / BW;
    auto NumBin = 100;
    auto Tmin = 2 * TarPos(0) / C - NumBin * Tpc;
    auto Tmax = 2 * TarPos(0) / C + NumBin * Tpc;
    
    auto Rmax = 0.5 * C * Tmax;
    auto Rmin = 0.5 * C * Tmin;
    auto Twid = Tmax - Tmin;
    auto Fs = 2.0 * BW;
    auto ts = 1.0 / Fs;
    auto Nwid = std::ceil(Twid / ts) + 1;

    Sig = arma::mat(7, Nwid, arma::fill::zeros);

    arma::vec3 Amp = arma::sqrt(2.0 * Power) % arma::sign(RxEchoGain);
    arma::cx_mat Srt = arma::cx_mat(3, Nwid, arma::fill::zeros);
    arma::cx_mat Spc = arma::cx_mat(3, Nwid, arma::fill::zeros);
    arma::vec Envelop = arma::vec(Nwid, arma::fill::zeros);

    arma::vec t = arma::linspace(2 * Rmin / C, 2 * Rmax / C, Nwid);
    Sig.row(0) = t.t();

    auto Nchirp = std::round(PW / ts);
    auto Nfft = Nwid + Nchirp - 1;

    auto t0 = arma::linspace(-PW / 2, PW / 2, Nchirp);
    arma::cx_vec xpnt{arma::vec(Nchirp).zeros(), arma::datum::pi * K * arma::pow(t0, 2)};
    arma::cx_vec St = arma::exp(xpnt);

    /**
        % 经过CFAR判决、聚心处理后的目标中心序列(可能有多个)
        CFARInd = [];

        % 开始生成雷达回波序列
        for j = 1:3
            % [注意]:这里没有考虑中频、射频、干扰、杂波等环境因素的影响，直接生成相干视频信号
            rt = TargetPos(1);
            
            % 生成目标回波信息
            Srt(j,:) = Amp(j)*exp(1i*pi*K*(t-2*rt/C).^2).*(abs(t-2*rt/C)<PW/2);
            
            % 叠加接收机热噪声
            Noise = sqrt(NoisePower)*randn(1,Nwid) + 1i*sqrt(NoisePower)*randn(1,Nwid);
            Srt(j,:) = Srt(j,:) + Noise;
            
            %-------------------------
            % [新增]:考虑干扰影响因素
            %-------------------------
            if IsJam
                % 计算得出干扰信号幅度
                JamAmp = sqrt(2.0*JamPower(j)).*sign(RxJamGain(j));
                
                % 依据不同的干扰样式，相应地生成干扰信号(待后续补充完成)
                Jam = zeros(1,Nwid) + 1i*zeros(1,Nwid);
                
                % 完成与干扰信号的相干叠加
                Srt(j,:) = Srt(j,:) + Jam;
            end
            
            % 在频域上进行处理，对应于频谱相乘
            Srw = fft(Srt(j,:),Nfft);
            Sw = fft(St,Nfft);
            Sot = ifft(Srw.*conj(Sw));
            Sot = circshift(Sot,[0, Nchirp/2]);
            
            % 最终得到经过脉压之后的结果(三通道取值)
            Spc(j,:) = Sot(1:Nwid);
            
            if j == 1
                % 对应于和通道，进行包络检波操作，方位差、俯仰差两通道无需执行检测操作
                Envelop = abs(Spc(j,:));
                
                % 执行CFAR检测操作
                % 对包络检波输出值进行归一化操作
                NormEnv = Envelop/max(Envelop);
                [Dec,Th] = CFARDetector(NormEnv, 0, 0); % Dec为检测判决结果(0或1)，Th为动态门限值
                
                % 执行CFAR检测结果定心操作
                [IsDetect,CFARInd] = CFARDecision(Dec);
                
                Sig(2,:) = real(Srt(j,:)); % 第二行记录原始回波实部信息
                Sig(3,:) = imag(Srt(j,:)); % 第三行记录原始回波虚部信息
                Sig(4,:) = real(Spc(j,:)); % 第四行记录匹配滤波后实部信息
                Sig(5,:) = imag(Spc(j,:)); % 第五行记录匹配滤波后虚部信息
                
                % 对包络进行归一化操作，并取dB形式并输出
                Z = Envelop/max(Envelop);
                Z = 20.0*log10(Z + eps);
                Sig(6,:) = NormEnv; % 第六行记录包络检波后取值(未取dB)
                Sig(7,:) = Th; % 第七行记录动态门限值，便于后续绘制对比图
            end
        end
    * 
    */

    QVector<int> CFARInd;
    arma::vec Z;

    for (auto j = 0; j < 3; ++j) {

        auto rt = TarPos(0);

        arma::uvec ltPW2 = arma::abs(t - 2 * rt / C) < PW / 2;
        arma::cx_vec xpntsrt{arma::vec(Nwid).zeros(), arma::datum::pi * K * arma::pow(t - 2 * rt / C, 2)};
        Srt.row(j) = (Amp(j) * arma::exp(xpntsrt) % ltPW2).t();

        arma::cx_vec Noise = std::sqrt(NoisePower) * Utilities::cx_randn(Nwid);
        Srt.row(j) += Noise.t();

        if (IsJam) {
            auto JamAmp = std::sqrt(2.0 * JamPower(j)) * arma::sign(RxJamGain(j));
            arma::cx_vec Jam = arma::cx_vec(Nwid, arma::fill::zeros);
            Srt.row(j) += Jam.t();
        }

        arma::cx_vec Srw = arma::fft(Srt.row(j).t(), Nfft);
        arma::cx_vec Sw = arma::fft(St, Nfft);
        arma::cx_vec Sot = arma::ifft(Srw % arma::conj(Sw));
        //                    dim=0, dim=1
        //                    shft=0,shft=Nchirp/2
        // Sot = circshift(Sot,[0, Nchirp/2]);
        // dimension 0 shifting 0
        // dimension 1 shifting Nchirp/2
        // but Sot is a vector, Nchirp / 2 should be row dimension
        Sot = arma::shift(Sot, Nchirp / 2);

        Spc.row(j) = Sot.head(Nwid).t();

        if (j == 0) {
            Envelop = arma::abs(Spc.row(j).t());

            arma::vec NormEnv = Envelop / arma::max(Envelop);
            arma::uvec Dec = arma::uvec(Nwid, arma::fill::zeros);
            arma::vec Th = arma::vec(Nwid, arma::fill::zeros);

            CFARDetector(NormEnv, 0, 0, Dec, Th);


            CFARDecision(Dec, IsDetected, CFARInd);

//            if (CFARInd.size() > 1) {
//               NormEnv.save("NormEnv2.dat", arma::raw_ascii);
//               Dec.save("Dec2.dat", arma::raw_ascii);
//               Th.save("Th2.dat", arma::raw_ascii);
//            }

            Sig.row(1) = arma::real(Srt.row(j));
            Sig.row(2) = arma::imag(Srt.row(j));
            Sig.row(3) = arma::real(Spc.row(j));
            Sig.row(4) = arma::imag(Spc.row(j));

            Z = 20.0 * arma::log10(NormEnv + eps);
            Sig.row(5) = NormEnv.t();
            Sig.row(6) = arma::conv_to<arma::rowvec>::from(Th.t());
        }
    }

//    Spc.save("Spc.dat", arma::raw_ascii);

    /**
     
        % 根据输出的判决结果，执行目标测量操作(包括脉冲压缩法测距、单脉冲法测角)
        DetNum = length(CFARInd); % 成功检测目标数目
        Meas = zeros(3,DetNum); % 各目标测量值
        AErr = zeros(2,DetNum); % 各目标对应的测角偏差值
        SNRLst = zeros(1,DetNum); % 各目标对应的RCS取值

        for i = 1:DetNum
            % 按照质心法求解，左右对称多取若干个采样点
            IndStart = CFARInd(i)-RefNum;
            IndEnd = CFARInd(i)+RefNum;
            
            if IndStart < 1
                IndStart = 1;
            end
            
            if IndEnd > Nwid
                IndEnd = Nwid;
            end
            
            RefInd = IndStart:IndEnd;
            
            % 对SNR进行简单操作，考虑了虚假目标对应的幅度值
            SNRLst(i) = SNR + Z(CFARInd(i));
            
            % 对三通道取值进行累加求和
            SumSamples = Spc(1,RefInd);
            AziSamples = Spc(2,RefInd);
            EleSamples = Spc(3,RefInd);
            
            % 通过单脉冲处理，得到偏差角估计值
            Alpha = real(AziSamples*SumSamples')/(SumSamples*SumSamples')/AngleDiff(1);
            Beta = real(EleSamples*SumSamples')/(SumSamples*SumSamples')/AngleDiff(2);
            
            % 求解距离值，采用定心法求解
            TimeDelay = (RefInd*Envelop(RefInd)'/sum(Envelop(RefInd))-1.5)*ts + Tmin;
            
            % 通过坐标转换得到雷达站球坐标系内的观测值
            Meas(:,i) = Orient2RadarPolar([Alpha,Beta]',BeamAntPolar(2),BeamAntPolar(3),RadarParam.AzCoverCenter, RadarParam.FrontInclineAngle);
            
            % 依据提取的回波时延，直接计算测距值
            Meas(1,i) = 0.5*C*TimeDelay;
            
            % 输出测角偏差值
            AErr(1,i) = TargetPos(2) - Meas(2,i); % 方位角偏差(雷达站心系内，下同)
            AErr(2,i) = TargetPos(3) - Meas(3,i); % 俯仰角偏差
        end
     * 
     */
    auto DetNum = CFARInd.size();
    MeasPos = arma::mat(3, DetNum, arma::fill::zeros);
    AErr = arma::cx_mat(2, DetNum, arma::fill::zeros);
    SNRLst = arma::vec(DetNum, arma::fill::zeros);

    for (auto i = 0; i < DetNum; ++i) {
        auto IndStart = CFARInd.at(i) - RefNum;
        auto IndEnd = CFARInd.at(i) + RefNum;

        if (IndStart < 0) {
            IndStart = 0;
        }

        if (IndEnd >= Nwid) {
            IndEnd = Nwid - 1;
        }

        arma::uvec RefInd = arma::uvec(arma::linspace<arma::uvec>(IndStart, IndEnd, IndEnd - IndStart + 1));

        SNRLst(i) = SNR + Z(CFARInd.at(i));

        arma::cx_vec SumSamples = arma::cx_vec(Spc.row(0).t())(RefInd);
        arma::cx_vec AziSamples = arma::cx_vec(Spc.row(1).t())(RefInd);
        arma::cx_vec EleSamples = arma::cx_vec(Spc.row(2).t())(RefInd);

        arma::cx_mat Alpha = arma::real(AziSamples.t() * SumSamples) / (SumSamples.t() * SumSamples) / AngleDiff(0);
        arma::cx_mat Beta  = arma::real(EleSamples.t() * SumSamples) / (SumSamples.t() * SumSamples) / AngleDiff(1);

        auto TimeDelay = (arma::accu(RefInd % Envelop.elem(RefInd)) / arma::accu(Envelop.elem(RefInd)) - 1.5) * ts + Tmin;

        arma::vec2 AB = arma::vec2{Alpha(0, 0).real(), Beta(0, 0).real()};
        arma::vec3 MeasPos0 = mpar::CoordTrans::Orient2RadarPolar(AB,
                                                                  BeamAntPolar(1),
                                                                  BeamAntPolar(2),
                                                                  this->mparparam_->AzCoverCenter,
                                                                  this->mparparam_->FrontInclineAngle);

        MeasPos.col(i) = mpar::Utilities::vec3ToVec(MeasPos0);

        MeasPos(0, i) = 0.5 * C * TimeDelay;

        AErr(0, i) = TarPos(1) - MeasPos(1, i);
        AErr(1, i) = TarPos(2) - MeasPos(2, i);
    }

}

void MPARRuntime::JamPowerCalculate(arma::vec3 &RxPower, arma::vec3 &RxGain) {

    /**
        C = 3.0e8; % 光速，m/s

        % 将干扰发射功率转换为dB形式
        TransPower = 10.0*log10(param.TransPower);

        % 将波长转换为dB形式
        wl = C/param.Carrier;
        WaveLength = 10.0*log10(wl);

        % 将距离转换为dB形式
        Range = 10.0*log10(param.Range);

        % 和通道接收增益值
        SumRxGain = 20.0*log10(param.Gain(1));

        % 方位差、俯仰差通道的接收增益值
        AzRxGain = 20.0*log10(abs(param.Gain(2))); % 注意：有可能是负值！
        ElRxGain = 20.0*log10(abs(param.Gain(3)));

        RxGain = [SumRxGain;AzRxGain;ElRxGain];

        % 带宽失配因子
        Br = 10.0*log10(param.Br);

        % 计算到达雷达接收机前端的回波功率值(dB形式)
        Power = TransPower + param.TxGain + RxGain + 2*WaveLength + Br - 20.0*log10(4*pi) - 2.0*Range - param.JamLoss;

        % 转换为标准单位
        RxPower = zeros(3,1);
        for i = 1:3
            RxPower(i) = 10^(Power(i)/10.0);
        end

        RxGain = param.Gain; % 注意这里的接收增益值是带正负号的
    */
    const auto C = 300000000.0; // arma::datum::c_0;

    auto TransPower = 10.0 * std::log10(this->JamParams_->TransPower);

    auto wl = C / this->JamParams_->Carrier;
    auto WaveLength = 10.0 * std::log10(wl);

    auto Range = 10.0 * std::log10(this->JamParams_->Range);

    auto SumRxGain = 20.0 * std::log10(this->JamParams_->Gain(0));

    auto AzRxGain = 20.0 * std::log10(std::abs(this->JamParams_->Gain(1)));
    auto ElRxGain = 20.0 * std::log10(std::abs(this->JamParams_->Gain(2)));

    RxGain = {SumRxGain, AzRxGain, ElRxGain};

    auto Br = 10.0 * std::log10(this->JamParams_->Br);

    arma::vec3 Power = TransPower + this->JamParams_->TxGain + RxGain + 2 * WaveLength + Br - 20.0 * std::log10(4 * arma::datum::pi) - 2.0 * Range - this->JamParams_->JamLoss;

    RxPower = arma::vec3{10.0 * std::pow(10, Power(0) / 10.0),
                         10.0 * std::pow(10, Power(1) / 10.0),
                         10.0 * std::pow(10, Power(2) / 10.0)};

    RxGain = this->JamParams_->Gain;

}

double MPARRuntime::DistanceBetweenPoints(OriginalPoint *Point, OriginalPoint *Origin)
{
    arma::vec3 CoordPt1 = {Point->r, Point->RadarAz, Point->RadarEl};
    arma::vec3 Ogn = {Origin->r, Origin->RadarAz, Origin->RadarEl};

    arma::vec3 Coord1 = {
        CoordPt1(0) * std::cos(CoordPt1(2)) * std::cos(CoordPt1(1)),
        CoordPt1(0) * std::sin(CoordPt1(2)),
        CoordPt1(0) * std::cos(CoordPt1(2)) * std::sin(CoordPt1(1))
    };

    arma::vec3 CoordOgn = {
        Ogn(0) * std::cos(Ogn(2)) * std::cos(Ogn(1)),
        Ogn(0) * std::sin(Ogn(2)),
        Ogn(0) * std::cos(Ogn(2)) * std::sin(Ogn(1))
    };

    return arma::norm(Coord1 - CoordOgn);
}

double MPARRuntime::RouteDistance(OriginalPoint *Point, RouteFusion *Route) 
{
    if (Route->OriginalPointList_->getOriginalPointListSize() == 1) {
        return DistanceBetweenPoints(Point, Route->OriginalPointList_->getOriginalPoints().front());
    }

    auto& STTFilter = Route->Filter_;

    arma::mat H = this->mparparam_->RMParam_.H;
    arma::mat RR = this->mparparam_->RMParam_.RR;

    arma::mat IM = H * STTFilter.M;

    arma::mat IS = RR + H * STTFilter.P * H.t();

    arma::vec3 Zk = {Point->r * std::cos(Point->RadarEl) * std::cos(Point->RadarAz),
                     Point->r * std::sin(Point->RadarEl),
                     Point->r * std::cos(Point->RadarEl) * std::sin(Point->RadarAz)};

    arma::vec3 Yk = Zk - IM;
    arma::mat Distance = Yk.t() * Yk;

    return std::sqrt(Distance(0, 0));
}

void MPARRuntime::PostProcessSRB()
{
    auto result = mpar::RadarExecutionResultSingleton::instance().getRadarExecutionResult(BEAM_REQ_SRB);
    result->Usage++;
    auto ResultPointLst = result->OriginalPointList_;
    auto& ResultPoints = ResultPointLst->getOriginalPoints();

    /**
        if ~isempty(PointLst)
            % 本次照射事件生成的新波束请求数目
            EventGenBRNum = 0;
     */
    if (!ResultPoints.isEmpty()) {
        // % 本次照射事件生成的新波束请求数目
        int EventGenBRNum = 0;

        for (auto ResultPoint : ResultPoints) {
            // % 是否需要申请一个确认波束请求标识位(默认为需要)
            //    IsRequest = 1;
            bool IsRequest = true;

            /**
             % 与已经建立航迹的目标进行关联，然后直接跳过该探测点迹，因为该目标会在其他类型事件中进行处理
                for n = 1:length(ConfirmRouteLst)
                    % [注意]：无需对同一调度周期内的点/航迹进行关联
                    % [注意]：当相邻两个搜索波束发现同一个目标时，同样要进行排除
                    Distance = RouteDistance(PointLst(j), ConfirmRouteLst(n), RMParam);
                    if Distance <= RMParam.G0
                        IsRequest = 0;
                        break;
                    end
                end
            *
            */
            auto& ConfirmRouteLst = RouteFusionSingleton::instance().getConfirmRouteLst();
            for (auto rid : ConfirmRouteLst.getRouteIDs()) {
                auto rf = ConfirmRouteLst.getRouteFusionOrNull(rid);
                if (!rf) {
                    continue;
                }
                auto Distance = RouteDistance(ResultPoint, rf);
                if (Distance <= this->mparparam_->RMParam_.G0) {
                    IsRequest = false;
                    break;
                }
            }

            /**
             % 与临时航迹进行关联，然后直接跳过该探测点迹，因为该临时航迹会在后续事件中进行处理
                % 当IsRequest = 0时，因为已经跳过该点迹，无需继续执行该操作
                if IsRequest
                    for n = 1:length(TemporaryRouteLst)
                        % [注意]：无需对同一调度周期内的点/航迹进行关联
                        Distance = RouteDistance(PointLst(j), TemporaryRouteLst(n), RMParam);
                        if Distance <= RMParam.G0
                            IsRequest = 0;
                            break;
                        end
                    end
                end
             * 
             */
            if (IsRequest) {
                auto& TemporaryRouteLst = RouteFusionSingleton::instance().getTemporaryRouteLst();
                for (auto rid : TemporaryRouteLst.getRouteIDs()) {
                    auto rf = TemporaryRouteLst.getRouteFusionOrNull(rid);
                    if (!rf) {
                        continue;
                    }
                    auto Distance = RouteDistance(ResultPoint, rf);
                    if (Distance <= this->mparparam_->RMParam_.G0) {
                        IsRequest = false;
                        break;
                    }
                }
            }

            /**
                if IsRequest
                    % 已经在当前编排波位上完成探测判决，并且不属于任何确认或临时航迹，因此需要生成一条临时航迹
                    [TempRoute,TempRouteID] = TemporaryRouteCreate(PointLst(j),TempRouteID,RMParam);
                    
                    % 已经在当前编排波位上完成探测判决，并且需要在发射目标的位置申请一个确认照射波束
                    BeamReq = BeamRequestGen('CRB',-1,TempRoute.RouteID,PointLst(j).az,PointLst(j).el,CurFrame);
                    
                    % 将该波束请求加入确认照射波束请求列表中
                    ConfirmLst = [ConfirmLst,BeamReq];
                    
                    % 同时将该航迹加入临时航迹列表中
                    TemporaryRouteLst = [TemporaryRouteLst,TempRoute];
                    
                    % [注意]：或者可以选取SNR最大的N个点迹加入波束请求列表
                    % 由于已经对PointLst按照SNR大小进行了降序处理，直接取该点迹序列前N个点即可
                    EventGenBRNum = EventGenBRNum + 1;
                    if j > RMParam.MaxEventGenBRNum  % if EventGenBRNum > SCParam.MaxEventGenBRNum
                        break;
                    end
                end
             * 
             */
            if (IsRequest) {
                auto TempRoute = this->TemporaryRouteCreate(ResultPoint);
                mpar::BeamEventSingleton::instance().BeamRequestGen("CRB",
                                                                    -1,
                                                                    TempRoute->RouteID_,
                                                                    ResultPoint->az,
                                                                    ResultPoint->el,
                                                                    this->gValues_.gCurSimFrame(),
                                                                    this);
                EventGenBRNum += 1;
                if (EventGenBRNum > this->mparparam_->RMParam_.MaxEventGenBRNum) {
                    break;
                }
            }
        }

    }
}

void MPARRuntime::PostProcessCRB(ScheduleEvent * event)
{
    /**
     % 找出当前确认波束对应的临时航迹编号
        ind = FindTempRouteByRouteID(TemporaryRouteLst, gEventLst(i).RouteID);
        % 增加波束照射次数，表明已经完成了一次完整的探测过程，后续执行数据处理与判决
        TemporaryRouteLst(ind).DwellCount = TemporaryRouteLst(ind).DwellCount + 1;
     */
    auto& TemporaryRouteLst = RouteFusionSingleton::instance().getTemporaryRouteLst();

    auto routeId = event->RouteID_;
    auto route = TemporaryRouteLst.getRouteFusionOrNull(routeId);
    if (route) {
        route->DwellCount += 1;
    } else {
        return;
    }

    auto result = mpar::RadarExecutionResultSingleton::instance().getRadarExecutionResult(BEAM_REQ_CRB);
    result->Usage++;
    auto ResultPointLst = result->OriginalPointList_;
    auto& ResultPoints = ResultPointLst->getOriginalPoints();

    /**
     % 保存一次回波信息
        if TemporaryRouteLst(ind).TargetID == SelectTarID && ~isempty(Sig)
            Envelop = Sig;
        end

        % 保存评估结果信息(在线评估)
        if TemporaryRouteLst(ind).TargetID == SelectTarID && ~isempty(EvaRes)
            RadarEva = EvaRes;
        end 
    */

    // 暂时不做选择显示，而是直接全部计算出来后，再做决定
    if (route->TargetID_ == this->mparparam_->SimEnv.SelectTarID && !result->Sig.is_empty()) {
//        result->Sig = route->Sig;
        mpar::RadarExecutionResultSingleton::instance().enqueueSigEnvelope(result->Sig);
    }

    if (route->TargetID_ == this->mparparam_->SimEnv.SelectTarID && !result->Eva.is_empty()) {
//        this->RadarEva_ = route->Eva_;
        // auto result = mpar::RadarExecutionResultSingleton::instance().getRadarExecutionResult(BEAM_REQ_CRB);
        mpar::RouteFusionSingleton::instance().enqueueParameters(this->gValues_.gSimTime(), result->Usage);
    }

    /**
     * if ~isempty(PointLst)
         if length(TemporaryRouteLst(ind).OriginalPointLst) < 3
     */
    if (!ResultPoints.isEmpty()) {
        if (route->OriginalPointList_->getOriginalPointListSize() < 3) {
            /**
                if length(TemporaryRouteLst(ind).OriginalPointLst) == 1
                    % 仅有一个点，执行航迹起始操作，通过距离最近准则来判决
                    % [注意]：更为严格的起始需要在RouteStart中增加一个门限判决
                    TemporaryRouteLst = RouteStart(TemporaryRouteLst,ind,PointLst,RMParam);
                elseif length(TemporaryRouteLst(ind).OriginalPointLst) == 2
                    % 临时航迹已经积累两个点迹，需要执行航迹滤波器起始操作了
                    TemporaryRouteLst = CurrentFilterStart(TemporaryRouteLst,ind,PointLst,RMParam);
                end
            */
           switch (route->OriginalPointList_->getOriginalPointListSize()) {
               case 1:
                    this->RouteStart(route, ResultPointLst);
                   break;
               case 2:
                   this->CurrentFilterStart(route, ResultPointLst);
                   break;
               default:
                   break;
           }

           /**
                % 执行临时航迹终结判决
                IsTerminate = RouteEnd(TemporaryRouteLst(ind),RMParam,'Temporary');
           */
           auto IsTerminate = this->RouteEnd(route, "Temporary");

            /**
               if IsTerminate
                    % 直接从临时航迹列表中删除该临时航迹(因为已标识为终止)
                    TemporaryRouteLst(ind) = [];
                else
                    % 重新生成一个确认波束
                    % [注意]：当RouteStart不成功时，波束照射位置不变，仍在该位置处照射
                    BeamReq = BeamRequestGen('CRB',-1,gEventLst(i).RouteID,TemporaryRouteLst(ind).az,TemporaryRouteLst(ind).el,CurFrame);

                    % 加入确认照射波束请求列表中
                    ConfirmLst = [ConfirmLst,BeamReq];
                end
             */
            if (IsTerminate) {
               // reset the whole route
               //route->reset();
               TemporaryRouteLst.removeRouteFusion(route->RouteID_);
            } else {
                mpar::BeamEventSingleton::instance().BeamRequestGen("CRB",
                                                                    -1,
                                                                    event->RouteID_,
                                                                    route->az,
                                                                    route->el,
                                                                    this->gValues_.gCurSimFrame(),
                                                                    this);
            }

            // 处理航点数量小于3结束
        } else {
            // 处理航点数量大于等于3
            /**
                % 实现点迹与临时航迹的关联操作
                [IsAssociated,TemporaryRouteLst] = RouteAssociation(PointLst,TemporaryRouteLst,ind,RMParam);
             *
             */
            auto IsAssociated = RouteAssociation(route, ResultPointLst);

            if (IsAssociated) {

                /**
                    % 更新当前航迹状态
                    % [注意]：航迹中的az和el两个字段也已经在函数中进行了修改
                    TemporaryRouteLst(ind) = RouteTrack(TemporaryRouteLst(ind),'UPDATE',RMParam);
                 */
                RouteTrack(route, "UPDATE");

                /**
                 *
                    % 判决是否满足转为跟踪的条件
                    IsConfirm = RouteConfirm(TemporaryRouteLst(ind),RMParam);
                 */
                auto IsConfirm = RouteConfirm(route);

                /**
                    if IsConfirm
                        % 已经转为确认，创建一条新的确认航迹
                        [ConfirmRoute,ConfirmRouteID] = ConfirmRouteCreate(TemporaryRouteLst(ind),ConfirmRouteID);
                        
                        % 生成跟踪波束请求
                        BeamReq = BeamRequestGen('TRB',-1,ConfirmRoute.RouteID,ConfirmRoute.az,ConfirmRoute.el,CurFrame);
                        
                        % 加入确认照射波束请求列表中
                        TrackLst = [TrackLst,BeamReq];
                        
                        % 添加至确认航迹列表中(具有完全相同的数据结构，无需更改)
                        ConfirmRouteLst = [ConfirmRouteLst, ConfirmRoute];
                        
                        % 最后从临时航迹中删除该航迹，相应地临时航迹列表将动态更新
                        TemporaryRouteLst(ind) = [];
                    else
                        % 尚不满足转换为确认航迹的条件，需要重新生成一个确认波束请求
                        BeamReq = BeamRequestGen('CRB',-1,gEventLst(i).RouteID,TemporaryRouteLst(ind).az,TemporaryRouteLst(ind).el,CurFrame);
                        
                        % 将其加入确认照射波束请求列表中
                        ConfirmLst = [ConfirmLst,BeamReq];
                    end 
                */
                if (IsConfirm) {
                    // % 已经转为确认，创建一条新的确认航迹
                    // % 添加至确认航迹列表中(具有完全相同的数据结构，无需更改)
                    auto newRoute = this->ConfirmRouteCreate(route);

                    // % 生成跟踪波束请求
                    // % 加入确认照射波束请求列表中
                    mpar::BeamEventSingleton::instance().BeamRequestGen("TRB",
                                                                        -1,
                                                                        newRoute->RouteID_,
                                                                        newRoute->az,
                                                                        newRoute->el,
                                                                        this->gValues_.gCurSimFrame(),
                                                                        this);
                    // % 最后从临时航迹中删除该航迹，相应地临时航迹列表将动态更新
                    TemporaryRouteLst.removeRouteFusion(route->RouteID_);
                } else {

                    // % 尚不满足转换为确认航迹的条件，需要重新生成一个确认波束请求
                    // % 将其加入确认照射波束请求列表中
                    mpar::BeamEventSingleton::instance().BeamRequestGen("CRB",
                                                                        -1,
                                                                        event->RouteID_,
                                                                        route->az,
                                                                        route->el,
                                                                        this->gValues_.gCurSimFrame(),
                                                                        this);

                }



                // 结束处理IsAssociated==true
            } else {
                // 结束处理IsAssociated==false
                /**
                    IsTerminate = RouteEnd(TemporaryRouteLst(ind),RMParam,'Temporary');

                    if IsTerminate
                        TemporaryRouteLst(ind) = [];
                    else
                        % 重新生成一个确认波束请求
                        BeamReq = BeamRequestGen('CRB',-1,gEventLst(i).RouteID,TemporaryRouteLst(ind).az,TemporaryRouteLst(ind).el,CurFrame);

                        % 加入确认照射波束请求列表中
                        ConfirmLst = [ConfirmLst,BeamReq];
                    end
                 */
                auto IsTerminate = RouteEnd(route, "Temporary");

                if (IsTerminate) {
                    TemporaryRouteLst.removeRouteFusion(route->RouteID_);
                } else {
                    mpar::BeamEventSingleton::instance().BeamRequestGen("CRB",
                                                                        -1,
                                                                        event->RouteID_,
                                                                        route->az,
                                                                        route->el,
                                                                        this->gValues_.gCurSimFrame(),
                                                                        this);
                }
            }
        }
    } else {
        /**
            % 本次确认搜索未发现目标，需要执行航迹终结的判决
            TemporaryRouteLst(ind).AssoState = [TemporaryRouteLst(ind).AssoState,0];
            TemporaryRouteLst(ind).AssoState(1) = []; % 删除第一个状态，确保序列长度固定

            IsTerminate = RouteEnd(TemporaryRouteLst(ind),RMParam,'Temporary');

            if IsTerminate
                TemporaryRouteLst(ind) = [];
            else
                % 重新生成一个确认波束请求
                BeamReq = BeamRequestGen('CRB',-1,gEventLst(i).RouteID,TemporaryRouteLst(ind).az,TemporaryRouteLst(ind).el,CurFrame);

                % 加入至确认照射波束请求列表中
                ConfirmLst = [ConfirmLst,BeamReq];
            end
         */

        route->AssoState_.push_back(0);
        route->AssoState_.pop_front();

        auto IsTerminate = RouteEnd(route, "Temporary");

        if (IsTerminate) {
            TemporaryRouteLst.removeRouteFusion(route->RouteID_);
        } else {
            mpar::BeamEventSingleton::instance().BeamRequestGen("CRB",
                                                                -1,
                                                                event->RouteID_,
                                                                route->az,
                                                                route->el,
                                                                this->gValues_.gCurSimFrame(),
                                                                this);
        }
    }
}

void MPARRuntime::PostProcessTRB(ScheduleEvent * event)
{
    /**
    Usage(1) = Usage(1) + 1;
            
    % 找出当前照射波束对应的确认航迹
    ind = FindConfirmRouteByRouteID(ConfirmRouteLst, gEventLst(i).RouteID);
    % 增加波束照射次数
    ConfirmRouteLst(ind).DwellCount = ConfirmRouteLst(ind).DwellCount + 1;
     * 
     * 
    */
    auto& ConfirmRouteLst = RouteFusionSingleton::instance().getConfirmRouteLst();

    auto routeId = event->RouteID_;
    // % 找出当前照射波束对应的确认航迹
    auto route = ConfirmRouteLst.getRouteFusionOrNull(routeId);
    if (route) {
        // % 增加波束照射次数
        route->DwellCount += 1;
    } else {
        return;
    }

    auto result = mpar::RadarExecutionResultSingleton::instance().getRadarExecutionResult(BEAM_REQ_TRB);
    result->Usage++;
    auto ResultPointLst = result->OriginalPointList_;

    /**
     % 保存一次回波信息
    if ConfirmRouteLst(ind).TargetID == SelectTarID && ~isempty(Sig)
        Envelop = Sig;
    end
    
    % 保存评估结果信息(在线评估)
    if ConfirmRouteLst(ind).TargetID == SelectTarID && ~isempty(EvaRes)
        RadarEva = EvaRes;
    end
     * 
     */
    if (route->TargetID_ == this->mparparam_->SimEnv.SelectTarID && !result->Sig.is_empty()) {
        mpar::RadarExecutionResultSingleton::instance().enqueueSigEnvelope(result->Sig);
    }

    if (route->TargetID_ == this->mparparam_->SimEnv.SelectTarID && !result->Eva.is_empty()) {
        mpar::RouteFusionSingleton::instance().enqueueParameters(this->gValues_.gSimTime(), result->Usage);
    }

    /**
     % 执行点迹与确认航迹的关联操作
    % [注意]：在关联之后，要进行航迹滤波的操作，包括预测/更新
    % [注意]：由于未对PointLst的长度进行校验，需要在函数内部进行判决！
    [IsAssociated,ConfirmRouteLst] = RouteAssociation(PointLst,ConfirmRouteLst,ind,RMParam);
    
     *
    */
    auto IsAssociated = RouteAssociation(route, ResultPointLst);

    if (IsAssociated) {

        /**
         * % 更新当前航迹状态
            ConfirmRouteLst(ind) = RouteTrack(ConfirmRouteLst(ind),'UPDATE',RMParam);
         * 
        */
        RouteTrack(route, "UPDATE");

        /**
         * 
         * 
         % 已经成功关联，继续发送跟踪的波束请求
            BeamReq = BeamRequestGen('TRB',-1,ConfirmRouteLst(ind).RouteID,ConfirmRouteLst(ind).az,ConfirmRouteLst(ind).el,CurFrame);
            
            % 加入确认照射波束请求列表中
            TrackLst = [TrackLst,BeamReq];
        */
        mpar::BeamEventSingleton::instance().BeamRequestGen("TRB",
                                                            -1,
                                                            route->RouteID_,
                                                            route->az,
                                                            route->el,
                                                            this->gValues_.gCurSimFrame(),
                                                            this);

         /**
          % 【新增】假设积累一定帧周期后，执行一次距离像处理
            if mod(ConfirmRouteLst(ind).DwellCount,20) == 1
                BeamReq = BeamRequestGen('RRB',-1,ConfirmRouteLst(ind).RouteID,ConfirmRouteLst(ind).az,ConfirmRouteLst(ind).el,CurFrame);
                
                % 将其加入至成像请求列表中
                RRPLst = [RRPLst,BeamReq];
            end
          * 
         */
        if (route->DwellCount % 20 == 1) {
            //std::cout << "RRB created" << std::endl;
            mpar::BeamEventSingleton::instance().BeamRequestGen("RRB",
                                                                -1,
                                                                route->RouteID_,
                                                                route->az,
                                                                route->el,
                                                                this->gValues_.gCurSimFrame(),
                                                                this);

        }

        /**
         % 【新增】假设积累一定帧周期后，执行一次速度跟踪处理
                if mod(ConfirmRouteLst(ind).DwellCount,10) == 1
                    BeamReq = BeamRequestGen('VRB',-1,ConfirmRouteLst(ind).RouteID,ConfirmRouteLst(ind).az,ConfirmRouteLst(ind).el,CurFrame);
                    
                    % 将其加入至成像请求列表中
                    VTrackLst = [VTrackLst,BeamReq];
                end
        */
        if (route->DwellCount % 10 == 1) {
            mpar::BeamEventSingleton::instance().BeamRequestGen("VRB",
                                                                -1,
                                                                route->RouteID_,
                                                                route->az,
                                                                route->el,
                                                                this->gValues_.gCurSimFrame(),
                                                                this);
        }

    } else {

        /**
         % 判决是否已经处于失跟状态
            % [注意]：对于确认航迹，当失跟之后不是直接转到终结判断，而是转到失踪处理！
            IsLost = LostTrackDecision(ConfirmRouteLst(ind),RMParam);
         * 
         * 
        */
        auto IsLost = LostTrackDecision(route);

        /**
         if IsLost
            % 产生补充照射波束请求
            % 因为已经完成了航迹滤波的预测，在预测位置处进行补充照射，这里进行了简化处理，更为严格的处理是需要产生四个波束或者九个波束
            BeamReq = BeamRequestGen('LRB',-1,ConfirmRouteLst(ind).RouteID,ConfirmRouteLst(ind).az,ConfirmRouteLst(ind).el,CurFrame);
            
            % 加入确认照射波束请求列表中
            LostLst = [LostLst,BeamReq];
        else
            % 已经完成了预测，继续完成跟踪操作
            BeamReq = BeamRequestGen('TRB',-1,ConfirmRouteLst(ind).RouteID,ConfirmRouteLst(ind).az,ConfirmRouteLst(ind).el,CurFrame);
            
            % 加入确认照射波束请求列表中
            TrackLst = [TrackLst,BeamReq];
        end
        */
        if (IsLost) {
            mpar::BeamEventSingleton::instance().BeamRequestGen("LRB",
                                                                -1,
                                                                route->RouteID_,
                                                                route->az,
                                                                route->el,
                                                                this->gValues_.gCurSimFrame(),
                                                                this);
        } else {
            mpar::BeamEventSingleton::instance().BeamRequestGen("TRB",
                                                                -1,
                                                                route->RouteID_,
                                                                route->az,
                                                                route->el,
                                                                this->gValues_.gCurSimFrame(),
                                                                this);
        }


    }

}

void MPARRuntime::PostProcessRRB(ScheduleEvent *event,
                                 const arma::mat &TargetPos,
                                 const arma::mat &TargetVel,
                                 const arma::vec& TargetRCS)
{
    /**
        % 【新增】距离像成像操作
        % 找到发出成像请求的航迹号
        ind = FindConfirmRouteByRouteID(ConfirmRouteLst, gEventLst(i).RouteID);

        % 获取其对应的目标编号
        TargetID = ConfirmRouteLst(ind).TargetID;

        % 传入该目标的全部状态，执行成像操作
        % 并将相关提取结果全部存入航迹状态中了
        ConfirmRouteLst(ind) = RRPProcess(ConfirmRouteLst(ind),gEventLst(i),TargetPos(:,TargetID),TargetVel(:,TargetID),TargetRCS(TargetID),MPARParam);
        Usage(2) = Usage(2) + 1;
     */

    auto& ConfirmRouteLst = RouteFusionSingleton::instance().getConfirmRouteLst();

    auto routeId = event->RouteID_;
    auto route = ConfirmRouteLst.getRouteFusionOrNull(routeId);
    auto TargetID = route->TargetID_;

    auto tpossz = TargetPos.n_cols;
    auto tvelsz = TargetVel.n_cols;
    auto trcssz = TargetRCS.size();
    if (tpossz == tvelsz && tvelsz == trcssz && TargetID >= 0 && TargetID < tpossz) {
        RRPProcess(route, event, TargetPos.col(TargetID), TargetVel.col(TargetID), TargetRCS.at(TargetID));
    }

    auto result = mpar::RadarExecutionResultSingleton::instance().getRadarExecutionResult(BEAM_REQ_RRB);
    result->Usage++;

}

void MPARRuntime::PostProcessVRB(ScheduleEvent *event,
                                 const arma::mat &TargetPos,
                                 const arma::mat &TargetVel,
                                 const arma::vec& TargetRCS)
{
    /**
     % 【新增】通过MTD处理提取目标径向速度
        ind = FindConfirmRouteByRouteID(ConfirmRouteLst, gEventLst(i).RouteID);
        
        % 获取其对应的目标编号
        TargetID = ConfirmRouteLst(ind).TargetID;
        
        % 传入该目标的全部状态，执行速度跟踪操作
        % 并将相关提取结果全部存入航迹状态中了
        ConfirmRouteLst(ind) = MTDProcess(ConfirmRouteLst(ind),gEventLst(i),TargetPos(:,TargetID),TargetVel(:,TargetID),TargetRCS(TargetID),MPARParam);
        Usage(6) = Usage(6) + 1;
    * 
    */
    auto& ConfirmRouteLst = RouteFusionSingleton::instance().getConfirmRouteLst();

    auto routeId = event->RouteID_;
    auto route = ConfirmRouteLst.getRouteFusionOrNull(routeId);
    auto TargetID = route->TargetID_;

    auto tpossz = TargetPos.n_cols;
    auto tvelsz = TargetVel.n_cols;
    auto trcssz = TargetRCS.size();
    if (tpossz == tvelsz && tvelsz == trcssz && TargetID >= 0 && TargetID < tpossz) {
        MTDProcess(route, event, TargetPos.col(TargetID), TargetVel.col(TargetID), TargetRCS.at(TargetID));
    }

    auto result = mpar::RadarExecutionResultSingleton::instance().getRadarExecutionResult(BEAM_REQ_VRB);
    result->Usage++;

}

void MPARRuntime::PostProcessLRB(ScheduleEvent *event)
{
    /**
     Usage(5) = Usage(5) + 1;
            
    % 找出当前照射波束对应的确认航迹
    ind = FindConfirmRouteByRouteID(ConfirmRouteLst, gEventLst(i).RouteID);
    % 增加波束照射次数
    ConfirmRouteLst(ind).DwellCount = ConfirmRouteLst(ind).DwellCount + 1; 
     *
    */
    auto& ConfirmRouteLst = RouteFusionSingleton::instance().getConfirmRouteLst();

    auto routeId = event->RouteID_;
    // % 找出当前照射波束对应的确认航迹
    auto route = ConfirmRouteLst.getRouteFusionOrNull(routeId);
    if(nullptr == route)
    {
        return;
    }
    if (route) {
        // % 增加波束照射次数
        route->DwellCount += 1;
    }

    auto result = mpar::RadarExecutionResultSingleton::instance().getRadarExecutionResult(BEAM_REQ_LRB);
    result->Usage++;
    auto ResultPointLst = result->OriginalPointList_;
//    auto points = ResultPointLst->getOriginalPoints();

    /**
     % 执行点迹与确认航迹的关联操作
        % [注意]：在关联之后，要进行航迹滤波的操作，包括预测/更新
        [IsAssociated,ConfirmRouteLst] = RouteAssociation(PointLst,ConfirmRouteLst,ind,RMParam);
        
        if IsAssociated
            % 更新当前航迹状态
            ConfirmRouteLst(ind) = RouteTrack(ConfirmRouteLst(ind),'UPDATE',RMParam);
            
            % 转回跟踪状态
            BeamReq = BeamRequestGen('TRB',-1,ConfirmRouteLst(ind).RouteID,ConfirmRouteLst(ind).az,ConfirmRouteLst(ind).el,CurFrame);
            
            % 加入确认照射波束请求列表中
            TrackLst = [TrackLst,BeamReq];
        else
            % 终结该确认航迹，并添加至保留航迹中(以便事后分析)
            ReserveRouteLst = [ReserveRouteLst,ConfirmRouteLst(ind)];
            ConfirmRouteLst(ind) = [];
        end 
     * 
    */
    auto IsAssociated = RouteAssociation(route, ResultPointLst);

    if (IsAssociated) {
        RouteTrack(route, "UPDATE");

        mpar::BeamEventSingleton::instance().BeamRequestGen("TRB",
                                                            -1,
                                                            route->RouteID_,
                                                            route->az,
                                                            route->el,
                                                            this->gValues_.gCurSimFrame(),
                                                            this);
    } else {
        // 终结该确认航迹，并添加至保留航迹中(以便事后分析)
        auto& reserveRouteLst = RouteFusionSingleton::instance().getReserveRouteLst();
        auto newRoute = reserveRouteLst.createAndAppendRouteFusion(route->RouteID_);
        newRoute->from(route);
        ConfirmRouteLst.removeRouteFusion(route->RouteID_);
    }

}

void MPARRuntime::PostProcessIRB()
{
}

RouteFusion *MPARRuntime::TemporaryRouteCreate(OriginalPoint *Point)
{
    /**
        route.RouteID = TempRouteID; % 临时航迹编号
        route.TargetID = Point.TargetID; % 该航迹对应的目标编号(不一定能够获取)
     */
    auto& TemporaryRouteLst = mpar::RouteFusionSingleton::instance().getTemporaryRouteLst();
    auto routeID = this->gValues_.gTempRouteID();
    auto route = TemporaryRouteLst.createAndAppendRouteFusion(routeID);
    if (!route) {
#if (defined(_WIN32)||defined(_WIN64)) /* WINDOWS */
        char const* const ex = "Bad Route Allocation in TemporaryRouteCreate";
        throw std::exception(ex);
#else /* UNIX */
#endif
    }
    route->TargetID_ = Point->TargetID;

    // % 航迹关联状态是后续执行航迹关联的关键依据
    // route.AssoState = zeros(1,RMParam.Temp2ConfirmWindow);
    // route.AssoState(end) = 1;
    auto& rmparam = this->mparparam_->RMParam_;

    route->AssoState_.clear();
    for (auto jasso = 0; jasso < rmparam.Temp2ConfirmWindow; ++jasso) {
        route->AssoState_.push_back(0);
    }
    route->AssoState_[rmparam.Temp2ConfirmWindow - 1] = 1;

    // % 执行航迹滤波器初始化操作
    auto& filter = route->Filter_;
    CurrentFilterInitialize(&filter, rmparam.AzCoverCenter, rmparam.FrontInclineAngle, 0.05, 25.0);

    /**
     
        M = zeros(6,1);
        % [注意]：因为并没有速度信息，用该状态变量进行预测时，将有可能出现跟踪中断的情形
        M(1) = Point.r*cos(Point.RadarEl)*cos(Point.RadarAz);
        M(3) = Point.r*sin(Point.RadarEl);
        M(5) = Point.r*cos(Point.RadarEl)*sin(Point.RadarAz);

        P = diag([100^2,10^2,100^2,10^2,100^2,10^2]);
        route.Filter.M = M; % 状态变量
        route.Filter.P = P; % 协方差矩阵
    * 
    */
    arma::vec M = arma::zeros(6, 1);
    M(0) = Point->r * std::cos(Point->RadarEl) * std::cos(Point->RadarAz);
    M(2) = Point->r * std::sin(Point->RadarEl);
    M(4) = Point->r * std::cos(Point->RadarEl) * std::sin(Point->RadarAz);

    arma::mat P = arma::diagmat(arma::vec{std::pow(100.0, 2), std::pow(10.0, 2), std::pow(100.0, 2), std::pow(10.0, 2), std::pow(100.0, 2), std::pow(10.0, 2)});
    filter.M = M;
    filter.P = P;

    /**
     % 补充航迹其它参数
        route.PredictCenter = [M(1);M(3);M(5)]; % 预测目标位置[Xt,Yt,Zt]中心值
        route.Threshold = 100.0; % 波门门限值，更合理的情形是针对临时/确认航迹有所差异
        route.TargetSpeed = norm([M(2),M(4),M(6)]); % 目标飞行速度大小
        route.VelocityDirection = atan2(M(6),M(2)); % 目标速度方向(实际上是在XOZ平面内的投影分量)
        route.RadicalSpeed = 0.0; % 径向速度测量值(通过MTD处理获取)
        route.FilterdPointLst = [M(1);M(3);M(5)]; % 它实际上是一个列表，当前仅有一个值
        route.QualityIndex = 0.0;
        route.OriginalPointLst = Point; % 初始点仅有一个，实际上是一个列表
     * 
     */
    route->PredictCenter_ = arma::vec{M(0), M(2), M(4)};
    route->Threshold_ = 100.0;
    route->TargetSpeed_ = arma::norm(arma::vec{M(1), M(3), M(5)});
    route->VelocityDirection_ = std::atan2(M(5), M(1));
    route->RadicalSpeed_ = 0.0;
    route->FilteredPointLst_.append(arma::vec3{M(0), M(2), M(4)});
    route->trimRuntimeHistory(lavic_runtime_mpar_route_history_limit());
    route->QualityIndex_ = 0.0;

    route->OriginalPointList_->createAndAppendOriginalPoint(Point);
    const double d2r = arma::datum::pi / 180.0;
    //std::cout << "point aerr 4353: "<<std::endl;// << Point->AErr.real() / d2r << "\n";

    /**
     % 滤波精度评估使用(在确认航迹中才会真正地赋值)
        route.PosEstErr = zeros(3,1); % 位置滤波误差(分别为三轴位置分量)
        route.PolarEstErr = zeros(3,1); % 位置滤波误差(分别为距离、方位角和俯仰角)
        route.VelEstErr = zeros(3,1); % 速度滤波误差(三轴速度分量)
        route.EstCov = zeros(6,1); % 分别为三轴位置、三轴速度估计估计协方差均方根
     */
    route->PosEstErr = arma::zeros(3, 1);
    route->PolarEstErr = arma::zeros(3, 1);
    route->VelEstErr = arma::zeros(3, 1);
    route->EstCov = arma::zeros(6, 1);

    /**
     % 最新关联点在天线球坐标系内的位置(波束编排使用)
        % [注意]：一定要把这里的az和el与点迹中的RadarAz和RadarEl区分开来，它们是在天线阵面坐标系内表述的
        route.az = Point.az;
        route.el = Point.el;

        % 增加波束照射次数，这个字段是用来衡量事件调度的一个重要指标
        route.DwellCount = 1;
     */
    route->az = Point->az;
    route->el = Point->el;

    route->DwellCount = 1;

    /**
     % 增加了距离像相关内容
        route.RRPFlag = 0; % 距离像更新标识位
        route.RRP.rres = []; % 对应的距离戳信息，m
        route.RRP.rrp = []; % 对应的一维距离像，相对幅度值，注意有两维(真实值、距离像模板)
        route.RRP.Nscatter = []; % 对应的散射强点个数，注意有两维
        route.RRP.Length = []; % 提取出的径向长度，注意有两维
        route.RRP.Tind = []; % 提取距离像对应的时间戳信息，s
        route.RRP.Coeff = []; % 计算的关联概率矩阵
     */
    route->RRPFlag = 0;
    route->RRP.rres = arma::mat();
    route->RRP.rrp = arma::mat();
    route->RRP.Nscatter = arma::mat();
    route->RRP.Length = arma::mat();
    route->RRP.Tind.clear();
    route->RRP.Coeff = arma::mat();
    
    /**
     % 增加了MTD处理相关内容
        route.MTDFlag = 0;
        route.RDMap.rres = []; % 距离维
        route.RDMap.fres = []; % 频率(多普勒)维
        route.RDMap.RDData = []; % 提取的距离-多普勒二维图
     */
    route->MTDFlag = 0;
    route->RDMap.rres = arma::mat();
    route->RDMap.fres = arma::mat();
    route->RDMap.RDData = arma::cx_mat();
    
    // increment TempRouteID
    this->gValues_.incTempRouteID();

    return route;
}

RouteFusion *MPARRuntime::ConfirmRouteCreate(RouteFusion *route)
{
    auto& ConfirmRouteLst = RouteFusionSingleton::instance().getConfirmRouteLst();
    auto cfmId = this->gValues_.gConfirmRouteID();
    auto newRoute = ConfirmRouteLst.createAndAppendRouteFusion(cfmId);
    if (!newRoute) {
#if (defined(_WIN32)||defined(_WIN64)) /* WINDOWS */
        char const* const ex = "Bad Route Allocation in ConfirmRouteCreate";
        throw std::exception(ex);
#else /* UNIX */
#endif
    }
    /**
        %ConfirmRouteCreate

        ConfirmRoute = Route;

        ConfirmRoute.RouteID = ConfirmRouteID;
        ConfirmRouteID = ConfirmRouteID + 1;
     */
    
    newRoute->from(route);
    newRoute->RouteID_ = cfmId;
    this->gValues_.incConfirmRouteID();

    return newRoute;
}

void MPARRuntime::GlobalValues::initSimTime(double simTime, double dSimTime)
{
    this->gSimTime_ = simTime;
    this->gSimTimeDelta_ = dSimTime;
}

double MPARRuntime::GlobalValues::gSimTime() const
{
    return gSimTime_;
}

int MPARRuntime::GlobalValues::gCurSimFrame() const
{
    return gCurSimFrame_;
}

int MPARRuntime::GlobalValues::gTempRouteID() const
{
    return gTempRouteID_;
}

int MPARRuntime::GlobalValues::gConfirmRouteID() const
{
    return gConfirmRouteID_;
}

UUID MPARRuntime::GlobalValues::gUUID() const
{
    return gUUID_;
}

void MPARRuntime::GlobalValues::incSimTime()
{
    this->gSimTime_ += this->gSimTimeDelta_;
}

void MPARRuntime::GlobalValues::incTempRouteID()
{
    this->gTempRouteID_++;
}

void MPARRuntime::GlobalValues::incConfirmRouteID()
{
    this->gConfirmRouteID_++;
}

void MPARRuntime::GlobalValues::incCurSimFrame()
{
    this->gCurSimFrame_++;
}

void MPARRuntime::GlobalValues::incUUID()
{
    this->gUUID_++;
}

}   // namespace mpar
