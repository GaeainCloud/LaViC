function varargout = ENDR(varargin)
% ENDR MATLAB code for ENDR.fig
%      ENDR, by itself, creates a new ENDR or raises the existing
%      singleton*.
%
%      H = ENDR returns the handle to a new ENDR or the handle to
%      the existing singleton*.
%
%      ENDR('CALLBACK',hObject,eventData,handles,...) calls the local
%      function named CALLBACK in ENDR.M with the given input arguments.
%
%      ENDR('Property','Value',...) creates a new ENDR or raises the
%      existing singleton*.  Starting from the left, property value pairs are
%      applied to the GUI before ENDR_OpeningFcn gets called.  An
%      unrecognized property name or invalid value makes property application
%      stop.  All inputs are passed to ENDR_OpeningFcn via varargin.
%
%      *See GUI Options on GUIDE's Tools menu.  Choose "GUI allows only one
%      instance to run (singleton)".
%
% See also: GUIDE, GUIDATA, GUIHANDLES

% Edit the above text to modify the response to help ENDR

% Last Modified by GUIDE v2.5 06-Sep-2021 16:47:03

% Begin initialization code - DO NOT EDIT
gui_Singleton = 1;
gui_State = struct('gui_Name',       mfilename, ...
                   'gui_Singleton',  gui_Singleton, ...
                   'gui_OpeningFcn', @ENDR_OpeningFcn, ...
                   'gui_OutputFcn',  @ENDR_OutputFcn, ...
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

% 创建者  ：黄思策
% 创建日期：2021/06/28
% 修改日期：2021/09/02

% --- Executes just before ENDR is made visible.
function ENDR_OpeningFcn(hObject, eventdata, handles, varargin)
% This function has no output args, see OutputFcn.
% hObject    handle to figure
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)
% varargin   command line arguments to ENDR (see VARARGIN)

%% 全局变量申明

% 加载性能计算所需变量
global Parameters

%% 性能计算所需参数初始化


% 飞机基本参数加载

handles.g = 9.8;

handles.height = 1000;          % 飞行高度

%飞行海拔高度取值范围
handles.H_min = 1000;            
handles.H_max = 7000;
handles.dH = 1000;
handles.H = handles.H_min: handles.dH :handles.H_max;


% 本模块特有参数

handles.Vv = 1;                           % 指定爬升下滑率
handles.H0 = 0;                           % 起飞高度, m
handles.CruiseH = 1500;                   % 巡航高度, m
handles.CruiseV = 31;                     % 巡航速度, EAS(当量空速）, m/s


% Choose default command line output for ENDR
handles.output = hObject;

% Update handles structure
guidata(hObject, handles);

% UIWAIT makes ENDR wait for user response (see UIRESUME)
% uiwait(handles.figure1);

% 初始化显示

set ( handles.mEdit, 'String', num2str(Parameters.m) );
set ( handles.PowerELoadEdit, 'String', num2str(Parameters.power_e_load) );
set ( handles.MaxPowerEdit, 'String', num2str(Parameters.power_f_max) );
set ( handles.PowerEfficiencyEdit, 'String', num2str(Parameters.rotor_efficiency) );

set ( handles.fuelEdit, 'String', num2str(Parameters.fuel) );
set ( handles.sfcEdit, 'String', num2str(Parameters.sfc,4) );
set ( handles.sfcTOEdit, 'String', num2str(Parameters.sfcTO,4) );
set ( handles.CfEdit, 'String', num2str(Parameters.Cf) );

set ( handles.VvEdit, 'String', num2str(handles.Vv) );
set ( handles.H0Edit, 'String', num2str(handles.H0) );
set ( handles.CruiseHEdit, 'String', num2str(handles.CruiseH) );
set ( handles.CruiseVEdit, 'String', num2str(handles.CruiseV) );

CruiseVHRadioBttn_Callback(handles.CruiseVHRadioBttn, eventdata, handles);


% --- Outputs from this function are returned to the command line.
function varargout = ENDR_OutputFcn(hObject, eventdata, handles) 
% varargout  cell array for returning output args (see VARARGOUT);
% hObject    handle to figure
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Get default command line output from handles structure
varargout{1} = handles.output;

%% 坐标轴建立

% --- Executes during object creation, after setting all properties.
function MainAxes_CreateFcn(hObject, eventdata, handles)
% hObject    handle to MainAxes (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: place code in OpeningFcn to populate MainAxes
xlabel('航程(km)');
ylabel('海拔高度(m)');
grid on
grid minor

handles.PlotMode = '1';
guidata(hObject, handles);


%% 模式选择按键

% --- Executes on button press in CruiseVHRadioBttn.
function CruiseVHRadioBttn_Callback(hObject, eventdata, handles)
% hObject    handle to CruiseVHRadioBttn (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hint: get(hObject,'Value') returns toggle state of CruiseVHRadioBttn
set(hObject, 'Value', 1);
set(handles.CruiseCLHRadioBttn, 'Value', 0);
set(handles.CruiseVCLRadioBttn, 'Value', 0);
handles.PlotMode = '1';
guidata(hObject, handles);
Plot_type();

% --- Executes on button press in CruiseCLHRadioBttn.
function CruiseCLHRadioBttn_Callback(hObject, eventdata, handles)
% hObject    handle to CruiseCLHRadioBttn (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hint: get(hObject,'Value') returns toggle state of CruiseCLHRadioBttn
set(hObject, 'Value', 1);
set(handles.CruiseVHRadioBttn, 'Value', 0);
set(handles.CruiseVCLRadioBttn, 'Value', 0);
handles.PlotMode = '2';
guidata(hObject, handles);
Plot_type();

% --- Executes on button press in CruiseVCLRadioBttn.
function CruiseVCLRadioBttn_Callback(hObject, eventdata, handles)
% hObject    handle to CruiseVCLRadioBttn (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hint: get(hObject,'Value') returns toggle state of CruiseVCLRadioBttn
set(hObject, 'Value', 1);
set(handles.CruiseVHRadioBttn, 'Value', 0);
set(handles.CruiseCLHRadioBttn, 'Value', 0);
handles.PlotMode = '3';
guidata(hObject, handles);
Plot_type();



%% 参数配置修改

% 质量配置

function mEdit_Callback(hObject, eventdata, handles)
% hObject    handle to mEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of mEdit as text
%        str2double(get(hObject,'String')) returns contents of mEdit as a double
global Parameters
val = str2double(get(hObject,'String'));
if (val < 1)
    val = 1;
end
Parameters.m = val;
set(hObject, 'String', num2str(Parameters.m));
assignin('base', 'Parameters', Parameters);
guidata(hObject, handles);
Plot_type();

% --- Executes during object creation, after setting all properties.
function mEdit_CreateFcn(hObject, eventdata, handles)
% hObject    handle to mEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: edit controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end

% 机载设备能耗

function PowerELoadEdit_Callback(hObject, eventdata, handles)
% hObject    handle to PowerELoadEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of PowerELoadEdit as text
%        str2double(get(hObject,'String')) returns contents of PowerELoadEdit as a double
global Parameters
val = str2double(get(hObject,'String'));
if (val < 0.1)
    val = 0.1;
end
Parameters.power_e_load = val;
set(hObject, 'String', num2str(Parameters.power_e_load));
assignin('base', 'Parameters', Parameters);
guidata(hObject, handles);
Plot_type();

% --- Executes during object creation, after setting all properties.
function PowerELoadEdit_CreateFcn(hObject, eventdata, handles)
% hObject    handle to PowerELoadEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: edit controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end

% 最大功率配置

function MaxPowerEdit_Callback(hObject, eventdata, handles)
% hObject    handle to MaxPowerEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of MaxPowerEdit as text
%        str2double(get(hObject,'String')) returns contents of MaxPowerEdit as a double
global Parameters
val = str2double(get(hObject,'String'));
if (val < 0.1)
    val = 0.1;
end
Parameters.power_f_max = val;
set(hObject, 'String', num2str(Parameters.power_f_max));
assignin('base', 'Parameters', Parameters);
guidata(hObject, handles);
Plot_type();

% --- Executes during object creation, after setting all properties.
function MaxPowerEdit_CreateFcn(hObject, eventdata, handles)
% hObject    handle to MaxPowerEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: edit controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end

% 动力系统输出效率配置

function PowerEfficiencyEdit_Callback(hObject, eventdata, handles)
% hObject    handle to PowerEfficiencyEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of PowerEfficiencyEdit as text
%        str2double(get(hObject,'String')) returns contents of PowerEfficiencyEdit as a double
global Parameters
val = str2double(get(hObject,'String'));
if (val > 1)
    val = 1;
end
if (val < 0.001)
    val = 0.001;
end
Parameters.rotor_efficiency = val;
set(hObject, 'String', num2str(Parameters.rotor_efficiency));
assignin('base', 'Parameters', Parameters);
guidata(hObject, handles);
Plot_type();

% --- Executes during object creation, after setting all properties.
function PowerEfficiencyEdit_CreateFcn(hObject, eventdata, handles)
% hObject    handle to PowerEfficiencyEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: edit controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end


%% 模块特有参数配置

% 巡航耗油率

function sfcEdit_Callback(hObject, eventdata, handles)
% hObject    handle to sfcEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of sfcEdit as text
%        str2double(get(hObject,'String')) returns contents of sfcEdit as a double
global Parameters
val = str2double(get(hObject,'String'));
if (val > 1)
    val = 1;
end
if (val < 0.01)
    val = 0.01;
end
Parameters.sfc = val;
set(hObject, 'String', num2str(Parameters.sfc));
assignin('base', 'Parameters', Parameters);
guidata(hObject, handles);
Plot_type();

% --- Executes during object creation, after setting all properties.
function sfcEdit_CreateFcn(hObject, eventdata, handles)
% hObject    handle to sfcEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: edit controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end

% 大车耗油率

function sfcTOEdit_Callback(hObject, eventdata, handles)
% hObject    handle to sfcTOEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of sfcTOEdit as text
%        str2double(get(hObject,'String')) returns contents of sfcTOEdit as a double
global Parameters
val = str2double(get(hObject,'String'));
if (val > 1)
    val = 1;
end
if (val < 0.01)
    val = 0.01;
end
Parameters.sfcTO = val;
set(hObject, 'String', num2str(Parameters.sfcTO));
assignin('base', 'Parameters', Parameters);
guidata(hObject, handles);
Plot_type();

% --- Executes during object creation, after setting all properties.
function sfcTOEdit_CreateFcn(hObject, eventdata, handles)
% hObject    handle to sfcTOEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: edit controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end

% 可用燃油率

function CfEdit_Callback(hObject, eventdata, handles)
% hObject    handle to CfEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of CfEdit as text
%        str2double(get(hObject,'String')) returns contents of CfEdit as a double
global Parameters
val = str2double(get(hObject,'String'));
if (val > 1)
    val = 1;
end
if (val < 0.05)
    val = 0.05;
end
Parameters.Cf = val;
set(hObject, 'String', num2str(Parameters.Cf));
assignin('base', 'Parameters', Parameters);
guidata(hObject, handles);
Plot_type();

% --- Executes during object creation, after setting all properties.
function CfEdit_CreateFcn(hObject, eventdata, handles)
% hObject    handle to CfEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: edit controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end

% 燃油重量

function fuelEdit_Callback(hObject, eventdata, handles)
% hObject    handle to fuelEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of fuelEdit as text
%        str2double(get(hObject,'String')) returns contents of fuelEdit as a double
global Parameters
val = str2double(get(hObject,'String'));
if (val < 0)
    val = 0;
end
Parameters.fuel = val;
set(hObject, 'String', num2str(Parameters.fuel));
assignin('base', 'Parameters', Parameters);
guidata(hObject, handles);
Plot_type();

% --- Executes during object creation, after setting all properties.
function fuelEdit_CreateFcn(hObject, eventdata, handles)
% hObject    handle to fuelEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: edit controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end

%% 任务参数配置

% 指定爬升下滑率

function VvEdit_Callback(hObject, eventdata, handles)
% hObject    handle to VvEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of VvEdit as text
%        str2double(get(hObject,'String')) returns contents of VvEdit as a double
val = str2double(get(hObject,'String'));
if (val < 0)
    val = 0;
end
handles.Vv = val;
set(hObject, 'String', num2str(handles.Vv));
guidata(hObject, handles);
Plot_type();


% --- Executes during object creation, after setting all properties.
function VvEdit_CreateFcn(hObject, eventdata, handles)
% hObject    handle to VvEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: edit controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end

% 起飞高度

function H0Edit_Callback(hObject, eventdata, handles)
% hObject    handle to H0Edit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of H0Edit as text
%        str2double(get(hObject,'String')) returns contents of H0Edit as a double
val = str2double(get(hObject,'String'));
if (val < 0)
    val = 0;
end
handles.H0 = val;
set(hObject, 'String', num2str(handles.H0));
guidata(hObject, handles);
Plot_type();

% --- Executes during object creation, after setting all properties.
function H0Edit_CreateFcn(hObject, eventdata, handles)
% hObject    handle to H0Edit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: edit controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end

% 巡航高度

function CruiseHEdit_Callback(hObject, eventdata, handles)
% hObject    handle to CruiseHEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of CruiseHEdit as text
%        str2double(get(hObject,'String')) returns contents of CruiseHEdit as a double
val = str2double(get(hObject,'String'));
if (val < 0)
    val = 0;
end
handles.CruiseH = val;
set(hObject, 'String', num2str(handles.CruiseH));
guidata(hObject, handles);
Plot_type();

% --- Executes during object creation, after setting all properties.
function CruiseHEdit_CreateFcn(hObject, eventdata, handles)
% hObject    handle to CruiseHEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: edit controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end

% 巡航速度, EAS(当量空速）, m/s

function CruiseVEdit_Callback(hObject, eventdata, handles)
% hObject    handle to CruiseVEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of CruiseVEdit as text
%        str2double(get(hObject,'String')) returns contents of CruiseVEdit as a double
val = str2double(get(hObject,'String'));
if (val < 0)
    val = 0;
end
handles.CruiseV = val;
set(hObject, 'String', num2str(handles.CruiseV));
guidata(hObject, handles);
Plot_type();

% --- Executes during object creation, after setting all properties.
function CruiseVEdit_CreateFcn(hObject, eventdata, handles)
% hObject    handle to CruiseVEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: edit controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end



%% 图像回调

% --- Executes on mouse press over axes background.
function MainAxes_ButtonDownFcn(hObject, eventdata, handles)
% hObject    handle to MainAxes (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)
switch handles.PlotMode
    case '1'
        title_text = '定高定速巡航';
    case '2'
        title_text = '定高定攻角巡航';
    case '3'
        title_text = '定速定攻角巡航';
end
f = figure('Name','续航性能','Position',[1920*0.25 1080*0.25 1920*0.5 1080*0.6]);
ax = copyobj(hObject, f);
ax.Units = 'normalized';
ax.Position = [0.1300 0.1100 0.7750 0.8150];
ax.Title.String = title_text;
ax.FontSize = 16;
grid minor


%% 函数

%% 清除图像


% 清除爬升率爬升角图像
function ClaMainAxes()
handles = guidata(gcf);
axes(handles.MainAxes);
cla;
legend off
xlabel('航程(km)');
ylabel('海拔高度(m)');


%% 画图判断

% 爬升类型判断&画图
function Plot_type()

global Parameters
handles = guidata(gcf);

% 参数赋值
W0 = Parameters.m;                         % 飞机重量
Wfuel = Parameters.fuel;                  % 燃油重量

S = Parameters.SRef;                      % 机翼参考面积

Pmax0 = Parameters.power_f_max;           % 发动机最大功率
eta = Parameters.rotor_efficiency;      % 螺旋桨效率
Pelec = Parameters.power_e_load/1000;     % 发电效率

Vv = handles.Vv;                       % 指定爬升下滑率
H0 = handles.H0;                       % 起飞高度, m
H = handles.CruiseH;                   % 巡航高度, m
EAS = handles.CruiseV;                 % 巡航速度, EAS(当量空速）, m/s
sfc = Parameters.sfc;                     % 巡航耗油率
sfcTO = Parameters.sfcTO;                 % 大车耗油率
C_f = Parameters.Cf;                      % 死油率


% 清空坐标区
ClaMainAxes();

switch handles.PlotMode
    case '1'
        [profile,P0,P9] = cruiseVH(H0,H,EAS,Vv,S,Pmax0,Pelec,sfc,sfcTO,eta,W0,Wfuel,C_f);
    case '2'
        [profile,TAS,P0,P9] = cruiseCLH(H0,H,EAS,Vv,S,Pmax0,Pelec,sfc,sfcTO,eta,W0,Wfuel,C_f);
    case '3'
        [profile,V,P0,P9] = cruiseVCL(H0,H,EAS,Vv,S,Pmax0,Pelec,sfc,sfcTO,eta,W0,Wfuel,C_f);
end

% 存储参数
handles.profile = profile;    % 每段任务起始坐标（航程，海拔）及航时
handles.P0 = P0;              % 满油巡航轴功率
handles.P9 = P9;              % 空油巡航轴功率

ax = handles.MainAxes;
axes(ax);

[col,~] = size(profile);

for i = 1:(col - 1)
    plot(profile(i:(i+1), 1), profile(i:(i+1), 2),'LineWidth',1.5);
    text(profile(i+1, 1), profile(i+1, 2) + 150, [num2str(profile(i+1, 3),2),'h'],'FontSize', 14);
end

text(profile(col, 1), profile(1, 2) - 200, num2str(profile(col, 1),6),'FontSize', 14, 'HorizontalAlignment', 'center');

ax.YLim = [min(profile(:,2)), max(profile(:,2)) + 1000];

set(handles.P0ShowEdit, 'String', num2str(handles.P0,6));
set(handles.P9ShowEdit, 'String', num2str(handles.P9,6));

guidata(gcf, handles);

%% 结果显示

% 满油巡航轴功率结果显示

function P0ShowEdit_Callback(hObject, eventdata, handles)
% hObject    handle to P0ShowEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of P0ShowEdit as text
%        str2double(get(hObject,'String')) returns contents of P0ShowEdit as a double
set(hObject, 'String', num2str(handles.P0,6));

% --- Executes during object creation, after setting all properties.
function P0ShowEdit_CreateFcn(hObject, eventdata, handles)
% hObject    handle to P0ShowEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: edit controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end

% 空油巡航轴功率结果显示

function P9ShowEdit_Callback(hObject, eventdata, handles)
% hObject    handle to P9ShowEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of P9ShowEdit as text
%        str2double(get(hObject,'String')) returns contents of P9ShowEdit as a double
set(hObject, 'String', num2str(handles.P9,6));

% --- Executes during object creation, after setting all properties.
function P9ShowEdit_CreateFcn(hObject, eventdata, handles)
% hObject    handle to P9ShowEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: edit controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end

%% 点击时刷新

% --- Executes on button press in FreshPushBttn.
function FreshPushBttn_Callback(hObject, eventdata, handles)
% hObject    handle to FreshPushBttn (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)
global Parameters

set ( handles.mEdit, 'String', num2str(Parameters.m) );
set ( handles.PowerELoadEdit, 'String', num2str(Parameters.power_e_load) );
set ( handles.MaxPowerEdit, 'String', num2str(Parameters.power_f_max) );
set ( handles.PowerEfficiencyEdit, 'String', num2str(Parameters.rotor_efficiency) );

set ( handles.fuelEdit, 'String', num2str(Parameters.fuel) );
set ( handles.sfcEdit, 'String', num2str(Parameters.sfc,4) );
set ( handles.sfcTOEdit, 'String', num2str(Parameters.sfcTO,4) );
set ( handles.CfEdit, 'String', num2str(Parameters.Cf) );

set ( handles.VvEdit, 'String', num2str(handles.Vv) );
set ( handles.H0Edit, 'String', num2str(handles.H0) );
set ( handles.CruiseHEdit, 'String', num2str(handles.CruiseH) );
set ( handles.CruiseVEdit, 'String', num2str(handles.CruiseV) );

Plot_type();
