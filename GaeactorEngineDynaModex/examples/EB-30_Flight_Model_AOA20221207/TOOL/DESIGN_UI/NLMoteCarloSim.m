function varargout = NLMoteCarloSim(varargin)
% NLMOTECARLOSIM MATLAB code for NLMoteCarloSim.fig
%      NLMOTECARLOSIM, by itself, creates a new NLMOTECARLOSIM or raises the existing
%      singleton*.
%
%      H = NLMOTECARLOSIM returns the handle to a new NLMOTECARLOSIM or the handle to
%      the existing singleton*.
%
%      NLMOTECARLOSIM('CALLBACK',hObject,eventData,handles,...) calls the local
%      function named CALLBACK in NLMOTECARLOSIM.M with the given input arguments.
%
%      NLMOTECARLOSIM('Property','Value',...) creates a new NLMOTECARLOSIM or raises the
%      existing singleton*.  Starting from the left, property value pairs are
%      applied to the GUI before NLMoteCarloSim_OpeningFcn gets called.  An
%      unrecognized property name or invalid value makes property application
%      stop.  All inputs are passed to NLMoteCarloSim_OpeningFcn via varargin.
%
%      *See GUI Options on GUIDE's Tools menu.  Choose "GUI allows only one
%      instance to run (singleton)".
%
% See also: GUIDE, GUIDATA, GUIHANDLES

% Edit the above text to modify the response to help NLMoteCarloSim

% Last Modified by GUIDE v2.5 22-Jul-2019 14:44:42

% Begin initialization code - DO NOT EDIT
gui_Singleton = 1;
gui_State = struct('gui_Name',       mfilename, ...
                   'gui_Singleton',  gui_Singleton, ...
                   'gui_OpeningFcn', @NLMoteCarloSim_OpeningFcn, ...
                   'gui_OutputFcn',  @NLMoteCarloSim_OutputFcn, ...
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


% --- Executes just before NLMoteCarloSim is made visible.
function NLMoteCarloSim_OpeningFcn(hObject, eventdata, handles, varargin)
% This function has no output args, see OutputFcn.
% hObject    handle to figure
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)
% varargin   command line arguments to NLMoteCarloSim (see VARARGIN)

% Choose default command line output for NLMoteCarloSim
handles.output = hObject;

% Update handles structure
guidata(hObject, handles);

% UIWAIT makes NLMoteCarloSim wait for user response (see UIRESUME)
% uiwait(handles.figure1);
%% 全局变量申明
% 状态控制变量
global globals cl_param 
% 飞行器目标路径
global vehicle_path gui_path rotor_info fixero eng_info over_all_info mass  file_path
% 飞行器参数与性能计算结果
global UnParamDistType NLM_UnParamList NLM_UnParamVal  UnParamCombDisplay HandleNum SimNum NLM_SimState NLM_UnParamInfo CurrentAxesHandleNum NLM_UnNorPts SimDataPath

%% 将base空间参数导入
mass            = evalin('base', 'mass');
rotor_info      = evalin('base', 'rotor_info');
fixero          = evalin('base', 'fixero');
eng_info        = evalin('base', 'eng_info');
over_all_info   = evalin('base', 'over_all_info');
vehicle_path    = evalin('base', 'vehicle_path');
globals         = evalin('base', 'globals');
cl_param        = evalin('base', 'cl_param');
gui_path        = evalin('base', 'gui_path');
file_path       = evalin('base', 'vehicle_path');
%% 初始化参数列表F
% 目前不确定参数列表定义
NLM_UnParamInfo.Name = {'MassInfo';'RotorInfo';'FixAeroInfo';'EngineInfo';'EnvInfo';'MissleInfo'}; %非线性中增加'ActInfo';'SensorInfo'
NLM_UnParamInfo.Param = {{'CG_o0x';'CG_o0y';'CG_o0z';'CG_o1x';'CG_o1y';'CG_o1z';'CG_ox';'CG_oy';'CG_oz';'Inertia0_xx';'Inertia0_yy';'Inertia0_zz';'Inertia0_xz';'Inertia1_xx';'Inertia1_yy';'Inertia1_zz';'Inertia1_xz'}...
                     {'dClda_mr';'Cd_mr';'dClda_tr';'Cd_tr'}...
                     {'CFX_B';'CFY_B';'CFZ_B';'CMX_B';'CMY_B';'CMZ_B';'CX_H';'CY_H';'CZ_H';'CR_H';'CM_H';'CN_H';'CX_V';'CY_V';'CZ_V';'CR_V';'CM_V';'CN_V'}...
                     {'FuelMass';'rpm'}...
                     {'rho';'V_windx';'V_windy';'V_windz'}...
                     {'MissleMassLeft';'MissleMassRight'}};                      
      
% assignin('base','NLM_UnParamInfo',NLM_UnParamInfo)
% 后期是否增加参数拉偏列表？？？目前和不确定参数列表相同

UnParamDistType.Type = 0;
UnParamDistType.TypeName = cell(4,1);
UnParamDistType.TypeName{1} = handles.NLM_NormVal;
UnParamDistType.TypeName{2} = handles.NLM_UiformDist;
UnParamDistType.TypeName{3} = handles.NLM_NormDist;
UnParamDistType.TypeName{4} = handles.NLM_ExpDist;
UnParamDistType.TypeVal = cell(2,1);
UnParamDistType.TypeVal{1} = handles.NLM_UnParamMin;
UnParamDistType.TypeVal{2} = handles.NLM_UnParamMax;
UnParamDistType.TypeStr = cell(2,1);
UnParamDistType.TypeStr{1} = handles.NLM_TypeStrMin;
UnParamDistType.TypeStr{2} = handles.NLM_TypeStrMax;
UnParamDistType.List = cell(length(NLM_UnParamInfo.Name),1);
NUnParamList = 0;
for i = 1:length(NLM_UnParamInfo.Name)
    UnParamDistType.List{i} = zeros(length(NLM_UnParamInfo.Param{i}),1);
    NUnParamList = NUnParamList + length(NLM_UnParamInfo.Param{i});
end
% assignin('base','UnParamDistType',UnParamDistType)

if isempty(get(handles.NLM_UnParamList,'String'))
   set(handles.NLM_UnParamList,'Value',1);
end
UnParamListIndex = get(handles.NLM_UnParamList,'Value');

if isempty(get(handles.NLM_UnParamListSub,'String'))
   set(handles.NLM_UnParamListSub,'Value',1);
end
UnParamListSubIndex = get(handles.NLM_UnParamListSub,'Value');

%加载不确定性参数
LoadUncertParam;
NLM_UnParamVal = evalin('base','UnParamVal');
assignin('base','NLM_UnParamVal', NLM_UnParamVal);

%加载指令数据
LoadCmdData;
CmdData = evalin('base','CmdData');

%参数组合列表
UnParamCombDisplay = handles.NLM_UnParamCombDisplay;
assignin('base','UnParamCombDisplay',UnParamCombDisplay);
%不确定列表参数显示
set(handles.NLM_UnParamList,'String',NLM_UnParamList);
%不确定性参数分布类型选择
UnParamTypeChose(UnParamDistType,NLM_UnParamVal,NLM_UnParamInfo.Param,UnParamListIndex,UnParamListSubIndex);

%仿真次数初始化
SimNum = 1;
set(handles.NLM_SimNum,'String',num2str(SimNum));

%是否仿真，0为未仿真，1为已仿真
NLM_SimState = 0;

% 仿真模式初始化，初始设置为loiter模式
ModeCmd = zeros(11,1);
% ModeCmd(6) = 1;
% ModeData.Time = CmdData.ModeData6.vx;
% ModeData.Data = CmdData.ModeData6.data;

% assignin('base','ModeCmd',ModeCmd);
% assignin('base','ModeData',ModeData);

set(handles.NLM_ModeSelection,'Value',6);

% Subplots句柄初始化
HandleNum = tight_subplot(1,1,[0.08 0.05],[0.05 0.02],[0.08 0.02],handles.NLM_DisplayPane);
set(HandleNum,'ButtonDown',@AxesButtonDownFcn);
% CurrentAxesHandleNum初始化
CurrentAxesHandleNum = 1;
% assignin('base','HandleNum',HandleNum);
% assignin('base','CurrentAxesHandleNum',CurrentAxesHandleNum);

% 初始化不确定参数组合列表
set(handles.NLM_UnParamList,'String',NLM_UnParamInfo.Name);
set(handles.NLM_UnParamListSub,'String',NLM_UnParamInfo.Param{UnParamListIndex});

% 初始化不确定参数组合列表
UnParamListInit = zeros(NUnParamList,1);
N = 1;
for i =1:length(NLM_UnParamInfo.Param)
    for j = 1:length(NLM_UnParamInfo.Param{i})
        StrTemp = char(NLM_UnParamInfo.Param{1,i}(j));
        eval(['UnParamListInit(N,1) = UnParamVal.',StrTemp,'(2,1);']);
        N = N + 1;
    end
end

% set(NLM_UnParamCombDisplay,'String',['Case1:' num2str(UnParamListInit')]);
set(UnParamCombDisplay,'String', num2str(UnParamListInit'));

% 异常点显示列表初始化
if ~isempty(NLM_UnNorPts)
   NLM_UnNorPts = []; 
   set(handles.UnNormPtsDisplay,'String',[]);
end

% 设置数据加载路径
SimDataPath = '\NLMSimData';
assignin('base','SimDataPath',SimDataPath);




% --- Outputs from this function are returned to the command line.
function varargout = NLMoteCarloSim_OutputFcn(hObject, eventdata, handles) 
% varargout  cell array for returning output args (see VARARGOUT);
% hObject    handle to figure
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Get default command line output from handles structure
varargout{1} = handles.output;


% --- Executes on selection change in NLM_UnParamCombDisplay.
function NLM_UnParamCombDisplay_Callback(hObject, eventdata, handles)
% hObject    handle to NLM_UnParamCombDisplay (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: contents = cellstr(get(hObject,'String')) returns NLM_UnParamCombDisplay contents as cell array
%        contents{get(hObject,'Value')} returns selected item from NLM_UnParamCombDisplay
global HandleNum logsout NLM_SimState HandlesList VarList NLM_HandlesOfSelected SimDataPath gui_path
if (NLM_SimState == 1||NLM_SimState == 2)
    Index = get(handles.NLM_UnParamCombDisplay,'Value');
%     cla;
    if ~isempty(NLM_HandlesOfSelected)
        if ishandle(NLM_HandlesOfSelected)
            delete(NLM_HandlesOfSelected);
            NLM_HandlesOfSelected = zeros(length(HandleNum),1);
        end
        cd([gui_path, SimDataPath]);
        eval(['load logsout',num2str(Index)]);
        cd(gui_path);
        for i = 1:length(HandleNum)
            axes(HandleNum(i))
            hold on
            if(VarList(i))
                Var = getElement(logsout,VarList(i));
                VarName = Var.Name;
                NLM_HandlesOfSelected(i) = plot(Var.Values.Time,Var.Values.data,'r','LineWidth',2,'DisplayName',HandlesList{Index},'ButtonDownFcn',@lineCallback);
                xlabel('Time');
                ylabel(VarName);
                grid on
                axis auto
            end
        end
    end
end
% assignin('base','NLM_HandlesOfSelected',NLM_HandlesOfSelected);

% --- Executes during object creation, after setting all properties.
function NLM_UnParamCombDisplay_CreateFcn(hObject, eventdata, handles)
% hObject    handle to NLM_UnParamCombDisplay (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: listbox controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end


% --- Executes on selection change in NLM_SubplotMenu.
function NLM_SubplotMenu_Callback(hObject, eventdata, handles)
% hObject    handle to NLM_SubplotMenu (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: contents = cellstr(get(hObject,'String')) returns NLM_SubplotMenu contents as cell array
%        contents{get(hObject,'Value')} returns selected item from NLM_SubplotMenu
global HandleNum CurrentAxesHandleNum VarList

%设定axes默认值
CurrentAxesHandleNum = 1;

Index = get(handles.NLM_SubplotMenu,'Value');

if ishandle(HandleNum)
   delete(HandleNum);
   HandleNum = zeros(Index,1);
end

switch Index
    case 1
        HandleNum = tight_subplot(1,1,[0.08 0.05],[0.05 0.02],[0.08 0.02],handles.NLM_DisplayPane);
    case 2
        HandleNum = tight_subplot(1,2,[0.08 0.05],[0.05 0.02],[0.08 0.02],handles.NLM_DisplayPane);
    case 3
        HandleNum = tight_subplot(1,3,[0.08 0.05],[0.05 0.02],[0.08 0.02],handles.NLM_DisplayPane);
    case 4
        HandleNum = tight_subplot(1,4,[0.08 0.05],[0.05 0.02],[0.08 0.02],handles.NLM_DisplayPane);
    case 5
        HandleNum = tight_subplot(2,1,[0.08 0.05],[0.05 0.02],[0.08 0.05],handles.NLM_DisplayPane);
    case 6
        HandleNum = tight_subplot(2,2,[0.08 0.05],[0.05 0.02],[0.08 0.02],handles.NLM_DisplayPane);
    case 7
        HandleNum = tight_subplot(2,3,[0.08 0.05],[0.05 0.02],[0.08 0.02],handles.NLM_DisplayPane);
    case 8
        HandleNum = tight_subplot(2,4,[0.08 0.05],[0.05 0.02],[0.08 0.02],handles.NLM_DisplayPane);
    case 9
        HandleNum = tight_subplot(3,1,[0.08 0.05],[0.05 0.02],[0.08 0.02],handles.NLM_DisplayPane);
    case 10
        HandleNum = tight_subplot(3,2,[0.08 0.05],[0.05 0.02],[0.08 0.02],handles.NLM_DisplayPane);
    case 11
        HandleNum = tight_subplot(3,3,[0.08 0.05],[0.05 0.02],[0.08 0.02],handles.NLM_DisplayPane);
    case 12
        HandleNum = tight_subplot(3,4,[0.08 0.05],[0.05 0.02],[0.08 0.02],handles.NLM_DisplayPane);
    case 13
        HandleNum = tight_subplot(4,1,[0.08 0.05],[0.05 0.02],[0.08 0.02],handles.NLM_DisplayPane);
    case 14
        HandleNum = tight_subplot(4,2,[0.08 0.05],[0.05 0.02],[0.08 0.02],handles.NLM_DisplayPane);
    case 15
        HandleNum = tight_subplot(4,3,[0.08 0.05],[0.05 0.02],[0.08 0.02],handles.NLM_DisplayPane);
    case 16
        HandleNum = tight_subplot(4,4,[0.08 0.05],[0.05 0.02],[0.08 0.02],handles.NLM_DisplayPane);
end

N = length(HandleNum);
for i = 1:N
    set(HandleNum(i),'ButtonDown',@AxesButtonDownFcn);
    set(HandleNum(i),'NextPlot','replacechildren');
end
linkaxes(HandleNum,'x');

VarList = zeros(1,length(HandleNum));
% assignin('base','HandleNum',HandleNum);


function AxesButtonDownFcn(hObject, eventdata, handles)
global CurrentAxesHandleNum 
TagName = get(gca,'Tag');
CurrentAxesHandleNum = str2num(TagName(5:end));
% assignin('base','CurrentAxesHandleNum',CurrentAxesHandleNum);



% --- Executes during object creation, after setting all properties.
function NLM_SubplotMenu_CreateFcn(hObject, eventdata, handles)
% hObject    handle to NLM_SubplotMenu (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: popupmenu controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end


% --- Executes on button press in NLM_SimStart.
function NLM_SimStart_Callback(hObject, eventdata, handles)
% hObject    handle to NLM_SimStart (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)
global SimNum NLM_UnParamCombList vehicle_path gui_path mass file_path NLM_SimState logsout HandleNum SimDataPath HandlesList NLM_UnParamVal
% 清空缓存文件夹下历史仿真数据
cd([gui_path, SimDataPath]);
if exist('HandlesList.mat')
    delete('*.mat');
end
if exist('ERPM.fig')
    delete('*.fig');
end
cd(gui_path);
SimDataPath = evalin('base','SimDataPath',SimDataPath);

RunModelWait = waitbar(0.1,'正在运行模型，请稍等...');
% 直接保存整个base空间数据有问题
evalin('base','save BaseWorkSpace');
save ('AllCurWorkSpace.mat','SimNum','mass','NLM_UnParamCombList','NLM_SimState',...
                        'vehicle_path','gui_path','logsout',...
                        'file_path','HandleNum','SimDataPath','HandlesList',...
                        'NLM_UnParamVal'); 
for i = 1:SimNum
    evalin('base','clear all');
    % 该实现方式存在问题
    evalin('base','load BaseWorkSpace');
    clc;
    load AllCurWorkSpace;
    
    assignin('base','NLM_UnParamCombList',NLM_UnParamCombList);
    assignin('base','NLM_UnParamVal',NLM_UnParamVal);
    assignin('base','SimNum',SimNum);
    assignin('base','SimDataPath',SimDataPath);
    % 待不确定参数数目更新后，补充该部分
    cd([vehicle_path,'\SIM']);
    LoadUnertData(i);
    warning off;
    evalin('base',['sim(''','AHFixLinModel.mdl',''')']);
    % gui_path路径可能存在问题
    cd([gui_path, SimDataPath]);
    evalin('base',['save logsout',num2str(i),' logsout']);
    cd(gui_path);
    waitbar(max(0.1,i/SimNum),RunModelWait,'正在运行模型，请稍等...');
end

delete AllCurWorkSpace.mat;
delete BaseWorkSpace.mat;

waitbar(1,RunModelWait,'模型运行完毕！');
pause(1.0);
close(RunModelWait);
% 获取仿真结果列表名称
cd([gui_path, SimDataPath]);
load logsout1;
cd(gui_path);
str = get(logsout);
StrArray = cell(length(str),1);
for i = 1:length(str)
    Var = getElement(logsout,i);
    StrArray{i} = Var.Name;
end
set(handles.NLM_SimVarNameList,'String',StrArray);
cd([gui_path, SimDataPath]);
save HandlesList HandlesList;
save NLM_UnParamCombList NLM_UnParamCombList;
cd(gui_path);
NLM_SimState = 1;
assignin('base','NLM_SimState',NLM_SimState);



function NLM_SimNum_Callback(hObject, eventdata, handles)
% hObject    handle to NLM_SimNum (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of NLM_SimNum as text
%        str2double(get(hObject,'String')) returns contents of NLM_SimNum as a double
global SimNum UnParamDistType NLM_UnParamList NLM_UnParamVal NLM_UnParamCombList HandlesList UnParamCombDisplay NLM_UnParamInfo

SimNum = str2num(get(handles.NLM_SimNum,'String'));
HandlesList = cell(SimNum,1);

% 不确定参数数目
NUnParamList = 0;
for i = 1:length(NLM_UnParamInfo.Param)
    for j = 1:length(NLM_UnParamInfo.Param{i})      
        NUnParamList = NUnParamList+1;
        NLM_UnParamDistType{NUnParamList} = UnParamDistType.List{i}(j);
    end
end
ParamNameArray = cell(NUnParamList,1);
num_temp = 1;
for i = 1:length(NLM_UnParamInfo.Param)
    for j = 1:length(NLM_UnParamInfo.Param{i})
        ParamNameArray(num_temp) = NLM_UnParamInfo.Param{i}(j);
        num_temp = num_temp + 1;
    end
end

NLM_UnParamCombList = zeros(SimNum,NUnParamList);
for i = 1:SimNum
    for j = 1:NUnParamList
        ParamName = char(ParamNameArray(j));
        if(NLM_UnParamDistType{j} == 0)
            eval(['NLM_UnParamCombList(i,j) = NLM_UnParamVal.',ParamName,'(2);']);
        end
        if(NLM_UnParamDistType{j} == 1)
            eval(['NLM_UnParamCombList(i,j) = random(''','Uniform',''',','NLM_UnParamVal.',ParamName,'(1),','NLM_UnParamVal.',ParamName,'(3));']);
        end
         % 正态分布方式需确定每个不确定参数的miu和sigma，也需要采用参数预置的方式加载，目前sigma全部为1，对于部分量不合适
        if(NLM_UnParamDistType{j} == 2)
            eval(['NLM_UnParamCombList(i,j) = random(''','Normal',''',','NLM_UnParamVal.',ParamName,'(2), 1);']);
        end
        % 指数分布方式目前尚未实现
        if(NLM_UnParamDistType{j} == 3)
            eval(['NLM_UnParamCombList(i,j) = random(''','Uniform',''',','NLM_UnParamVal.',ParamName,'(1),','NLM_UnParamVal.',ParamName,'(3));']);
        end
    end
    eval(['HandlesList{i} = ''','Case',num2str(i),''';']);
end

assignin('base','SimNum',SimNum);
assignin('base','NLM_UnParamCombList',NLM_UnParamCombList);
% assignin('base','NLM_UnParamDistType',NLM_UnParamDistType);
set(UnParamCombDisplay,'String',num2str(NLM_UnParamCombList));




% --- Executes during object creation, after setting all properties.
function NLM_SimNum_CreateFcn(hObject, eventdata, handles)
% hObject    handle to NLM_SimNum (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: edit controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end


% --- Executes on selection change in NLM_SimVarNameList.
function NLM_SimVarNameList_Callback(hObject, eventdata, handles)
% hObject    handle to NLM_SimVarNameList (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: contents = cellstr(get(hObject,'String')) returns NLM_SimVarNameList contents as cell array
%        contents{get(hObject,'Value')} returns selected item from NLM_SimVarNameList



% --- Executes during object creation, after setting all properties.
function NLM_SimVarNameList_CreateFcn(hObject, eventdata, handles)
% hObject    handle to NLM_SimVarNameList (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: listbox controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end


% --- Executes on button press in NLM_UiformDist.
function NLM_UiformDist_Callback(hObject, eventdata, handles)
% hObject    handle to NLM_UiformDist (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hint: get(hObject,'Value') returns toggle state of NLM_UiformDist
global UnParamDistType NLM_UnParamInfo NLM_UnParamVal 

UnParamDistType.Type = 1;
UnParamListIndex = get(handles.NLM_UnParamList,'Value');
UnParamListSubIndex = get(handles.NLM_UnParamListSub,'Value');

NLM_UnParamVal = evalin('base','UnParamVal');
%不确定性参数分布类型选择
UnParamTypeChose(UnParamDistType,NLM_UnParamVal,NLM_UnParamInfo.Param,UnParamListIndex,UnParamListSubIndex);

% --- Executes on button press in NLM_NormDist.
function NLM_NormDist_Callback(hObject, eventdata, handles)
% hObject    handle to NLM_NormDist (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hint: get(hObject,'Value') returns toggle state of NLM_NormDist
global UnParamDistType NLM_UnParamInfo NLM_UnParamVal 
NLM_UnParamInfo = evalin('base','NLM_UnParamInfo');
UnParamDistType = evalin('base','UnParamDistType');

UnParamDistType.Type = 2;
UnParamListIndex = get(handles.NLM_UnParamList,'Value');
UnParamListSubIndex = get(handles.NLM_UnParamListSub,'Value');

NLM_UnParamVal = evalin('base','UnParamVal');
%不确定性参数分布类型选择
UnParamTypeChose(UnParamDistType,NLM_UnParamVal,NLM_UnParamInfo.Param,UnParamListIndex,UnParamListSubIndex);

% --- Executes on button press in NLM_ExpDist.
function NLM_ExpDist_Callback(hObject, eventdata, handles)
% hObject    handle to NLM_ExpDist (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hint: get(hObject,'Value') returns toggle state of NLM_ExpDist
global UnParamDistType NLM_UnParamInfo NLM_UnParamVal 
NLM_UnParamInfo = evalin('base','NLM_UnParamInfo');
UnParamDistType = evalin('base','UnParamDistType');

UnParamDistType.Type = 3;
UnParamListIndex = get(handles.NLM_UnParamList,'Value');
UnParamListSubIndex = get(handles.NLM_UnParamListSub,'Value');

NLM_UnParamVal = evalin('base','UnParamVal');
%不确定性参数分布类型选择
UnParamTypeChose(UnParamDistType,NLM_UnParamVal,NLM_UnParamInfo.Param,UnParamListIndex,UnParamListSubIndex);



function NLM_UnParamMin_Callback(hObject, eventdata, handles)
% hObject    handle to NLM_UnParamMin (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of NLM_UnParamMin as text
%        str2double(get(hObject,'String')) returns contents of NLM_UnParamMin as a double


% --- Executes during object creation, after setting all properties.
function NLM_UnParamMin_CreateFcn(hObject, eventdata, handles)
% hObject    handle to NLM_UnParamMin (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: edit controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end


function NLM_UnParamMax_Callback(hObject, eventdata, handles)
% hObject    handle to NLM_UnParamMax (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of NLM_UnParamMax as text
%        str2double(get(hObject,'String')) returns contents of NLM_UnParamMax as a double


% --- Executes during object creation, after setting all properties.
function NLM_UnParamMax_CreateFcn(hObject, eventdata, handles)
% hObject    handle to NLM_UnParamMax (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: edit controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end


% --- Executes on button press in NLM_NormVal.
function NLM_NormVal_Callback(hObject, eventdata, handles)
% hObject    handle to NLM_NormVal (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hint: get(hObject,'Value') returns toggle state of NLM_NormVal
global UnParamDistType NLM_UnParamInfo NLM_UnParamVal 
% NLM_UnParamInfo = evalin('base','NLM_UnParamInfo');
% UnParamDistType = evalin('base','UnParamDistType');

UnParamDistType.Type = 0;
UnParamListIndex = get(handles.NLM_UnParamList,'Value');
UnParamListSubIndex = get(handles.NLM_UnParamListSub,'Value');
%加载不确定性参数
LoadUncertParam;
NLM_UnParamVal = evalin('base','UnParamVal');
%不确定性参数分布类型选择
UnParamTypeChose(UnParamDistType,NLM_UnParamVal,NLM_UnParamInfo.Param,UnParamListIndex,UnParamListSubIndex);

% --- Executes on selection change in NLM_UnParamList.
function NLM_UnParamList_Callback(hObject, eventdata, handles)
% hObject    handle to NLM_UnParamList (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: contents = cellstr(get(hObject,'String')) returns NLM_UnParamList contents as cell array
%        contents{get(hObject,'Value')} returns selected item from NLM_UnParamList
global NLM_UnParamInfo
UnParamListIndex = get(handles.NLM_UnParamList,'Value');
set(handles.NLM_UnParamListSub,'Value',1);
set(handles.NLM_UnParamListSub,'String',NLM_UnParamInfo.Param{UnParamListIndex});

% --- Executes during object creation, after setting all properties.
function NLM_UnParamList_CreateFcn(hObject, eventdata, handles)
% hObject    handle to NLM_UnParamList (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: listbox controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end

function NLM_DisplayPane_ButtonDownFcn(hObject,eventdata,handles)


% --- Executes on selection change in ModeSeletion.
function ModeSeletion_Callback(hObject, eventdata, handles)
% hObject    handle to ModeSeletion (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: contents = cellstr(get(hObject,'String')) returns ModeSeletion contents as cell array
%        contents{get(hObject,'Value')} returns selected item from ModeSeletion


% --- Executes during object creation, after setting all properties.
function ModeSeletion_CreateFcn(hObject, eventdata, handles)
% hObject    handle to ModeSeletion (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: popupmenu controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end


% --- Executes on selection change in NLM_ModeSelection.
function NLM_ModeSelection_Callback(hObject, eventdata, handles)
% hObject    handle to NLM_ModeSelection (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: contents = cellstr(get(hObject,'String')) returns NLM_ModeSelection contents as cell array
%        contents{get(hObject,'Value')} returns selected item from NLM_ModeSelection
global ModeCmd CmdData ModeData
Index = get(handles.NLM_ModeSelection,'Value');
ModeCmd = zeros(11,1);
ModeCmd(Index) = 1;
% eval(['ModeData.Time = CmdData.ModeData',num2str(Index),'.vx;']);
% eval(['ModeData.Data = CmdData.ModeData',num2str(Index),'.data;']);


% --- Executes during object creation, after setting all properties.
function NLM_ModeSelection_CreateFcn(hObject, eventdata, handles)
% hObject    handle to NLM_ModeSelection (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: popupmenu controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end


% --- Executes on selection change in UnNormPtsDisplay.
function UnNormPtsDisplay_Callback(hObject, eventdata, handles)
% hObject    handle to UnNormPtsDisplay (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: contents = cellstr(get(hObject,'String')) returns UnNormPtsDisplay contents as cell array
%        contents{get(hObject,'Value')} returns selected item from UnNormPtsDisplay



% --- Executes during object creation, after setting all properties.
function UnNormPtsDisplay_CreateFcn(hObject, eventdata, handles)
% hObject    handle to UnNormPtsDisplay (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: listbox controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end


% --- Executes on button press in NLM_SingleSim.
function NLM_SingleSim_Callback(hObject, eventdata, handles)
% hObject    handle to NLM_SingleSim (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)
global NLM_UnNorPts HandleNum VarList HandlesList vehicle_path gui_path mass SimDataPath
global logsout file_path NLM_SimState NLM_UnNorPtsNum NLM_UnParamVal NLM_UnParamCombList

RunModelWait = waitbar(0.25,'正在运行模型，请稍等...');

% 直接保存整个base空间数据有问题
evalin('base','save BaseWorkSpace');
save ('AllCurWorkSpace.mat','mass','NLM_SimState','NLM_UnParamVal',...
                        'vehicle_path','gui_path','logsout','NLM_UnParamCombList',...
                        'file_path','HandleNum','HandlesList','VarList',...
                        'NLM_UnNorPts','NLM_UnNorPtsNum','SimDataPath'); 
                                       
cd([vehicle_path,'\SIM']);
evalin('base','clear all');
% 该实现方式存在问题
evalin('base','load BaseWorkSpace');
clc;
load AllCurWorkSpace;

assignin('base','NLM_UnParamCombList',NLM_UnParamCombList);
assignin('base','NLM_UnParamVal',NLM_UnParamVal);
assignin('base','SimDataPath',SimDataPath);
% 待不确定参数数目更新后，补充该部分
Val = get(handles.UnNormPtsDisplay,'Value');
LoadUnertData(NLM_UnNorPtsNum(Val));
warning off;
sim('AHFixLinModel.mdl');
% gui_path路径可能存在问题
cd(gui_path);
eval(['save logsoutFail',' logsout']);
delete AllCurWorkSpace.mat;
delete BaseWorkSpace.mat;

waitbar(1,RunModelWait,'模型运行完毕！');
pause(1.0);
close(RunModelWait);
for i = 1:length(HandleNum)
    Var = getElement(logsout,VarList(i));
    VarName = Var.Name;
    axes(HandleNum(i))
    cla;
    hold on
    plot(Var.Values.Time,Var.Values.data,'--');
    xlabel('Time');
    ylabel(VarName);
    grid on
    axis auto
end
NLM_SimState = 2;


% --- Executes on button press in NLM_UnNormPtsSelection.
function NLM_UnNormPtsSelection_Callback(hObject, eventdata, handles)
% hObject    handle to NLM_UnNormPtsSelection (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)
global NLM_UnParamCombList NLM_UnNorPts  NLM_UnNorPtsNum
Val = get(handles.NLM_UnParamCombDisplay,'Value');
[m1,n1] = size(NLM_UnParamCombList);
[m2,n2] = size(NLM_UnNorPts);
if isempty(NLM_UnNorPts)
    NLM_UnNorPts = NLM_UnParamCombList(Val,:);
elseif (m1>m2)
    for i = 1:m2
        temp(i) = all(NLM_UnParamCombList(Val,:) == NLM_UnNorPts(i,:));
    end
    if(~any(temp))
        NLM_UnNorPts = [NLM_UnNorPts;NLM_UnParamCombList(Val,:)];
    end
end
if isempty(NLM_UnNorPtsNum)
    NLM_UnNorPtsNum = Val;
elseif(~find(NLM_UnNorPtsNum == Val))
    NLM_UnNorPtsNum = [NLM_UnNorPtsNum Val];
end
set(handles.UnNormPtsDisplay,'String',num2str(NLM_UnNorPts));

% --- Executes on selection change in NLM_UnParamListSub.
function NLM_UnParamListSub_Callback(hObject, eventdata, handles)
% hObject    handle to NLM_UnParamListSub (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: contents = cellstr(get(hObject,'String')) returns NLM_UnParamListSub contents as cell array
%        contents{get(hObject,'Value')} returns selected item from NLM_UnParamListSub
global UnParamDistType NLM_UnParamVal NLM_UnParamInfo
UnParamListIndex = get(handles.NLM_UnParamList,'Value');
UnParamListSubIndex = get(handles.NLM_UnParamListSub,'Value');
UnParamTypeChose(UnParamDistType,NLM_UnParamVal,NLM_UnParamInfo.Param,UnParamListIndex,UnParamListSubIndex);


% --- Executes during object creation, after setting all properties.
function NLM_UnParamListSub_CreateFcn(hObject, eventdata, handles)
% hObject    handle to NLM_UnParamListSub (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: listbox controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end


% --- Executes on button press in DeleteUnNormPts.
function DeleteUnNormPts_Callback(hObject, eventdata, handles)
% hObject    handle to DeleteUnNormPts (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)
global NLM_UnNorPts NLM_UnNorPtsNum
Index = get(handles.UnNormPtsDisplay,'Value');
[m,n] = size(NLM_UnNorPts);
if (Index == 1)
    NLM_UnNorPts = NLM_UnNorPts(2:end,:);
    NLM_UnNorPtsNum = NLM_UnNorPtsNum(2:end,:);
end
if (Index == m)
    NLM_UnNorPts = NLM_UnNorPts(1:end-1,:);
    NLM_UnNorPtsNum = NLM_UnNorPtsNum(1:end-1,:);
end
if (Index > 1 && Index < m)
    NLM_UnNorPts = [NLM_UnNorPts(1:Index-1,:);NLM_UnNorPts(Index+1:end,:)];
    NLM_UnNorPtsNum = [NLM_UnNorPtsNum(1:Index-1,:);NLM_UnNorPtsNum(Index+1:end,:)];
end
set(handles.UnNormPtsDisplay,'Value',1);
set(handles.UnNormPtsDisplay,'String',num2str(NLM_UnNorPts));

function LoadUnertData(k)
global mass NLM_UnParamVal NLM_UnParamCombList
mass.CG_o0 = [NLM_UnParamCombList(k,1); NLM_UnParamCombList(k,2); NLM_UnParamCombList(k,3)];
mass.CG_o1 = [NLM_UnParamCombList(k,4); NLM_UnParamCombList(k,5); NLM_UnParamCombList(k,6)];
NLM_UnParamVal.CG_ox(2,1) = NLM_UnParamCombList(k,7); 
NLM_UnParamVal.CG_oy(2,1) = NLM_UnParamCombList(k,8); 
NLM_UnParamVal.CG_oz(2,1) = NLM_UnParamCombList(k,9);
mass.innertial0 = [NLM_UnParamCombList(k,10) 0 NLM_UnParamCombList(k,13);0 NLM_UnParamCombList(k,11) 0;NLM_UnParamCombList(k,13) 0 NLM_UnParamCombList(k,12)]; 
mass.innertial1 = [NLM_UnParamCombList(k,14) 0 NLM_UnParamCombList(k,17);0 NLM_UnParamCombList(k,15) 0;NLM_UnParamCombList(k,17) 0 NLM_UnParamCombList(k,16)]; 

NLM_UnParamVal.dClda_mr(2,1) = NLM_UnParamCombList(k,18);
NLM_UnParamVal.Cd_mr(2,1) = NLM_UnParamCombList(k,19);
NLM_UnParamVal.dClda_tr(2,1) = NLM_UnParamCombList(k,20);
NLM_UnParamVal.Cd_tr(2,1) = NLM_UnParamCombList(k,21);

NLM_UnParamVal.CFX_B(2,1) = NLM_UnParamCombList(k,22);
NLM_UnParamVal.CFY_B(2,1) = NLM_UnParamCombList(k,23);
NLM_UnParamVal.CFZ_B(2,1) = NLM_UnParamCombList(k,24);
NLM_UnParamVal.CMX_B(2,1) = NLM_UnParamCombList(k,25);
NLM_UnParamVal.CMY_B(2,1) = NLM_UnParamCombList(k,26);
NLM_UnParamVal.CMZ_B(2,1) = NLM_UnParamCombList(k,27);

NLM_UnParamVal.CX_H(2,1) = NLM_UnParamCombList(k,28);
NLM_UnParamVal.CY_H(2,1) = NLM_UnParamCombList(k,29);
NLM_UnParamVal.CZ_H(2,1) = NLM_UnParamCombList(k,30);
NLM_UnParamVal.CR_H(2,1) = NLM_UnParamCombList(k,31);
NLM_UnParamVal.CM_H(2,1) = NLM_UnParamCombList(k,32);
NLM_UnParamVal.CN_H(2,1) = NLM_UnParamCombList(k,33);

NLM_UnParamVal.CX_V(2,1) = NLM_UnParamCombList(k,34);
NLM_UnParamVal.CY_V(2,1) = NLM_UnParamCombList(k,35);
NLM_UnParamVal.CZ_V(2,1) = NLM_UnParamCombList(k,36);
NLM_UnParamVal.CR_V(2,1) = NLM_UnParamCombList(k,37);
NLM_UnParamVal.CM_V(2,1) = NLM_UnParamCombList(k,38);
NLM_UnParamVal.CN_V(2,1) = NLM_UnParamCombList(k,39);

NLM_UnParamVal.FuelMass(2,1) = NLM_UnParamCombList(k,40);
NLM_UnParamVal.rpm(2,1) = NLM_UnParamCombList(k,41);

NLM_UnParamVal.rho(2,1) = NLM_UnParamCombList(k,42);
NLM_UnParamVal.V_windx(2,1) = NLM_UnParamCombList(k,43);
NLM_UnParamVal.V_windy(2,1) = NLM_UnParamCombList(k,44);
NLM_UnParamVal.V_windz(2,1) = NLM_UnParamCombList(k,45);

NLM_UnParamVal.MissleMassLeft(2,1) = NLM_UnParamCombList(k,46);
NLM_UnParamVal.MissleMassRight(2,1) = NLM_UnParamCombList(k,47);

NLM_UnParamVal.StressFlag = 1;

assignin('base','mass',mass);
assignin('base','NLM_UnParamVal',NLM_UnParamVal);


% --- Executes on button press in NLM_LoadSimData.
function NLM_LoadSimData_Callback(hObject, eventdata, handles)
% hObject    handle to NLM_LoadSimData (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)
global gui_path HandlesList SimNum NLM_UnParamCombList UnParamCombDisplay logsout SimDataPath NLM_SimState
[SimDataName, SimDataPath1] = uigetfile({'.mat'},'Open simulation data directory');
if ~isequal(SimDataPath1,0)
    SimDataPath = SimDataPath1(end-12:end-1);
    SimDataPath = ['\',SimDataPath];
    cd([gui_path, SimDataPath]);
    load NLM_UnParamCombList.mat;
    load HandlesList.mat;
    [M2,N2] = size(NLM_UnParamCombList);
    SimNum = M2;
    NLM_SimState = 1;
    set(handles.NLM_SimNum,'String',num2str(SimNum));
  
    % 设置不确定参数组合列表
    set(UnParamCombDisplay,'Value',1);
    set(UnParamCombDisplay,'String',num2str(NLM_UnParamCombList));
    
    load logsout1;
    str = get(logsout);
    StrArray = cell(length(str),1);
    for i = 1:length(str)
        Var = getElement(logsout,i);
        StrArray{i} = Var.Name;
    end
    set(handles.NLM_SimVarNameList,'String',StrArray);
    cd(gui_path);
    assignin('base','SimDataPath',SimDataPath);
%     assignin('base','HandlesList',HandlesList);
end


% --- Executes on button press in NLM_SaveSimData.
function NLM_SaveSimData_Callback(hObject, eventdata, handles)
% hObject    handle to NLM_SaveSimData (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)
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
copyfile('NLMSimData',str);


% --- Executes on button press in NLM_ParamStatistics.
function NLM_ParamStatistics_Callback(hObject, eventdata, handles)
% hObject    handle to NLM_ParamStatistics (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)
global NLM_UnParamCombList NLM_UnParamVal NLM_UnParamInfo SimNum
NLM_UnParamList_Index = get(handles.NLM_UnParamList,'Value');
NLM_UnParamListSub_Index = get(handles.NLM_UnParamListSub,'Value');
if NLM_UnParamList_Index == 1
    figure
    for i = 1:1:SimNum
        plot(i,NLM_UnParamCombList(i,NLM_UnParamListSub_Index),'*');
        hold on;
    end
end
if NLM_UnParamList_Index == 2
    figure
    for i = 1:1:SimNum
        plot(i,NLM_UnParamCombList(i,NLM_UnParamListSub_Index+17),'*');
        hold on;
    end
end
if NLM_UnParamList_Index == 3
    figure
    for i = 1:1:SimNum
        plot(i,NLM_UnParamCombList(i,NLM_UnParamListSub_Index+21),'*');
        hold on;
    end
end
if NLM_UnParamList_Index == 4
    figure
    for i = 1:1:SimNum
        plot(i,NLM_UnParamCombList(i,NLM_UnParamListSub_Index+39),'*');
        hold on;
    end
end
if NLM_UnParamList_Index == 5
    figure
    for i = 1:1:SimNum
        plot(i,NLM_UnParamCombList(i,NLM_UnParamListSub_Index+41),'*');
        hold on;
    end
end
if NLM_UnParamList_Index == 6
    figure
    for i = 1:1:SimNum
        plot(i,NLM_UnParamCombList(i,NLM_UnParamListSub_Index+45),'*');
        hold on;
    end
end


% --- Executes on button press in SaveFigure.
function SaveFigure_Callback(hObject, eventdata, handles)
% hObject    handle to SaveFigure (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)
global logsout NLM_SimState SimNum gui_path SimDataPath

figure(1)
if (NLM_SimState == 1)
    Index = get(handles.NLM_SimVarNameList,'Value');
    cd([gui_path, SimDataPath]); 
    for i = 1:SimNum
        eval(['load logsout',num2str(i)]);
        Var = getElement(logsout,Index);
        VarName = Var.Name;
        FigHandle = plot(Var.Values.Time,Var.Values.data);
        hold on
    end
    xlabel('Time');
    ylabel(VarName);
    grid on
    axis auto
    saveas(FigHandle,VarName)
    close Figure 1;
    cd(gui_path);
end
if (NLM_SimState == 2)
    Index = get(handles.NLM_SimVarNameList,'Value');
    cd([gui_path, SimDataPath]); 
    
    load logsoutFail;
    Var = getElement(logsout,Index);
    VarName = Var.Name;
    FigHandle = plot(Var.Values.Time,Var.Values.data);
    hold on
    
    xlabel('Time');
    ylabel(VarName);
    grid on
    axis auto
    saveas(FigHandle,VarName)
    close Figure 1;
    cd(gui_path);
end

% --- Executes on button press in PlotFigure.
function PlotFigure_Callback(hObject, eventdata, handles)
% hObject    handle to PlotFigure (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)
global CurrentAxesHandleNum HandleNum logsout NLM_SimState SimNum HandlesList VarList gui_path SimDataPath
% HandlesList = evalin('base','HandlesList');
% HandleNum = evalin('base','HandleNum');
% CurrentAxesHandleNum = evalin('base','CurrentAxesHandleNum');

if (NLM_SimState == 1)
    Index = get(handles.NLM_SimVarNameList,'Value');
    cla;
    for i = 1:SimNum
        cd([gui_path, SimDataPath]);
        eval(['load logsout',num2str(i)]);
        cd(gui_path);
        Var = getElement(logsout,Index);
        VarName = Var.Name;
        axes(HandleNum(CurrentAxesHandleNum))
        hold on
        plot(Var.Values.Time,Var.Values.data,'DisplayName',HandlesList{i},'ButtonDownFcn',@lineCallback_nlm);
        delete logsout;
    end
    xlabel('Time');
    ylabel(VarName);
    grid on
    axis auto
    VarList(CurrentAxesHandleNum) = Index;
end

if (NLM_SimState == 2)
%     Index = get(handles.NLM_SimVarNameList,'Value');
    Index = get(handles.NLM_SimVarNameList,'Value');
    cla;
    load logsoutFail;
    Var = getElement(logsout,Index);
    VarName = Var.Name;
    axes(HandleNum(CurrentAxesHandleNum))
    hold on
    plot(Var.Values.Time,Var.Values.data,'--');
    xlabel('Time');
    ylabel(VarName);
    grid on
    axis auto
    VarList(CurrentAxesHandleNum) = Index;
end
