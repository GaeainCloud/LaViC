function varargout = LMoteCarloSim(varargin)
% LMOTECARLOSIM MATLAB code for LMoteCarloSim.fig
%      LMOTECARLOSIM, by itself, creates a new LMOTECARLOSIM or raises the existing
%      singleton*.
%
%      H = LMOTECARLOSIM returns the handle to a new LMOTECARLOSIM or the handle to
%      the existing singleton*.
%
%      LMOTECARLOSIM('CALLBACK',hObject,eventData,handles,...) calls the local
%      function named CALLBACK in LMOTECARLOSIM.M with the given input arguments.
%
%      LMOTECARLOSIM('Property','Value',...) creates a new LMOTECARLOSIM or raises the
%      existing singleton*.  Starting from the left, property value pairs are
%      applied to the GUI before LMoteCarloSim_OpeningFcn gets called.  An
%      unrecognized property name or invalid value makes property application
%      stop.  All inputs are passed to LMoteCarloSim_OpeningFcn via varargin.
%
%      *See GUI Options on GUIDE's Tools menu.  Choose "GUI allows only one
%      instance to run (singleton)".
%
% See also: GUIDE, GUIDATA, GUIHANDLES

% Edit the above text to modify the response to help LMoteCarloSim

% Last Modified by GUIDE v2.5 24-Dec-2018 10:17:36

% Begin initialization code - DO NOT EDIT
gui_Singleton = 1;
gui_State = struct('gui_Name',       mfilename, ...
                   'gui_Singleton',  gui_Singleton, ...
                   'gui_OpeningFcn', @LMoteCarloSim_OpeningFcn, ...
                   'gui_OutputFcn',  @LMoteCarloSim_OutputFcn, ...
                   'gui_LayoutFcn',  [] , ...
                   'gui_Callback',   []);
if nargin && ischar(varargin{1})
    gui_State.gui_Callback = str2func(varargin{1});
end

if nargout
    [varargout{1:nargout}] = gui_mainfcn(gui_State, varargin{:});
else
    gui_mainfcn(gui_State, varargin{:});
end
% End initialization code - DO NOT EDIT
%作者：周文杰
%创建日期：2019年3月28日；
%修改日期：2019年4月1日；

% --- Executes just before LMoteCarloSim is made visible.
function LMoteCarloSim_OpeningFcn(hObject, eventdata, handles, varargin)
% This function has no output args, see OutputFcn.
% hObject    handle to figure
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)
% varargin   command line arguments to LMoteCarloSim (see VARARGIN)

% Choose default command line output for LMoteCarloSim
handles.output = hObject;

% Update handles structure
guidata(hObject, handles);

% UIWAIT makes LMoteCarloSim wait for user response (see UIRESUME)
% uiwait(handles.figure1);
%% 全局变量申明
% 状态控制变量
global TrmLn PFM CtrlDev_State globals cl_param 
% 飞行器目标路径
global vehicle_path gui_path rotor_info fixero eng_info over_all_info mass SimDataPath
% 飞行器参数与性能计算结果
global LM_LoopsLst LM_Bode_or_Nicols LM_StepsAxes OutputLst LM_XList SimState HandlesOfSelected SimNum ModelList HandlesList LM_FigHdl LM_LoopLstBx 
% 参数列表信息
global UnParamDistType UnParamVal UnParamCombDisplay UnParamInfo StressParamInfo UnNorPts TrmLn_sim LM_TrimResArray UnParamCombList LM_TrimThrCmd TrimResDisp
%% 将base空间参数导入
vehicle_path    = evalin('base', 'vehicle_path');
globals         = evalin('base', 'globals');
cl_param         = evalin('base', 'cl_param');
CtrlDev_State  	= evalin('base', 'CtrlDev_State');
gui_path        = evalin('base', 'gui_path');
%PFM             = evalin('base', 'PFM');
mass            = evalin('base', 'mass_info');
rotor_info      = evalin('base', 'rotor_info');
fixero          = evalin('base', 'fixero');
eng_info        = evalin('base', 'eng_info');
over_all_info   = evalin('base', 'over_all_info');
TrmLn        	= evalin('base', 'TrmLn');
TrmLn_sim       = TrmLn;
assignin('base','TrmLn_sim',TrmLn_sim)

%% 初始化控制器种类
% ControlLoop listbox initialization
NLoopsLst          = 13;
LM_LoopsLst        = cell(NLoopsLst,1);
LM_LoopsLst{1}     = 'CAS_PIT';
LM_LoopsLst{2}     = 'CAS_ROL';
LM_LoopsLst{3}     = 'CAS_YAW';
LM_LoopsLst{4}     = 'CAS_AEZ';
LM_LoopsLst{5}     = 'CAS_VEZ';
LM_LoopsLst{6}     = 'AP_THETA';
LM_LoopsLst{7}     = 'AP_PHI';
LM_LoopsLst{8}     = 'AP_PSI';
LM_LoopsLst{9}     = 'AP_VEX';
LM_LoopsLst{10}    = 'AP_VEY';
LM_LoopsLst{11}    = 'AP_XE';
LM_LoopsLst{12}    = 'AP_YE';
LM_LoopsLst{13}    = 'AP_ZE';

LM_Bode_or_Nicols  = 0;        % 0==Nicols,1==Bode
set(handles.LM_BodeRdBttn,'Value',LM_Bode_or_Nicols);
set(handles.LM_NclsRdBttn,'Value',not(LM_Bode_or_Nicols));

LM_StepsAxes = cell(12,1);
LM_StepsAxes{1} = handles.LM_TmVarAxes1;
LM_StepsAxes{2} = handles.LM_TmVarAxes2;
LM_StepsAxes{3} = handles.LM_TmVarAxes3;
LM_StepsAxes{4} = handles.LM_TmVarAxes4;
LM_StepsAxes{5} = handles.LM_TmVarAxes5;
LM_StepsAxes{6} = handles.LM_TmVarAxes6;
LM_StepsAxes{7} = handles.LM_TmVarAxes7;
LM_StepsAxes{8} = handles.LM_TmVarAxes8;
LM_StepsAxes{9} = handles.LM_TmVarAxes9;
LM_StepsAxes{10}= handles.LM_TmVarAxes10;
LM_StepsAxes{11}= handles.LM_TmVarAxes11;
LM_StepsAxes{12}= handles.LM_TmVarAxes12;

% NXList = 12;
% LM_XList = cell(NXList,1);
% LM_XList{1} = 't[sec]-vs-p[deg/s]';
% LM_XList{2} = 't[sec]-vs-q[deg/s]';
% LM_XList{3} = 't[sec]-vs-r[deg/s]';
% LM_XList{4} = 't[sec]-vs-phi[deg]';
% LM_XList{5} = 't[sec]-vs-theta[deg]';
% LM_XList{6} = 't[sec]-vs-psi[deg]';
% LM_XList{7} = 't[sec]-vs-vex[m/s]';
% LM_XList{8} = 't[sec]-vs-vey[m/s]';
% LM_XList{9} = 't[sec]-vs-vez[m/s]';
% LM_XList{10} = 't[sec]-vs-xe[m]';
% LM_XList{11} = 't[sec]-vs-ye[m]';
% LM_XList{12} = 't[sec]-vs-ze[m]';

% for i = 1:NXList
%     HandlesOfSelected(i) = plot([1],[1]);
% end

%%不确定参数列表内容
% 目前不确定参数列表定义
UnParamInfo.Name = {'MassInfo';'RotorInfo';'FixAeroInfo';'EngineInfo';'EnvInfo';'MissleInfo'}; %非线性中增加'ActInfo';'SensorInfo'
UnParamInfo.Param = {{'CG_o0x';'CG_o0y';'CG_o0z';'CG_o1x';'CG_o1y';'CG_o1z';'CG_ox';'CG_oy';'CG_oz';'Inertia0_xx';'Inertia0_yy';'Inertia0_zz';'Inertia0_xz';'Inertia1_xx';'Inertia1_yy';'Inertia1_zz';'Inertia1_xz'}...
                     {'dClda_mr';'Cd_mr';'dClda_tr';'Cd_tr'}...
                     {'CFX_B';'CFY_B';'CFZ_B';'CMX_B';'CMY_B';'CMZ_B';'CX_H';'CY_H';'CZ_H';'CR_H';'CM_H';'CN_H';'CX_V';'CY_V';'CZ_V';'CR_V';'CM_V';'CN_V'}...
                     {'FuelMass';'rpm'}...
                     {'rho';'V_windx';'V_windy';'V_windz'}...
                     {'MissleMassLeft';'MissleMassRight'}};
% 不确定参数数目
NUnParamList = 0;
for i = 1:length(UnParamInfo.Param)
    NUnParamList = NUnParamList + length(UnParamInfo.Param{i});
end

%%拉偏参数列表内容
% 拉偏参数列表,当增加拉偏参数时，需在StressParamSelectAndLoad.m和UncertainDataList.txt中注册该参数相关数据和信息
StressParamInfo.Name = {'MassInfo';'RotorInfo';'FixAeroInfo';'EngineInfo';'MissleInfo'}; 
StressParamInfo.Param = {{'CG_ox';'CG_oy';'CG_oz'}...
                     {'dClda_mr';'Cd_mr';'dClda_tr';'Cd_tr'}...
                     {'CFX_B';'CFY_B';'CFZ_B';'CMX_B';'CMY_B';'CMZ_B';'CX_H';'CY_H';'CZ_H';'CR_H';'CM_H';'CN_H';'CX_V';'CY_V';'CZ_V';'CR_V';'CM_V';'CN_V';'delta_ht';'delta_vt'}...
                     {'FuelMass'}...
                     {'MissleMassLeft';'MissleMassRight'}};
                           
% 拉偏参数数目
NLM_ShiftParamList = 0;
for i = 1:length(StressParamInfo.Param)
    NLM_ShiftParamList = NLM_ShiftParamList + length(StressParamInfo.Param{i});
end

% 不确定参数散布类型定义
UnParamDistType.Type = 0;
UnParamDistType.TypeName = cell(4,1);
UnParamDistType.TypeName{1} = handles.LM_NormVal;
UnParamDistType.TypeName{2} = handles.LM_UiformDist;
UnParamDistType.TypeName{3} = handles.LM_NormDist;
UnParamDistType.TypeName{4} = handles.LM_ExpDist;
UnParamDistType.TypeVal = cell(2,1);
UnParamDistType.TypeVal{1} = handles.LM_UnParamMin;
UnParamDistType.TypeVal{2} = handles.LM_UnParamMax;
UnParamDistType.TypeStr = cell(2,1);
UnParamDistType.TypeStr{1} = handles.LM_TypeStrMin;
UnParamDistType.TypeStr{2} = handles.LM_TypeStrMax;
NUnParamList = 0;
for i = 1:length(UnParamInfo.Name)
    UnParamDistType.List{i} = zeros(length(UnParamInfo.Param{i}),1);
    NUnParamList = NUnParamList + length(UnParamInfo.Param{i});
end

UnParamCombDisplay = handles.LM_UnParamCombDisplay;
% LM_TrimA0AB = handles.LM_TrimA0AB; 
LM_TrimThrCmd = handles.LM_TrimThrCmd; 
% LM_TrimDaLCmd = handles.LM_TrimDaLCmd; 
% LM_TrimDaRCmd = handles.LM_TrimDaRCmd; 
% LM_TrimDeLCmd = handles.LM_TrimDeLCmd; 
% LM_TrimDeRCmd = handles.LM_TrimDeRCmd; 

TrimResDisp = handles.TrimResDisp;
LM_LoopLstBx = handles.LM_LoopsLstBx;

% 检查是否加载增益参数,若等于1则加载增益列表
% 根据回路数量初始化增益列表
OutputLst   = cell(NLoopsLst,1);
GainsList   = cell(NLoopsLst,1);
%打开每个控制器并获得相对应控制器的增益和输出
for i=1:NLoopsLst
    mdlname     = LM_LoopsLst{i};
    eval(['load_system(''',mdlname,''')']);
    [GainsList{i},OutputLst{i}]= getTunableGains(mdlname);
    eval(['close_system(''',mdlname,''')']);
end
%%列表初始化和检查
% 全参数List初始化检查及设置
if isempty(get(handles.LM_UnParamList,'String'))
   set(handles.LM_UnParamList,'Value',1);
end
UnParamListIndex = get(handles.LM_UnParamList,'Value');
% 子参数List初始化检查及设置
if isempty(get(handles.LM_UnParamListSub,'String'))
   set(handles.LM_UnParamListSub,'Value',1);
end
UnParamListSubIndex = get(handles.LM_UnParamListSub,'Value');
% 拉偏参数List初始化检查及设置
if isempty(get(handles.LM_ShiftParamList,'String'))
   set(handles.LM_ShiftParamList,'Value',1);
end
ShiftParamListIndex = get(handles.LM_ShiftParamList,'Value');
% 拉偏子参数List初始化检查及设置
if isempty(get(handles.LM_ShiftParamListSub,'String'))
   set(handles.LM_ShiftParamListSub,'Value',1);
end
ShiftParamListSubIndex = get(handles.LM_ShiftParamListSub,'Value');

% 加载不确定性参数
LoadUncertParam;
UnParamVal = evalin('base','UnParamVal');
% 加载拉偏参数
% LoadStressParam;
% StressParamVal = evalin('base','StressParamVal');

%不确定列表参数显示
set(handles.LM_UnParamList,'String',UnParamInfo.Name);
set(handles.LM_UnParamListSub,'String',UnParamInfo.Param{UnParamListIndex});
%不确定性参数分布类型选择
% UnParamTypeChose(UnParamDistType,UnParamVal,UnParamInfo.Param,UnParamListIndex,UnParamListSubIndex);
% 参数拉偏列表显示
set(handles.LM_ShiftParamList,'String',StressParamInfo.Name);
set(handles.LM_ShiftParamListSub,'String',StressParamInfo.Param{ShiftParamListIndex});
% 参数拉偏sliderEdit最小值
set(handles.LM_ShiftParamMin,'String',num2str(UnParamVal.CG_o0x(1,1)));
% 参数拉偏sliderEdit最大值
set(handles.LM_ShiftParamMax,'String',num2str(UnParamVal.CG_o0x(3,1)));
% 参数拉偏sliderEdit初始值
set(handles.LM_ShiftParamVal,'String',num2str(UnParamVal.CG_o0x(2,1)));
% 参数拉偏slider初始值
set(handles.LM_ShiftParamSlider,'value',UnParamVal.CG_o0x(2,1));
% 参数拉偏slider最小值
set(handles.LM_ShiftParamSlider,'Min',UnParamVal.CG_o0x(1,1));
% 参数拉偏slider最大值
set(handles.LM_ShiftParamSlider,'Max',UnParamVal.CG_o0x(3,1));

% 异常点显示列表初始化
if ~isempty(UnNorPts)
   UnNorPts = []; 
   set(handles.LM_UnParamCombFailed,'String',[]);
end

% 判断是否加载已有蒙特卡洛仿真结果,如果不加载，是否删除上次仿真结果
cd([gui_path,'\SimData']);
try 
    load UnParamCombList.mat;
    load TrimPtsInfo.mat;
    [M1,N1] = size(table_hv_data);
    [M2,N2] = size(UnParamCombList);
    eval(['load Pt',num2str(M1),'Case',num2str(M2),'_Trim;']);
    eval(['clear Pt',num2str(M1),'Case',num2str(M2),'_Trim;']);
    qstring = '是否加载已有仿真结果？';
    choice = questdlg(qstring,'加载上次仿真结果','是','否','否');
    if (choice == '是')
        SimState = 1;
        set(handles.LM_SelectButton,'Value',1);
        set(handles.LM_ParamStressButton,'Value',0);
        SimNum = M2;
        load HandlesList.mat;
        set(handles.LM_TrimPtsTable,'Data',table_hv_data);
    else
        clear UnParamCombList;
        SimState = 0;
        set(handles.LM_SelectButton,'Value',0);
        set(handles.LM_ParamStressButton,'Value',1);
        Colname={'配平模式','空速(m/s)','海高(m)','航迹角(deg)','法向过载','侧滑/滚转角(deg)','回转速率(deg/s)','配平状态'};
        set(handles.LM_TrimPtsTable,'ColumnName',Colname);
        table_hv_data   = [TrmLn_sim.Model(1:TrmLn_sim.NTrimPts),...
                   TrmLn_sim.VVc0(1:TrmLn_sim.NTrimPts),...
                   TrmLn_sim.VAlt(1:TrmLn_sim.NTrimPts),...
                   TrmLn_sim.Vgamma0(1:TrmLn_sim.NTrimPts),...
                   TrmLn_sim.VNzw(1:TrmLn_sim.NTrimPts),...
                   TrmLn_sim.VBeta0(1:TrmLn_sim.NTrimPts),...
                   TrmLn_sim.Vr0(1:TrmLn_sim.NTrimPts),...
                    ~isnan(TrmLn_sim.VTrimDaLCmd(1:TrmLn_sim.NTrimPts))];
        % 保存配平点工况信息
        save TrimPtsInfo table_hv_data;
        % 添加表格内容[Vel Alt Gamma Nz]
        set(handles.LM_TrimPtsTable,'Data',table_hv_data);
    end
catch ME
    ME = warning('No simuilation data!');
    SimState = 0;
    set(handles.LM_SelectButton,'Value',0);
    set(handles.LM_ParamStressButton,'Value',1);
    %% 初始化界面参数
    Colname={'配平模式','空速(m/s)','海高(m)','航迹角(deg)','法向过载','侧滑/滚转角(deg)','回转速率(deg/s)','配平状态'};
    set(handles.LM_TrimPtsTable,'ColumnName',Colname);
    table_hv_data   = [TrmLn_sim.Model(1:TrmLn_sim.NTrimPts),...
                       TrmLn_sim.VVc0(1:TrmLn_sim.NTrimPts),...
                       TrmLn_sim.VAlt(1:TrmLn_sim.NTrimPts),...
                       TrmLn_sim.Vgamma0(1:TrmLn_sim.NTrimPts),...
                       TrmLn_sim.VNzw(1:TrmLn_sim.NTrimPts),...
                       TrmLn_sim.VBeta0(1:TrmLn_sim.NTrimPts),...
                       TrmLn_sim.Vr0(1:TrmLn_sim.NTrimPts),...
                        ~isnan(TrmLn_sim.VTrimDaLCmd(1:TrmLn_sim.NTrimPts))];
    % 保存配平点工况信息
    save TrimPtsInfo table_hv_data;
    % 添加表格内容[Vel Alt Gamma Nz]
    set(handles.LM_TrimPtsTable,'Data',table_hv_data);
end
SimDataPath = 'SimData';
cd(gui_path);
set(handles.LM_LoopsLstBx,'String',LM_LoopsLst);
% 初始化不确定参数组合列表
UnParamListInit = zeros(NUnParamList,1);
temp = 0;
for i =1:length(UnParamInfo.Param)
    for j = 1:length(UnParamInfo.Param{i})
        StrTemp = char(UnParamInfo.Param{1,i}(j));
        temp = temp+1;
        eval(['UnParamListInit(temp,1) = UnParamVal.',StrTemp,'(2,1);']);
    end
end

%若LoopsLstBx初始未选定，则设置默认选定第一个
if isempty(get(handles.LM_LoopsLstBx,'String'))
    set(handles.LM_LoopsLstBx,'Value',1);
    return;
end
LoopListIndex = get(handles.LM_LoopsLstBx,'Value');
mdlname     = LM_LoopsLst{LoopListIndex};
Outputs     = OutputLst{LoopListIndex};
% 检验是否已经有线性蒙特卡洛仿真数据
% cd([vehicle_path,'\SIM']);
if  SimState == 0;
    SimNum = 1;
    set(handles.LM_SimNum,'String',num2str(SimNum));
    % 初始化LM_TrimThrCmd,绘制A0与sqrt(A1*A1 + B1*B1)
    axes(LM_TrimThrCmd);
    grid on;
    hold on;
    plot([0,TrmLn.MaxTrimPts],[-5,-5],'r-','LineWidth',2);
    plot(i,TrmLn.VTrimThrCmd(i),'*');
    plot([0,TrmLn.MaxTrimPts],[5,5],'r-','LineWidth',2);
    xlabel('配平点号','Color',[1 0 1]);
    ylabel('油门指令','Color',[1 0 1]);
    
%     plot([PFM.A0_UseBnd, PFM.A0_UseBnd(1)], [PFM.A1B1s_UseBnd, ...
%         PFM.A1B1s_UseBnd(1)],'r','LineWidth',2);
    % 配平总距及周期变距窗口初始化
    if isempty(LM_TrimResArray)
        axes(LM_TrimThrCmd);
        MsgText_temp  = TrimResDispFunc(1,0);
        set(TrimResDisp,'String',MsgText_temp);
    end
    % 设置不确定参数组合列表
    set(UnParamCombDisplay,'String',[]);
    NicholsStepsPlot(mdlname,Outputs,handles.LM_NicholsBodeAxes,LM_StepsAxes,LM_Bode_or_Nicols);
else
    set(handles.LM_SimNum,'String',num2str(SimNum));
    MoteCarloNicholsStepsPlot(HandlesList,TrmLn_sim.CrntPtNum,LoopListIndex,SimNum,Outputs,handles.LM_NicholsBodeAxes,LM_StepsAxes,LM_Bode_or_Nicols);
    % 初始化LM_TrimThrCmd,绘制A0与sqrt(A1*A1 + B1*B1)
    axes(LM_TrimThrCmd);
    grid on;
    hold on;
    xlabel('总距(deg)','Color',[1 0 1]);
    ylabel('周期变距总量(deg)','Color',[1 0 1]);
    plot([PFM.A0_UseBnd, PFM.A0_UseBnd(1)], [PFM.A1B1s_UseBnd, ...
        PFM.A1B1s_UseBnd(1)],'r','LineWidth',2);
    % 配平总距及周期变距窗口初始化
    if isempty(LM_TrimResArray)
        for i = 1:SimNum
            MsgText_temp  = TrimResDispFunc(1,i);
            MsgText(:,:,i) = MsgText_temp;
        end
        set(TrimResDisp,'String',MsgText);
    end
    % 设置不确定参数组合列表
    set(UnParamCombDisplay,'Value',1);
    set(UnParamCombDisplay,'String',num2str(UnParamCombList));
end
% cd(gui_path);

% --- Outputs from this function are returned to the command line.
function varargout = LMoteCarloSim_OutputFcn(hObject, eventdata, handles) 
% varargout  cell array for returning output args (see VARARGOUT);
% hObject    handle to figure
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Get default command line output from handles structure
varargout{1} = handles.output;


% --- Executes when selected cell(s) is changed in LM_TrimPtsTable.
function LM_TrimPtsTable_CellSelectionCallback(hObject, eventdata, handles)
% hObject    handle to LM_TrimPtsTable (see GCBO)
% eventdata  structure with the following fields (see MATLAB.UI.CONTROL.TABLE)
%	Indices: row and column indices of the cell(s) currently selecteds
% handles    structure with handles and user data (see GUIDATA)
global TrmLn_sim UnNorPts SimState LM_FigHdl SimNum LM_TrimResArray LM_TrimThrCmd TrimResDisp HandlesList

if ~isempty(UnNorPts)
   UnNorPts = []; 
   set(handles.LM_UnParamCombFailed,'String',[]);
end

% persistent last_selected
if(isempty(eventdata.Indices))
    return;
end
row	= eventdata.Indices(1);
TrmLn_sim.CrntPtNum = row;
% assignin('base','TrmLn', TrmLn);
LM_LoopsLstBx_Callback(hObject, eventdata, handles);
% % 配平总距及周期变距关系
% axes(LM_TrimThrCmd);
% if ~isempty(LM_FigHdl.TrimA0AB)
%     delete(LM_FigHdl.TrimA0AB);
% end

axes(LM_TrimThrCmd);
if ~isempty(LM_FigHdl.TrimThrCmd)
    delete(LM_FigHdl.TrimThrCmd);
end
if SimState == 0
    MsgText_temp  = TrimResDispFunc(TrmLn_sim.CrntPtNum,0);
    set(TrimResDisp,'String',MsgText_temp);
end
if SimState == 1
    for i = 1:SimNum
        MsgText_temp  = TrimResDispFunc(TrmLn_sim.CrntPtNum,i);
        MsgText(:,:,i) = MsgText_temp;
    end
    set(TrimResDisp,'String',MsgText);
end

% --- Executes on selection change in LM_LoopsLstBx.
function LM_LoopsLstBx_Callback(hObject, eventdata, handles)
% hObject    handle to LM_LoopsLstBx (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: contents = cellstr(get(hObject,'String')) returns LM_LoopsLstBx contents as cell array
%        contents{get(hObject,'Value')} returns selected item from LM_LoopsLstBx
global SimNum SimState TrmLn_sim LM_LoopsLst OutputLst LM_StepsAxes LM_Bode_or_Nicols vehicle_path gui_path HandlesList UnNorPts
if ~isempty(UnNorPts)
   UnNorPts = []; 
   set(handles.LM_UnParamCombFailed,'String',[]);
end
LoopListIndex = get(handles.LM_LoopsLstBx,'Value');

% 此处判断条件，后期需仔细探究
if(SimState ==0 || SimState ==1)
    A_cas   = TrmLn_sim.TA_cas(:,:,TrmLn_sim.CrntPtNum);
    B_cas   = TrmLn_sim.TB_cas(:,:,TrmLn_sim.CrntPtNum);
    C_cas   = TrmLn_sim.TC_cas(:,:,TrmLn_sim.CrntPtNum);
    D_cas   = TrmLn_sim.TD_cas(:,:,TrmLn_sim.CrntPtNum);

    A_lon   = TrmLn_sim.TA_lon(:,:,TrmLn_sim.CrntPtNum);
    B_lon   = TrmLn_sim.TB_lon(:,:,TrmLn_sim.CrntPtNum);
    C_lon   = TrmLn_sim.TC_lon(:,:,TrmLn_sim.CrntPtNum);
    D_lon   = TrmLn_sim.TD_lon(:,:,TrmLn_sim.CrntPtNum);

    A_lat   = TrmLn_sim.TA_lat(:,:,TrmLn_sim.CrntPtNum);
    B_lat   = TrmLn_sim.TB_lat(:,:,TrmLn_sim.CrntPtNum);
    C_lat   = TrmLn_sim.TC_lat(:,:,TrmLn_sim.CrntPtNum);
    D_lat   = TrmLn_sim.TD_lat(:,:,TrmLn_sim.CrntPtNum);

    X0_cas  = zeros(9,1);
    X0_lon  = zeros(9,1);
    X0_lat  = zeros(9,1);

    theta0  = TrmLn_sim.VTrimTheta(TrmLn_sim.CrntPtNum);
    phi0    = TrmLn_sim.VTrimPhi(TrmLn_sim.CrntPtNum);
    gamma0  = TrmLn_sim.Vgamma0(TrmLn_sim.CrntPtNum);
    Nzw0    = TrmLn_sim.VNzw(TrmLn_sim.CrntPtNum);
    Beta0   = TrmLn_sim.VBeta0(TrmLn_sim.CrntPtNum);
    Alpha0  = TrmLn_sim.VAlpha0(TrmLn_sim.CrntPtNum);
    aex0_g  = -tan(theta0/57.3);
    aey0_g  = tan(phi0/57.3);

    assignin('base','A_cas',A_cas);
    assignin('base','B_cas',B_cas);
    assignin('base','C_cas',C_cas);
    assignin('base','D_cas',D_cas);

    assignin('base','A_lon',A_lon);
    assignin('base','B_lon',B_lon);
    assignin('base','C_lon',C_lon);
    assignin('base','D_lon',D_lon);

    assignin('base','A_lat',A_lat);
    assignin('base','B_lat',B_lat);
    assignin('base','C_lat',C_lat);
    assignin('base','D_lat',D_lat);

    assignin('base','X0_cas',X0_cas);
    assignin('base','X0_lon',X0_lon);
    assignin('base','X0_lat',X0_lat);

    assignin('base','theta0',theta0);
    assignin('base','phi0',phi0);
    assignin('base','gamma0',gamma0);
    assignin('base','Nzw0',Nzw0);
    assignin('base','Beta0',Beta0);
    assignin('base','Alpha0',Alpha0);
    assignin('base','aex0_g',aex0_g);
    assignin('base','aey0_g',aey0_g);    

    mdlname     = LM_LoopsLst{LoopListIndex};
    Outputs     = OutputLst{LoopListIndex};
    cd([vehicle_path,'\SIM']);

    InterpGainParam(TrmLn_sim.Vc(TrmLn_sim.CrntPtNum),TrmLn_sim.Vt(TrmLn_sim.CrntPtNum),...
                    TrmLn_sim.alt_sl(TrmLn_sim.CrntPtNum),TrmLn_sim.DaLCmd(TrmLn_sim.CrntPtNum));
    NicholsStepsPlot(mdlname,Outputs,handles.LM_NicholsBodeAxes,LM_StepsAxes,LM_Bode_or_Nicols);
    cd(gui_path);
end


if(SimState == 2)
    Outputs     = OutputLst{LoopListIndex};
    MoteCarloNicholsStepsPlot(HandlesList,TrmLn_sim.CrntPtNum,LoopListIndex,SimNum,Outputs,handles.LM_NicholsBodeAxes,LM_StepsAxes,LM_Bode_or_Nicols);
end

% --- Executes during object creation, after setting all properties.
function LM_LoopsLstBx_CreateFcn(hObject, eventdata, handles)
% hObject    handle to LM_LoopsLstBx (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: listbox controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end

% --- Executes on button press in LM_BodeRdBttn.
function LM_ParamStatistics_Callback(hObject, ~, handles)
% hObject    handle to LM_ParamStatistics (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hint: get(hObject,'Value') returns toggle state of LM_ParamStatistics
global UnParamCombList UnParamVal UnParamInfo SimNum
LM_UnParamList_Index = get(handles.LM_UnParamList,'Value');
LM_UnParamListSub_Index = get(handles.LM_UnParamListSub,'Value');
if LM_UnParamList_Index == 1
    figure
    for i = 1:1:SimNum
        plot(i,UnParamCombList(i,LM_UnParamListSub_Index),'*');
        hold on;
    end
end
if LM_UnParamList_Index == 2
    figure
    for i = 1:1:SimNum
        plot(i,UnParamCombList(i,LM_UnParamListSub_Index+17),'*');
        hold on;
    end
end
if LM_UnParamList_Index == 3
    figure
    for i = 1:1:SimNum
        plot(i,UnParamCombList(i,LM_UnParamListSub_Index+21),'*');
        hold on;
    end
end
if LM_UnParamList_Index == 4
    figure
    for i = 1:1:SimNum
        plot(i,UnParamCombList(i,LM_UnParamListSub_Index+39),'*');
        hold on;
    end
end
if LM_UnParamList_Index == 5
    figure
    for i = 1:1:SimNum
        plot(i,UnParamCombList(i,LM_UnParamListSub_Index+41),'*');
        hold on;
    end
end
if LM_UnParamList_Index == 6
    figure
    for i = 1:1:SimNum
        plot(i,UnParamCombList(i,LM_UnParamListSub_Index+45),'*');
        hold on;
    end
end

% --- Executes on button press in LM_BodeRdBttn.
function LM_LoadSimData_Callback(hObject, eventdata, handles)
% hObject    handle to LM_BodeRdBttn (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hint: get(hObject,'Value') returns toggle state of LM_BodeRdBttn
global gui_path HandlesList SimNum UnParamCombList LM_TrimResArray TrimResDisp LM_TrimThrCmd UnParamCombDisplay PFM SimState LM_FigHdl SimDataPath
[SimDataName, SimDataPath1] = uigetfile({'.mat'},'Open simulation data directory');
if ~isequal(SimDataPath1,0)
    SimDataPath = SimDataPath1(end-12:end-1);
    cd([gui_path,'\',SimDataPath]);
    load UnParamCombList.mat;
    load TrimPtsInfo.mat;
    load HandlesList.mat;
    [M1,N1] = size(table_hv_data);
    [M2,N2] = size(UnParamCombList);
    SimState = 1;
    set(handles.LM_SelectButton,'Value',1);
    set(handles.LM_ParamStressButton,'Value',0);
    SimNum = M2;
    set(handles.LM_TrimPtsTable,'Data',table_hv_data);
    set(handles.LM_SimNum,'String',num2str(SimNum));
    LM_LoopsLstBx_Callback(hObject, eventdata, handles)
    % 初始化LM_TrimThrCmd,绘制A0与sqrt(A1*A1 + B1*B1)
    axes(LM_TrimThrCmd);
    grid on;
    hold on;
    xlabel('总距(deg)','Color',[1 0 1]);
    ylabel('周期变距总量(deg)','Color',[1 0 1]);
    plot([PFM.A0_UseBnd, PFM.A0_UseBnd(1)], [PFM.A1B1s_UseBnd, ...
        PFM.A1B1s_UseBnd(1)],'r','LineWidth',2);
    % 配平总距及周期变距窗口初始化
    if ~isempty(LM_FigHdl.TrimA0AB)
        delete(LM_FigHdl.TrimA0AB);
    end
    if isempty(LM_TrimResArray)
        for i = 1:SimNum
            MsgText_temp  = TrimResDispFunc(1,i);
            MsgText(:,:,i) = MsgText_temp;
        end
        set(TrimResDisp,'String',MsgText);
    end
    % 设置不确定参数组合列表
    set(UnParamCombDisplay,'Value',1);
    set(UnParamCombDisplay,'String',num2str(UnParamCombList));
    cd(gui_path);
end

% --- Executes on button press in LM_BodeRdBttn.
function LM_SaveSimData_Callback(hObject, eventdata, handles)
% hObject    handle to LM_BodeRdBttn (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hint: get(hObject,'Value') returns toggle state of LM_BodeRdBttn
StrYear = num2str(year(datetime));
StrMonth = num2str(month(datetime));
if(length(StrMonth) == 1)
    StrMonth = ['0' StrMonth];
end
StrDay = num2str(day(datetime));
if(length(StrDay) == 1)
    StrDay = ['0' StrDay];
end
StrHour = num2str(hour(datetime));
if(length(StrHour) == 1)
    StrHour = ['0' StrHour];
end
StrMinute = num2str(minute(datetime));
if(length(StrMinute) == 1)
    StrMinute = ['0' StrMinute];
end

str = [StrYear StrMonth StrDay StrHour StrMinute];
% 后期改为将仿真结果保存在指定路径中
% [FileName,PathName] = uigetfile('','选择保存文件路径');
mkdir(str);
% 此处是否增加保存完成提示功能？？？
copyfile('SimData',str);

% --- Executes on button press in LM_BodeRdBttn.
function LM_BodeRdBttn_Callback(hObject, eventdata, handles)
% hObject    handle to LM_BodeRdBttn (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hint: get(hObject,'Value') returns toggle state of LM_BodeRdBttn
global LM_Bode_or_Nicols 
LM_Bode_or_Nicols  = 1;        % 0==Nicols,1==Bode
set(handles.LM_BodeRdBttn,'Value',LM_Bode_or_Nicols);
set(handles.LM_NclsRdBttn,'Value',not(LM_Bode_or_Nicols));

LM_LoopsLstBx_Callback(hObject, eventdata, handles);

% --- Executes on button press in LM_BodeRdBttn.
function LM_SelectButton_Callback(hObject, eventdata, handles)
% hObject    handle to LM_BodeRdBttn (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hint: get(hObject,'Value') returns toggle state of LM_BodeRdBttn
global SimState SimNum LM_FigHdl TrmLn_sim LM_TrimThrCmd TrimResDisp HandlesList

axes(LM_TrimThrCmd);
% if ~isempty(LM_FigHdl.TrimA0AB)
%    delete(LM_FigHdl.TrimA0AB); 
% end
if ~isempty(LM_FigHdl.TrimThrCmd)
   delete(LM_FigHdl.TrimThrCmd); 
end
% 增加SimState == 1的判断条件，避免第一次加载时没有仿真数据
if SimState  == 1; 
    for i = 1:SimNum
        MsgText_temp = TrimResDispFunc(TrmLn_sim.CrntPtNum,i);  
        MsgText(:,:,i) = MsgText_temp;
    end
    set(TrimResDisp,'String',MsgText);
end
    
if ~isempty(HandlesList)
    LM_LoopsLstBx_Callback(hObject, eventdata, handles);
end

SimState  = 1; 
set(handles.LM_SelectButton,'Value',SimState);
set(handles.LM_ParamStressButton,'Value',not(SimState));

% --- Executes on button press in LM_BodeRdBttn.
function LM_ParamStressButton_Callback(hObject, eventdata, handles)
% hObject    handle to LM_BodeRdBttn (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hint: get(hObject,'Value') returns toggle state of LM_BodeRdBttn
global SimState LM_FigHdl LM_TrimThrCmd TrmLn_sim TrimResDisp
SimState  = 0;        
set(handles.LM_SelectButton,'Value',SimState);
set(handles.LM_ParamStressButton,'Value',not(SimState));

% if ~isempty(LM_FigHdl.TrimA0AB)
%     axes(LM_TrimThrCmd);
%     delete (LM_FigHdl.TrimA0AB(1,:));
%     if SimState == 0
%         MsgText_temp  = TrimResDispFunc(TrmLn_sim.CrntPtNum,0);
%         set(TrimResDisp,'String',MsgText_temp);
%     end
% end
if ~isempty(LM_FigHdl.TrimThrCmd)
    axes(LM_TrimThrCmd);
    delete (LM_FigHdl.TrimThrCmd(1,:));
    if SimState == 0
        MsgText_temp  = TrimResDispFunc(TrmLn_sim.CrntPtNum,0);
        set(TrimResDisp,'String',MsgText_temp);
    end
end
LM_LoopsLstBx_Callback(hObject, eventdata, handles);


% --- Executes on button press in LM_NclsRdBttn.
function LM_NclsRdBttn_Callback(hObject, eventdata, handles)
% hObject    handle to LM_NclsRdBttn (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hint: get(hObject,'Value') returns toggle state of LM_NclsRdBttn
global  LM_Bode_or_Nicols 
LM_Bode_or_Nicols  = 0;        % 0==Nicols,1==Bode
set(handles.LM_BodeRdBttn,'Value',LM_Bode_or_Nicols);
set(handles.LM_NclsRdBttn,'Value',not(LM_Bode_or_Nicols));

LM_LoopsLstBx_Callback(hObject, eventdata, handles);

function TrimResDisp_Callback(hObject, eventdata, handles)
% hObject    handle to TrimResDisp (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of TrimResDisp as text
%        str2double(get(hObject,'String')) returns contents of TrimResDisp as a double
global TrimResDisp_Index DisName UnParamCombDisplay LM_XList HandlesOfSelected LM_StepsAxes TrmLn_sim HandlesList SimState LM_LoopLstBx LM_FigHdl LM_TrimThrCmd SimNum LM_TrimResArray TrimResDisp gui_path
TrimResDisp_Index = get(handles.TrimResDisp,'Value');
temp = floor(TrimResDisp_Index / 8)+1;
if(SimState ==1)
    set(UnParamCombDisplay,'Value',temp);
    Index = get(UnParamCombDisplay,'Value');
    LoopListIndex = get(LM_LoopLstBx,'Value');
    N   = length(LM_XList);

    if ishandle(HandlesOfSelected)
        delete(HandlesOfSelected);
        HandlesOfSelected = zeros(N,1);
    end
    cd([gui_path,'\SimData']);
    for i=1:N
        axes(LM_StepsAxes{i});
        hold on;
        eval(['load Pt',num2str(TrmLn_sim.CrntPtNum),'Case',num2str(Index),'_Time;']);
        eval(['DrawVarsList = Pt',num2str(TrmLn_sim.CrntPtNum),'Case',num2str(Index),'_Time;']);
        HandlesOfSelected(i) = plot(DrawVarsList{LoopListIndex}(:,end),DrawVarsList{LoopListIndex}(:,i),'r','LineWidth',2,'DisplayName',HandlesList{Index},'ButtonDownFcn',@lineCallback);
        axis auto;
        eval(['clear Pt',num2str(TrmLn_sim.CrntPtNum),'Case',num2str(Index),'_Time;']);
    end
    
    axes(LM_TrimThrCmd)
    if ~isempty(LM_FigHdl.TrimA0AB)
        delete(LM_FigHdl.TrimA0AB);
        for i = 1:SimNum
           eval(['load Pt',num2str(TrmLn_sim.CrntPtNum),'Case',num2str(i),'_Trim;']);
           A0 = eval(['Pt',num2str(TrmLn_sim.CrntPtNum),'Case',num2str(i),'_Trim.A0']);
           A1 = eval(['Pt',num2str(TrmLn_sim.CrntPtNum),'Case',num2str(i),'_Trim.A1']);
           B1 = eval(['Pt',num2str(TrmLn_sim.CrntPtNum),'Case',num2str(i),'_Trim.B1']);
           if i == Index
                LM_FigHdl.TrimA0AB(i) = plot(A0,sqrt(A1*A1 + B1*B1),'x','LineWidth',2,'DisplayName',HandlesList{i},'ButtonDownFcn',@lineCallback);
           else
                LM_FigHdl.TrimA0AB(i) = plot(A0,sqrt(A1*A1 + B1*B1),'x','DisplayName',HandlesList{i},'ButtonDownFcn',@lineCallback);
           end
           eval(['clear Pt',num2str(TrmLn_sim.CrntPtNum),'Case',num2str(i),'_Trim;']);
       end
    end
    cd(gui_path);
    % 设定对应配平值
    set(TrimResDisp,'Value',((Index-1)*8+1));
end

% --- Executes on slider movement.
function LM_ShiftParamSlider_Callback(hObject, eventdata, handles)
% hObject    handle to LM_ShiftParamSlider (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'Value') returns position of slider
%        get(hObject,'Min') and get(hObject,'Max') to determine range of slider
global TrmLn_sim SimState vehicle_path gui_path LM_FigHdl LM_TrimThrCmd TrimResDisp

ShiftParamValTemp = get(handles.LM_ShiftParamSlider,'Value');
% 参数拉偏sliderEdit当前值
set(handles.LM_ShiftParamVal,'String',num2str(ShiftParamValTemp));

ShiftParamListIndex = get(handles.LM_ShiftParamList,'Value');
ShiftParamListSubIndex = get(handles.LM_ShiftParamListSub,'Value');
% ParamName = char(StressParamInfo{ShiftParamListIndex}(ShiftParamListSubIndex));
% 后期需对拉偏参数列表中参数名称进行更新
% 需对不确定变量命名规则重新定义
% 选择写进base空间数据
StressParamSelectAndLoad(ShiftParamListIndex,ShiftParamListSubIndex,ShiftParamValTemp);
RunModelWait = waitbar(0.5,'正在运行模型，请稍等...');
cd([vehicle_path,'\SIM']);
% HATrimLinFuncSim(TrmLn_sim.CrntPtNum);
AHtrimlin(TrmLn_sim.CrntPtNum);
cd(gui_path);
waitbar(1,RunModelWait,'模型运行完毕！');
pause(1.0);
close(RunModelWait);
if SimState == 0
    LM_LoopsLstBx_Callback(hObject, eventdata, handles);
%     % 配平总距及周期变距关系
%     if ~isempty(LM_FigHdl.TrimA0AB)
%         axes(LM_TrimThrCmd);
%         delete (LM_FigHdl.TrimA0AB(1,:));
%         if SimState == 0
%             MsgText_temp  = TrimResDispFunc(TrmLn_sim.CrntPtNum,0);
%             set(TrimResDisp,'String',MsgText_temp);
%         end
%     end
% end
  % 配平总距及周期变距关系
    if ~isempty(LM_FigHdl.TrimThrCmd)
        axes(LM_TrimThrCmd);
        delete (LM_FigHdl.TrimThrCmd(1,:));
        if SimState == 0
            MsgText_temp  = TrimResDispFunc(TrmLn_sim.CrntPtNum,0);
            set(TrimResDisp,'String',MsgText_temp);
        end
    end
end


% --- Executes during object creation, after setting all properties.
function LM_ShiftParamSlider_CreateFcn(hObject, eventdata, handles)
% hObject    handle to LM_ShiftParamSlider (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: slider controls usually have a light gray background.
if isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor',[.9 .9 .9]);
end

function LM_ShiftParamVal_Callback(hObject, eventdata, handles)
% hObject    handle to LM_ShiftParamVal (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of LM_ShiftParamVal as text
%        str2double(get(hObject,'String')) returns contents of LM_ShiftParamVal as a double
global StressParamInfo UnParamVal TrmLn_sim SimState vehicle_path gui_path LM_FigHdl LM_TrimThrCmd TrimResDisp

ShiftParamListIndex = get(handles.LM_ShiftParamList,'Value');
ShiftParamListSubIndex = get(handles.LM_ShiftParamListSub,'Value');
LM_ShiftParamVal = str2num(get(handles.LM_ShiftParamVal,'String'));
set(handles.LM_ShiftParamSlider,'Value',LM_ShiftParamVal);

current_val1 = str2num(get(handles.LM_ShiftParamMin,'String'));
current_val2 = str2num(get(handles.LM_ShiftParamMax,'String'));

if (LM_ShiftParamVal >= current_val1 && LM_ShiftParamVal <= current_val2)
    set(handles.LM_ShiftParamSlider,'String',num2str(LM_ShiftParamVal));
    StressParamSelectAndLoad(ShiftParamListIndex,ShiftParamListSubIndex,LM_ShiftParamVal);
    cd([vehicle_path,'\SIM']);
    RunModelWait = waitbar(0.5,'正在运行模型，请稍等...');
    HATrimLinFuncSim(TrmLn_sim.CrntPtNum);
    waitbar(1,RunModelWait,'模型运行完毕！');
    pause(1.0);
    close(RunModelWait);
    LM_LoopsLstBx_Callback(hObject, eventdata, handles);
    cd(gui_path);
end
% if SimState == 0
%     % 配平总距及周期变距关系
%     if ~isempty(LM_FigHdl.TrimA0AB)
%         axes(LM_TrimThrCmd);
%         delete (LM_FigHdl.TrimA0AB(1,:));
%         MsgText_temp  = TrimResDispFunc(TrmLn_sim.CrntPtNum,0);
%         set(TrimResDisp,'String',MsgText_temp);
%     end
% end
if SimState == 0
    % 配平油门指令
    if ~isempty(LM_FigHdl.TrimThrCmd)
        axes(LM_TrimThrCmd);
        delete (LM_FigHdl.TrimThrCmd(1,:));
        MsgText_temp  = TrimResDispFunc(TrmLn_sim.CrntPtNum,0);
        set(TrimResDisp,'String',MsgText_temp);
    end
end

% --- Executes during object creation, after setting all properties.
function LM_ShiftParamVal_CreateFcn(hObject, eventdata, handles)
% hObject    handle to LM_ShiftParamVal (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: edit controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end


function LM_ShiftParamMin_Callback(hObject, eventdata, handles)
% hObject    handle to LM_ShiftParamMin (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of LM_ShiftParamMin as text
%        str2double(get(hObject,'String')) returns contents of LM_ShiftParamMin as a double
global StressParamInfo UnParamVal 

ShiftParamListIndex = get(handles.LM_ShiftParamList,'Value');
ShiftParamListSubIndex = get(handles.LM_ShiftParamListSub,'Value');
LM_ShiftParamMinVal = str2num(get(handles.LM_ShiftParamMin,'String'));

ParamName = char(StressParamInfo.Param{1,ShiftParamListIndex}(ShiftParamListSubIndex));
eval(['current_val = UnParamVal.',ParamName,'(1,1);']);
if LM_ShiftParamMinVal < current_val
    eval(['UnParamVal.',ParamName,'(1,1) = LM_ShiftParamMinVal;']);
    assignin('base','UnParamVal',UnParamVal);
end

% 参数拉偏slider最小值
set(handles.LM_ShiftParamSlider,'Min',LM_ShiftParamMinVal);


% --- Executes during object creation, after setting all properties.
function LM_ShiftParamMin_CreateFcn(hObject, eventdata, handles)
% hObject    handle to LM_ShiftParamMin (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: edit controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end



function LM_ShiftParamMax_Callback(hObject, eventdata, handles)
% hObject    handle to LM_ShiftParamMax (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of LM_ShiftParamMax as text
%        str2double(get(hObject,'String')) returns contents of LM_ShiftParamMax as a double
global StressParamInfo UnParamVal 

ShiftParamListIndex = get(handles.LM_ShiftParamList,'Value');
ShiftParamListSubIndex = get(handles.LM_ShiftParamListSub,'Value');
LM_ShiftParamMaxVal = str2num(get(handles.LM_ShiftParamMax,'String'));

ParamName = char(StressParamInfo.Param{1,ShiftParamListIndex}(ShiftParamListSubIndex));
eval(['current_val = UnParamVal.',ParamName,'(3,1);']);
if LM_ShiftParamMaxVal < current_val
    eval(['UnParamVal.',ParamName,'(3,1) = LM_ShiftParamMaxVal;']);
    assignin('base','UnParamVal',UnParamVal);
end

% 参数拉偏slider最大值
set(handles.LM_ShiftParamSlider,'Max',LM_ShiftParamMaxVal);


% --- Executes during object creation, after setting all properties.
function LM_ShiftParamMax_CreateFcn(hObject, eventdata, handles)
% hObject    handle to LM_ShiftParamMax (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: edit controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end


% --- Executes on selection change in LM_ShiftParamList.
function LM_ShiftParamListSub_Callback(hObject, eventdata, handles)
% hObject    handle to LM_ShiftParamListSub (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: contents = cellstr(get(hObject,'String')) returns LM_ShiftParamListSub contents as cell array
%        contents{get(hObject,'Value')} returns selected item from LM_ShiftParamListSub
global StressParamInfo UnParamVal over_all_info vehicle_path SimState gui_path TrmLn_sim LM_FigHdl LM_TrimThrCmd TrimResDisp
% 加载拉偏参数
LoadUncertParam;
UnParamVal = evalin('base','UnParamVal');

ShiftParamListIndex = get(handles.LM_ShiftParamList,'Value');
set(handles.LM_ShiftParamListSub,'String',StressParamInfo.Param{ShiftParamListIndex});
ShiftParamListSubIndex = get(handles.LM_ShiftParamListSub,'Value');

ParamName = char(StressParamInfo.Param{1,ShiftParamListIndex}(ShiftParamListSubIndex));
eval(['current_val = UnParamVal.',ParamName,';']);
% 参数拉偏sliderEdit最小值
set(handles.LM_ShiftParamMin,'String',num2str(current_val(1,1)));
% 参数拉偏sliderEdit最大值
set(handles.LM_ShiftParamMax,'String',num2str(current_val(3,1)));
% 参数拉偏sliderEdit初始值
set(handles.LM_ShiftParamVal,'String',num2str(current_val(2,1)));
% 参数拉偏slider初始值
set(handles.LM_ShiftParamSlider,'value',current_val(2,1));
% 参数拉偏slider最小值
set(handles.LM_ShiftParamSlider,'Min',current_val(1,1));
% 参数拉偏slider最大值
set(handles.LM_ShiftParamSlider,'Max',current_val(3,1));
% cd([vehicle_path,'\SIM']);
% RunModelWait = waitbar(0.5,'正在运行模型，请稍等...');
% HATrimLinFuncSim(TrmLn_sim.CrntPtNum);
% waitbar(1,RunModelWait,'模型运行完毕！');
% pause(1.0);
% close(RunModelWait);
% LM_LoopsLstBx_Callback(hObject, eventdata, handles);
% cd(gui_path);
% % 配平总距及周期变距关系
% if ~isempty(LM_FigHdl.TrimA0AB)
%     axes(LM_TrimThrCmd);
%     delete (LM_FigHdl.TrimA0AB(1,:));
%     MsgText_temp  = TrimResDispFunc(TrmLn_sim.CrntPtNum,0);
%     set(TrimResDisp,'Value',1);
%     set(TrimResDisp,'String',MsgText_temp);
% end

% --- Executes on selection change in LM_ShiftParamList.
function LM_ShiftParamListSub_CreateFcn(hObject, eventdata, handles)
% hObject    handle to LM_ShiftParamListSub (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: contents = cellstr(get(hObject,'String')) returns LM_ShiftParamListSub contents as cell array
%        contents{get(hObject,'Value')} returns selected item from LM_ShiftParamListSub



% --- Executes on selection change in LM_ShiftParamList.
function LM_ShiftParamList_Callback(hObject, eventdata, handles)
% hObject    handle to LM_ShiftParamList (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: contents = cellstr(get(hObject,'String')) returns LM_ShiftParamList contents as cell array
%        contents{get(hObject,'Value')} returns selected item from LM_ShiftParamList
global StressParamInfo SimState UnParamVal

% 加载拉偏参数
% LoadUncertParam;
% UnParamVal = evalin('base','UnParamVal');

ShiftParamListIndex = get(handles.LM_ShiftParamList,'Value');
set(handles.LM_ShiftParamListSub,'Value',1);
set(handles.LM_ShiftParamListSub,'String',StressParamInfo.Param{ShiftParamListIndex});
ShiftParamListSubIndex = get(handles.LM_ShiftParamListSub,'Value');

ParamName = char(StressParamInfo.Param{1,ShiftParamListIndex}(ShiftParamListSubIndex));
eval(['current_val = UnParamVal.',ParamName,';']);
% 参数拉偏sliderEdit最小值
set(handles.LM_ShiftParamMin,'String',num2str(current_val(1,1)));
% 参数拉偏sliderEdit最大值
set(handles.LM_ShiftParamMax,'String',num2str(current_val(3,1)));
% 参数拉偏sliderEdit初始值
set(handles.LM_ShiftParamVal,'String',num2str(current_val(2,1)));
% 参数拉偏slider初始值
set(handles.LM_ShiftParamSlider,'value',current_val(2,1));
% 参数拉偏slider最小值
set(handles.LM_ShiftParamSlider,'Min',current_val(1,1));
% 参数拉偏slider最大值
set(handles.LM_ShiftParamSlider,'Max',current_val(3,1));

LM_LoopsLstBx_Callback(hObject, eventdata, handles);



% --- Executes during object creation, after setting all properties.
function LM_ShiftParamList_CreateFcn(hObject, ~, handles)
% hObject    handle to LM_ShiftParamList (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: listbox controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end


% --- Executes on button press in LM_SimStart.
function LM_SimStart_Callback(hObject, eventdata, handles)
% hObject    handle to LM_SimStart (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)
global SimNum  UnParamCombList LM_LoopsLst TrmLn_sim mass SimState vehicle_path gui_path ModelList LM_TrimResArray LM_FigHdl LM_TrimThrCmd TrimResDisp HandlesList SimDataPath
SimDataPath = 'SimData';
rmdir('SimData','s');
mkdir('SimData');
NLoopLst = length(LM_LoopsLst);
cd([vehicle_path,'\SIM']);
RunModelWait = waitbar(0.05,'正在运行模型，请稍等...');
SimNumTemp = 0;
for k = 1:SimNum
    % 加载不确定参数
%     UnParamLoad;
    LoadUncertParam;
    for i = 1:TrmLn_sim.NTrimPts
        AHtrimlin(i);
        A_cas   = TrmLn_sim.TA_cas(:,:,i);
        B_cas   = TrmLn_sim.TB_cas(:,:,i);
        C_cas   = TrmLn_sim.TC_cas(:,:,i);
        D_cas   = TrmLn_sim.TD_cas(:,:,i);

        A_lon   = TrmLn_sim.TA_lon(:,:,i);
        B_lon   = TrmLn_sim.TB_lon(:,:,i);
        C_lon   = TrmLn_sim.TC_lon(:,:,i);
        D_lon   = TrmLn_sim.TD_lon(:,:,i);

        A_lat   = TrmLn_sim.TA_lat(:,:,i);
        B_lat   = TrmLn_sim.TB_lat(:,:,i);
        C_lat   = TrmLn_sim.TC_lat(:,:,i);
        D_lat   = TrmLn_sim.TD_lat(:,:,i);

        X0_cas  = zeros(9,1);
        X0_lon  = zeros(9,1);
        X0_lat  = zeros(9,1);

        theta0  = TrmLn_sim.VTrimTheta(i);
        phi0    = TrmLn_sim.VTrimPhi(i);
        gamma0  = TrmLn_sim.Vgamma0(i);
        Nzw0    = TrmLn_sim.VNzw(i);
        Beta0   = TrmLn_sim.VBeta0(i);
        Alpha0  = TrmLn_sim.VAlpha0(i);
        aex0_g  = -tan(theta0/57.3);
        aey0_g  = tan(phi0/57.3);
        
        eval(['Pt',num2str(i),'Case',num2str(k),'_Trim.Phi = TrmLn_sim.VTrimPhi(',num2str(i)',');']);
        eval(['Pt',num2str(i),'Case',num2str(k),'_Trim.Theta = TrmLn_sim.VTrimTheta(',num2str(i)',');']);
        eval(['Pt',num2str(i),'Case',num2str(k),'_Trim.Prs = TrmLn_sim.VTrimPrs(',num2str(i)',');']);
        
        eval(['Pt',num2str(i),'Case',num2str(k),'_Trim.TrimThrCmd = TrmLn_sim.VTrimThrCmd(',num2str(i)',');']);
        eval(['Pt',num2str(i),'Case',num2str(k),'_Trim.TrimDaLCmd = TrmLn_sim.VTrimDaLCmd(',num2str(i)',');']);
        eval(['Pt',num2str(i),'Case',num2str(k),'_Trim.TrimDaRCmd = TrmLn_sim.VTrimDaRCmd(',num2str(i)',');']);
        eval(['Pt',num2str(i),'Case',num2str(k),'_Trim.TrimDeLCmd = TrmLn_sim.VTrimDeLCmd(',num2str(i)',');']);
        eval(['Pt',num2str(i),'Case',num2str(k),'_Trim.TrimDeRCmd = TrmLn_sim.VTrimDeRCmd(',num2str(i)',');']);
%         eval(['Pt',num2str(i),'Case',num2str(k),'_Trim.A0 = TrmLn_sim.VTrimDaLCmd(',num2str(i)',');']);
%         eval(['Pt',num2str(i),'Case',num2str(k),'_Trim.A1 = TrmLn_sim.VTrimA1(',num2str(i)',');']);
%         eval(['Pt',num2str(i),'Case',num2str(k),'_Trim.B1 = TrmLn_sim.VTrimB1(',num2str(i)',');']);
%         eval(['Pt',num2str(i),'Case',num2str(k),'_Trim.A0tr = TrmLn_sim.VTrimDaLCmdtr(',num2str(i)',');']);

        assignin('base','A_cas',A_cas);
        assignin('base','B_cas',B_cas);
        assignin('base','C_cas',C_cas);
        assignin('base','D_cas',D_cas);

        assignin('base','A_lon',A_lon);
        assignin('base','B_lon',B_lon);
        assignin('base','C_lon',C_lon);
        assignin('base','D_lon',D_lon);

        assignin('base','A_lat',A_lat);
        assignin('base','B_lat',B_lat);
        assignin('base','C_lat',C_lat);
        assignin('base','D_lat',D_lat);

        assignin('base','X0_cas',X0_cas);
        assignin('base','X0_lon',X0_lon);
        assignin('base','X0_lat',X0_lat);

        assignin('base','theta0',theta0);
        assignin('base','phi0',phi0);
        assignin('base','gamma0',gamma0);
        assignin('base','Nzw0',Nzw0);
        assignin('base','Beta0',Beta0);
        assignin('base','Alpha0',Alpha0);
        assignin('base','aex0_g',aex0_g);
        assignin('base','aey0_g',aey0_g);
        
        %采用插值表是否合适？？？
        InterpGainParam(TrmLn_sim.Vc(i),TrmLn_sim.Vt(i),...
                        TrmLn_sim.alt_sl(i),TrmLn_sim.A0(i));
       for j = 1:NLoopLst
           mdlname          = LM_LoopsLst{j};
           [A,B,C,D]        = linmod(mdlname);
%            ModelList{k,i,j}  = ss(A,B,C,D);
           sim(mdlname);
           % 后期增加仿真结果保存功能，将线性蒙特卡洛仿真结果保存，再次仿真时需检查是否覆盖上次仿真结果。
           % 将仿真结果拆分成多组进行保存
           eval(['Pt',num2str(i),'Case',num2str(k),'_Frequency{',num2str(j),'}=ss(A,B,C,D);']);
           eval(['Pt',num2str(i),'Case',num2str(k),'_Time{',num2str(j),'}=[DrawVars tout];']);
           SimNumTemp = SimNumTemp +1;
           waitbar(max(0.1,SimNumTemp/(TrmLn_sim.NTrimPts * NLoopLst * SimNum)),RunModelWait,'正在进行蒙特卡洛仿真，请稍等...');
       end
           cd([gui_path,'\SimData']);
           eval(['save ','Pt',num2str(i),'Case',num2str(k),'_Trim ','Pt',num2str(i),'Case',num2str(k),'_Trim;']);
           eval(['clear ','Pt',num2str(i),'Case',num2str(k),'_Trim;']);
           eval(['save ','Pt',num2str(i),'Case',num2str(k),'_Frequency',' ','Pt',num2str(i),'Case',num2str(k),'_Frequency;']);
           eval(['clear ','Pt',num2str(i),'Case',num2str(k),'_Frequency;']);
           eval(['save ','Pt',num2str(i),'Case',num2str(k),'_Time',' ','Pt',num2str(i),'Case',num2str(k),'_Time;']);
           eval(['clear ','Pt',num2str(i),'Case',num2str(k),'_Time;']);
           cd([vehicle_path,'\SIM']);
    end
end
waitbar(1,RunModelWait,'模型运行完毕！');
pause(1.0);
close(RunModelWait);
cd(gui_path);
cd([gui_path,'\SimData']);
save HandlesList HandlesList;
save UnParamCombList UnParamCombList;
cd(gui_path);
if (SimState == 1 || SimState == 2)
    axes(LM_TrimThrCmd);
    if ~isempty(LM_FigHdl.TrimA0AB)
       delete(LM_FigHdl.TrimA0AB); 
    end
    for i = 1:SimNum
        MsgText_temp = TrimResDispFunc(TrmLn_sim.CrntPtNum,i);  
        MsgText(:,:,i) = MsgText_temp;
    end
    set(TrimResDisp,'String',MsgText);
    LM_LoopsLstBx_Callback(hObject, eventdata, handles);
end
SimState == 2;
% assignin('base','ModelList',ModelList);
% assignin('base','SimNum',SimNum);

function LM_SimNum_Callback(hObject, eventdata, handles)
% hObject    handle to LM_SimNum (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of LM_SimNum as text
%        str2double(get(hObject,'String')) returns contents of LM_SimNum as a double
global SimNum UnParamDistType UnParamInfo UnParamVal UnParamCombList SimState TrmLn_sim LM_LoopsLst ModelList HandlesList UnParamCombDisplay gui_path

SimNum = str2num(get(handles.LM_SimNum,'String'));
HandlesList = cell(SimNum,1);
% 不确定参数数目
NUnParamList = 0;
for i = 1:length(UnParamInfo.Param)
    for j = 1:length(UnParamInfo.Param{i})      
        NUnParamList = NUnParamList+1;
        UnParamDistTypeTemp{NUnParamList} = UnParamDistType.List{i}(j);
    end
end
ParamNameArray = cell(NUnParamList,1);
num_temp = 1;
for i = 1:length(UnParamInfo.Param)
    for j = 1:length(UnParamInfo.Param{i})
        ParamNameArray(num_temp) = UnParamInfo.Param{i}(j);
        num_temp = num_temp + 1;
    end
end
UnParamCombList = zeros(SimNum,NUnParamList);
NLoopLst = length(LM_LoopsLst);
ListTemp = cell(SimNum);
for i = 1:SimNum
    for j = 1:NUnParamList
        ParamName = char(ParamNameArray(j));
        if(UnParamDistTypeTemp{j} == 0)
            eval(['UnParamCombList(i,j) = UnParamVal.',ParamName,'(2);']);
        end
        if(UnParamDistTypeTemp{j} == 1)
            eval(['UnParamCombList(i,j) = random(''','Uniform',''',','UnParamVal.',ParamName,'(1),','UnParamVal.',ParamName,'(3));']);
        end
         % 正态分布方式需确定每个不确定参数的miu和sigma，也需要采用参数预置的方式加载，目前sigma全部为1，对于部分量不合适
        if(UnParamDistTypeTemp{j} == 2)
            eval(['UnParamCombList(i,j) = random(''','Normal',''',','UnParamVal.',ParamName,'(2), 1);']);
        end
        % 指数分布方式目前尚未实现
        if(UnParamDistTypeTemp{j} == 3)
            eval(['UnParamCombList(i,j) = random(''','Uniform',''',','UnParamVal.',ParamName,'(1),','UnParamVal.',ParamName,'(3));']);
        end
    end
    eval(['HandlesList{i} = ''','Case',num2str(i),''';']);
end
set(UnParamCombDisplay,'String',num2str(UnParamCombList));
% 后期增加功能：重新仿真时，是够删除上次仿真结果
% ModelList = cell(SimNum,TrmLn_sim.NTrimPts,NLoopLst);
assignin('base','UnParamCombList',UnParamCombList);
assignin('base','HandlesList',HandlesList);


% --- Executes during object creation, after setting all properties.
function LM_SimNum_CreateFcn(hObject, eventdata, handles)
% hObject    handle to LM_SimNum (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: edit controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end



% --- Executes on button press in LM_NormVal.
function LM_NormVal_Callback(hObject, eventdata, handles)
% hObject    handle to LM_NormVal (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hint: get(hObject,'Value') returns toggle state of LM_NormVal
global UnParamDistType UnParamVal UnParamListIndex UnParamInfo
UnParamDistType.Type = 0;
%加载不确定性参数
LoadUncertParam;
UnParamVal = evalin('base','UnParamVal');
UnParamListIndex = get(handles.LM_UnParamList,'Value');
UnParamListSubIndex = get(handles.LM_UnParamListSub,'Value');
UnParamTypeChose(UnParamDistType,UnParamVal,UnParamInfo.Param,UnParamListIndex,UnParamListSubIndex);



% --- Executes on button press in LM_UiformDist.
function LM_UiformDist_Callback(hObject, eventdata, handles)
% hObject    handle to LM_UiformDist (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hint: get(hObject,'Value') returns toggle state of LM_UiformDist
global UnParamDistType UnParamInfo UnParamVal UnParamListIndex
UnParamDistType.Type = 1;
UnParamListIndex = get(handles.LM_UnParamList,'Value');
UnParamListSubIndex = get(handles.LM_UnParamListSub,'Value');
UnParamTypeChose(UnParamDistType,UnParamVal,UnParamInfo.Param,UnParamListIndex,UnParamListSubIndex);



% --- Executes on button press in LM_NormDist.
function LM_NormDist_Callback(hObject, eventdata, handles)
% hObject    handle to LM_NormDist (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hint: get(hObject,'Value') returns toggle state of LM_NormDist
global UnParamDistType UnParamInfo UnParamVal 
UnParamDistType.Type = 2;
UnParamListIndex = get(handles.LM_UnParamList,'Value');
UnParamListSubIndex = get(handles.LM_UnParamListSub,'Value');
UnParamTypeChose(UnParamDistType,UnParamVal,UnParamInfo.Param,UnParamListIndex,UnParamListSubIndex);



% --- Executes on button press in LM_ExpDist.
function LM_ExpDist_Callback(hObject, eventdata, handles)
% hObject    handle to LM_ExpDist (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hint: get(hObject,'Value') returns toggle state of LM_ExpDist
global UnParamDistType UnParamInfo UnParamVal 
UnParamDistType.Type = 3;
UnParamListIndex = get(handles.LM_UnParamList,'Value');
UnParamListSubIndex = get(handles.LM_UnParamListSub,'Value');
UnParamTypeChose(UnParamDistType,UnParamVal,UnParamInfo.Param,UnParamListIndex,UnParamListSubIndex);



function LM_UnParamMin_Callback(hObject, eventdata, handles)
% hObject    handle to LM_UnParamMin (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of LM_UnParamMin as text
%        str2double(get(hObject,'String')) returns contents of LM_UnParamMin as a double


% --- Executes during object creation, after setting all properties.
function LM_UnParamMin_CreateFcn(hObject, eventdata, handles)
% hObject    handle to LM_UnParamMin (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: edit controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end


function LM_UnParamMax_Callback(hObject, eventdata, handles)
% hObject    handle to LM_UnParamMax (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of LM_UnParamMax as text
%        str2double(get(hObject,'String')) returns contents of LM_UnParamMax as a double


% --- Executes during object creation, after setting all properties.
function LM_UnParamMax_CreateFcn(hObject, eventdata, handles)
% hObject    handle to LM_UnParamMax (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: edit controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end



% --- Executes on selection change in LM_UnParamList.
function LM_UnParamList_Callback(hObject, eventdata, handles)
% hObject    handle to LM_UnParamList (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: contents = cellstr(get(hObject,'String')) returns LM_UnParamList contents as cell array
%        contents{get(hObject,'Value')} returns selected item from LM_UnParamList
global UnParamInfo
UnParamListIndex = get(handles.LM_UnParamList,'Value');
set(handles.LM_UnParamListSub,'Value',1);
set(handles.LM_UnParamListSub,'String',UnParamInfo.Param{UnParamListIndex});



% --- Executes during object creation, after setting all properties.
function LM_UnParamList_CreateFcn(hObject, eventdata, handles)
% hObject    handle to LM_UnParamList (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: listbox controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end


% --- Executes on selection change in LM_UnParamListSub.
function LM_UnParamListSub_Callback(hObject, eventdata, handles)
% hObject    handle to LM_UnParamListSub (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: contents = cellstr(get(hObject,'String')) returns LM_UnParamListSub contents as cell array
%        contents{get(hObject,'Value')} returns selected item from
%        LM_UnParamListSub
global UnParamInfo UnParamDistType UnParamVal
UnParamListIndex = get(handles.LM_UnParamList,'Value');
UnParamListSubIndex = get(handles.LM_UnParamListSub,'Value');
UnParamTypeChose(UnParamDistType,UnParamVal,UnParamInfo.Param,UnParamListIndex,UnParamListSubIndex);

% --- Executes during object creation, after setting all properties.
function LM_UnParamListSub_CreateFcn(hObject, eventdata, handles)
% hObject    handle to LM_UnParamListSub (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: listbox controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end


% --- Executes on mouse press over axes background.
function LM_NicholsBodeAxes_ButtonDownFcn(hObject, eventdata, handles)
% hObject    handle to LM_NicholsBodeAxes (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)


% --- Executes on selection change in LM_UnParamCombDisplay.
function LM_UnParamCombDisplay_Callback(hObject, eventdata, handles)
% hObject    handle to LM_UnParamCombDisplay (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: contents = cellstr(get(hObject,'String')) returns LM_UnParamCombDisplay contents as cell array
%        contents{get(hObject,'Value')} returns selected item from LM_UnParamCombDisplay
global LM_XList HandlesOfSelected LM_StepsAxes TrmLn_sim HandlesList UnParamCombDisplay SimState LM_LoopLstBx LM_FigHdl LM_TrimResArray SimNum LM_TrimThrCmd TrimResDisp gui_path

if(SimState ==1)
    Index = get(UnParamCombDisplay,'Value');
    LoopListIndex = get(LM_LoopLstBx,'Value');
    N   = length(LM_XList);

    if  ishandle(HandlesOfSelected)
        delete(HandlesOfSelected);
        HandlesOfSelected = zeros(N,1);
    end

    cd([gui_path,'\SimData']);
    for i=1:N
        axes(LM_StepsAxes{i});
        hold on;
        eval(['load Pt',num2str(TrmLn_sim.CrntPtNum),'Case',num2str(Index),'_Time;']);
        eval(['DrawVarsList = Pt',num2str(TrmLn_sim.CrntPtNum),'Case',num2str(Index),'_Time;']);
        HandlesOfSelected(i) = plot(DrawVarsList{LoopListIndex}(:,end),DrawVarsList{LoopListIndex}(:,i),'r','LineWidth',2,'DisplayName',HandlesList{Index},'ButtonDownFcn',@lineCallback);
        axis auto;
        eval(['clear Pt',num2str(TrmLn_sim.CrntPtNum),'Case',num2str(Index),'_Time;']);
    end
 
    axes(LM_TrimThrCmd)
    if ~isempty(LM_FigHdl.TrimA0AB)
        delete(LM_FigHdl.TrimA0AB);
           for i = 1:SimNum
               eval(['load Pt',num2str(TrmLn_sim.CrntPtNum),'Case',num2str(i),'_Trim;']);
               A0 = eval(['Pt',num2str(TrmLn_sim.CrntPtNum),'Case',num2str(i),'_Trim.A0']);
               A1 = eval(['Pt',num2str(TrmLn_sim.CrntPtNum),'Case',num2str(i),'_Trim.A1']);
               B1 = eval(['Pt',num2str(TrmLn_sim.CrntPtNum),'Case',num2str(i),'_Trim.B1']);
               if i == Index
                    LM_FigHdl.TrimA0AB(i) = plot(A0,sqrt(A1*A1 + B1*B1),'x','LineWidth',2,'DisplayName',HandlesList{i},'ButtonDownFcn',@lineCallback);
               else
                    LM_FigHdl.TrimA0AB(i) = plot(A0,sqrt(A1*A1 + B1*B1),'x','DisplayName',HandlesList{i},'ButtonDownFcn',@lineCallback);
               end
               eval(['clear Pt',num2str(TrmLn_sim.CrntPtNum),'Case',num2str(i),'_Trim;']);
           end
    end
    cd(gui_path);
    % 设定对应配平值
    set(TrimResDisp,'Value',((Index-1)*8+1));
end

% --- Executes during object creation, after setting all properties.
function LM_UnParamCombDisplay_CreateFcn(hObject, eventdata, handles)
% hObject    handle to LM_UnParamCombDisplay (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: listbox controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end

% --- Executes on button press in LM_NclsRdBttn.
function LM_UnNormalPtsSelect_Callback(hObject, eventdata, handles)
% hObject    handle to LM_UnNormalPtsSelect (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hint: get(hObject,'Value') returns toggle state of LM_UnNormalPtsSelect
global UnParamCombList UnNorPts 
Val = get(handles.LM_UnParamCombDisplay,'Value');
[m1,n1] = size(UnParamCombList);
[m2,n2] = size(UnNorPts);
if isempty(UnNorPts)
    UnNorPts = UnParamCombList(Val,:);
elseif (m1>m2)
    for i = 1:m2
        temp(i) = all(UnParamCombList(Val,:) == UnNorPts(i,:));
    end
    if(~any(temp))
        UnNorPts = [UnNorPts;UnParamCombList(Val,:)];
    end
end
set(handles.LM_UnParamCombFailed,'String',num2str(UnNorPts));


% --- Executes on button press in LM_NclsRdBttn.
function LM_SingleSim_Callback(hObject, eventdata, handles)
% hObject    handle to LM_SingleSim (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hint: get(hObject,'Value') returns toggle state of LM_SingleSim
global UnNorPts vehicle_path LM_LoopsLst gui_path mass LM_Bode_or_Nicols LM_StepsAxes OutputLst TrmLn_sim SimState
Val = get(handles.LM_UnParamCombFailed,'Value');
LoopListIndex = get(handles.LM_LoopsLstBx,'Value');
cd([vehicle_path,'\SIM']);
RunModelWait = waitbar(0.1,'正在运行模型，请稍等...');
% 待不确定参数数目更新后，补充该部分
mass.mass0 = UnNorPts(Val,1);
mass.CG_o0 = [UnNorPts(Val,2); UnNorPts(Val,3); UnNorPts(Val,4)];
mass.CG_fuel = [UnNorPts(Val,5); UnNorPts(Val,6); UnNorPts(Val,7)];
mass.innertial0(1,1) = UnNorPts(Val,8); 
mass.innertial0(2,2) = UnNorPts(Val,9); 
mass.innertial0(3,3) = UnNorPts(Val,10);
assignin('base','mass',mass);

HATrimLinFuncSim(TrmLn_sim.CrntPtNum);
A_cas   = TrmLn_sim.TA_cas(:,:,TrmLn_sim.CrntPtNum);
B_cas   = TrmLn_sim.TB_cas(:,:,TrmLn_sim.CrntPtNum);
C_cas   = TrmLn_sim.TC_cas(:,:,TrmLn_sim.CrntPtNum);
D_cas   = TrmLn_sim.TD_cas(:,:,TrmLn_sim.CrntPtNum);

A_lon   = TrmLn_sim.TA_lon(:,:,TrmLn_sim.CrntPtNum);
B_lon   = TrmLn_sim.TB_lon(:,:,TrmLn_sim.CrntPtNum);
C_lon   = TrmLn_sim.TC_lon(:,:,TrmLn_sim.CrntPtNum);
D_lon   = TrmLn_sim.TD_lon(:,:,TrmLn_sim.CrntPtNum);

A_lat   = TrmLn_sim.TA_lat(:,:,TrmLn_sim.CrntPtNum);
B_lat   = TrmLn_sim.TB_lat(:,:,TrmLn_sim.CrntPtNum);
C_lat   = TrmLn_sim.TC_lat(:,:,TrmLn_sim.CrntPtNum);
D_lat   = TrmLn_sim.TD_lat(:,:,TrmLn_sim.CrntPtNum);

X0_cas  = zeros(9,1);
X0_lon  = zeros(9,1);
X0_lat  = zeros(9,1);

theta0  = TrmLn_sim.VTrimTheta(TrmLn_sim.CrntPtNum);
phi0    = TrmLn_sim.VTrimPhi(TrmLn_sim.CrntPtNum);
gamma0  = TrmLn_sim.Vgamma0(TrmLn_sim.CrntPtNum);
Nzw0    = TrmLn_sim.VNzw(TrmLn_sim.CrntPtNum);
Beta0   = TrmLn_sim.VBeta0(TrmLn_sim.CrntPtNum);
Alpha0  = TrmLn_sim.VAlpha0(TrmLn_sim.CrntPtNum);
aex0_g  = -tan(theta0/57.3);
aey0_g  = tan(phi0/57.3);

assignin('base','A_cas',A_cas);
assignin('base','B_cas',B_cas);
assignin('base','C_cas',C_cas);
assignin('base','D_cas',D_cas);

assignin('base','A_lon',A_lon);
assignin('base','B_lon',B_lon);
assignin('base','C_lon',C_lon);
assignin('base','D_lon',D_lon);

assignin('base','A_lat',A_lat);
assignin('base','B_lat',B_lat);
assignin('base','C_lat',C_lat);
assignin('base','D_lat',D_lat);

assignin('base','X0_cas',X0_cas);
assignin('base','X0_lon',X0_lon);
assignin('base','X0_lat',X0_lat);

assignin('base','theta0',theta0);
assignin('base','phi0',phi0);
assignin('base','gamma0',gamma0);
assignin('base','Nzw0',Nzw0);
assignin('base','Beta0',Beta0);
assignin('base','Alpha0',Alpha0);
assignin('base','aex0_g',aex0_g);
assignin('base','aey0_g',aey0_g);

%采用插值表是否合适？？？
InterpGainParam(TrmLn_sim.Vc(TrmLn_sim.CrntPtNum),TrmLn_sim.Vt(TrmLn_sim.CrntPtNum),...
                TrmLn_sim.alt_sl(TrmLn_sim.CrntPtNum),TrmLn_sim.A0(TrmLn_sim.CrntPtNum));

mdlname          = LM_LoopsLst{LoopListIndex};
Outputs     = OutputLst{LoopListIndex};
[A,B,C,D]        = linmod(mdlname);
sim(mdlname);
waitbar(1,RunModelWait,'模型运行完毕！');
pause(1.0);
close(RunModelWait);
axes(handles.LM_NicholsBodeAxes)
cla;
NicholsStepsPlot(mdlname,Outputs,handles.LM_NicholsBodeAxes,LM_StepsAxes,LM_Bode_or_Nicols);
cd(gui_path);
% SimState = 0;

function MsgText_temp = TrimResDispFunc(CrntPtNum,SimCase)  
global LM_FigHdl gui_path HandlesList TrmLn_sim SimDataPath
cd([gui_path,'\',SimDataPath]);
if SimCase ==0
    texttitle   =   ['设计点',num2str(TrmLn_sim.CrntPtNum),'的配平结果如下：'];
    text1       =   ['俯仰角(deg)：',num2str(TrmLn_sim.VTrimTheta(TrmLn_sim.CrntPtNum))];
    text2       =   ['滚转角(deg)：',num2str(TrmLn_sim.VTrimPhi(TrmLn_sim.CrntPtNum))];
    text3       =   ['配平精度：',num2str(TrmLn_sim.VTrimPrs(TrmLn_sim.CrntPtNum))];
    
%     text4       =   ['旋翼总距(deg)：',num2str(TrmLn_sim.VTrimA0(TrmLn_sim.CrntPtNum))];
%     text5       =   ['横向周期变距(deg)：',num2str(TrmLn_sim.VTrimA1(TrmLn_sim.CrntPtNum))];
%     text6       =   ['纵向周期变距(deg)：',num2str(TrmLn_sim.VTrimB1(TrmLn_sim.CrntPtNum))];
%     text7       =   ['尾桨桨距(deg)：',num2str(TrmLn_sim.VTrimA0tr(TrmLn_sim.CrntPtNum))]; 
    
    text4       =   ['配平油门指令：',num2str(TrmLn_sim.VTrimThrCmd(TrmLn_sim.CrntPtNum))];
    text5       =   ['配平左副翼舵偏(deg)：',num2str(TrmLn_sim.VTrimDaLCmd(TrmLn_sim.CrntPtNum))];
    text6       =   ['配平右副翼舵偏(deg)：',num2str(TrmLn_sim.VTrimDaRCmd(TrmLn_sim.CrntPtNum))];
    text7       =   ['配平左V尾舵偏(deg)：',num2str(TrmLn_sim.VTrimDeLCmd(TrmLn_sim.CrntPtNum))]; 
    text8       =   ['配平左V尾舵偏(deg)：',num2str(TrmLn_sim.VTrimDeRCmd(TrmLn_sim.CrntPtNum))]; 
    
%     LM_FigHdl.TrimA0AB(1) = plot(TrmLn_sim.VTrimA0(TrmLn_sim.CrntPtNum),...
%         sqrt(TrmLn_sim.VTrimA1(TrmLn_sim.CrntPtNum)*TrmLn_sim.VTrimA1(TrmLn_sim.CrntPtNum) +... 
%         TrmLn_sim.VTrimB1(TrmLn_sim.CrntPtNum)*TrmLn_sim.VTrimB1(TrmLn_sim.CrntPtNum)),'x'); 
    
    LM_FigHdl.TrimThrCmd(1) = plot(TrmLn_sim.VTrimThrCmd(TrmLn_sim.CrntPtNum),'x');
else
    eval(['load ','Pt',num2str(CrntPtNum),'Case',num2str(SimCase),'_Trim;']);
    Phi = eval(['Pt',num2str(CrntPtNum),'Case',num2str(SimCase),'_Trim.Phi']);
    Theta = eval(['Pt',num2str(CrntPtNum),'Case',num2str(SimCase),'_Trim.Theta']);
    Prs = eval(['Pt',num2str(CrntPtNum),'Case',num2str(SimCase),'_Trim.Prs']);

%     A0 = eval(['Pt',num2str(CrntPtNum),'Case',num2str(SimCase),'_Trim.A0']);
%     A1 = eval(['Pt',num2str(CrntPtNum),'Case',num2str(SimCase),'_Trim.A1']);
%     B1 = eval(['Pt',num2str(CrntPtNum),'Case',num2str(SimCase),'_Trim.B1']);
%     A0tr = eval(['Pt',num2str(CrntPtNum),'Case',num2str(SimCase),'_Trim.A0tr']);
    
    ThrCmd = eval(['Pt',num2str(CrntPtNum),'Case',num2str(SimCase),'_Trim.ThrCmd']);
    DaLCmd= eval(['Pt',num2str(CrntPtNum),'Case',num2str(SimCase),'_Trim.DaLCmd']);
    DaRCmd= eval(['Pt',num2str(CrntPtNum),'Case',num2str(SimCase),'_Trim.DaRCmd']);
    DeLCmd = eval(['Pt',num2str(CrntPtNum),'Case',num2str(SimCase),'_Trim.DeLCmd']);
    DeRCmd = eval(['Pt',num2str(CrntPtNum),'Case',num2str(SimCase),'_Trim.DeRCmd']);
    
%  if ~isempty(HandlesList)
%         LM_FigHdl.TrimA0AB(SimCase) = plot(A0,sqrt(A1*A1 + B1*B1),'x','DisplayName',HandlesList{SimCase},'ButtonDownFcn',@lineCallback);
%     else
%         LM_FigHdl.TrimA0AB(SimCase) = plot(A0,sqrt(A1*A1 + B1*B1),'x');
%     end
%     texttitle   =   ['设计点',num2str(CrntPtNum),',Case',num2str(SimCase),'的配平结果如下：'];
%     text1       =   ['俯仰角(deg)：',num2str(Theta)];
%     text2       =   ['滚转角(deg)：',num2str(Phi)];
%     text3       =   ['配平精度：',num2str(Prs)];
%     text4       =   ['旋翼总距(deg)：',num2str(A0)];
%     text5       =   ['横向周期变距(deg)：',num2str(A1)];
%     text6       =   ['纵向周期变距(deg)：',num2str(B1)];
%     text7       =   ['尾桨桨距(deg)：',num2str(A0tr)];  
    
    if ~isempty(HandlesList)
        LM_FigHdl.TrimThrCmd(SimCase) = plot(TrmLn_sim.VTrimThrCmd(TrmLn_sim.CrntPtNum),'x','DisplayName',HandlesList{SimCase},'ButtonDownFcn',@lineCallback);
    else
        LM_FigHdl.TrimThrCmd(SimCase) = plot(TrmLn_sim.VTrimThrCmd(TrmLn_sim.CrntPtNum),'x');
    end
    texttitle   =   ['设计点',num2str(CrntPtNum),',Case',num2str(SimCase),'的配平结果如下：'];
    text1       =   ['俯仰角(deg)：',num2str(Theta)];
    text2       =   ['滚转角(deg)：',num2str(Phi)];
    text3       =   ['配平精度：',num2str(Prs)];
    
    text4       =   ['配平油门指令：',num2str(ThrCmd)];
    text5       =   ['配平左副翼舵偏(deg)：',num2str(DaLCmd)];
    text6       =   ['配平右副翼舵偏(deg)：',num2str(DaRCmd)];
    text7       =   ['配平左V尾舵偏(deg)：',num2str(DeLCmd )];  
    text8       =   ['配平右V尾舵偏(deg)：',num2str(DeRCmd )];  
    
end 
MsgText_temp = {texttitle;text1;text2;text3;text4;text5;text6;text7};
eval(['clear ','Pt',num2str(CrntPtNum),'Case',num2str(SimCase)],'_Trim;');
cd(gui_path);