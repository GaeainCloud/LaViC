function varargout = ACTURUS_GUI(varargin)
% ACTURUS_GUI MATLAB code for ACTURUS_GUI.fig
%      ACTURUS_GUI, by itself, creates a new ACTURUS_GUI or raises the existing
%      singleton*.
%
%      H = ACTURUS_GUI returns the handle to a new ACTURUS_GUI or the handle to
%      the existing singleton*.
%
%      ACTURUS_GUI('CALLBACK',hObject,eventData,handles,...) calls the local
%      function named CALLBACK in ACTURUS_GUI.M with the given input arguments.
%
%      ACTURUS_GUI('Property','Value',...) creates a new ACTURUS_GUI or raises the
%      existing singleton*.  Starting from the left, property value pairs are
%      applied to the GUI before ACTURUS_GUI_OpeningFcn gets called.  An
%      unrecognized property name or invalid value makes property application
%      stop.  All inputs are passed to ACTURUS_GUI_OpeningFcn via varargin.
%
%      *See GUI Options on GUIDE's Tools menu.  Choose "GUI allows only one
%      instance to run (singleton)".
%
% See also: GUIDE, GUIDATA, GUIHANDLES

% Edit the above text to modify the response to help ACTURUS_GUI

% Last Modified by GUIDE v2.5 21-Sep-2020 16:22:00

% Begin initialization code - DO NOT EDIT
gui_Singleton = 1;
gui_State = struct('gui_Name',       mfilename, ...
                   'gui_Singleton',  gui_Singleton, ...
                   'gui_OpeningFcn', @ACTURUS_GUI_OpeningFcn, ...
                   'gui_OutputFcn',  @ACTURUS_GUI_OutputFcn, ...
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


% --- Executes just before ACTURUS_GUI is made visible.
function ACTURUS_GUI_OpeningFcn(hObject, eventdata, handles, varargin)
% This function has no output args, see OutputFcn.
% hObject    handle to figure
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)
% varargin   command line arguments to ACTURUS_GUI (see VARARGIN)

% Choose default command line output for ACTURUS_GUI
handles.output = hObject;

% Update handles structure
guidata(hObject, handles);

% UIWAIT makes ACTURUS_GUI wait for user response (see UIRESUME)
% uiwait(handles.figure1);
%% 统计所有面板打开状态，并初始化为全部关闭
% 定义所有面板句柄，并设为全局变量
%%打开主界面,设置坐标轴可见或不可见
set(handles.ACTURUS_axes1,'visible','off');

%% 所有初始参数加载、性能计算状态、控制器设计状态
global vload_states trimlin_states CtrlDev_State PFM_states
global vehicle_path gui_path

%% 项目平台主界面菜单激活状态初始化，平台任务调度顺序说明，后续新增任务可依次顺序添加 
vload_states    = 0;  %已成功加载参数=1；
PFM_states      = 0;  %打开目标飞行器前设置为空PFM_states      = 0;
                      %配平线化=2
                      %控制参数调节=3
                      %线性蒙特卡洛仿真=4  
                      %非线性蒙特卡洛仿真=5
trimlin_states  = 0;  %已选点=1，未完全配平=2，完全配平=3；
CtrlDev_State   = 1;  %已有增益=1
% vehicle_path  	= []; %打开目标飞行器前设置为空
gui_path    = cd;
addpath(gui_path);
%% 将变量（标志）写入base基本工作空间以便其他模块调用，并设定初始化值
assignin('base','gui_path', gui_path);
assignin('base','vload_states', vload_states);
assignin('base','PFM_states', PFM_states);
assignin('base','trimlin_states', trimlin_states);
assignin('base','CtrlDev_State', CtrlDev_State);
assignin('base','vehicle_path', vehicle_path);

%% 初始化所有功能菜单项，避免在没有加载飞行前可以点击
set(handles.EditDat,'Enable','off');
set(handles.EditReport,'Enable','off');
set(handles.EditFig,'Enable','off');
set(handles.TrimLinUI,'Enable','on');
set(handles.CtrlDev,'Enable','on');
set(handles.NLMoteCarloSim,'Enable','off');
set(handles.LMoteCarloSim,'Enable','off');
set(handles.ACTURUS_Guid,'Enable','off');
set(handles.About,'Enable','off');

% --- Outputs from this function are returned to the command line.
function varargout = ACTURUS_GUI_OutputFcn(hObject, eventdata, handles) 
% varargout  cell array for returning output args (see VARARGOUT);
% hObject    handle to figure
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Get default command line output from handles structure
varargout{1} = handles.output;


% --------------------------------------------------------------------
function File_Callback(hObject, eventdata, handles)
% hObject    handle to File (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)


% --------------------------------------------------------------------
function CtrllrDev_Callback(hObject, eventdata, handles)
% hObject    handle to CtrllrDev (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)


% --------------------------------------------------------------------
function CtrlRateDev_Callback(hObject, eventdata, handles)
% hObject    handle to CtrlRateDev (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)


% --------------------------------------------------------------------
function SimAndEvl_Callback(hObject, eventdata, handles)
% hObject    handle to SimAndEvl (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)


% --------------------------------------------------------------------
function Help_Callback(hObject, eventdata, handles)
% hObject    handle to Help (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)


% --------------------------------------------------------------------
function ACTURUS_Guid_Callback(hObject, eventdata, handles)
% hObject    handle to ACTURUS_Guid (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)


% --------------------------------------------------------------------
function About_Callback(hObject, eventdata, handles)
% hObject    handle to About (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)


% --------------------------------------------------------------------
function NLMoteCarloSim_Callback(hObject, eventdata, handles)
% hObject    handle to NLMoteCarloSim (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)
global CtrlDev_State PFM_states
if(CtrlDev_State>=1)
    %打开非线性蒙特卡洛仿真界面
    NLMoteCarloSim;
    PFM_states  = 5;
    assignin('base','PFM_states', PFM_states);
end

% --------------------------------------------------------------------
function LMoteCarloSim_Callback(hObject, eventdata, handles)
% hObject    handle to LMoteCarloSim (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)
global CtrlDev_State PFM_states
if(CtrlDev_State>=1)
    %打开线性蒙特卡洛仿真界面
    LMoteCarloSim;
    PFM_states  = 4;
    assignin('base','PFM_states', PFM_states);
end
    set(handles.NLMoteCarloSim,'Enable','on');

% --------------------------------------------------------------------
function CtrlDev_Callback(hObject, eventdata, handles)
% hObject    handle to CtrlDev (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)
% GainSchedule_UI;
global CtrlDev_State PFM_states
if(CtrlDev_State>=1)
    %打开调参界面
    GainSchedule_UI;
    PFM_states  = 3;
    assignin('base','PFM_states', PFM_states);
else
    msgbox('未配平线化完成所有点', '错误','error');
end
    set(handles.LMoteCarloSim,'Enable','on');


% --------------------------------------------------------------------
function TrimLinUI_Callback(hObject, eventdata, handles)
% hObject    handle to TrimLinUI (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)
%% 配平与线化菜单项
% TrimLim_UI;  
global trimlin_states TrmLn CtrlDev_State 
TrimLim_UI;                  %打开配平与线化界面
PFM_states  = 2;
trimlin_states  = 1;         %已选点
if(CtrlDev_State)
 	trimlin_states  = 3;     %已配平完
elseif(TrmLn.NTrimPts>0)
  	trimlin_states  = 2;     %已选点、未配平完
end
assignin('base','trimlin_states', trimlin_states);
assignin('base','PFM_states', PFM_states);
set(handles.CtrlDev,'Enable','on');

% --------------------------------------------------------------------
function EditDat_Callback(hObject, eventdata, handles)
% hObject    handle to EditDat (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)


% --------------------------------------------------------------------
function EditReport_Callback(hObject, eventdata, handles)
% hObject    handle to EditReport (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)


% --------------------------------------------------------------------
function EditFig_Callback(hObject, eventdata, handles)
% hObject    handle to EditFig (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)


% --------------------------------------------------------------------
function LoadVehicle_Callback(hObject, eventdata, handles)
% hObject    handle to LoadVehicle (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)
%% 加载飞行器菜单项
global vload_states vehicle_path gui_path 
% 此处修改为在base空间执行setup,将基础数据量导入base空间
gui_path    = cd;                                           %%更改当前文件夹
addpath(gui_path);                                          %%加载路径
assignin('base','gui_path', gui_path);                      %%指派基本工作空间并初始化
[VehicleName, vehicle_path] = uigetfile({'*.v'},'打开飞行器');   %%获取加载飞行器文件名和路径
if VehicleName~=0 
    cd([vehicle_path,'\SIM']);                               %%更改当前文件夹
    try
        hwait       = waitbar(0.25,'正在加载模型...');        %%显示进度条
        % 此处修改为在base空间执行setup,将基础数据量导入base空间
        evalin('base','setup');                              %%开辟基本工作空间，在base空间执行setup,将基础数据量导入base空间
        cd(gui_path);
        vload_states = 1;                                    %%开始加载飞行器菜状态
        waitbar(1,hwait,'模型加载完成!');
        pause(0.5);                                          %%加载完飞行器后间隔0.5s显示图像 
        close(hwait);
        axes(handles.ACTURUS_axes1);                         %%在axes1坐标轴里显示图像
        imshow(imread([vehicle_path VehicleName]));          %%读取合成路径和文件里的图像并显示
        set(handles.ACTURUS_axes1,'visible','on');
        set(gca,'xtick',[],'xticklabel',[]);
        set(gca,'ytick',[],'yticklabel',[]);
    catch ME
        close(hwait);                                        %%关闭进步条
        msgbox(ME.message, 'Error','error');                 %%消息框错误提示
        cd(gui_path);
        vload_states = 0;
    end
    % 更新base空间状态标志
    assignin('base','vload_states', vload_states);
    assignin('base','vehicle_path', vehicle_path);
    assignin('base','VehicleName', VehicleName);
    set(handles.TrimLinUI,'Enable','on');                  
end

% --------------------------------------------------------------------
function LoadPrj_Callback(hObject, eventdata, handles)
% hObject    handle to LoadPrj (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)
%% 加载工程菜单项
global vload_states PFM_states trimlin_states CtrlDev_State 
global vehicle_path gui_path globals file_path
% % 飞行器参数与性能计算结果
global mass over_all_info rotor_info fixero eng_info PFM
%% 载入计算数据

[PrjName,PathName,FilterIndex] = uigetfile('*.prj','打开工程','AH.prj');   %%获取加载工程文件名和路径
if PrjName==0
    return;
end
assignin('base','PrjName', PrjName);
evalin('base','LoadPrj');
%% 根据计算状态使能相关菜单

vload_states    = evalin('base','vload_states');
PFM_states      = evalin('base','PFM_states');
trimlin_states  = evalin('base','trimlin_states');
CtrlDev_State   = evalin('base','CtrlDev_State');
% vehicle_path    = evalin('base','vehicle_path');
gui_path        = cd;
assignin('base','gui_path', gui_path);
gui_path     	= evalin('base','gui_path');
globals         = evalin('base','globals');
mass            = evalin('base','mass');
over_all_info   = evalin('base','over_all_info');
rotor_info      = evalin('base','rotor_info');
fixero          = evalin('base','fixero');
eng_info        = evalin('base','eng_info');
PFM             = evalin('base','PFM');

if vload_states==1
    if PFM_states>=4
        set(handles.NLMoteCarloSim,'Enable','on');
    end
    if PFM_states>=3
        set(handles.LMoteCarloSim,'Enable','on');
    end
    if PFM_states>=2
        set(handles.CtrlDev,'Enable','on');
    end
    if PFM_states>=1
        set(handles.TrimLinUI,'Enable','on');
    end
    if trimlin_states>=3 && CtrlDev_State==1
        set(handles.CtrlDev,'Enable','on');
        set(handles.NLMoteCarloSim,'Enable','on');
        set(handles.LMoteCarloSim,'Enable','on');
    end
end
VehicleName   	= evalin('base','VehicleName');
axes(handles.ACTURUS_axes1);
[VehicleName, vehicle_path] = uigetfile({'*.v'},'打开飞行器');
assignin('base','vehicle_path', vehicle_path);
imshow(imread([vehicle_path VehicleName]));
set(handles.ACTURUS_axes1,'visible','on');
set(gca,'xtick',[],'xticklabel',[]);
set(gca,'ytick',[],'yticklabel',[]);

%% 添加函数工作路径集合
cd([vehicle_path,'\SIM']);
    AddToPath;
cd(gui_path);

% --------------------------------------------------------------------
function SavePrj_Callback(hObject, eventdata, handles)
% hObject    handle to SavePrj (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)
%% 保存工程菜单项
[PrjName,PrjPathName,FilterIndex] = uiputfile('*.prj','保存工程');
if PrjName==0
    return;
end
assignin('base','PrjName', PrjName);
assignin('base','PrjPathName', PrjPathName);
evalin('base','SavePrj');