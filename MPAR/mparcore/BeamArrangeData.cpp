#include "BeamArrangeData.h"
#include "ParameterSettings/MPARParam.h"
#include <QMap>
#include "Utilities/CoordTrans.h"

namespace mpar {

BeamArrangeData::BeamArrangeData(QObject *parent)
    : QObject{parent}
{

}

void BeamArrangeData::BeamArrange(MPARParam *mparparam)
{
    /**
     * 
     function BeamLst = BeamArrange(MPARParam)
    %BeamArrange  执行波位编排操作，输出完整的波位编排列表，供执行常规搜索使用
    % 输入参数：
    %   MPARParam   相控阵雷达技战术参数
    % 输出参数：
    %   BeamLst     经过编排的搜索波位列表

    RowsNum = 1.0/sin(MPARParam.BeamWidthEl); % 对应于Alpha增量
    ColsNum = 1.0/sin(MPARParam.BeamWidthAz); % 对应于Beta增量

    BeamUUID = 1; % 唯一标识的波位码

    if strcmp(MPARParam.ArrangeMode,'TRIANGLE')
        RowsNum = RowsNum*2/sqrt(3);
    end

    RowsNum = ceil(2*RowsNum+1);
    ColsNum = ceil(2*ColsNum+1);

    SingleRows = (RowsNum-1)/2;
    SingleCols = (ColsNum-1)/2;

    */

    double RowsNum = 1.0 / sin(mparparam->BeamWidthEl);
    double ColsNum = 1.0 / sin(mparparam->BeamWidthAz);

    int BeamUUID = 1;

    if (mparparam->ArrangeMode == "TRIANGLE") {
        RowsNum = RowsNum * 2 / sqrt(3);
    }

    RowsNum = ceil(2 * RowsNum + 1);
    ColsNum = ceil(2 * ColsNum + 1);

    float SingleRows = (RowsNum - 1.0f) / 2.0f;
    float SingleCols = (ColsNum - 1.0f) / 2.0f;

    /*

    if strcmp(MPARParam.ArrangeMode,'RECTANGLE')
        % 采用矩形编排方式
        for i = -SingleRows:SingleRows
            for j = -SingleCols:SingleCols
                % 在正弦空间坐标系内进行波束编排
                Beam.rt = 1.0;
                Beam.alpha = i*sin(MPARParam.BeamWidthAz);
                Beam.beta = j*sin(MPARParam.BeamWidthEl);
                BeamInSine(i+SingleRows+1,j+SingleCols+1) = Beam;
            end
        end
    elseif strcmp(MPARParam.ArrangeMode,'TRIANGLE')
        % 采用三角形编排方式
        for i = -SingleRows:SingleRows
            for j = -SingleCols:SingleCols
                % 在正弦空间坐标系内进行波束编排
                Beam.rt = 1.0;
                Beam.alpha = i*MPARParam.BeamWidthAz + 0.5*MPARParam.BeamWidthAz*(mod(abs(j),2));
                Beam.beta = j*MPARParam.BeamWidthEl*sqrt(3)/2.0;
                BeamInSine(i+SingleRows+1,j+SingleCols+1) = Beam;
            end
        end
    end

    */

   struct BeamInSine {
       double rt_;
       double alpha_;
       double beta_;
    };

   float loop_epsilon = 1.0e-20;

    // preallocate the BeamInSine
    QMap<int, QMap<int, BeamInSine>> beamInSine;

    if (mparparam->ArrangeMode == "RECTANGLE") {
       for (float i = -SingleRows; i - SingleRows < loop_epsilon; i += 1.0) {
           for (float j = -SingleCols; j - SingleCols < loop_epsilon; j += 1.0) {
                BeamInSine beam;
                beam.rt_ = 1.0;
                beam.alpha_ = i * sin(mparparam->BeamWidthAz);
                beam.beta_ = j * sin(mparparam->BeamWidthEl);
                beamInSine[i + SingleRows + 1][j + SingleCols + 1] = beam;
            }
        }
    } else if (mparparam->ArrangeMode == "TRIANGLE") {
        for (float i = -SingleRows; i - SingleRows < loop_epsilon; i += 1.0) {
            for (float j = -SingleCols; j - SingleCols < loop_epsilon; j += 1.0) {
                BeamInSine beam;
                beam.rt_ = 1.0;
                beam.alpha_ = i * mparparam->BeamWidthAz + 0.5 * mparparam->BeamWidthAz * (fmod(fabs(j) , 2.0));
                beam.beta_ = j * mparparam->BeamWidthEl * sqrt(3.0) / 2.0;
                beamInSine[i + SingleRows + 1][j + SingleCols + 1] = beam;
            }
        }
    }

    /*

        BeamLst = []; % 经过编排之后的波形（以结构体形式呈现便于后续获取）

        % 在雷达球坐标系中表示的阵列天线位置
        AntennaPos.rt = 1.0;
        AntennaPos.az = MPARParam.AzCoverCenter;
        AntennaPos.el = MPARParam.FrontInclineAngle;

        % 进行坐标变换，以判决是否满足覆盖空域要求
        for i = -SingleRows:SingleRows
            for j = -SingleCols:SingleCols
                % 取出正弦空间下的波位编排值
                Beam = BeamInSine(i+SingleRows+1,j+SingleCols+1);
                
                if ~isempty(Beam.rt)
                    % 将其转换至阵面球坐标系中
                    BeamCoord = zeros(3,1);
                    BeamCoord(1) = Beam.rt;
                    BeamCoord(2) = Beam.alpha;
                    BeamCoord(3) = Beam.beta;
                    
                    % 执行坐标转换操作
                    BeamInAnteCart = SinCart2AnteCart(BeamCoord);
                    BeamInAntePolar = AnteCart2AntePolar(BeamInAnteCart);
                    BeamInRadarPolar = AntePolar2RadarPolar(BeamInAntePolar, AntennaPos.az, AntennaPos.el);
                    azimuth = BeamInRadarPolar(2); % 雷达站心系内的方位角
                    elevation = BeamInRadarPolar(3); % 雷达站心系内的俯仰角
                    
                    % 是否落入方位监视区内
                    FlagAZ = azimuth >= MPARParam.AzCoverCenter - 1.0*MPARParam.AzCoverRange && azimuth <= MPARParam.AzCoverCenter + 1.0*MPARParam.AzCoverRange;
                    % 是否落入俯仰监视区内
                    FlagEL = elevation >= MPARParam.MinElCoverAngle && elevation <= MPARParam.MaxElCoverAngle;
                    
                    % 同时满足上述条件后，将其保存至列表中(注意ScanBeam的结构体定义)
                    if and(FlagAZ,FlagEL)
                        ScanBeam.BeamID = BeamUUID; % 唯一的波控码(对应于实际系统中各T/R阵元的相移量)
                        ScanBeam.alpha = Beam.alpha; % 正弦空间坐标系内的alpha值
                        ScanBeam.beta = Beam.beta; % 正弦空间坐标系内的beta值
                        ScanBeam.BeamAzAngle = BeamInAntePolar(2); % 天线阵面坐标系内的波束方位角
                        ScanBeam.BeamElAngle = BeamInAntePolar(3); % 天线阵面坐标系内的波束俯仰角
                        ScanBeam.RadarAz = BeamInRadarPolar(2); % 雷达站坐标系内的波束方位角
                        ScanBeam.RadarEl = BeamInRadarPolar(3); % 雷达站坐标系内的波束俯仰角
                        
                        BeamLst = [BeamLst,ScanBeam];
                        
                        BeamUUID = BeamUUID + 1;
                    end
                end
            end
        end

        % 已经完成波位编排，将其加入到对应的列表中
        BeamArrangeNum = length(BeamLst);

        end
     * 
     */

    double AntennaPos_rt = 1.0;
    double AntennaPos_az = mparparam->AzCoverCenter;
    double AntennaPos_el = mparparam->FrontInclineAngle;

    for (float i = -SingleRows; i - SingleRows < loop_epsilon; i += 1.0f) {
        for (float j = -SingleCols; j - SingleCols < loop_epsilon; j += 1.0f) {
            BeamInSine& beam = beamInSine[i + SingleRows + 1][j + SingleCols + 1];

            if (beam.rt_ != 0) {

                arma::vec3 BeamCoord;
                BeamCoord(0) = beam.rt_;
                BeamCoord(1) = beam.alpha_;
                BeamCoord(2) = beam.beta_;

                arma::vec3 BeamInAnteCart = CoordTrans::SinCart2AnteCart(BeamCoord);
                arma::vec3 BeamInAntePolar = CoordTrans::AnteCart2AntePolar(BeamInAnteCart);
                arma::vec3 BeamInRadarPolar = CoordTrans::AntePolar2RadarPolar(BeamInAntePolar, AntennaPos_az, AntennaPos_el);
                double azimuth = BeamInRadarPolar(1);
                double elevation = BeamInRadarPolar(2);

                // 是否落入方位监视区内
                bool FlagAZ = azimuth >= mparparam->AzCoverCenter - 1.0 * mparparam->AzCoverRange && azimuth <= mparparam->AzCoverCenter + 1.0 * mparparam->AzCoverRange;
                // 是否落入俯仰监视区内
                bool FlagEL = elevation >= mparparam->MinElCoverAngle && elevation <= mparparam->MaxElCoverAngle;

                // 同时满足上述条件后，将其保存至列表中(注意ScanBeam的结构体定义)
                if (FlagAZ && FlagEL) {
                    this->addBeamUnit(BeamUUID,
                                      beam.alpha_,
                                      beam.beta_,
                                      BeamInAntePolar (1),
                                      BeamInAntePolar (2),
                                      BeamInRadarPolar(1),
                                      BeamInRadarPolar(2));
                    BeamUUID = BeamUUID + 1;
                }
            }
        }
    }


}

void BeamArrangeData::reorderBeamUnits()
{
    std::sort(this->beamIdsOrdered_.begin(),
              this->beamIdsOrdered_.end());
}

void BeamArrangeData::addBeamUnit(BeamIDType BeamID,
                                  BeamAngleType alpha,
                                  BeamAngleType beta,
                                  BeamAngleType BeamAzAngle,
                                  BeamAngleType BeamElAngle,
                                  RadarAngleType RadarAz,
                                  RadarAngleType RadarEl)
{


    if (!this->beam_arrange_hash_.contains(BeamID)) {
        auto bunit = new BeamUnit(this);
        bunit->BeamID_ = BeamID;
        bunit->alpha_ = alpha;
        bunit->beta_ = beta;
        bunit->BeamAzAngle_ = BeamAzAngle;
        bunit->BeamElAngle_ = BeamElAngle;
        bunit->RadarAz_ = RadarAz;
        bunit->RadarEl_ = RadarEl;
        this->beam_arrange_hash_.insert(BeamID, bunit);
        this->beamIdsOrdered_.append(BeamID);
    }
}

BeamUnit *BeamArrangeData::getBeamUnitOrNull(BeamIDType BeamID)
{
    if (this->beam_arrange_hash_.contains(BeamID)) {
        return this->beam_arrange_hash_.value(BeamID);
    } else {
        return nullptr;
    }
}

int BeamArrangeData::getBeamArrangeNum()
{
    return this->beam_arrange_hash_.size();
}

void BeamArrangeData::purgeBeamUnits()
{
    qDeleteAll(this->beam_arrange_hash_);
    this->beam_arrange_hash_.clear();
    this->beamIdsOrdered_.clear();
}

QList<BeamIDType> BeamArrangeData::getBeamIdsOrdered() const
{
    return beamIdsOrdered_;
}

BeamUnit::BeamUnit(QObject *parent)
    : QObject{parent}
{

}

}


