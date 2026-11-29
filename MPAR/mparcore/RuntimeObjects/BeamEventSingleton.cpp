#include "BeamEventSingleton.h"
#include "ParameterSettings/MPARParam.h"
#include "BeamArrangeData.h"
#include "MPARGlobals.h"

#include "loghelper.h"
#include <algorithm>
#include <cstdlib>

namespace {
bool lavic_runtime_mpar_trace_log_enabled()
{
    const char* value = std::getenv("LAVIC_RUNTIME_MPAR_TRACE_LOG");
    return value && value[0] != '\0' && !(value[0] == '0' && value[1] == '\0');
}
}

mpar::BeamRequestOptionHelper2 mpar::BeamEventSingleton::BeamRequestOptionName2Enum_;
QHash<mpar::BeamRequestOptions, int> mpar::BeamEventSingleton::beamEventNums_;
QHash<mpar::BeamRequestOptions, QList<mpar::BeamEventBase*>> mpar::BeamEventSingleton::beamEventCaches_;
//QHash<mpar::BeamRequestOptions, QList<mpar::BeamEventBase*>> mpar::BeamEventSingleton::beamEventCachesRecycle_;

namespace mpar {

namespace {
void deleteBeamEventNow(BeamEventBase *event)
{
    delete event;
}

void deleteBeamEventsPrefix(QList<BeamEventBase*> &events, int count)
{
    const int removeCount = std::max(0, std::min(count, events.size()));
    for(int i = 0; i < removeCount; ++i)
    {
        deleteBeamEventNow(events.at(i));
    }
    if(removeCount > 0)
    {
        events.erase(events.begin(), events.begin() + removeCount);
    }
}

void deleteAndClearBeamEvents(QList<BeamEventBase*> &events)
{
    qDeleteAll(events);
    events.clear();
}
}

BeamEventBase::BeamEventBase(QObject* parent)
    : QObject(parent)
{

}

BeamEventBase::BeamEventBase(EventType event_type,
                             BeamIDType beam_id,
                             RouteIDType route_id,
                             BeamAngleType beam_az_angle,
                             BeamAngleType beam_el_angle,
                             ProdFrameType prod_frame,
                             QObject* parent)
    : QObject(parent)
    , EventType_(event_type)
    , BeamID_(beam_id)
    , RouteID_(route_id)
    , BeamAzAngle_(beam_az_angle)
    , BeamElAngle_(beam_el_angle)
    , ProdFrame_(prod_frame)
{

}

BeamEventSingleton &BeamEventSingleton::instance()
{
    static BeamEventSingleton instance;
    return instance;
}

void BeamEventSingleton::initBeamRequests(MPARParam *mparparam, ProdFrameType frameId, QObject* beamEventParent)
{

    auto beamReqGen = [&beamEventParent, this](BeamUnit * bu, ProdFrameType frameId){
        /**
            *
            *  %BeamRequestGen     依据传入的参数，生成一个新的波束照射请求
            % 输入参数：
            %   Type        波束请求类型
            %   BeamID      该请求波束对应的波位编码(仅例行搜索时使用)
            %   RouteID     波束请求相对应的航迹编号(在不同的请求类型中，它对应的含义不同)
            %   BeamAz      天线阵面球坐标系内的波束方位角
            %   BeamEl      天线阵面球坐标系内的波束俯仰角
            %   Frame       该波束请求发出时对应的处理帧数(作为该波束请求的寿命属性，过期的请求将被定期清理)
            % 输出参数：
            %   BeamReq     产生的新的波束请求

            BeamReq.EventType = Type;
            BeamReq.BeamID = BeamID;
            BeamReq.RouteID = RouteID;
            BeamReq.BeamAzAngle = BeamAz; % 天线阵面坐标系内表述的波束方位角(rad)
            BeamReq.BeamElAngle = BeamEl; % 天线阵面坐标系内表述的波束俯仰角(rad)
            BeamReq.ProdFrame = Frame; % 该波束请求发出的雷达工作帧周期
        */

        /**
            *
            *
            % 新生成一个波束请求(详见波束请求的结构体定义)
            BeamReq = BeamRequestGen('SRB',BeamArrangeLst(i).BeamID,-1,BeamArrangeLst(i).BeamAzAngle,BeamArrangeLst(i).BeamElAngle,CurSimFrame);

        */
            auto bev = new BeamEventBase{"SRB",
                                bu->BeamID_,
                                -1,
                                bu->BeamAzAngle_,
                                bu->BeamElAngle_,
                                frameId,
                                beamEventParent
            };
        getBeamEventStorageRef(BEAM_REQ_SRB).append(bev);
    };
    auto beamIds = mparparam->getBeamArrangeData()->getBeamIdsOrdered();
    for (auto beamId : beamIds) {
        auto bu = mparparam->getBeamArrangeData()->getBeamUnitOrNull(beamId);
        if (bu) {
            beamReqGen(bu, frameId);
        }
    }
}


QList<BeamEventBase*> &BeamEventSingleton::getBeamEventStorageRef(BeamRequestOptions beamEventOption)
 {
    if(beamEventOption == BEAM_REQ_TRB)
    {
        if(lavic_runtime_mpar_trace_log_enabled())
        {
            std::stringstream ss;
            ss << "-----------------------length of beamEventCaches_[beamEventOption] = " << beamEventCaches_[beamEventOption].size() << "\n";
            TRACE_LOG_PRINT_EX2(ss);
        }
    }
    return beamEventCaches_[beamEventOption];
}

void BeamEventSingleton::appendBeamEvent(const EventType event_type,
                                         const BeamIDType beam_id,
                                         const RouteIDType route_id,
                                         const BeamAngleType beam_az_angle,
                                         const BeamAngleType beam_el_angle,
                                         const ProdFrameType prod_frame,
                                         QObject *parent)
{
    auto beamEventOption = BeamRequestOptionName2Enum_[event_type];
    auto be = new BeamEventBase(event_type,
                                beam_id,
                                route_id,
                                beam_az_angle,
                                beam_el_angle,
                                prod_frame,
                                parent);
    this->beamEventCaches_[beamEventOption].append(be);
    if(beamEventOption == BEAM_REQ_TRB)
    {
        //std::cout << "-----------------------appendBeamEvent" << std::endl;
    }
}

void BeamEventSingleton::removeBeamEvent(BeamRequestOptions beamEventOption, int indexToRemove)
{
    // remove the event from the list by index
    if (indexToRemove >= 0 && indexToRemove < beamEventCaches_[beamEventOption].size()) {
        auto be = beamEventCaches_[beamEventOption][indexToRemove];
        deleteBeamEventNow(be);
        if(beamEventOption == BEAM_REQ_TRB) {
            if(lavic_runtime_mpar_trace_log_enabled())
            {
                std::stringstream ss;
                ss << "-----------------------removeBeamEvent 1 \n";
                TRACE_LOG_PRINT_EX2(ss);
            }
        }
        beamEventCaches_[beamEventOption].removeAt(indexToRemove);
    }
}

void BeamEventSingleton::BeamRequestGen(const EventType event_type,
                                        const BeamIDType beam_id,
                                        const RouteIDType route_id,
                                        const BeamAngleType beam_az_angle,
                                        const BeamAngleType beam_el_angle,
                                        const ProdFrameType prod_frame,
                                        QObject *parent)
{
    appendBeamEvent(event_type,
                    beam_id,
                    route_id,
                    beam_az_angle,
                    beam_el_angle,
                    prod_frame,
                    parent);
}

void BeamEventSingleton::purgeBeamEvents(BeamRequestOptions beamEventOption)
{
    deleteAndClearBeamEvents(this->beamEventCaches_[beamEventOption]);
    if(lavic_runtime_mpar_trace_log_enabled())
    {
        std::stringstream ss;
        ss << "-----------------------removeBeamEvent 2 \n";
        TRACE_LOG_PRINT_EX2(ss);
    }

}

void BeamEventSingleton::purgeBeamEvents(BeamRequestOptions beamEventOption,
                                         int                size) {
    // 删掉开头的size个list对象
    // 使用迭代器删除开头size个list对象
    if(beamEventOption == BEAM_REQ_TRB)
    {
        if(lavic_runtime_mpar_trace_log_enabled())
        {
            std::stringstream ss;
            ss << "size = " << size << "\n";
            ss << "beamEventCache_[beamEventOption].size() = " << beamEventCaches_[beamEventOption].size() << "\n";
            TRACE_LOG_PRINT_EX2(ss);
        }
    }
    auto it = this->beamEventCaches_[beamEventOption].begin();
    for (auto i = 0; i < size && it != this->beamEventCaches_[beamEventOption].end(); ++i) {
        auto be = *it;
        deleteBeamEventNow(be);
        if(beamEventOption == BEAM_REQ_TRB)
            //std::cout << "-----------------------removeBeamEvent 3" << std::endl;
        it = this->beamEventCaches_[beamEventOption].erase(it);
    }
    if(beamEventOption == BEAM_REQ_TRB)
    {
        if(lavic_runtime_mpar_trace_log_enabled())
        {
            std::stringstream ss;
            ss  << "beamEventCache_[beamEventOption].size() after purge = " << beamEventCaches_[beamEventOption].size() << "\n";
            TRACE_LOG_PRINT_EX2(ss);
        }
    }
}

void BeamEventSingleton::circleShiftBeamEvents(
    BeamRequestOptions beamEventOption, int size) {
    
    // make the circle shift of the list
    for (auto r = 0; r < size && !this->beamEventCaches_[beamEventOption].isEmpty(); ++r) {
        auto e = this->beamEventCaches_[beamEventOption].takeFirst();
        this->beamEventCaches_[beamEventOption].append(e);
        if(beamEventOption == BEAM_REQ_TRB)
        {
            if(lavic_runtime_mpar_trace_log_enabled())
            {
                std::stringstream ss;
                ss  << "-----------------------shift"<< "\n";
                TRACE_LOG_PRINT_EX2(ss);
            }
        }
    }
}

const QHash<BeamRequestOptions, int> &
BeamEventSingleton::updateAndGetBeamEventNums(int ASBeamNum, int MaxEventNum) {
    /**
     *  %************************************
        % 1.计算上述所有类型波束请求的总数目
        %************************************
        SearchNum = ASBeamNum;
        ConfirmNum = length(ConfirmLst);
        TrackNum = length(TrackLst);
        RRPNum = length(RRPLst);
        VTrackNum = length(VTrackLst);
        LostNum = length(LostLst);
     * 
     */
    auto SearchNum = ASBeamNum;
    auto ConfirmNum = beamEventCaches_[BEAM_REQ_CRB].size();
    auto TrackNum   = beamEventCaches_[BEAM_REQ_TRB].size();
    auto RRPNum     = beamEventCaches_[BEAM_REQ_RRB].size();
    auto VTrackNum  = beamEventCaches_[BEAM_REQ_VRB].size();
    auto LostNum    = beamEventCaches_[BEAM_REQ_LRB].size();

    //     % 所有波束请求数目
    // TotalNum = SearchNum + ConfirmNum + TrackNum + RRPNum + VTrackNum + LostNum;
    auto TotalNum = SearchNum + ConfirmNum + TrackNum + RRPNum + VTrackNum + LostNum;

    if(TotalNum > MaxEventNum) {
        int d = TotalNum - MaxEventNum;
        if(RRPNum > d) {
            deleteBeamEventsPrefix(beamEventCaches_[BEAM_REQ_RRB], d);
        } else {
            deleteAndClearBeamEvents(beamEventCaches_[BEAM_REQ_RRB]);
            d -= RRPNum;
            if(VTrackNum > d) {
                deleteBeamEventsPrefix(beamEventCaches_[BEAM_REQ_VRB], d);
            } else {
                deleteAndClearBeamEvents(beamEventCaches_[BEAM_REQ_VRB]);
                d -= VTrackNum;
                if(ConfirmNum > d) {
                    deleteBeamEventsPrefix(beamEventCaches_[BEAM_REQ_CRB], d);
                } else {
                    deleteAndClearBeamEvents(beamEventCaches_[BEAM_REQ_CRB]);
                    d -= ConfirmNum;
                }
            }
        }
    }
    RRPNum     = beamEventCaches_[BEAM_REQ_RRB].size();
    VTrackNum  = beamEventCaches_[BEAM_REQ_VRB].size();
    ConfirmNum = beamEventCaches_[BEAM_REQ_CRB].size();

    TotalNum = SearchNum + ConfirmNum + TrackNum + RRPNum + VTrackNum + LostNum;

    /**
     *  %************************************
        % 2.按比例分配各种类型波束的波位数量
        %************************************
        % 向上取整，可有效处理请求数量为1的列表
        RENum = ceil(MaxEventNum*RRPNum/TotalNum);
        if RENum > RRPNum
            RENum = RRPNum;
        end

        VENum = ceil(MaxEventNum*VTrackNum/TotalNum);
        if VENum > VTrackNum
            VENum = VTrackNum;
        end

        CENum = ceil(MaxEventNum*ConfirmNum/TotalNum);
        if CENum > ConfirmNum
            CENum = ConfirmNum;
        end

        TENum = ceil(MaxEventNum*TrackNum/TotalNum); 
        if TENum > TrackNum
            TENum = TrackNum;
        end

        LENum = ceil(MaxEventNum*LostNum/TotalNum); 
        if LENum > LostNum
            LENum = LostNum;
        end

        % 安排例行搜索事件
        SENum = MaxEventNum - CENum - TENum - RENum - VENum - LENum;
     * 
     */
    auto RENum = ceil(MaxEventNum*RRPNum/TotalNum);
    if (RENum > RRPNum) {
        RENum = RRPNum;
    }

    auto VENum = ceil(MaxEventNum*VTrackNum/TotalNum);
    if (VENum > VTrackNum) {
        VENum = VTrackNum;
    }

    auto CENum = ceil(MaxEventNum*ConfirmNum/TotalNum);
    if (CENum > ConfirmNum) {
        CENum = ConfirmNum;
    }
    auto TENum = ceil(MaxEventNum*TrackNum/TotalNum);
    if(lavic_runtime_mpar_trace_log_enabled())
    {
        std::stringstream ss;
        ss << "TENum = " << TENum << "\n";
        ss << "TrackNum = " << TrackNum << "\n";
        ss << "TotalNum = " << TotalNum << "\n";
        ss << "---------------------" << "\n";
        ss << "SearchNum = " << SearchNum << "\n";
        ss << "ConfirmNum = " << ConfirmNum << "\n";
        ss << "TrackNum = " << TrackNum << "\n";
        ss << "RRPNum = " << RRPNum << "\n";
        ss << "VTrackNum = " << VTrackNum << "\n";
        ss << "LostNum = " << LostNum << "\n";

        TRACE_LOG_PRINT_EX2(ss);
    }
    if (TENum > TrackNum) {
        TENum = TrackNum;
    }

    auto LENum = ceil(MaxEventNum*LostNum/TotalNum);
    if (LENum > LostNum) {
        LENum = LostNum;
    }

    auto SENum = MaxEventNum - CENum - TENum - RENum - VENum - LENum;

    beamEventNums_[BEAM_REQ_CRB] = CENum;
    beamEventNums_[BEAM_REQ_TRB] = TENum;
    beamEventNums_[BEAM_REQ_RRB] = RENum;
    beamEventNums_[BEAM_REQ_VRB] = VENum;
    beamEventNums_[BEAM_REQ_LRB] = LENum;
    beamEventNums_[BEAM_REQ_SRB] = SENum;

    return beamEventNums_;
}
}
