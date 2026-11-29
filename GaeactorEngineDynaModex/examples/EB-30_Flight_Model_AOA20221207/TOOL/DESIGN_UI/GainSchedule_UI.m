function varargout = GainSchedule_UI(varargin)
% GAINSCHEDULE_UI MATLAB code for GainSchedule_UI.fig
%      GAINSCHEDULE_UI, by    itself, creates a new GAINSCHEDULE_UI or raises the existing
%      singleton*.
%
%      H = GAINSCHEDULE_UI returns the handle to a new GAINSCHEDULE_UI or the handle to
%      the existing singleton*.
%
%      GAINSCHEDULE_UI('CALLBACK',hObject,eventData,handles,...) calls the local
%      function named CALLBACK in GAINSCHEDULE_UI.M with the given input arguments.
%
%      GAINSCHEDULE_UI('Property','Value',...) creates a new GAINSCHEDULE_UI or raises the
%      existing singleton*.  Starting from the left, property value pairs are
%      applied to the GUI before GainSchedule_UI_OpeningFcn gets called.  An
%      unrecognized property name or invalid value makes property application
%      stop.  All inputs are passed to GainSchedule_UI_OpeningFcn via varargin.
%
%      *See GUI Options on GUIDE's Tools menu.  Choose "GUI allows only one
%      instance to run (singleton)".
%
% See also: GUIDE, GUIDATA, GUIHANDLES

% Edit the above text to modify the response to help GainSchedule_UI
% Begin initialization code - DO NOT EDIT
gui_Singleton = 1;
gui_State = struct('gui_Name',       mfilename, ...
                   'gui_Singleton',  gui_Singleton, ...
                   'gui_OpeningFcn', @GainSchedule_UI_OpeningFcn, ...
                   'gui_OutputFcn',  @GainSchedule_UI_OutputFcn, ...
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


% --- Executes just before GainSchedule_UI is made visible.
function GainSchedule_UI_OpeningFcn(hObject, eventdata, handles, varargin)
% This function has no output args, see OutputFcn.
% hObject    handle to figure
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)
% varargin   command line arguments to GainSchedule_UI (see VARARGIN)

% Choose default command line output for GainSchedule_UI
handles.output = hObject;

% Update handles structure
guidata(hObject, handles);

% UIWAIT makes GainSchedule_UI wait for user response (see UIRESUME)
% uiwait(handles.figure1);
%% 全局变量申明
% 状态控制变量
global TrmLn PFM CtrlDev_State globals cl_param cl_param_init
% 飞行器目标路径
global vehicle_path gui_path rotor_info fixero eng_info over_all_info  mass
% 飞行器参数与性能计算结果
global GainsList LoopsLst Bode_or_Nicols StepsAxes OutputLst CurGainInfo
%% 将base空间参数导入
mass            = evalin('base', 'mass_info');
% PFM             = evalin('base', 'PFM');
rotor_info      = evalin('base', 'rotor_info');
fixero          = evalin('base', 'fixero_info');
% eng_info        = evalin('base', 'eng_info');
% over_all_info   = evalin('base', 'over_all_info');
vehicle_path    = evalin('base', 'vehicle_path');
globals         = evalin('base', 'globals');
gui_path        = evalin('base', 'gui_path');
TrmLn        	= evalin('base', 'TrmLn');
CtrlDev_State  	= evalin('base', 'CtrlDev_State');
% assignin('base','cl_param', cl_param);
%% 整理现有配平点自变量(升序)
% 为了防止自变量相同的情况，在每个自变量的基础上加上一个小扰动值；
TrmLn.Vc                    = TrmLn.VVc0(1:TrmLn.NTrimPts) + 0.01*rand(TrmLn.NTrimPts,1);
TrmLn.Vt                    = TrmLn.VVel(1:TrmLn.NTrimPts) + 0.01*rand(TrmLn.NTrimPts,1);
TrmLn.alt_sl                = TrmLn.VAlt(1:TrmLn.NTrimPts) + 0.01*rand(TrmLn.NTrimPts,1);
TrmLn.DaCmd                   = TrmLn.VTrimDaCmd(1:TrmLn.NTrimPts) + 0.01*rand(TrmLn.NTrimPts,1);
[CurGainInfo.Vc,CurGainInfo.VcN]            = sort(TrmLn.Vc);
[CurGainInfo.Vt,CurGainInfo.VtN]            = sort(TrmLn.Vt);
[CurGainInfo.alt_sl,CurGainInfo.alt_slN]	= sort(TrmLn.alt_sl);
[CurGainInfo.DaCmd,CurGainInfo.DaCmdN]	        = sort(TrmLn.DaCmd);
%
CurGainInfo.CurPtColl = 1;
assignin('base','CurGainInfo', CurGainInfo);
assignin('base','TrmLn', TrmLn);
%% 将TrmLn参数导入base空间
TrmLn        	= evalin('base', 'TrmLn');
%% 初始化控制器种类
% ControlLoop listbox initialization
% 初始化控制器总数
NLoops          = 5;
LoopsLst        = cell(NLoops,1);
LoopsLst{1}     = 'CAS_PIT_tl';
LoopsLst{2}     = 'CAS_PIT_ft';
LoopsLst{3}     = 'CAS_ROL_tl';
LoopsLst{4}     = 'CAS_ROL_ft';
LoopsLst{5}     = 'CAS_YAW';

Bode_or_Nicols  = 0;        % 0==Nicols,1==Bode
set(handles.BodeRdBttn,'Value',Bode_or_Nicols);
set(handles.NclsRdBttn,'Value',not(Bode_or_Nicols));
%% 初始化图形显示顺序
StepsAxes = cell(12,1);
StepsAxes{1} = handles.TDSRAxes1;
StepsAxes{2} = handles.TDSRAxes2;
StepsAxes{3} = handles.TDSRAxes3;
StepsAxes{4} = handles.TDSRAxes4;
StepsAxes{5} = handles.TDSRAxes5;
StepsAxes{6} = handles.TDSRAxes6;
StepsAxes{7} = handles.TDSRAxes7;
StepsAxes{8} = handles.TDSRAxes8;
StepsAxes{9} = handles.TDSRAxes9;
StepsAxes{10}= handles.TDSRAxes10;
StepsAxes{11}= handles.TDSRAxes11;
StepsAxes{12}= handles.TDSRAxes12;
OutputLst   = cell(NLoops,1);
GainsList   = cell(NLoops,1);
%% 显示未配平提示对话框
if (CtrlDev_State<=0)
	msgbox('未配平线化完成所有点', '错误','error');
    return;
elseif(CtrlDev_State==1)
    cd([vehicle_path,'TOOL','\TRIM']);
    % 检查是否加载增益参数,若等于1则加载增益列表
    % 根据回路数量初始化增益列表
    for i=1:NLoops
        mdlfilename    = LoopsLst{i};
        eval(['load_system(''',mdlfilename,''')']);
        [GainsList{i},OutputLst{i}]= getTunableGains(mdlfilename);
        eval(['close_system(''',mdlfilename,''')']);
    end    
%% 加载增益与参数
    LoadGains;
    LoadParams;
%% 保存初始化增益及参数；
   cl_param_init     = cl_param;
   assignin('base','cl_param_init', cl_param_init);
% %% 初始化分配配平点增益参数存储空间，分别调用各自的参数
% SetWorkPointParam;
%% 默认安装第一个配平点状态插值增益
  	InterpGainParam(TrmLn.Vc(1,1),TrmLn.Vt(1,1),TrmLn.alt_sl(1,1),TrmLn.DaCmd(1,1));
    cd(gui_path);
else
   
end
% cl_param  	= evalin('base', 'cl_param');
%% 初始化界面参数
Colname={'配平模式','空速(m/s)','海高(m)','航迹角(deg)','法向过载','侧滑/滚转角(deg)','回转速率(deg/s)','配平状态'};
set(handles.TrimPtsTable,'ColumnName',Colname);
table_hv_data   = [TrmLn.Model(1:TrmLn.NTrimPts),...
                   TrmLn.VVc0(1:TrmLn.NTrimPts),...
                   TrmLn.VAlt(1:TrmLn.NTrimPts),...
                   TrmLn.Vgamma0(1:TrmLn.NTrimPts),...
                   TrmLn.VNzw(1:TrmLn.NTrimPts),...
                   TrmLn.VBeta0(1:TrmLn.NTrimPts),...
                   TrmLn.Vr0(1:TrmLn.NTrimPts),...
                    ~isnan(TrmLn.VTrimDaCmd(1:TrmLn.NTrimPts))];
%% 添加表格内容[Vel Alt Gamma Nz]
set(handles.TrimPtsTable,'Data',table_hv_data);
set(handles.LoopsLstBx,'String',LoopsLst);
set(handles.GainsLstBx,'String',GainsList{1});
%% 给设计界面实时调整的增益cl_param赋予初值(暂且按照线性1维插值)；
cl_param.Vc  = CurGainInfo.Vc;
cl_param.VcN = CurGainInfo.VcN;
cl_param.Vt  = CurGainInfo.Vt;
cl_param.VtN = CurGainInfo.VtN;
cl_param.alt_sl  = CurGainInfo.alt_sl;
cl_param.alt_slN = CurGainInfo.alt_slN;
cl_param.DaCmd  = CurGainInfo.DaCmd;
cl_param.DaCmdN = CurGainInfo.DaCmdN;
%% 按照线化配平点数及自变量(Vc,Vt,alt_sl)排序进行增益插值表的初始化;
NGainTable   = length(cl_param_init.ListOfMatrix);
for i=1:NGainTable
    TVarName = cl_param_init.gains.ListOfMatrix{i};
    eval(['Var_stx	= cl_param_init.gains.',TVarName,'.tx;']);
    % 超出自变量范围，则拉平
    eval(['Temp_Var = CurGainInfo.',Var_stx,';']);
    for j=1:TrmLn.NTrimPts

        eval(['IsB = CurGainInfo.',Var_stx,'(j)>max(cl_param_init.gains.',TVarName,'.vx);']);
        eval(['IsS = CurGainInfo.',Var_stx,'(j)<min(cl_param_init.gains.',TVarName,'.vx);']);
        % 若超出上边界
        if(IsB)
            eval(['Temp_Var(j)=max(cl_param_init.gains.',TVarName,'.vx);']);
        end
        % 若超出下边界
        if(IsS)
            eval(['Temp_Var(j)=min(cl_param_init.gains.',TVarName,'.vx);']);
        end
    end
    eval(['cl_param.gains.',TVarName,'.nx = TrmLn.NTrimPts;']);
    eval(['cl_param.gains.',TVarName,'.vx = CurGainInfo.',Var_stx,';']);
    eval(['Var.data = interp1(cl_param_init.gains.',TVarName,'.vx,cl_param_init.gains.',TVarName,'.data,','Temp_Var',');']);
    eval(['cl_param.gains.',TVarName,'.data = Var.data;']);
end
assignin('base','cl_param', cl_param);
%%
GainsLstBx_Callback(hObject, eventdata, handles);
%% 增益曲线图形显示
axes(handles.GainAxes);
title('增益曲线');
%% 纵向CAS特征根图形显示
axes(handles.EigValueLonAxes);
xlabel('Re');
ylabel('Im');
title('纵向CAS特征根');
%% 横航向CAS特征根图形显示
axes(handles.EigValueLatAxes);
xlabel('Re');
ylabel('Im');
title('横航向CAS特征根');

% --- Outputs from this function are returned to the command line.
function varargout = GainSchedule_UI_OutputFcn(hObject, eventdata, handles) 
% varargout  cell array for returning output args (see VARARGOUT);
% hObject    handle to figure
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Get default command line output from handles structure
varargout{1} = handles.output;


% --- Executes on selection change in LoopsLstBx.
function LoopsLstBx_Callback(hObject, eventdata, handles)
% hObject    handle to LoopsLstBx (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: contents = cellstr(get(hObject,'String')) returns LoopsLstBx contents as cell array
%        contents{get(hObject,'Value')} returns selected item from LoopsLstBx
%% 飞行器参数与性能计算结果
global GainsList
if isempty(get(handles.LoopsLstBx,'String'))
    set(handles.LoopsLstBx,'Value',1);
    return;
end
index   = get(handles.LoopsLstBx,'Value');
value   = length(GainsList{index});
set(handles.GainsLstBx,'String',GainsList{index},'value',value);
%% 强制刷新增益列表、频域时域曲线
GainsLstBx_Callback(hObject, eventdata, handles);


% --- Executes during object creation, after setting all properties.
function LoopsLstBx_CreateFcn(hObject, eventdata, handles)
% hObject    handle to LoopsLstBx (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: listbox controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end


% --- Executes on selection change in GainsLstBx.
function GainsLstBx_Callback(hObject, eventdata, handles)
% hObject    handle to GainsLstBx (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: contents = cellstr(get(hObject,'String')) returns GainsLstBx contents as cell array
%        contents{get(hObject,'Value')} returns selected item from GainsLstBx
persistent last_gain_value last_gain_name isfirst_in last_pt last_loop 
global GainsList OutputLst TrmLn LoopsLst StepsAxes Bode_or_Nicols
global vehicle_path gui_path 
global CurGainInfo cl_param

cl_param 	= evalin('base', 'cl_param');
%% 若LoopsLstBx初始未选定，则设置默认选定第一个
if isempty(get(handles.LoopsLstBx,'String'))
    set(handles.LoopsLstBx,'Value',1);
    return;
end
loop_index = get(handles.LoopsLstBx,'Value');
%% 若GainsLstBx初始未选定，则设置默认选定第一个
if isempty(get(handles.GainsLstBx,'String'))
    set(handles.GainsLstBx,'Value',1);
    return;
end
gain_index  = get(handles.GainsLstBx,'Value');
GainName    = GainsList{loop_index}{gain_index};
mdlname     = LoopsLst{loop_index};
Outputs     = OutputLst{loop_index};
% set(handles.GainEdit,'String',GainName);
%% 从cl_param中查询当前所有table配平点的增益(GainName)
[CurGainInfo.IsTable,CurGainInfo.TVarName,CurGainInfo.Var]=SearchIsTable(GainName);
assignin('base','CurGainInfo', CurGainInfo);
% 根据选中点TrmLn.CurPtNum的当前增益Gainname，查询cl_param对应的下标,返回CurGainInfo.CurPtColl
NumCurGainParam(CurGainInfo.IsTable,CurGainInfo.Var,TrmLn.CrntPtNum);
%% 根据当前点插值增益结果，更新调节条和edit框显示
eval(['initialvalue    = cl_param.',GainName,';']);
set(handles.GainEdit,'String',num2str(initialvalue));%%读取滑动条数值显示在文本编辑框内
if (abs(initialvalue)<0.001)    %%滑动条在边界处
    minValue = -1;
    maxValue = 1;
elseif(initialvalue>0.001)       %%滑动条不在边界处
    minValue = 0;
    maxValue = initialvalue*2.;
    if maxValue < initialvalue
        maxValue = initialvalue + 1.;
    end
else
    minValue = initialvalue*2.;
    maxValue = 0;
    if minValue > initialvalue
        minValue = initialvalue - 1.;
    end
end
set(handles.GainMinEdit,'String',num2str(minValue));
set(handles.GainMaxEdit,'String',num2str(maxValue));
set(handles.GainEdit,'String',num2str(initialvalue));

set(handles.GainSldr,'Max',maxValue);
set(handles.GainSldr,'Min',minValue);
set(handles.GainSldr,'Value',initialvalue);
%% 根据操作视情刷新
if(isempty(last_gain_value))
    last_gain_name  = GainName;
    last_gain_value = CurGainInfo.Var;
    last_pt         = TrmLn.CrntPtNum;
    last_loop       = mdlname;
    isfirst_in      = 1;
else
    isfirst_in      = 0;
end
IsChgGainName       = not(strcmp(last_gain_name,GainName));
IsChgGainValue      = (not(isequal(last_gain_value,CurGainInfo.Var)) && not(IsChgGainName));
IsChangePt          = (last_pt~=TrmLn.CrntPtNum);
IsChangeLoop      	= not(strcmp(last_loop,mdlname));

if(isfirst_in || IsChgGainName || IsChgGainValue || IsChangePt || IsChangeLoop)
%     if(isfirst_in || IsChgGainName || IsChgGainValue || IsChangeLoop)
        % 绘制当前所有table配平点的增益曲线
        PlotGainFunc(hObject, eventdata, handles,CurGainInfo.IsTable,CurGainInfo.TVarName,CurGainInfo.Var);
%     end
    if(isfirst_in || IsChgGainValue || IsChangeLoop || IsChangePt)
%% 刷新频域时域飞行品质响应
        A_cas   = TrmLn.TA_cas(:,:,TrmLn.CrntPtNum);
        B_cas   = TrmLn.TB_cas(:,:,TrmLn.CrntPtNum);
        C_cas   = TrmLn.TC_cas(:,:,TrmLn.CrntPtNum);
        D_cas   = TrmLn.TD_cas(:,:,TrmLn.CrntPtNum);

        A_lon   = TrmLn.TA_lon(:,:,TrmLn.CrntPtNum);
        B_lon   = TrmLn.TB_lon(:,:,TrmLn.CrntPtNum);
        C_lon   = TrmLn.TC_lon(:,:,TrmLn.CrntPtNum);
        D_lon   = TrmLn.TD_lon(:,:,TrmLn.CrntPtNum);

        A_lat   = TrmLn.TA_lat(:,:,TrmLn.CrntPtNum);
        B_lat   = TrmLn.TB_lat(:,:,TrmLn.CrntPtNum);
        C_lat   = TrmLn.TC_lat(:,:,TrmLn.CrntPtNum);
        D_lat   = TrmLn.TD_lat(:,:,TrmLn.CrntPtNum);

        X0_cas  = zeros(9,1);
        X0_lon  = zeros(9,1);
        X0_lat  = zeros(9,1);

        theta0  = TrmLn.VTrimTheta(TrmLn.CrntPtNum);
        phi0    = TrmLn.VTrimPhi(TrmLn.CrntPtNum);
        gamma0  = TrmLn.Vgamma0(TrmLn.CrntPtNum);
        Nzw0    = TrmLn.VNzw(TrmLn.CrntPtNum);
        Beta0   = TrmLn.VBeta0(TrmLn.CrntPtNum);
        Alpha0  = TrmLn.VAlpha0(TrmLn.CrntPtNum);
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
        %
        cd([vehicle_path,'\SIM']);
%% 根据当前点插值增益
        InterpGainParam(TrmLn.Vc(TrmLn.CrntPtNum),TrmLn.Vt(TrmLn.CrntPtNum),...
                        TrmLn.alt_sl(TrmLn.CrntPtNum),TrmLn.DaCmd(TrmLn.CrntPtNum));
        NicholsStepsPlot(mdlname,Outputs,handles.NicolsBodeAxes,StepsAxes,Bode_or_Nicols);
%% 绘制Cas回路开环/闭环特征根图
        PlotCasLoopEig(handles,TrmLn.CrntPtNum);
        cd(gui_path);        
    end
end
%% 如果发生改变就更新状态
last_gain_name  = GainName;
last_gain_value = CurGainInfo.Var;
last_pt         = TrmLn.CrntPtNum;
last_loop       = mdlname;
assignin('base','CurGainInfo', CurGainInfo);
% assignin('base','cl_param', cl_param);

% --- Executes during object creation, after setting all properties.
function GainsLstBx_CreateFcn(hObject, eventdata, handles)
% hObject    handle to GainsLstBx (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: listbox controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end


% --- Executes on slider movement.
function GainSldr_Callback(hObject, eventdata, handles)
% hObject    handle to GainSldr (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'Value') returns position of slider
%        get(hObject,'Min') and get(hObject,'Max') to determine range of slider
global CurGainInfo TrmLn cl_param vehicle_path gui_path GainsList
global LoopsLst OutputLst Bode_or_Nicols StepsAxes
%%判断控制器列表、增益列表内是否有与配平点对应的控制器类型、增益类型
if isempty(get(handles.LoopsLstBx,'String'))
    set(handles.LoopsLstBx,'Value',1);
    return;
end
loop_index = get(handles.LoopsLstBx,'Value');
if isempty(get(handles.GainsLstBx,'String'))
    set(handles.GainsLstBx,'Value',1);
    return;
end
gain_index  = get(handles.GainsLstBx,'Value');
GainName    = GainsList{loop_index}{gain_index};
%% 将从滑动条得到的数值显示在文本编辑框内
NewValue    = get(handles.GainSldr,'Value');
set(handles.GainEdit,'String',num2str(NewValue));
%% 更新增益表cl_param
AdjustCurGainParam(CurGainInfo.Var,CurGainInfo.IsTable,...
                CurGainInfo.TVarName,NewValue);    
% %% 分配配平点增益参数存储空间，分别调用各自的参数
% % SetWorkPointParam(hObject, eventdata, handles,TrmLn.NTrimPts);
% SetWorkPointParam;
%% 从cl_param中查询当前所有table配平点的增益(GainName)
[CurGainInfo.IsTable,CurGainInfo.TVarName,CurGainInfo.Var]=SearchIsTable(GainName);
assignin('base','CurGainInfo', CurGainInfo);
PlotGainFunc(hObject, eventdata, handles,CurGainInfo.IsTable,CurGainInfo.TVarName,CurGainInfo.Var);
%%
% 根据当前点插值增益，用于控制回路稳定性分析及闭环仿真；
InterpGainParam(TrmLn.Vc(TrmLn.CrntPtNum),TrmLn.Vt(TrmLn.CrntPtNum),...
                TrmLn.alt_sl(TrmLn.CrntPtNum),TrmLn.DaCmd(TrmLn.CrntPtNum));
%
mdlname     = LoopsLst{loop_index};
Outputs     = OutputLst{loop_index};
cd([vehicle_path,'\SIM']);
%
NicholsStepsPlot(mdlname,Outputs,handles.NicolsBodeAxes,StepsAxes,Bode_or_Nicols);
%
PlotCasLoopEig(handles,TrmLn.CrntPtNum);
cd(gui_path);

% --- Executes during object creation, after setting all properties.
function GainSldr_CreateFcn(hObject, eventdata, handles)
% hObject    handle to GainSldr (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: slider controls usually have a light gray background.
if isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor',[.9 .9 .9]);
end


function GainEdit_Callback(hObject, eventdata, handles)
% hObject    handle to GainEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of GainEdit as text
%        str2double(get(hObject,'String')) returns contents of GainEdit as a double
global CurGainInfo TrmLn cl_param vehicle_path gui_path 
global LoopsLst OutputLst GainsList Bode_or_Nicols StepsAxes
if isempty(get(handles.LoopsLstBx,'String'))
    set(handles.LoopsLstBx,'Value',1);
    return;
end
loop_index = get(handles.LoopsLstBx,'Value');
if isempty(get(handles.GainsLstBx,'String'))
    set(handles.GainsLstBx,'Value',1);
    return;
end
gain_index  = get(handles.GainsLstBx,'Value');
GainName    = GainsList{loop_index}{gain_index};
%%
cur_value 	= str2double(get(handles.GainEdit,'String'));
cur_min     = get(handles.GainSldr,'Min');
cur_max     = get(handles.GainSldr,'Max');

if(cur_value>cur_max)
    cur_max= cur_value + 0.1;
end
if(cur_value<cur_min)
    cur_min= cur_value - 0.1;
end

set(handles.GainMaxEdit,'String',num2str(cur_max));
set(handles.GainMinEdit,'String',num2str(cur_min));
set(handles.GainSldr,'Max',cur_max);
set(handles.GainSldr,'Min',cur_min);
set(handles.GainSldr,'Value',cur_value);

%% 更新增益表cl_param
AdjustCurGainParam(CurGainInfo.Var,CurGainInfo.IsTable,...
                CurGainInfo.TVarName,cur_value);  
% %% 分配配平点增益参数存储空间，分别调用各工况点的参数
% % SetWorkPointParam(hObject, eventdata, handles,TrmLn.NTrimPts);
% SetWorkPointParam;
%% 从cl_param中查询当前所有table配平点的增益(GainName)
[CurGainInfo.IsTable,CurGainInfo.TVarName,CurGainInfo.Var]=SearchIsTable(GainName);
assignin('base','CurGainInfo', CurGainInfo);
PlotGainFunc(hObject, eventdata, handles,CurGainInfo.IsTable,CurGainInfo.TVarName,CurGainInfo.Var);
%%
% 根据当前点插值增益，用于控制回路稳定性分析及闭环仿真；
InterpGainParam(TrmLn.Vc(TrmLn.CrntPtNum),TrmLn.Vt(TrmLn.CrntPtNum),...
                TrmLn.alt_sl(TrmLn.CrntPtNum),TrmLn.DaCmd(TrmLn.CrntPtNum));
%
mdlname     = LoopsLst{loop_index};
Outputs     = OutputLst{loop_index};
cd([vehicle_path,'\SIM']);
NicholsStepsPlot(mdlname,Outputs,handles.NicolsBodeAxes,StepsAxes,Bode_or_Nicols);
%
PlotCasLoopEig(handles,TrmLn.CrntPtNum);
cd(gui_path);


% --- Executes during object creation, after setting all properties.
function GainEdit_CreateFcn(hObject, eventdata, handles)
% hObject    handle to GainEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: edit controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end


% --- Executes on button press in LoadBttn.
function LoadBttn_Callback(hObject, eventdata, handles)
% hObject    handle to LoadBttn (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)
global vehicle_path gui_path  cl_param cl_param_init
global TrmLn LoopsLst OutputLst StepsAxes Bode_or_Nicols CurGainInfo GainsList
cl_param 	= evalin('base', 'cl_param');
% 弹出对话框提示，先保存当前参数调试结果（txt），再导入欲加载的txt文档
qstring = '是否导入增益文件*.txt？';
choice = questdlg(qstring,'导入txt增益文件','是','否','否');
if (choice == '是')
    % 是否保存现有调试结果
    SaveCurGainButt_Callback(hObject, eventdata, handles);
    %
    if isempty(get(handles.LoopsLstBx,'String'))
        set(handles.LoopsLstBx,'Value',1);
        return;
    end
    loop_index = get(handles.LoopsLstBx,'Value');
    if isempty(get(handles.GainsLstBx,'String'))
        set(handles.GainsLstBx,'Value',1);
        return;
    end
    gain_index  = get(handles.GainsLstBx,'Value');
    GainName    = GainsList{loop_index}{gain_index};
    mdlname     = LoopsLst{loop_index};
    Outputs     = OutputLst{loop_index};
    cd([vehicle_path,'\SIM']);
    %% 加载增益与参数(加载保存之后的？)
    LoadGains;
    LoadParams;   
    cl_param_init = cl_param;
%% 按照线化配平点数及自变量(Vc,Vt,alt_sl)排序进行增益插值表的初始化;
    NGainTable   = length(cl_param_init.gains.ListOfMatrix);
    for i=1:NGainTable
        TVarName = cl_param_init.gains.ListOfMatrix{i};
        eval(['Var_stx	= cl_param_init.gains.',TVarName,'.tx;']);
        % 超出自变量范围，则拉平
        eval(['Temp_Var = CurGainInfo.',Var_stx,';']);
        for j=1:TrmLn.NTrimPts
            
            eval(['IsB = CurGainInfo.',Var_stx,'(j)>max(cl_param_init.gains.',TVarName,'.vx);']);
            eval(['IsS = CurGainInfo.',Var_stx,'(j)<min(cl_param_init.gains.',TVarName,'.vx);']);
            % 若超出上边界
            if(IsB)
                eval(['Temp_Var(j)=max(cl_param_init.gains.',TVarName,'.vx);']);
            end
            % 若超出下边界
            if(IsS)
                eval(['Temp_Var(j)=min(cl_param_init.gains.',TVarName,'.vx);']);
            end
        end
        %
        eval(['cl_param.gains.',TVarName,'.nx = TrmLn.NTrimPts;']);
        eval(['cl_param.gains.',TVarName,'.vx = CurGainInfo.',Var_stx,';']);
        eval(['Var.data = interp1(cl_param_init.gains.',TVarName,'.vx,cl_param_init.gains.',TVarName,'.data,','Temp_Var',');']);
        eval(['cl_param.gains.',TVarName,'.data = Var.data;']);
    end 
    assignin('base','cl_param', cl_param);
%% 查询增益曲线
    [CurGainInfo.IsTable,CurGainInfo.TVarName,CurGainInfo.Var]=SearchIsTable(GainName);
    assignin('base','CurGainInfo', CurGainInfo);
%% 默认安装第一个配平点状态插值增益
    InterpGainParam(TrmLn.Vc(1,1),TrmLn.Vt(1,1),TrmLn.alt_sl(1,1),TrmLn.DaCmd(1,1));
    cl_param 	= evalin('base', 'cl_param');
    
%% 刷新曲线
    PlotGainFunc(hObject, eventdata, handles,CurGainInfo.IsTable,CurGainInfo.TVarName,CurGainInfo.Var);
    NicholsStepsPlot(mdlname,Outputs,handles.NicolsBodeAxes,StepsAxes,Bode_or_Nicols);
    cd(gui_path); 
    eval(['initialvalue    = cl_param.gains.',GainName,';']);
    set(handles.GainEdit,'String',num2str(initialvalue));  
    if (abs(initialvalue)<0.001)
        minValue = -1;
        maxValue = 1;
    elseif(initialvalue>0.001)
        minValue = 0;
        maxValue = initialvalue*2.;
        if maxValue < initialvalue
            maxValue = initialvalue + 1.;
        end
    else
        minValue = initialvalue*2.;
        maxValue = 0;
        if minValue > initialvalue
            minValue = initialvalue - 1.;
        end
    end
    set(handles.GainMinEdit,'String',num2str(minValue));
    set(handles.GainMaxEdit,'String',num2str(maxValue));
    set(handles.GainEdit,'String',num2str(initialvalue));
    
    set(handles.GainSldr,'Max',maxValue);
    set(handles.GainSldr,'Min',minValue);
    set(handles.GainSldr,'Value',initialvalue);
end


% --- Executes on button press in SaveBttn.
function SaveBttn_Callback(hObject, eventdata, handles)
% hObject    handle to SaveBttn (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)
global cl_param cl_param_init CurGainInfo
%% 弹出对话框提示
qstring = '请选择增益导出方式！';
choice = questdlg(qstring,'导出方式选择','插值后导出','当前调试值导出','取消');
if (isequal(choice,'插值后导出'))
%% 按照给定的自变量进行增益的重新插值计算;
    interpVar_Vc  = [0;10;20;30;40;50;60];
    interpVar_Vt  = [0;10;20;30;40;50;60];
    interpVar_alt = [0;1000;2000;3000;4000;5000;6000;7000;8000];
    interpVar_DaCmd  = [-30;-24;-18;-12;-6;0;6;12;18;24;30];
    NGainTable   = length(cl_param_init.gains.ListOfMatrix);
    for i=1:NGainTable
        TVarName = cl_param_init.gains.ListOfMatrix{i};
        % 对于增益 TPwrRqmt 和 TThr0 不进行插值，保存原来的初值；
        if (strcmp(TVarName,'TPwrRqmt') || strcmp(TVarName,'TThr0'))
            eval(['cl_param.gains.',TVarName,' = cl_param_init.gains.',TVarName,';']);
        else
            eval(['Var_stx	= cl_param_init.gains.',TVarName,'.tx;']);
            eval(['Temp_Var = CurGainInfo.',Var_stx,';']);
            %
            if strcmp(Var_stx,'Vc')
                interpVar = interpVar_Vc;
            elseif strcmp(Var_stx,'Vt')
                interpVar = interpVar_Vt;
            elseif strcmp(Var_stx,'alt_sl')
                interpVar = interpVar_alt;
            elseif strcmp(Var_stx,'DaCmd')
                interpVar = interpVar_DaCmd;
            else
                disp('自变量索引错误！')
            end
%             % 若增益cl_param.gains自变量范围小于interpVar_Vc，则先把增益cl_param.gains两端拉平；
%             if (min(Temp_Var) > min(interpVar))
%                 eval(['cl_param.gains.',TVarName,'.vx = [min(interpVar);cl_param.gains.',TVarName,'.vx];']);
%                 eval(['cl_param.gains.',TVarName,'.data = [cl_param.gains.',TVarName,'.data(1);cl_param.gains.',TVarName,'.data];']);
%             end
%             if (max(Temp_Var) < max(interpVar))
%                 eval(['cl_param.gains.',TVarName,'.vx = [cl_param.gains.',TVarName,'.vx;max(interpVar)];']);
%                 eval(['cl_param.gains.',TVarName,'.data = [cl_param.gains.',TVarName,'.data;cl_param.gains.',TVarName,'.data(end);];']);
%             end
%             %用自变量interpVar对拉平后的增益列表进行插值，得到最终的增益输出值；
%             eval(['InterpGain.data = interp1(cl_param.gains.',TVarName,'.vx,cl_param.gains.',TVarName,'.data,','interpVar',');']);
%             eval(['cl_param.gains.',TVarName,'.data = InterpGain.data;']);
            % 增益自变量和维数；
            eval(['cl_param.gains.',TVarName,'.tx = Var_stx;']);
            eval(['cl_param.gains.',TVarName,'.nx = length(interpVar);']);
            eval(['cl_param.gains.',TVarName,'.vx = interpVar;']);
        end
    end
    assignin('base','cl_param', cl_param);
    %
    SaveGainsFunc();
elseif (isequal(choice,'当前调试值导出'))
    SaveGainsFunc();    
end
%% 强制导入刚才导出的增益txt文件；
% LoadBttn_Callback(hObject, eventdata, handles)



% --- Executes when selected cell(s) is changed in TrimPtsTable.
function TrimPtsTable_CellSelectionCallback(hObject, eventdata, handles)
% hObject    handle to TrimPtsTable (see GCBO)
% eventdata  structure with the following fields (see MATLAB.UI.CONTROL.TABLE)
%	Indices: row and column indices of the cell(s) currently selecteds
% handles    structure with handles and user data (see GUIDATA)
global TrmLn FigHdl
% persistent last_selected
if(isempty(eventdata.Indices))
    return;
end
row	= eventdata.Indices(1);
% 绘制选择点的增稳内回路特征根
% PlotCasLoopEig(handles,row);
TrmLn.CrntPtNum = row;
% TrmLn.CrntPtNum 	= eventdata.Indices(1);
assignin('base','TrmLn', TrmLn);
%% 强制刷新
 LoopsLstBx_Callback(hObject, eventdata, handles);


% --- Executes on button press in BodeRdBttn.
function BodeRdBttn_Callback(hObject, eventdata, handles)
% hObject    handle to BodeRdBttn (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hint: get(hObject,'Value') returns toggle state of BodeRdBttn
global Bode_or_Nicols LoopsLst StepsAxes vehicle_path gui_path OutputLst
if isempty(get(handles.LoopsLstBx,'String'))
    set(handles.LoopsLstBx,'Value',1);
    return;
end
loop_index = get(handles.LoopsLstBx,'Value');
if isempty(get(handles.GainsLstBx,'String'))
    set(handles.GainsLstBx,'Value',1);
    return;
end
mdlname     = LoopsLst{loop_index};
Outputs     = OutputLst{loop_index};
Bode_or_Nicols  = 1;
%% 更新绘图
set(handles.BodeRdBttn,'Value',Bode_or_Nicols);
set(handles.NclsRdBttn,'Value',not(Bode_or_Nicols));

cd([vehicle_path,'\SIM']);
NicholsStepsPlot(mdlname,Outputs,handles.NicolsBodeAxes,StepsAxes,Bode_or_Nicols);
cd(gui_path);

% --- Executes on button press in NclsRdBttn.
function NclsRdBttn_Callback(hObject, eventdata, handles)
% hObject    handle to NclsRdBttn (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hint: get(hObject,'Value') returns toggle state of NclsRdBttn
global Bode_or_Nicols LoopsLst StepsAxes vehicle_path gui_path OutputLst
if isempty(get(handles.LoopsLstBx,'String'))
    set(handles.LoopsLstBx,'Value',1);
    return;
end
loop_index = get(handles.LoopsLstBx,'Value');
if isempty(get(handles.GainsLstBx,'String'))
    set(handles.GainsLstBx,'Value',1);
    return;
end
mdlname     = LoopsLst{loop_index};
Outputs     = OutputLst{loop_index};
Bode_or_Nicols  = 0;
%% 更新绘图
set(handles.BodeRdBttn,'Value',Bode_or_Nicols);
set(handles.NclsRdBttn,'Value',not(Bode_or_Nicols));
cd([vehicle_path,'\SIM']);
NicholsStepsPlot(mdlname,Outputs,handles.NicolsBodeAxes,StepsAxes,Bode_or_Nicols);
cd(gui_path);



function GainMinEdit_Callback(hObject, eventdata, handles)
% hObject    handle to GainMinEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of GainMinEdit as text
%        str2double(get(hObject,'String')) returns contents of GainMinEdit as a double
%% 对滑动条左侧显示的最小值进行定义计算
minValue    = str2double(get(handles.GainMinEdit,'String'));
cur_max     = get(handles.GainSldr,'Max');
cur_value   = get(handles.GainSldr,'Value');
if(minValue>cur_max)
    minValue= cur_max-0.001;
end
if(minValue>cur_value)
    minValue= cur_value-0.001;
end
set(handles.GainMinEdit,'String',num2str(minValue));
set(handles.GainSldr,'Min',minValue);

% --- Executes during object creation, after setting all properties.
function GainMinEdit_CreateFcn(hObject, eventdata, handles)
% hObject    handle to GainMinEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: edit controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end


function GainMaxEdit_Callback(hObject, eventdata, handles)
% hObject    handle to GainMaxEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of GainMaxEdit as text
%        str2double(get(hObject,'String')) returns contents of GainMaxEdit as a double
%% 对滑动条左侧显示的最大值进行定义计算
maxValue    = str2double(get(handles.GainMaxEdit,'String'));
cur_min     = get(handles.GainSldr,'Min');
cur_value   = get(handles.GainSldr,'Value');
if(maxValue<cur_min)
    maxValue= cur_min+0.001;
end
if(maxValue<cur_value)
    maxValue= cur_value+0.001;
end
set(handles.GainMaxEdit,'String',num2str(maxValue));
set(handles.GainSldr,'Max',maxValue);

% --- Executes during object creation, after setting all properties.
function GainMaxEdit_CreateFcn(hObject, eventdata, handles)
% hObject    handle to GainMaxEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: edit controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end

%%--绘制增益曲线
function PlotGainFunc(hObject, eventdata, handles,IsTable,TVarName,Var)
global CurGainInfo TrmLn cl_param_init 
%% 绘制table所有配平点的增益曲线
axes(handles.GainAxes);
cla;
grid on;
hold on;
Strlegend = {};
if(IsTable==1)
    eval(['vx  = CurGainInfo.',Var.tx,';']);
    plot(vx,Var.data,'ro','LineWidth',2);
    plot(vx(CurGainInfo.CurPtColl),Var.data(CurGainInfo.CurPtColl),'mv','MarkerSize',10);
    % txt文件增益表cl_param_init
    eval(['IVar.tx     = cl_param_init.gains.',TVarName,'.vx;']);
    eval(['IVar.data = cl_param_init.gains.',TVarName,'.data;']);
    plot(IVar.tx,IVar.data,'kx-.','LineWidth',1);
    %
    xlabel(Var.tx,'Color',[1 0 1]);
    ylabel(TVarName,'Color',[1 0 1]);
%     cur_min     = get(handles.GainSldr,'Min');
%     cur_max     = get(handles.GainSldr,'Max');
%     ylim([cur_min cur_max]);
    YLTable = max(max(abs(IVar.data)),max(abs(Var.data)));
    ylim([-2*YLTable-0.01 2*YLTable+0.01]);
else
    plot(0,Var,'rd','LineWidth',2);
    % txt文件增益cl_param_init
    eval(['IVar     = cl_param_init.',TVarName,';']);
    plot(0,IVar,'kx','LineWidth',2);
    % 
    xlabel(' ');
 	ylabel(TVarName,'Color',[1 0 1]);
%     cur_min     = get(handles.GainSldr,'Min');
%     cur_max     = get(handles.GainSldr,'Max');
%     ylim([cur_min cur_max]);
    YL = max(abs(IVar),abs(Var));
    if YL==0
        ylim([-1 1]); 
    else
        ylim([-2*YL 2*YL]); 
    end

end

%%--绘制选择点的增稳内回路特征根
function PlotCasLoopEig(handles,CrntPtNum)
global TrmLn
if(CrntPtNum~=0)
%% 计算闭环特征根
%     CasLoopEig(CrntPtNum);
%% 纵向CAS特征根
    axes(handles.EigValueLonAxes);
    cla;
    PlotPropertyFunc(handles,CrntPtNum,0);
    hold on;
    grid on;
    % 开环特征根
    plot(real(TrmLn.Teig_cas_lon(:,:,CrntPtNum)),...
                                imag(TrmLn.Teig_cas_lon(:,:,CrntPtNum)),'k*');

%% 横向CAS特征根
    axes(handles.EigValueLatAxes);
    cla;
    PlotPropertyFunc(handles,CrntPtNum,1);
    hold on;
    grid on;
     % 开环特征根
    plot(real(TrmLn.Teig_cas_lat(:,:,CrntPtNum)),...
                                imag(TrmLn.Teig_cas_lat(:,:,CrntPtNum)),'k*')
end

%--根据选中点TrmLn.CurPtNum的当前增益Gainname，查询cl_param对应的下标；
function NumCurGainParam(IsTable,Var,CurPtNum)
%#############################函数功能说明#################################
% 根据单点或数组完成对当前增益的调整,（暂定不改变原增益表里面的值；）
%###############################输入说明###################################
% 暂无
%###############################输出说明###################################
% cl_param
%###############################编辑信息###################################
%作者：谢瑞强
%创建日期：2018年5月2日；
%修改日期：2018年5月2日；
%% ###########################输入检查及处理#################################
%无
%% ###############################程序正文##################################
global cl_param CurGainInfo TrmLn
cl_param 	= evalin('base', 'cl_param');
CurGainInfo	= evalin('base', 'CurGainInfo');
if(IsTable)
    % 根据变量名确定自变量,根据自变量选取输入参数值
    eval(['Str_x 	= ','Var.tx;']);
    %
    if strcmp(Str_x,'Vc')
        for Num=1:TrmLn.NTrimPts
            if (CurPtNum == cl_param.VcN(Num))
                CurGainInfo.CurPtColl = Num;
                break;
            end
        end

    end
    %
    if strcmp(Str_x,'Vt')
        for Num=1:TrmLn.NTrimPts
            if (CurPtNum == cl_param.VtN(Num))
                CurGainInfo.CurPtColl = Num;
                break;
            end
        end
    end
    %
    if strcmp(Str_x,'alt_sl')
        for Num=1:TrmLn.NTrimPts
            if (CurPtNum == cl_param.alt_slN(Num))
                CurGainInfo.CurPtColl = Num;
                break;
            end
        end
    end
    %
    if strcmp(Str_x,'DaCmd')
        for Num=1:TrmLn.NTrimPts
            if (CurPtNum == cl_param.DaCmdN(Num))
                CurGainInfo.CurPtColl = Num;
                break;
            end
        end
    end
    %
else
    %
end
%% ###########################输出检查及处理#################################
%无
assignin('base','CurGainInfo', CurGainInfo);

%-- 调整当前增益列表
function AdjustCurGainParam(Var,IsTable,TVarName,NewValue)
%#############################函数功能说明#################################
% 根据单点或数组完成对当前增益的调整,（暂定不改变原增益表里面的值；）
%###############################输入说明###################################
% 暂无
%###############################输出说明###################################
% 调整当前增益，完成后直接打入base空间
%###############################编辑信息###################################
%作者：谢瑞强 周文杰
%创建日期：2018年4月28日；
%修改日期：2018年7月3日；
%% ###########################输入检查及处理#################################
%无
%% ###############################程序正文##################################
global cl_param CurGainInfo
cl_param 	= evalin('base', 'cl_param');
CurGainInfo 	= evalin('base', 'CurGainInfo');
if(IsTable)
    % 根据变量名确定自变量,根据自变量选取输入参数值
    eval(['cl_param.',TVarName,'.data(CurGainInfo.CurPtColl) = NewValue;']);    
else
    eval(['cl_param.',TVarName,' = NewValue;']);
end
%% ###########################输出检查及处理#################################
%无
assignin('base','cl_param', cl_param);


% --- Executes on button press in SaveCurGainButt.
function SaveCurGainButt_Callback(hObject, eventdata, handles)
% hObject    handle to SaveCurGainButt (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)
global cl_param TrmLn
cl_param 	= evalin('base', 'cl_param');
%% 判断配平列表配平速度、高度是否为空数据
if (~isempty(TrmLn.VVel(1:TrmLn.NTrimPts)) && ~isempty(TrmLn.VAlt(1:TrmLn.NTrimPts)))
%% 以mat形式保存当前调试结果(当前设计点)
qstring = '是否以mat形式保存当前调试结果？';
choice = questdlg(qstring,'保存增益变量','是','否','否');
if (choice == '是')
    [Filename, Filepath,Fileindex] = uiputfile('*.mat', 'Pick a file');
    if (~isequal(Filename,0)) && (~isequal(Filepath,0))
        save(Filename,'cl_param');
    end
end
end
% --- Executes on button press in LoadCurGainButt.
function LoadCurGainButt_Callback(hObject, eventdata, handles)
% hObject    handle to LoadCurGainButt (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)
global cl_param TrmLn 
%% 判断配平列表配平速度、高度是否为空数据
if (~isempty(TrmLn.VVel(1:TrmLn.NTrimPts)) && ~isempty(TrmLn.VAlt(1:TrmLn.NTrimPts)))
%% 弹出对话框提示,先保存当前调试参数结果再加载欲加载对象文件（*.mat）
qstring = '是否加载mat形式的调试结果？';
choice = questdlg(qstring,'加载增益变量','是','否','否');
if (choice == '是')
    SaveCurGainButt_Callback(hObject, eventdata, handles);
    [Filename, Filepath,Fileindex] = uigetfile('*.mat', 'Pick a file');
    if (~isequal(Filename,0)) && (~isequal(Filepath,0))
        load(Filename,'cl_param');
    end
end
    assignin('base','cl_param', cl_param);
%% 强制刷新增益列表、频域时域曲线
    GainsLstBx_Callback(hObject, eventdata, handles);
end

%--绘制飞行品质；
function PlotPropertyFunc(handles,CrntPtNum,lon_or_lat)
global TrmLn 
  %从base控件中读取TrmLn存入的数据
TrmLn        	= evalin('base', 'TrmLn');
% 
max_lon_real_open = max(real(TrmLn.Teig_cas_lon(:,:,CrntPtNum)));
min_lon_real_open = min(real(TrmLn.Teig_cas_lon(:,:,CrntPtNum)));
max_lon_img_open  = max(imag(TrmLn.Teig_cas_lon(:,:,CrntPtNum)));
max_lat_real_open = max(real(TrmLn.Teig_cas_lat(:,:,CrntPtNum)));
min_lat_real_open = min(real(TrmLn.Teig_cas_lat(:,:,CrntPtNum)));
max_lat_img_open  = max(imag(TrmLn.Teig_cas_lat(:,:,CrntPtNum)));

max_lon_real = max_lon_real_open;
min_lon_real = min_lon_real_open;
max_lon_img  = max_lon_img_open;
max_lat_real = max_lat_real_open;
min_lat_real = min_lat_real_open;
max_lat_img  =  max_lat_img_open;
if(max_lon_img<2)
    max_lon_img = 2;
end

if(lon_or_lat == 0)
%% 计算性能边界    
%纵向性能边界点
thetap1_lon=atan(sqrt(1-(0.35)^2)/0.35);
thetap2_lon=pi-atan(sqrt(1-(0.2)^2)/0.2);

%纵向性能边界分段曲线
% 边界1
r1_lon=0.5:0.01:max_lon_img*1.1/sin(thetap1_lon);
x1_lon=-r1_lon*cos(thetap1_lon);
y1_lon=r1_lon*sin(thetap1_lon);
%
theta1_lon=thetap1_lon:0.01:thetap2_lon;
x2_lon=-0.5*cos(theta1_lon);
y2_lon=0.5*sin(theta1_lon);

r3_lon=0:0.01:0.5;
x3_lon=r3_lon*cos(pi-thetap2_lon);
y3_lon=r3_lon*sin(pi-thetap2_lon);

%边界2
x4_lon=[0.139 0.139];
y4_lon=[0 1];

x5_lon=[0 0.139];
y5_lon=[1 1];

x6_lon=[0 0];
y6_lon=[1 max_lon_img*1.1];

%区域边界 
xlevel1_lon = [min_lon_real*1.1  min_lon_real*1.1  x1_lon(end:-1:1) x2_lon x3_lon(end:-1:1) x3_lon   x2_lon(end:-1:1)  x1_lon min_lon_real*1.1];
ylevel1_lon = [-max_lon_img*1.1   max_lon_img*1.1  y1_lon(end:-1:1) y2_lon y3_lon(end:-1:1) -y3_lon -y2_lon(end:-1:1) -y1_lon -max_lon_img*1.1];

xlevel2_lon = [0               x1_lon(end:-1:1) x2_lon x3_lon(end:-1:1) x3_lon   x2_lon(end:-1:1)  x1_lon  0                0 0.139 0.139 0 0];
ylevel2_lon = [max_lon_img*1.1 y1_lon(end:-1:1) y2_lon y3_lon(end:-1:1) -y3_lon -y2_lon(end:-1:1) -y1_lon -max_lon_img*1.1 -1 -1    1     1 max_lon_img*1.1];

xlevel3_lon = [0                0 0.139 0.139 0  0                  max(abs(max_lon_real),0.139)*1.1        max(abs(max_lon_real),0.139)*1.1   0];
ylevel3_lon = [max_lon_img*1.1  1 1     -1    -1 -max_lon_img*1.1   -max_lon_img*1.1                      max_lon_img*1.1                  max_lon_img*1.1];

    %绘制短周期模态边界
    axes(handles.EigValueLonAxes);
    axis tight;
    % Strlegend = {};
    grid on;
    hold on;
    fill(xlevel1_lon,ylevel1_lon,'m');
    fill(xlevel2_lon,ylevel2_lon,'c');
    fill(xlevel3_lon,ylevel3_lon,'b');
    alpha(0.2);
    legend('等级1','等级2','等级3');
end

if(lon_or_lat ==1)
    %绘制横航向模态边界
    thetap1_lat=atan(sqrt(1-(0.05/0.4)^2)/(0.05/0.4));
    thetap2_lat=atan(sqrt(1-(0.35)^2)/0.35);
    thetap3_lat=atan(sqrt(1-(0.19)^2)/0.19);


    %计算横航向性能边界分段曲线
    %边界1
    theta1_lat=0:0.01:thetap1_lat;
    x1_lat=-0.4*cos(theta1_lat);
    y1_lat=0.4*sin(theta1_lat);

    theta2_lat=0:0.01:thetap2_lat;
    x2_lat=-cos(theta2_lat);
    y2_lat=sin(theta2_lat);

    r1_lat=1:0.01:max_lat_img*1.1/sin(thetap2_lat);
    x3_lat=-r1_lat*cos(thetap2_lat);
    y3_lat=r1_lat*sin(thetap2_lat);

    r2_lat=0.35/cos(thetap3_lat):0.01:max_lat_img*1.1/sin(thetap3_lat);
    x4_lat=-r2_lat*cos(thetap3_lat);
    y4_lat=r2_lat*sin(thetap3_lat);

    x5_lat=[-0.35 -0.35];
    y5_lat=[0.35*tan(thetap2_lat) 0.35*tan(thetap3_lat)];

    x6_lat=[-0.05 -0.05];
    y6_lat=[0.4*sin(thetap1_lat) max_lat_img*1.1];

    x7_lat=[0 0];
    y7_lat=[0.4*sin(thetap1_lat) max_lat_img*1.1];

    xlevel1_lat = [min_lat_real*1.1 min_lat_real*1.1 x3_lat(end:-1:1)  x2_lat(end:-1:1) x2_lat  x3_lat  min_lat_real*1.1];
    ylevel1_lat = [-max_lat_img*1.1 max_lat_img*1.1  y3_lat(end:-1:1)  y2_lat(end:-1:1) -y2_lat -y3_lat -max_lat_img*1.1];

    xlevel22_lat = [ x3_lat(end:-1:1)  x5_lat   x4_lat x3_lat(end:-1:1)];
    ylevel22_lat = [ -y3_lat(end:-1:1) -y5_lat -y4_lat -y3_lat(end:-1:1)];
    xlevel21_lat = [ x3_lat(end:-1:1) x5_lat x4_lat  x3_lat(end:-1:1)];
    ylevel21_lat = [ y3_lat(end:-1:1) y5_lat y4_lat  y3_lat(end:-1:1)];


    xlevel3_lat = [-0.05               x4_lat(end:-1:1)   x5_lat(end:-1:1)  x2_lat(end:-1:1) x2_lat  x5_lat  x4_lat  x6_lat(end:-1:1)  x1_lat(end:-1:1)  x1_lat x6_lat];
    ylevel3_lat = [max_lat_img*1.1     y4_lat(end:-1:1)   y5_lat(end:-1:1)  y2_lat(end:-1:1) -y2_lat -y5_lat -y4_lat  -y6_lat(end:-1:1) -y1_lat(end:-1:1) y1_lat y6_lat];

    xlevel4_lat = [x6_lat(end:-1:1) x1_lat(end:-1:1)  x1_lat  x6_lat  0                 0                 -0.05];
    ylevel4_lat = [y6_lat(end:-1:1) y1_lat(end:-1:1)  -y1_lat -y6_lat -max_lat_img*1.1  max_lat_img*1.1   max_lat_img*1.1];

    xlevel5_lat = [0                 0                  abs(max_lat_real)*1.5  abs(max_lat_real)*1.5  0];
    ylevel5_lat = [ -max_lat_img*1.1  max_lat_img*1.1   max_lat_img*1.1        -max_lat_img*1.1       -max_lat_img*1.1];

    axes(handles.EigValueLatAxes);
    axis tight;
    % Strlegend = {};
    grid on;
    hold on;
    fill(xlevel1_lat,ylevel1_lat,'m');
    fill(xlevel3_lat,ylevel3_lat,'b');
    fill(xlevel4_lat,ylevel4_lat,'g');
    fill(xlevel5_lat,ylevel5_lat,'r');
    fill(xlevel21_lat,ylevel21_lat,'w',xlevel22_lat,ylevel22_lat,'w');
    alpha(0.2);
    legend('等级1','等级3-1','等级3-2','等级4','等级2');
end
% --- Executes during object creation, after setting all properties.
function TDSRAxes1_CreateFcn(hObject, eventdata, handles)
% hObject    handle to edit_lat (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: edit controls usually have a white background on Windows.
%       See ISPC and COMPUTER.


% --- Executes during object creation, after setting all properties.
function FDSRAxes_CreateFcn(hObject, eventdata, handles)
% hObject    handle to FDSRAxes (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: place code in OpeningFcn to populate FDSRAxes


% --- Executes during object creation, after setting all properties.
function EigValueLonAxes_CreateFcn(hObject, eventdata, handles)
% hObject    handle to EigValueLonAxes (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: place code in OpeningFcn to populate EigValueLonAxes


% --- Executes during object creation, after setting all properties.
function GainAxes_CreateFcn(hObject, eventdata, handles)
% hObject    handle to GainAxes (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: place code in OpeningFcn to populate GainAxes


% --- Executes during object creation, after setting all properties.
function TrimPtsTable_CreateFcn(hObject, eventdata, handles)
% hObject    handle to TrimPtsTable (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called
