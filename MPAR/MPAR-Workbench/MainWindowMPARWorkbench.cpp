#include "MainWindowMPARWorkbench.h"
#include "ui_MainWindowMPARWorkbench.h"
#include "DialogLog.h"
#include <QFileDialog>
#include "ParameterSettings/MPARParam.h"
#include "RuntimeObjects/MPARRuntime.h"
#include "RuntimeObjects/ScheduleEventSingleton.h"
#include "RuntimeObjects/RouteFusionSingleton.h"
#include "RuntimeObjects/RadarExecutionResultSingleton.h"
#include "RuntimeObjects/RadarExecutionResult.h"
#include "BeamArrangeData.h"
#include "MotionDataDriver.h"
#include "Utilities/CoordTrans.h"

#include "GaeaComm.h"
#include "gaeactor_comm_interface.h"
#include "RuntimeObjects/MPARRuntime.h"
#include "RuntimeObjects/RouteFusionSingleton.h"
#include "ParameterSettings/MPARParam.h"
#include "proto/protoc/MPARMotionInfo.pb.h"
#include "proto/protoc/CustomTransInfo.pb.h"

#include "MPARGlobals.h"

#define MAX_INTERP 5

MainWindowMPARWorkbench::MainWindowMPARWorkbench(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindowMPARWorkbench)
    , DialogLog_(new DialogLog(this))
    , motion_data_driver_(new mpar::MotionDataDriver(nullptr))
{
    ui->setupUi(this);


    this->setCorner(Qt::BottomLeftCorner, Qt::LeftDockWidgetArea);
    this->setCorner(Qt::BottomRightCorner, Qt::RightDockWidgetArea);

    // add label display to status bar
    this->status_label_->setAlignment(Qt::AlignCenter);
    this->status_label_->setMinimumSize(this->statusBar()->sizeHint());
    this->status_label_->setFrameShape(QFrame::NoFrame);
    this->status_label_->setFrameShadow(QFrame::Plain);
    this->status_label_->setLineWidth(0);
    this->status_label_->setText("Ready");
    this->statusBar()->addPermanentWidget(this->status_label_);

    // make the splitter ratio by default 3:8
    QList<int> sizes;
    sizes.append(3);
    sizes.append(8);
    ui->splitter->setSizes(sizes);

    {
        // show beam arrange
        // %---------------------------------
        // % 2.1 绘制空间波束扫描图基础框架
        // %---------------------------------
        // % 有两种展示方式，一是在正弦空间坐标系内，二是在雷达站球坐标系内展示，本程序采用第一种方式
        // ADisp = figure('PaperType','<custom>','Position',[1 1 1100 610],'Color',[0 0 0]);
        // axes1 = axes('Parent',ADisp,'Color',[0 0 0],'LineWidth',1,'ZColor',[1 0 0],'YColor',[1 0 0],'XColor',[1 0 0]);
        // box(axes1,'on');grid(axes1,'on');hold(axes1,'all');
        // axis([-1.0 1.0 -0.4 0.8]);
        // % axis([-65.0 65.0 -1.0 65.0]);
        // xlabel('\bfAlpha'),ylabel('\bfBeta');
        // % xlabel('\bf方位角(\circ)'),ylabel('\bf俯仰角(\circ)');

        // use qcustomplot to show beam arrange
        // set Color [0 0 0]
        // set axis [-1.0 1.0 -0.4 0.8]
        // set LineWidth 1
        // set ZColor [1 0 0]
        // set YColor [1 0 0]
        // set XColor [1 0 0]
        ui->widgetMPARDisplay->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom | QCP::iSelectPlottables);
        ui->widgetMPARDisplay->xAxis->setRange(-1.0, 1.0);
        ui->widgetMPARDisplay->yAxis->setRange(-0.4, 0.8);
        ui->widgetMPARDisplay->xAxis->setLabel("Alpha");
        ui->widgetMPARDisplay->yAxis->setLabel("Beta");
        ui->widgetMPARDisplay->xAxis->setLabelColor(QColor(255, 0, 0));
        ui->widgetMPARDisplay->yAxis->setLabelColor(QColor(255, 0, 0));
        ui->widgetMPARDisplay->xAxis->setBasePen(QPen(QColor(255, 0, 0), 1));
        ui->widgetMPARDisplay->yAxis->setBasePen(QPen(QColor(255, 0, 0), 1));
        ui->widgetMPARDisplay->xAxis->setTickPen(QPen(QColor(255, 0, 0), 1));
        ui->widgetMPARDisplay->yAxis->setTickPen(QPen(QColor(255, 0, 0), 1));
        ui->widgetMPARDisplay->xAxis->setSubTickPen(QPen(QColor(255, 0, 0), 1));
        ui->widgetMPARDisplay->yAxis->setSubTickPen(QPen(QColor(255, 0, 0), 1));
        ui->widgetMPARDisplay->xAxis->setTickLabelColor(QColor(255, 0, 0));
        ui->widgetMPARDisplay->yAxis->setTickLabelColor(QColor(255, 0, 0));
        // set the graph background color of the graph to black
        ui->widgetMPARDisplay->setBackground(QColor(0, 0, 0));

        // add beam graphs
        this->graph_beam_arrange_ = ui->widgetMPARDisplay->addGraph();
        this->graph_beam_scanning_ = ui->widgetMPARDisplay->addGraph();
    }

    {
        //%----------------------------------
        //% 2.2 绘制雷达PPI显示器基础框架
        //%----------------------------------
        //MaxDetectRange = MPARParam.MaxDetectRange; % 最大显示量程(实际中显示量程和最大作用距离会有所区别)
        //MaxScanAngle = MPARParam.AzCoverRange; % 注意这里的方位角是以雷达阵面法向为基准的
        //RingNum = 10; % 距离环显示数目(可根据显示量程范围进行调整)
        //RingBin = MaxDetectRange/RingNum/1e3; % 距离环对应的距离差(单位为km)
        //angles = pi/2-MaxScanAngle:MPARParam.BeamWidthAz:pi/2+MaxScanAngle; % [注意]:注意这里的角度取值！

        //% 创建PPI显示控件
        auto mparparam = this->motion_data_driver_->mparrt_->mparparam_;
        auto MaxDetectRange = mparparam->MaxDetectRange;
        auto MaxScanAngle = mparparam->AzCoverRange;
        auto RingNum = 10;
        auto RingBin = MaxDetectRange / RingNum / 1e3;
        auto angles = arma::regspace<arma::vec>(arma::datum::pi / 2 - MaxScanAngle, mparparam->BeamWidthAz, arma::datum::pi / 2 + MaxScanAngle);

        //PPIDisp = figure('PaperType','<custom>','Position',[1 1 1100 610]);
        //axesPPI = axes('Parent',PPIDisp,'Position',[0.1019 0.06074 0.8552 0.9011],...
        //    'PlotBoxAspectRatio',[1e+005 1e+005 1],...
        //    'FontSize',12,...
        //    'DataAspectRatio',[1 1 1],...
        //    'Color',[0 0 0]); % [0 0.498 0]
        //box(axesPPI,'on');hold(axesPPI,'all');
        ui->widgetPPIDisplay->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom | QCP::iSelectPlottables);
        ui->widgetPPIDisplay->xAxis->setRange(-MaxDetectRange / 1e3 - 10, MaxDetectRange / 1e3 + 10);
        ui->widgetPPIDisplay->yAxis->setRange(0, MaxDetectRange / 1e3 + 10);
        ui->widgetPPIDisplay->xAxis->setLabel("X(km)");
        ui->widgetPPIDisplay->yAxis->setLabel("Y(km)");
        ui->widgetPPIDisplay->xAxis->setLabelColor(QColor(255, 255, 255));
        ui->widgetPPIDisplay->yAxis->setLabelColor(QColor(255, 255, 255));
        ui->widgetPPIDisplay->xAxis->setBasePen(QPen(QColor(255, 255, 255), 1));
        ui->widgetPPIDisplay->yAxis->setBasePen(QPen(QColor(255, 255, 255), 1));
        ui->widgetPPIDisplay->xAxis->setTickPen(QPen(QColor(255, 255, 255), 1));
        ui->widgetPPIDisplay->yAxis->setTickPen(QPen(QColor(255, 255, 255), 1));
        ui->widgetPPIDisplay->xAxis->setSubTickPen(QPen(QColor(255, 255, 255), 1));
        ui->widgetPPIDisplay->yAxis->setSubTickPen(QPen(QColor(255, 255, 255), 1));
        ui->widgetPPIDisplay->xAxis->setTickLabelColor(QColor(255, 255, 255));
        ui->widgetPPIDisplay->yAxis->setTickLabelColor(QColor(255, 255, 255));
        // set the graph background color of the graph to black
        ui->widgetPPIDisplay->setBackground(QColor(0, 0, 0));


        //for n = 1:RingNum
        //    x = cos(angles)*RingBin*n;
        //    y = sin(angles)*RingBin*n;
        //    plot(axesPPI,x,y,'Color',[128 128 135]/256);
        //    text(x(1),y(1),num2str(RingBin*n),'color','w','parent',axesPPI,'fontSize',12); % 显示距离环刻度
        //end
        //line([0,cos(pi/2-MaxScanAngle)*MaxDetectRange/1e3],[0,sin(pi/2-MaxScanAngle)*MaxDetectRange/1e3],'Color',[128 128 135]/256,'LineWidth',2,'parent',axesPPI);
        //line([0,cos(pi/2+MaxScanAngle)*MaxDetectRange/1e3],[0,sin(pi/2+MaxScanAngle)*MaxDetectRange/1e3],'Color',[128 128 135]/256,'LineWidth',2,'parent',axesPPI);
        //plot(axesPPI,0,0,'+g','MarkerSize',12,'LineWidth',3); % 显示雷达光轴指向
        //set(axesPPI,'xlim',[-MaxDetectRange-10e3 MaxDetectRange+10e3]/1e3, 'ylim', [0 MaxDetectRange+10e3]/1e3);

        
        //% 在PPI控件左上角显示运行信息
        //h_text = annotation(PPIDisp,'textbox',[0.109 0.710869 0.078 0.172],'FitBoxToText','on',...
        //            'String',{['Time(s): ' num2str(0.0)],['Routes: ' num2str(0)],['Frame: ' num2str(0)],['Beams: ' num2str(0)],['Points: ' num2str(0)]},...
        //            'LineStyle','none','EdgeColor','none','Color',[1 1 1],'BackgroundColor','none',...
        //            'FontSize',12,'FontName','Garamond');
        //% 在PPI空间左下角显示各种类型雷达事件数目(当前调度周期内)
        //h_RBNum = annotation(PPIDisp,'textbox',[0.1046 0.124 0.093 0.203],'FitBoxToText','on',...
        //            'String',{['SRBNum: ' num2str(0.0)],['CRBNum: ' num2str(0)],['TRBNum: ' num2str(0)],['RRBNum: ' num2str(0)],['VRBNum: ' num2str(0)],...
        //            ['LRBNum: ' num2str(0)]},'LineStyle','none','EdgeColor','none','Color',[1 1 1],'BackgroundColor','none',...
        //            'FontSize',12,'FontName','Garamond');
        ui->widgetPPIDisplay->legend->setVisible(true);
        ui->widgetPPIDisplay->legend->setFont(QFont("Helvetica", 9));
        ui->widgetPPIDisplay->legend->setBrush(QColor(255, 255, 255, 150));
        ui->widgetPPIDisplay->legend->setBorderPen(QPen(QColor(0, 0, 0, 0)));
        ui->widgetPPIDisplay->legend->setSelectedFont(QFont("Helvetica", 10));
        ui->widgetPPIDisplay->legend->setSelectedTextColor(QColor(255, 0, 0));
        ui->widgetPPIDisplay->legend->setSelectableParts(QCPLegend::spItems); // legend box shall not be selectable, only legend items
        ui->widgetPPIDisplay->legend->setSelectedParts(QCPLegend::spItems); // by default, legend items are selectable, make them unselectable
        ui->widgetPPIDisplay->legend->setSelectableParts(QCPLegend::spNone); // legend box shall not be selectable, only legend items
        ui->widgetPPIDisplay->legend->setSelectedParts(QCPLegend::spNone); // by default, legend items are selectable, make them unselectable

        this->graph_ppi_origin = ui->widgetPPIDisplay->addGraph();
        this->graph_ppi_targets = ui->widgetPPIDisplay->addGraph();
        this->graph_ppi_target_traces = ui->widgetPPIDisplay->addGraph();
    }

    auto init_subgraph = [](QCustomPlot* widget, QString labelx, QString labely, int i, int j){
        QCPAxisRect *subPlot = new QCPAxisRect(widget);
        widget->plotLayout()->addElement(i, j, subPlot); // add subPlot to position (i, j) in the grid
        subPlot->setupFullAxesBox(true);
        auto graph =  widget->addGraph(subPlot->axis(QCPAxis::atBottom), subPlot->axis(QCPAxis::atLeft));
        graph->setLineStyle(QCPGraph::lsLine);
        graph->setPen(QPen(QColor(255, 0, 0)));
        // no scatter style
        graph->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssNone));

        // set x axis label
        subPlot->axis(QCPAxis::atBottom)->setLabel(labelx);
        // set y axis label
        subPlot->axis(QCPAxis::atLeft)->setLabel(labely);
        // set x axis label color
        subPlot->axis(QCPAxis::atBottom)->setLabelColor(QColor(255, 0, 0));
        // set y axis label color
        subPlot->axis(QCPAxis::atLeft)->setLabelColor(QColor(255, 0, 0));
        // set x axis line color
        subPlot->axis(QCPAxis::atBottom)->setBasePen(QPen(QColor(255, 0, 0), 1));
        // set y axis line color
        subPlot->axis(QCPAxis::atLeft)->setBasePen(QPen(QColor(255, 0, 0), 1));
        // set x axis tick color
        subPlot->axis(QCPAxis::atBottom)->setTickPen(QPen(QColor(255, 0, 0), 1));
        // set y axis tick color
        subPlot->axis(QCPAxis::atLeft)->setTickPen(QPen(QColor(255, 0, 0), 1));
        // set x axis subtick color
        subPlot->axis(QCPAxis::atBottom)->setSubTickPen(QPen(QColor(255, 0, 0), 1));
        // set y axis subtick color
        subPlot->axis(QCPAxis::atLeft)->setSubTickPen(QPen(QColor(255, 0, 0), 1));
        // set x axis tick label color
        subPlot->axis(QCPAxis::atBottom)->setTickLabelColor(QColor(255, 0, 0));
        // set y axis tick label color
        subPlot->axis(QCPAxis::atLeft)->setTickLabelColor(QColor(255, 0, 0));
        // set the graph background color of the graph to black
        widget->setBackground(QColor(0, 0, 0));

        return graph;
    };
    {
        ui->widgetParamsShow->plotLayout()->clear();
        // set the graph background color of the graph to black
        ui->widgetParamsShow->setBackground(QColor(0, 0, 0));
        /*
            %-------------------------------------------------
            % 2.3 雷达一次、二次信息显示框架(共显示9幅图像)
            %-------------------------------------------------

            % 1.显示原始回波信号序列
                EchoChart = subplot(3,3,1,'Parent',InfoDisp,'Color',[0 0 0],'LineWidth',1,'ZColor',[1 0 0],'YColor',[1 0 0],'XColor',[1 0 0],'YGrid','on','XGrid','on');
            box(EchoChart,'on'); hold(EchoChart,'on');
            xlabel('\bfRange/km'),ylabel('\bfAmplitude/V');

        */
        this->graph_1st2nd_echochart_331 = init_subgraph(ui->widgetParamsShow, "Range/km", "Amplitude/V", 0, 0);
        this->graph_1st2nd_echochart_331x = init_subgraph(ui->widgetParamsShow, "Range/km", "Amplitude/V", 0, 0);
        


        /*

            % 2.显示经过正交鉴相后的I、Q两路基带信号序列
                    WaveChart = subplot(3,3,2,'Parent',InfoDisp,'Color',[0 0 0],'LineWidth',1,'ZColor',[1 0 0],'YColor',[1 0 0],'XColor',[1 0 0],'YGrid','on','XGrid','on');
            box(WaveChart,'on'); hold(WaveChart,'on');
            xlabel('\bfRange/km'),ylabel('\bfAmplitude/V');

        */
        this->graph_1st2nd_wavechart_332 = init_subgraph(ui->widgetParamsShow, "Range/km", "Amplitude/V", 0, 1);

        /*

            % 3.显示包络检波信号序列(归一化)、动态门限序列，便于直观对比分析
                    EnvChart = subplot(3,3,3,'Parent',InfoDisp,'Color',[0 0 0],'LineWidth',1,'ZColor',[1 0 0],'YColor',[1 0 0],'XColor',[1 0 0],'YGrid','on','XGrid','on');
            box(EnvChart,'on'); hold(EnvChart,'on');
            xlabel('\bfRange/km'),ylabel('\bfEnvelop/Normalized');

        */
        this->graph_1st2nd_envochart_333 = init_subgraph(ui->widgetParamsShow, "Range/km", "Envelop/Normalized", 0, 2);
        /*

            % 4.显示距离误差信息(包括测量误差、滤波估计误差)
                    RErrChart = subplot(3,3,4,'Parent',InfoDisp,'Color',[0 0 0],'LineWidth',1,'ZColor',[1 0 0],'YColor',[1 0 0],'XColor',[1 0 0],'YGrid','on','XGrid','on');
            box(RErrChart,'on'); hold(RErrChart,'on');
            xlabel('\bfTime/s'),ylabel('\bfRange Error/m');

        */
        this->graph_1st2nd_Rerrchart_334 = init_subgraph(ui->widgetParamsShow, "Time/s", "Range Error/m", 1, 0);

        /*

            % 5.显示方位角误差信息(包括测量误差、滤波估计误差)
                    AErrChart = subplot(3,3,5,'Parent',InfoDisp,'Color',[0 0 0],'LineWidth',1,'ZColor',[1 0 0],'YColor',[1 0 0],'XColor',[1 0 0],'YGrid','on','XGrid','on');
            box(AErrChart,'on'); hold(AErrChart,'on');
            xlabel('\bfTime/s'),ylabel('\bfAzimuth Error/\circ');

        */
        this->graph_1st2nd_Aerrchart_335 = init_subgraph(ui->widgetParamsShow, "Time/s", "Azimuth Error/°", 1, 1);

        /*

            % 6.显示俯仰角误差信息(包括测量误差、滤波估计误差)
                    EErrChart = subplot(3,3,6,'Parent',InfoDisp,'Color',[0 0 0],'LineWidth',1,'ZColor',[1 0 0],'YColor',[1 0 0],'XColor',[1 0 0],'YGrid','on','XGrid','on');
            box(EErrChart,'on'); hold(EErrChart,'on');
            xlabel('\bfTime/s'),ylabel('\bfElevation Error/\circ');

        */
        this->graph_1st2nd_Eerrchart_336 = init_subgraph(ui->widgetParamsShow, "Time/s", "Elevation Error/°", 1, 2);

        /*

            % 7.显示三轴位置滤波协方差矩阵
                PosCovChart = subplot(3,3,7,'Parent',InfoDisp,'Color',[0 0 0],'LineWidth',1,'ZColor',[1 0 0],'YColor',[1 0 0],'XColor',[1 0 0],'YGrid','on','XGrid','on');
            box(PosCovChart,'on'); hold(PosCovChart,'on');
            xlabel('\bfTime/s'),ylabel('\bfPosition RMSE/m');

        */
        this->graph_1st2nd_pscvchart_337 = init_subgraph(ui->widgetParamsShow, "Time/s", "Position RMSE/m", 2, 0);

        /*

            % 8.显示三轴速度滤波协方差矩阵
                VelCovChart = subplot(3,3,8,'Parent',InfoDisp,'Color',[0 0 0],'LineWidth',1,'ZColor',[1 0 0],'YColor',[1 0 0],'XColor',[1 0 0],'YGrid','on','XGrid','on');
            box(VelCovChart,'on'); hold(VelCovChart,'on');
            xlabel('\bfTime/s'),ylabel('\bfVelocity RMSE/m/s');

        */
        this->graph_1st2nd_vlcvchart_338 = init_subgraph(ui->widgetParamsShow, "Time/s", "Velocity RMSE/m/s", 2, 1);

        /*

            % 9.显示当前雷达资源占用情况(共五条曲线，对应于五种不同的雷达事件)
                    UsageChart = subplot(3,3,9,'Parent',InfoDisp,'Color',[0 0 0],'LineWidth',1,'ZColor',[1 0 0],'YColor',[1 0 0],'XColor',[1 0 0],'YGrid','on','XGrid','on');
            box(UsageChart,'on'); hold(UsageChart,'on');
            xlabel('\bfTime/s'),ylabel('\bfUsage');

        */
        this->graph_1st2nd_usagchart_339 = init_subgraph(ui->widgetParamsShow, "Time/s", "Usage", 2, 2);

        ui->widgetParamsShow->rescaleAxes();
        ui->widgetParamsShow->replot();
    }

    {
        /**

        %-------------------------------------------------
        % 2.4 雷达效能评估显示框架(共显示9幅图像)
        %-------------------------------------------------
                                                          EvaDisp = figure('PaperType','<custom>','Position',[1 1 1600 900],'Color',[0 0 0]); % 完整的雷达效能评估显示框架

        % 1.显示信噪比变化曲线(包括理论值、综合判决值)
            SNRChart = subplot(2,3,1,'Parent',EvaDisp,'Color',[0 0 0],'LineWidth',1,'ZColor',[1 0 0],'YColor',[1 0 0],'XColor',[1 0 0],'YGrid','on','XGrid','on');
        box(SNRChart,'on'); hold(SNRChart,'on');
        xlabel('\bfTime/s'),ylabel('\bfSNR/dB');

        % 2.显示雷达对特定目标检测概率评估结果(包括理论值、综合判决值)
                PdChart = subplot(2,3,2,'Parent',EvaDisp,'Color',[0 0 0],'LineWidth',1,'ZColor',[1 0 0],'YColor',[1 0 0],'XColor',[1 0 0],'YGrid','on','XGrid','on');
        box(PdChart,'on'); hold(PdChart,'on');
        xlabel('\bfTime/s'),ylabel('\bfProbability');

        % 3.显示测距精度评估值
            RResChart = subplot(2,3,3,'Parent',EvaDisp,'Color',[0 0 0],'LineWidth',1,'ZColor',[1 0 0],'YColor',[1 0 0],'XColor',[1 0 0],'YGrid','on','XGrid','on');
        box(RResChart,'on'); hold(RResChart,'on');
        xlabel('\bfTime/s'),ylabel('\bfRange Resolution/m');

        % 4.显示测角精度评估值
            AResChart = subplot(2,3,4,'Parent',EvaDisp,'Color',[0 0 0],'LineWidth',1,'ZColor',[1 0 0],'YColor',[1 0 0],'XColor',[1 0 0],'YGrid','on','XGrid','on');
        box(AResChart,'on'); hold(AResChart,'on');
        xlabel('\bfTime/s'),ylabel('\bfAngle Resolution/\circ');

        % 5.显示提取出的一维距离像
            RRPChart = subplot(2,3,5,'Parent',EvaDisp,'Color',[0 0 0],'LineWidth',1,'ZColor',[1 0 0],'YColor',[1 0 0],'XColor',[1 0 0],'YGrid','on','XGrid','on');
        box(RRPChart,'on'); hold(RRPChart,'on');
        xlabel('\bfRelative Range/m'),ylabel('\bfRelative Amplitude');

        % 6.显示距离像与模板匹配程度(共包括四条曲线)
                CoeffChart = subplot(2,3,6,'Parent',EvaDisp,'Color',[0 0 0],'LineWidth',1,'ZColor',[1 0 0],'YColor',[1 0 0],'XColor',[1 0 0],'YGrid','on','XGrid','on');
        box(CoeffChart,'on'); hold(CoeffChart,'on');
        xlabel('\bfTime/s'),ylabel('\bfMatch Coeff');

         *
         */

        ui->widgetEvaluationShow->plotLayout()->clear();
        // set the graph background color of the graph to black
        ui->widgetEvaluationShow->setBackground(QColor(0, 0, 0));

        graph_evaluation_SNR_chart_231 = init_subgraph(ui->widgetEvaluationShow, "Time/s", "SNR/dB", 0, 0);
        graph_evaluation_PD__chart_232 = init_subgraph(ui->widgetEvaluationShow, "Time/s", "Probability", 0, 1);
        graph_evaluation_RReschart_233 = init_subgraph(ui->widgetEvaluationShow, "Time/s", "Range Resolution/m", 1, 0);
        graph_evaluation_AReschart_234 = init_subgraph(ui->widgetEvaluationShow, "Time/s", "Angle Resolution/°", 1, 1);
        graph_evaluation_RRP_chart_235 = init_subgraph(ui->widgetEvaluationShow, "Relative Range/m", "Relative Amplitude", 2, 0);
        graph_evaluation_Coefchart_236 = init_subgraph(ui->widgetEvaluationShow, "Time/s", "Match Coeff", 2, 1);

        ui->widgetEvaluationShow->rescaleAxes();
        ui->widgetEvaluationShow->replot();
    }
    
    connect(motion_data_driver_,
            &mpar::MotionDataDriver::sig_motion_data_info,
            this,
            &MainWindowMPARWorkbench::slot_status_bar_display);

    connect(this->motion_data_driver_,
            &mpar::MotionDataDriver::sig_motion_data_draw,
            this,
            &MainWindowMPARWorkbench::slot_motion_data_draw);


    auto max_event_num = get_max_event_number();
    eventTuplePool_ = QVector<mpar::ScheduleEventTuple>(max_event_num);

    // set all widget plots to be scalable
    ui->widgetMPARDisplay->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom | QCP::iSelectPlottables);
    ui->widgetPPIDisplay->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom | QCP::iSelectPlottables);
    ui->widgetParamsShow->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom | QCP::iSelectPlottables);
    ui->widgetEvaluationShow->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom | QCP::iSelectPlottables);


    {
        m_global_timer = std::make_shared<QTimer>();
        connect(m_global_timer.get(), &QTimer::timeout, this, &MainWindowMPARWorkbench::slot_global_timeout);
    }
    test_init_ecal();
    // maximize Window
    this->showMaximized();

}

MainWindowMPARWorkbench::~MainWindowMPARWorkbench()
{
    delete ui;

}

void MainWindowMPARWorkbench::start()
{
}

void MainWindowMPARWorkbench::pause()
{
}

void MainWindowMPARWorkbench::stop()
{
}

#define ECAL_CHANNEL_MPAR_MOTION_UPDATE_STR_SRC ("mpar_motion_update_src")
void MainWindowMPARWorkbench::test_init_ecal()
{
    m_subscribe_channel_mpar_motion_update_cluster_service = gaeactorcomm::GaeactorComm::getInstance()
    .allocProtobufSubscribeTopicChannel<::msg::MPARMotionInfo::msg_MPARMotionInfo_Array>(
        SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_MPAR_MOTION_UPDATE_STR_SRC).c_str());

    gaeactorcomm::GaeactorComm::getInstance().set_protobuf_data_callback<::msg::MPARMotionInfo::msg_MPARMotionInfo_Array>(m_subscribe_channel_mpar_motion_update_cluster_service,
                                                                                                                          std::bind(&MainWindowMPARWorkbench::deal_mpar_motion_update_service_callback,
                                                                                                                                    this,
                                                                                                                                    std::placeholders::_1,
                                                                                                                                    std::placeholders::_2));
    // // if(isAllocChannel(E_TRANS_MSG_TYPE_UPDATETARGETINFO_PUBLISH))
    // {

    //     gaeacomm::GaeaComm::getInstance().conn_channel().appendProtoPublishChannel<::msg::MPARMotionInfo::msg_MPARMotionInfo_Array>(E_TRANS_MSG_TYPE_MPARMOTION_PUBLISH,
    //                                                                                                                                 SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_MPAR_MOTION_UPDATE_STR).c_str());
    // }

    // // if(isAllocChannel(E_TRANS_MSG_TYPE_UPDATETARGETINFO_SUBSCRIBE))
    // {
    //     gaeacomm::GaeaComm::getInstance().conn_channel().appendProtoSubscribeChannel<::msg::MPARMotionInfo::msg_MPARMotionInfo_Array>(E_TRANS_MSG_TYPE_MPARMOTION_SUBSCRIBE,
    //                                                                                                                                   SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_MPAR_MOTION_UPDATE_STR).c_str(),
    //                                                                                                                                   std::bind(&MainWindowMPARWorkbench::deal_mpar_motion_update_service_callback,
    //                                                                                                                                             this,
    //                                                                                                                                             std::placeholders::_1,
    //                                                                                                                                             std::placeholders::_2));
    // }


    // UINT64 allocChannel = (UINT64)(E_TRANS_MSG_TYPE_MPARMOTION_SUBSCRIBE |
    //                                 E_TRANS_MSG_TYPE_MPARMOTION_PUBLISH
    //                                 );

    // gaeacomm::GaeaComm::getInstance().conn_channel().initTransChannel(allocChannel);
}

void MainWindowMPARWorkbench::show_beam_arrange()
{

    // show beam arrange
    // %---------------------------------
    // %-------------------------------------------------------
    // % 3.1 在坐标轴上绘制所有的例行搜索波束，即波位编排规律
    // %-------------------------------------------------------
    // hBeam = zeros(1,BeamArrangeNum);
    // for i = 1:BeamArrangeNum
    //     % 正弦空间坐标系内波位编排
    //     hBeam(i) = plot(axes1,BeamArrangeLst(i).alpha,BeamArrangeLst(i).beta,'o','MarkerSize',11,'Color',[0 1 1]);
    //     % 雷达站球坐标系内波位编排
    //     % hBeam(i) = plot(BeamArrangeLst(i).RadarAz/d2r,BeamArrangeLst(i).RadarEl/d2r,'o','MarkerSize',11,'Color',[0 1 1]);
    // end

    // clear beam arrange graph
    ui->widgetMPARDisplay->removeGraph(this->graph_beam_arrange_);
    this->graph_beam_arrange_ = ui->widgetMPARDisplay->addGraph();
    // Only plot scattered postion of beams, not lines between them
    this->graph_beam_arrange_->setLineStyle(QCPGraph::lsNone);

    auto beamdata = this->motion_data_driver_->mparrt_->mparparam_->getBeamArrangeData();
    auto beamIds = beamdata->getBeamIdsOrdered();
//    std::cout << "# Beams" << beamIds.size() << std::endl;
    for (auto beamid : beamIds) {
        auto beam_unit = beamdata->getBeamUnitOrNull(beamid);
        if (beam_unit) {
            this->graph_beam_arrange_->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssCircle, 11));
            this->graph_beam_arrange_->setPen(QPen(QColor(0, 255, 255)));
            this->graph_beam_arrange_->addData(beam_unit->alpha_, beam_unit->beta_);
        }
    }
    ui->widgetMPARDisplay->replot();
}

void MainWindowMPARWorkbench::show_beam_scanning()
{
    static mpar::BeamRequestOptionHelper2 optionName2Enum;

    // dequeue bulk
    auto max_event_num = get_max_event_number();
    auto& event_queue = mpar::ScheduleEventSingleton::instance();
    for (auto ievent = real_event_num_; ievent < max_event_num; ++ievent) {
        auto& tuple = eventTuplePool_[real_event_num_];
        auto success = event_queue.tryDequeueRadarEvent(tuple);
        if (success) {
            real_event_num_++;
        }
    }

    if (real_event_num_ != max_event_num) {
        return;
    }

    ui->widgetMPARDisplay->removeGraph(this->graph_beam_scanning_);
    this->graph_beam_scanning_ = ui->widgetMPARDisplay->addGraph();
    // no lines between scattered circles
    this->graph_beam_scanning_->setLineStyle(QCPGraph::lsNone);

    for (auto iev = 0; iev < real_event_num_; ++iev) {

        // get the event reference
        auto& event = this->eventTuplePool_[iev];

        /**

        % 取出该事件对应的波束位置（天线阵面球坐标系内）
            BeamCoord = zeros(3,1);
            BeamCoord(1) = 1.0;
            BeamCoord(2) = gEventLst(i).BeamAzAngle;
            BeamCoord(3) = gEventLst(i).BeamElAngle;

            % 执行坐标转换操作，转换至正弦空间坐标系内
            BeamInSine = AntePolar2Sine(BeamCoord);
            % 进一步转换至雷达站球坐标系内
            % BeamInRadar = AntePolar2RadarPolar(BeamCoord,MPARParam.AzCoverCenter,MPARParam.FrontInclineAngle);

            % 依据事件类型进行处理
            switch gEventLst(i).EventType
                case 'SRB'
                    % 对应于例行搜索事件，用绿色来表示
                    Color = [0 1 0];
                case 'CRB'
                    % 对应于确认事件，用黄色来表示
                    Color = [1 1 0];
                case 'TRB'
                    % 对应于跟踪事件，用红色来表示
                    Color = [1 0 0];
                case 'RRB'
                    % 对应于距离像处理事件，用蓝色来表示
                    Color = [0 0 1];
                case 'LRB'
                    % 对应于失跟波束，用白色来表示
                    Color = [1 1 1];
                otherwise
                    % 不执行任何操作处理
                    Color = [1 0 0];
            end

            % 用不同的颜色来标注当前波束，正弦空间坐标系内表示
            hEvent(i) = plot(axes1,BeamInSine(2),BeamInSine(3),'ko','MarkerSize',11,'MarkerFaceColor',Color);

            % 雷达站球坐标系内表示
            % hEvent(i) = plot(BeamInRadar(2)/d2r,BeamInRadar(3)/d2r,'ko','MarkerSize',11,'MarkerFaceColor',Color);
        * 
        */

        mpar::BeamAngleType             &BeamAzAngle_ = std::get<0>(event);
        mpar::BeamAngleType             &BeamElAngle_ = std::get<1>(event);
        mpar::BeamRequestOptions        &option       = std::get<2>(event);
        arma::vec3 beam_coord;
        beam_coord(0) = 1.0;
        beam_coord(1) = BeamAzAngle_;
        beam_coord(2) = BeamElAngle_;

        arma::vec3 beam_in_sine = mpar::CoordTrans::AntePolar2Sine(beam_coord);
        // arma::vec3 beam_in_radar = mpar::CoordTrans::AntePolar2RadarPolar(beam_coord, mparrt->mparparam_->getAzCoverCenter(), mparrt->mparparam_->getFrontInclineAngle());

        QColor color;
        switch (option) {
        case mpar::BeamRequestOptions::BEAM_REQ_SRB:
            color = QColor(0, 255, 0);
            break;
        case mpar::BeamRequestOptions::BEAM_REQ_CRB:
            color = QColor(255, 255, 0);
            break;
        case mpar::BeamRequestOptions::BEAM_REQ_TRB:
            color = QColor(255, 0, 0);
            break;
        case mpar::BeamRequestOptions::BEAM_REQ_RRB:
            color = QColor(0, 0, 255);
            break;
        case mpar::BeamRequestOptions::BEAM_REQ_LRB:
            color = QColor(255, 255, 255);
            break;
        default:
            color = QColor(255, 0, 0);
            break;
        }

        
        // Set the scatter style to filled circles
        QCPScatterStyle scatterStyle;
        scatterStyle.setShape(QCPScatterStyle::ssCircle);
        scatterStyle.setBrush(QBrush(color)); // Set the fill color to blue
        scatterStyle.setSize(10);
        // this->graph_beam_scanning_->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssCircle, 11));
        // this->graph_beam_scanning_->setPen(QPen(color));
        // this->graph_beam_scanning_->setBrush(QBrush(color));
        this->graph_beam_scanning_->setScatterStyle(scatterStyle);
        // fill the scattered circle with color
        
        this->graph_beam_scanning_->addData(beam_in_sine(1), beam_in_sine(2));

    }

    ui->widgetMPARDisplay->replot();

//    {

//        auto& confirmRouteLst = mpar::RouteFusionSingleton::instance().getConfirmRouteLst();
//        auto crids = confirmRouteLst.getRouteIDs(); // % 该周期内所有的确认航迹
//        for (auto crid : crids) {

//        }
//    }

//    {
//        auto& tempRouteLst = mpar::RouteFusionSingleton::instance().getTemporaryRouteLst();
//        auto trids = tempRouteLst.getRouteIDs();
//        for (auto trid : trids) {

//        }
//    }



    // reset real event num accumulations
    auto reset_real_event_num =[this](){
        real_event_num_ = 0;
    };
    reset_real_event_num();

}

void MainWindowMPARWorkbench::show_ppi()
{
    {
        ui->widgetPPIDisplay->removeGraph(this->graph_ppi_targets);
        this->graph_ppi_targets = ui->widgetPPIDisplay->addGraph();
        // no lines between scattered circles
        this->graph_ppi_targets->setLineStyle(QCPGraph::lsNone);
        this->graph_ppi_targets->data().clear();
    }

    // get parameters
    auto mparparam = this->motion_data_driver_->mparrt_->mparparam_;
    // show ppi
    {
        const auto pointlist = mpar::RadarExecutionResultSingleton::instance().getRadarExecutionOriginalListTotal();
        for (const auto Pt : pointlist) {
            /**
            for i = 1:PtNum
                % 取出该点迹对应的位置
                Pt = CurFramePtLst(i);
                Theta = pi/2.0 - (Pt.RadarAz - MPARParam.AzCoverCenter); % 注意这里的角度取值！
                PtX = Pt.r*cos(Theta);
                PtY = Pt.r*sin(Theta);
                % 直接在PPI显示控件上显示该点迹(方框)
                hPts(i) = plot(axesPPI,PtX/1.0e3,PtY/1.0e3,'cs','MarkerSize',4);
            end
         */
            auto Theta = arma::datum::pi / 2.0 - (Pt->RadarAz - mparparam->AzCoverCenter);
            auto PtX = Pt->r * std::cos(Theta);
            auto PtY = Pt->r * std::sin(Theta);
            this->graph_ppi_targets->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssSquare, 4));
            this->graph_ppi_targets->setPen(QPen(QColor(0, 255, 255)));
            this->graph_ppi_targets->addData(PtX/1.0e3, PtY/1.0e3);
        }
    }

//    static quint64 counter = 0;
//    counter++;
//    if (counter % 100 != 0) {
//        return;
//    }

    {
//        ui->widgetPPIDisplay->removeGraph(this->graph_ppi_target_traces);
//        this->graph_ppi_target_traces = ui->widgetPPIDisplay->addGraph();
        // no lines between scattered circles
        this->graph_ppi_target_traces->setLineStyle(QCPGraph::lsNone);
//        this->graph_ppi_target_traces->data().clear();
    }
    
    {
        /**

            CRNum = length(ConfirmRouteLst); % 该周期内所有的确认航迹
            TRNum = length(TemporaryRouteLst); % 该周期内所有的临时航迹
            hCRoutes = zeros(1,CRNum);
            hTRoutes = zeros(1,TRNum);

            % 用红色显示精跟航迹信息
            for i = 1:CRNum
                % 取出该航迹对应的原始点迹列表
                PtLst = ConfirmRouteLst(i).OriginalPointLst;
                PtX = zeros(1,length(PtLst));
                PtY = zeros(1,length(PtLst));
                % [注意]:已经关联上的点可能有多个
                for j = 1:length(PtLst)
                    Theta = pi/2.0 - (PtLst(j).RadarAz - MPARParam.AzCoverCenter); % 注意这里的角度取值！
                    PtX(j) = PtLst(j).r*cos(Theta);
                    PtY(j) = PtLst(j).r*sin(Theta);
                end
                % 考虑对应不同的事件，用不同颜色对点迹进行区分显示
                hCRoutes(i) = plot(axesPPI,PtX/1.0e3,PtY/1.0e3,'r','LineWidth',2);
            end
        *
        */

//        // 单独点绘制
//        auto confirmRouteLst = mpar::RadarExecutionResultSingleton::instance().getRadarExecutionResult(mpar::BEAM_REQ_CRB);
//        auto points = confirmRouteLst->OriginalPointList_->getOriginalPoints();
//        for (auto point : points) {
//            auto Theta = arma::datum::pi / 2.0 - (point->RadarAz - mparparam->AzCoverCenter);
//            auto PtX = point->r * std::cos(Theta);
//            auto PtY = point->r * std::sin(Theta);
//            // draw the trace of the point in red
//            this->graph_ppi_target_traces->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssCircle, 1));
//            this->graph_ppi_target_traces->setPen(QPen(QColor(255, 0, 0)));
//            this->graph_ppi_target_traces->addData(PtX/1.0e3, PtY/1.0e3);
//        }

        // 整条确认航路绘制
        auto cfmtotal = 0;
        auto& ConfirmRouteLst = mpar::RouteFusionSingleton::instance().getConfirmRouteLst();
        for (auto rid : ConfirmRouteLst.getRouteIDs()) {
            auto rf = ConfirmRouteLst.getRouteFusionOrNull(rid);
            if (!rf) {
                continue;
            }
            auto& points = rf->OriginalPointList_->getOriginalPoints();
//            for (auto& point : points)
            if (!points.isEmpty()) {
                auto& point = points.last();
                // point->RealPolar;
                auto Theta = arma::datum::pi / 2.0 - (point->RadarAz - mparparam->AzCoverCenter);
                auto PtX = point->r * std::cos(Theta);
                auto PtY = point->r * std::sin(Theta);
                // draw the trace of the point in red
                this->graph_ppi_target_traces->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssCircle, 1));
                this->graph_ppi_target_traces->setPen(QPen(QColor(255, 0, 0)));
                this->graph_ppi_target_traces->addData(PtX/1.0e3, PtY/1.0e3);
            }
            cfmtotal += points.size();
        }
        //std::cout << "Confirm Point Total:" << cfmtotal << std::endl;
    }



    {
        /**
            
            CRNum = length(ConfirmRouteLst); % 该周期内所有的确认航迹
            TRNum = length(TemporaryRouteLst); % 该周期内所有的临时航迹
            hCRoutes = zeros(1,CRNum);
            hTRoutes = zeros(1,TRNum);
            
        
            % 用黄色显示临时航迹信息
            for i = 1:TRNum
                % 取出该航迹对应的原始点迹列表
                PtLst = TemporaryRouteLst(i).OriginalPointLst;
                PtX = zeros(1,length(PtLst));
                PtY = zeros(1,length(PtLst));
                for j = 1:length(PtLst)
                    Theta = pi/2.0 - (PtLst(j).RadarAz - MPARParam.AzCoverCenter); % 注意这里的角度取值！
                    PtX(j) = PtLst(j).r*cos(Theta);
                    PtY(j) = PtLst(j).r*sin(Theta);
                end
                hTRoutes(i) = plot(axesPPI,PtX/1.0e3,PtY/1.0e3,'y','LineWidth',2);
            end
        *
        */

        // 整条临时航迹绘制
//        auto tmptotal = 0;
//        auto& TemporaryRouteLst = mpar::RouteFusionSingleton::instance().getTemporaryRouteLst();
//        for (auto rid : TemporaryRouteLst.getRouteIDs()) {
//            auto rf = TemporaryRouteLst.getRouteFusionOrNull(rid);
//            if (!rf) {
//                continue;
//            }
//            auto& points = rf->OriginalPointList_->getOriginalPoints();
//            for (auto& point : points) {
//                auto Theta = arma::datum::pi / 2.0 - (point->RadarAz - mparparam->AzCoverCenter);
//                auto PtX = point->r * std::cos(Theta);
//                auto PtY = point->r * std::sin(Theta);
//                // draw the trace of the point in red
//                this->graph_ppi_target_traces->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssCircle, 1));
//                this->graph_ppi_target_traces->setPen(QPen(QColor(255, 255, 0)));
//                this->graph_ppi_target_traces->addData(PtX/1.0e3, PtY/1.0e3);
//            }
//            tmptotal += points.size();
//        }
//        std::cout << "Temporary Point Total:" << tmptotal << std::endl;
    
    }
    

    ui->widgetPPIDisplay->replot();
}

void MainWindowMPARWorkbench::show_1st_2nd_radar_plots()
{

//    auto result = mpar::RadarExecutionResultSingleton::instance().getRadarExecutionResult(mpar::BEAM_REQ_CRB);
//    if (result->Sig.n_elem == 0) {
//        return;
//    }

    auto sigSize = mpar::RadarExecutionResultSingleton::instance().queueSize();
    this->status_label_->setText(QString("Motion Sig Size: %1").arg(QString::number(sigSize)));
    if (sigSize == 0) {
        return;
    }

    auto graph_restyle = [](QCPGraph *  graph){
        graph->setPen(QPen(QColor(0, 255, 0)));
        graph->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssNone));
        graph->rescaleAxes();
    };

    auto graph_restyle_scatter = [](QCPGraph *  graph){
        graph->setPen(QPen(QColor(0, 255, 0)));
        graph->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssCircle, 2));
        graph->setLineStyle(QCPGraph::lsNone);
        graph->rescaleAxes();
    };

    // ::msg::CustomTransInfo::msg_Trans_Element _msg_Trans_Element;
    // _msg_Trans_Element.set_dataname("1111");
    // _msg_Trans_Element.set_datatype(::msg::CustomTransInfo::E_DATATYPE_DOUBLE_TWO_DIMENSINAL_ARRAY);

    // ::msg::CustomTransInfo::msg_Agent_Trans_Two_Dimensional_Array _msg_Agent_Trans_Two_Dimensional_Array;
    // _msg_Agent_Trans_Two_Dimensional_Array.set_agentid("1223");
    // _msg_Agent_Trans_Two_Dimensional_Array.set_sensingmod_sig("1223");
    // static int32_t frameindex = 0;
    // _msg_Agent_Trans_Two_Dimensional_Array.set_packindex(frameindex++);


    for (auto iSig = 0; iSig < sigSize; ++iSig) {
        arma::mat Sig;
        auto ok = mpar::RadarExecutionResultSingleton::instance().tryDequeueSigEnvelope(Sig);
        if (!ok || Sig.n_elem == 0 || iSig != sigSize - 1) {
            continue;
        }

        /**
        tres = Envelop(1,:); % 时间序列
        Rres = 0.5*LightSpeed*tres/1.0e3; % 转换为对应的距离标度(单位为km)
         */
            arma::vec tres = Sig.row(0).t();
            arma::vec rres = 0.5 * arma::datum::c_0 * tres / 1.0e3;

        /**
            % 绘制原始回波信号
            hEcho = plot(EchoChart,Rres,Envelop(2,:),'g',Rres,Envelop(3,:),'c');
         */
        {
            // clear the graph first
            this->graph_1st2nd_echochart_331->data()->clear();
            this->graph_1st2nd_echochart_331x->data()->clear();
            this->graph_1st2nd_wavechart_332->data()->clear();
            this->graph_1st2nd_envochart_333->data()->clear();

            ui->widgetParamsShow->replot();

            //  plot on graph_1st2nd_echochart_331
            //  plot on graph_1st2nd_echochart_331x

            // ::msg::CustomTransInfo::msg_Trans_Two_Dimensional_Array _msg_Trans_Two_Dimensional_Array_part1;
            // _msg_Trans_Two_Dimensional_Array_part1.add_msg_trans_one_dimensional_array_values_desc("时域1");
            // _msg_Trans_Two_Dimensional_Array_part1.add_msg_trans_one_dimensional_array_values_desc("时域2");
            // _msg_Trans_Two_Dimensional_Array_part1.add_msg_trans_one_dimensional_array_values_desc("时域3");
            // _msg_Trans_Two_Dimensional_Array_part1.add_msg_trans_one_dimensional_array_values_desc("时域4");

            ::msg::CustomTransInfo::msg_Trans_One_Dimensional_Array _msg_Trans_One_Dimensional_Array;
            for (int i = 0; i < Sig.n_cols; ++i) {
                this->graph_1st2nd_echochart_331->addData(rres(i), Sig(1, i));
                this->graph_1st2nd_echochart_331x->addData(rres(i), Sig(2, i));
                this->graph_1st2nd_wavechart_332->addData(rres(i), Sig(3, i));
                this->graph_1st2nd_envochart_333->addData(rres(i), Sig(5, i));

                // ////////////////////////////////////////////////////////////////////////////////////////////////////////
                // _msg_Trans_One_Dimensional_Array.set_key(rres(i));
                // _msg_Trans_One_Dimensional_Array.add_values(Sig(1, i));
                // _msg_Trans_One_Dimensional_Array.add_values(Sig(2, i));
                // _msg_Trans_One_Dimensional_Array.add_values(Sig(3, i));
                // _msg_Trans_One_Dimensional_Array.add_values(Sig(5, i));
                // *_msg_Trans_Two_Dimensional_Array_part1.add_values() = std::move(_msg_Trans_One_Dimensional_Array);
                // ////////////////////////////////////////////////////////////////////////////////////////////////////////
            }

            // for (int j = 0; j < _msg_Trans_Two_Dimensional_Array.values_size(); ++j) {
            //     auto key = _msg_Trans_Two_Dimensional_Array.values(j).key();
            //     this->graph_1st2nd_echochart_331->addData(key, _msg_Trans_Two_Dimensional_Array.values(j).values(0));
            //     this->graph_1st2nd_echochart_331x->addData(key, _msg_Trans_Two_Dimensional_Array.values(j).values(1));
            //     this->graph_1st2nd_wavechart_332->addData(key, _msg_Trans_Two_Dimensional_Array.values(j).values(2));
            //     this->graph_1st2nd_envochart_333->addData(key, _msg_Trans_Two_Dimensional_Array.values(j).values(3));
            // }
            // if(_msg_Trans_Two_Dimensional_Array_part1.values_size() != 0)
            // {
            //     *_msg_Agent_Trans_Two_Dimensional_Array.mutable_two_dimensional_array() = std::move(_msg_Trans_Two_Dimensional_Array_part1);
            // }

            graph_restyle(this->graph_1st2nd_echochart_331);
            graph_restyle(this->graph_1st2nd_echochart_331x);
            graph_restyle(this->graph_1st2nd_wavechart_332);
            graph_restyle(this->graph_1st2nd_envochart_333);

            ui->widgetParamsShow->replot();

        }
    }





    auto& routes = mpar::RouteFusionSingleton::instance();
    auto qsz = routes.queueSize();
//    std::cout << "routes queue size: " << qsz << std::endl;
    // ::msg::CustomTransInfo::msg_Trans_Two_Dimensional_Array _msg_Trans_Two_Dimensional_Array_part2;
    // _msg_Trans_Two_Dimensional_Array_part2.add_msg_trans_one_dimensional_array_values_desc("RERR");
    // _msg_Trans_Two_Dimensional_Array_part2.add_msg_trans_one_dimensional_array_values_desc("AERR");
    // _msg_Trans_Two_Dimensional_Array_part2.add_msg_trans_one_dimensional_array_values_desc("EERR");
    // _msg_Trans_Two_Dimensional_Array_part2.add_msg_trans_one_dimensional_array_values_desc("ESTCVPS");
    // _msg_Trans_Two_Dimensional_Array_part2.add_msg_trans_one_dimensional_array_values_desc("ESTCVVL");
    // _msg_Trans_Two_Dimensional_Array_part2.add_msg_trans_one_dimensional_array_values_desc("USAGE");
    for (auto i = 0; i < qsz; ++i) {
        mpar::Radar1st2ndImageParameters params;
        auto ok = routes.tryDequeueRadarEvent(params);
        if (ok) {
            auto time = std::get<mpar::RADAR12IMG_TIME>(params);
            this->graph_1st2nd_Rerrchart_334->addData(time, std::get<mpar::RADAR12IMG_RERR>(params));
            this->graph_1st2nd_Aerrchart_335->addData(time, std::get<mpar::RADAR12IMG_AERR>(params));
            this->graph_1st2nd_Eerrchart_336->addData(time, std::get<mpar::RADAR12IMG_EERR>(params));
            this->graph_1st2nd_pscvchart_337->addData(time, std::get<mpar::RADAR12IMG_ESTCVPS>(params));
            this->graph_1st2nd_vlcvchart_338->addData(time, std::get<mpar::RADAR12IMG_ESTCVVL>(params));
            this->graph_1st2nd_usagchart_339->addData(time, std::get<mpar::RADAR12IMG_USAGE>(params));
            // ////////////////////////////////////////////////////////////////////////////////////////////////////////
            // ::msg::CustomTransInfo::msg_Trans_One_Dimensional_Array _msg_Trans_One_Dimensional_Array;
            // _msg_Trans_One_Dimensional_Array.set_key(time);

            // _msg_Trans_One_Dimensional_Array.add_values(std::get<mpar::RADAR12IMG_RERR>(params));
            // _msg_Trans_One_Dimensional_Array.add_values(std::get<mpar::RADAR12IMG_AERR>(params));
            // _msg_Trans_One_Dimensional_Array.add_values(std::get<mpar::RADAR12IMG_EERR>(params));
            // _msg_Trans_One_Dimensional_Array.add_values(std::get<mpar::RADAR12IMG_ESTCVPS>(params));
            // _msg_Trans_One_Dimensional_Array.add_values(std::get<mpar::RADAR12IMG_ESTCVVL>(params));
            // _msg_Trans_One_Dimensional_Array.add_values(std::get<mpar::RADAR12IMG_USAGE>(params));
            // *_msg_Trans_Two_Dimensional_Array_part2.add_values() = std::move(_msg_Trans_One_Dimensional_Array);
            // ////////////////////////////////////////////////////////////////////////////////////////////////////////

        }
    }
    // for (int j = 0; j < _msg_Trans_Two_Dimensional_Array.values_size(); ++j) {
    //     auto key = _msg_Trans_Two_Dimensional_Array.values(j).key();
    //     this->graph_1st2nd_Rerrchart_334->addData(key, _msg_Trans_Two_Dimensional_Array.values(j).values(0));
    //     this->graph_1st2nd_Aerrchart_335->addData(key, _msg_Trans_Two_Dimensional_Array.values(j).values(1));
    //     this->graph_1st2nd_Eerrchart_336->addData(key, _msg_Trans_Two_Dimensional_Array.values(j).values(2));
    //     this->graph_1st2nd_pscvchart_337->addData(key, _msg_Trans_Two_Dimensional_Array.values(j).values(3));
    //     this->graph_1st2nd_vlcvchart_338->addData(key, _msg_Trans_Two_Dimensional_Array.values(j).values(4));
    //     this->graph_1st2nd_usagchart_339->addData(key, _msg_Trans_Two_Dimensional_Array.values(j).values(5));
    // }
    // if(_msg_Trans_Two_Dimensional_Array_part2.values_size() != 0)
    // {
    //     *_msg_Agent_Trans_Two_Dimensional_Array.mutable_two_dimensional_array() = std::move(_msg_Trans_Two_Dimensional_Array_part2);
    // }

    // std::cout<<_msg_Agent_Trans_Two_Dimensional_Array.DebugString()<<"\n";

    graph_restyle_scatter(this->graph_1st2nd_Rerrchart_334);
    graph_restyle_scatter(this->graph_1st2nd_Aerrchart_335);
    graph_restyle_scatter(this->graph_1st2nd_Eerrchart_336);
    graph_restyle_scatter(this->graph_1st2nd_pscvchart_337);
    graph_restyle_scatter(this->graph_1st2nd_vlcvchart_338);
    graph_restyle_scatter(this->graph_1st2nd_usagchart_339);

    ui->widgetParamsShow->replot();
}

void MainWindowMPARWorkbench::show_evaluation_plots()
{

}

int MainWindowMPARWorkbench::get_max_event_number()
{
    return this->motion_data_driver_->mparrt_->mparparam_->getMaxEventNum();
}

void MainWindowMPARWorkbench::deal_mpar_motion_update_service_callback(const COMM_CHANNEL_INFO &channelinfo, const msg::MPARMotionInfo::msg_MPARMotionInfo_Array *pdata)
{
    ::msg::MPARMotionInfo::msg_MPARMotionInfo_Array *pmsg = const_cast<::msg::MPARMotionInfo::msg_MPARMotionInfo_Array *>(pdata);
    int pnum = pmsg->packagenum();
    if(pnum == 0) return;
    const google::protobuf::RepeatedPtrField<::msg::MPARMotionInfo::msg_MPARMotionInfo>& motion_infos = pmsg->mparmotioninfos();
    for(int r = 0; r < pnum; r++){
        ::msg::MPARMotionInfo::msg_MPARMotionInfo motion_info = motion_infos[r];
        QString motion_sig = QString::fromStdString(motion_info.targetid());
        if(!m_motion_caches.contains(motion_sig)){
            MotionCache cache;
            cache.current_target_x = motion_info.targetposx();
            cache.current_target_y = motion_info.targetposy();
            cache.current_target_z = motion_info.targetposz();
            cache.target_rcs = motion_info.targetrcs();
            m_motion_caches[motion_sig] = cache;
        } else {
            m_motion_caches[motion_sig].last_target_x = m_motion_caches[motion_sig].current_target_x;
            m_motion_caches[motion_sig].last_target_y = m_motion_caches[motion_sig].current_target_y;
            m_motion_caches[motion_sig].last_target_z = m_motion_caches[motion_sig].current_target_z;

            m_motion_caches[motion_sig].current_target_x = motion_info.targetposx();
            m_motion_caches[motion_sig].current_target_y = motion_info.targetposy();
            m_motion_caches[motion_sig].current_target_z = motion_info.targetposz();
            m_motion_caches[motion_sig].target_rcs = motion_info.targetrcs();
            m_motion_caches[motion_sig].current_motion_updated = true;
            m_motion_caches[motion_sig].interp_cursor = 0;
        }
    }
}

bool MainWindowMPARWorkbench::get_interp_motion_data(MotionCache &cache, double &tx, double &ty, double &tz, double &rcs)
{
    if(cache.interp_cursor < MAX_INTERP){
        double t = cache.interp_cursor / MAX_INTERP;
        tx = cache.last_target_x + t * (cache.current_target_x - cache.last_target_x);
        ty = cache.last_target_y + t * (cache.current_target_y - cache.last_target_y);
        tz = cache.last_target_z + t * (cache.current_target_z - cache.last_target_z);
        rcs = (double)cache.target_rcs;
        cache.interp_cursor++;
        return true;
    } else {
        cache.current_motion_updated = false;
        return false;
    }
}


void MainWindowMPARWorkbench::slot_status_bar_display(QString msg)
{
    this->status_label_->setText(msg);
}

void MainWindowMPARWorkbench::slot_motion_data_draw()
{
    // draw radar scanning
    this->show_beam_scanning();
    //
    this->show_ppi();
    // sub plot
    this->show_1st_2nd_radar_plots();
    this->show_evaluation_plots();
}


void MainWindowMPARWorkbench::on_actionOpen_MPAR_triggered()
{
    QString file_name = QFileDialog::getOpenFileName(nullptr, "Open Motion File", qApp->applicationDirPath(), "Motion Files (*.txt)");
    if (file_name.isEmpty()) {
        return;
    }
    if (!QFileInfo(file_name).exists()) {
        return;
    }
    this->motion_data_driver_->load_motion_data(file_name);
}

void MainWindowMPARWorkbench::on_actionQuit_triggered()
{
}

void MainWindowMPARWorkbench::on_actionClose_MPAR_triggered()
{
    {
        // test
        auto sid = this->motion_data_driver_->mparrt_->mparparam_->SimEnv.SelectTarID;
        sid++;
        if(sid % 2 == 0){
            sid = 0;
        }
        static int select_route = 0;
        auto& ConfirmRouteLst = mpar::RouteFusionSingleton::instance().getConfirmRouteLst();
        auto routes = ConfirmRouteLst.getRouteIDs();
        if(routes.isEmpty()) return;
        select_route++;
        if(select_route % routes.size() == 0){
            select_route = 0;
        }
        auto route = ConfirmRouteLst.getRouteFusionOrNull(routes.at(select_route));
        this->motion_data_driver_->mparrt_->mparparam_->SimEnv.SelectTarID = route->TargetID_;
        this->status_label_->setText(tr("Current Select TarID %1.").arg(QString::number(route->TargetID_)));
    }
}

void MainWindowMPARWorkbench::on_actionStart_triggered()
{
    if (!motion_data_driver_->is_motion_data_empty())
    {
        this->motion_data_driver_->setStarted(true);
        show_beam_arrange();
        show_ppi();
        show_1st_2nd_radar_plots();
        show_evaluation_plots();
        this->motion_data_driver_->set_by_file(true);
        this->motion_data_driver_->start_motion();
//        show_beam_scanning();
    }
    else {
        this->status_label_->setText(tr("Motion Data Not Loaded."));
    }

}

void MainWindowMPARWorkbench::on_actionStop_triggered()
{
    this->motion_data_driver_->setStarted(false);
    this->stop();
}

void MainWindowMPARWorkbench::on_actionPause_triggered()
{

}

void MainWindowMPARWorkbench::on_actionLink_triggered()
{
    // {
    //     if(test == nullptr){
    //         test = new GeneralUUVFlocking();
    //         test->init(1);
    //     }
    //     return;
    // }
    this->motion_data_driver_->setStarted(true);
    show_beam_arrange();
    show_ppi();
    show_1st_2nd_radar_plots();
    show_evaluation_plots();
    this->motion_data_driver_->set_by_file(false);

    m_global_timer->start(50);
}

void MainWindowMPARWorkbench::slot_global_timeout()
{
    // 定时触发雷达扫描，从缓存数据中提取插值结果
    int vaild_num = 0;
    QVector<double> vaild_x, vaild_y, vaild_z, vaild_rcs;
    for(auto key : m_motion_caches.keys()){
        double x,y,z,rcs;
        if(get_interp_motion_data(m_motion_caches[key], x, y, z, rcs)){
            vaild_num++;
            vaild_x.append(x);
            vaild_y.append(y);
            vaild_z.append(z);
            vaild_rcs.append(rcs);
        }
    }
    //if(vaild_num == 0) return;
    arma::mat mid_target_pos(vaild_num, 3), mid_target_vel(vaild_num, 3);
    arma::vec target_rcs(vaild_num);
    for(int r = 0; r < vaild_num; r++){
        {
            mid_target_pos(r, 2) = vaild_x[r];
            mid_target_pos(r, 0) = vaild_y[r];
            mid_target_pos(r, 1) = vaild_z[r];
        }
        {
            mid_target_vel(r, 0) = 0;
            mid_target_vel(r, 1) = 0;
            mid_target_vel(r, 2) = 0;
        }
        {
            target_rcs(r) = vaild_rcs[r];
        }
    }
    motion_data_driver_->step_motion(mid_target_pos, mid_target_vel, target_rcs);
}

