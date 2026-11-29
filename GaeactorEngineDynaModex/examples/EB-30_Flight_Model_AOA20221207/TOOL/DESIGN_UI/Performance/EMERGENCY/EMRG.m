function varargout = EMRG(varargin)
% EMRG MATLAB code for EMRG.fig
%      EMRG, by itself, creates a new EMRG or raises the existing
%      singleton*.
%
%      H = EMRG returns the handle to a new EMRG or the handle to
%      the existing singleton*.
%
%      EMRG('CALLBACK',hObject,eventData,handles,...) calls the local
%      function named CALLBACK in EMRG.M with the given input arguments.
%
%      EMRG('Property','Value',...) creates a new EMRG or raises the
%      existing singleton*.  Starting from the left, property value pairs are
%      applied to the GUI before EMRG_OpeningFcn gets called.  An
%      unrecognized property name or invalid value makes property application
%      stop.  All inputs are passed to EMRG_OpeningFcn via varargin.
%
%      *See GUI Options on GUIDE's Tools menu.  Choose "GUI allows only one
%      instance to run (singleton)".
%
% See also: GUIDE, GUIDATA, GUIHANDLES

% Edit the above text to modify the response to help EMRG

% Last Modified by GUIDE v2.5 06-Sep-2021 16:33:47

% Begin initialization code - DO NOT EDIT
gui_Singleton = 1;
gui_State = struct('gui_Name',       mfilename, ...
                   'gui_Singleton',  gui_Singleton, ...
                   'gui_OpeningFcn', @EMRG_OpeningFcn, ...
                   'gui_OutputFcn',  @EMRG_OutputFcn, ...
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
% 修改日期：2021/09/06

% --- Executes just before EMRG is made visible.
function EMRG_OpeningFcn(hObject, eventdata, handles, varargin)
% This function has no output args, see OutputFcn.
% hObject    handle to figure
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)
% varargin   command line arguments to EMRG (see VARARGIN)

%% 全局变量申明

% 加载性能计算所需变量
global Parameters

%% 性能计算所需参数初始化


% 飞机基本参数加载

handles.g = 9.8;

handles.height = 5000;          % 飞行高度

%飞行海拔高度取值范围
handles.H_min = 0;            
handles.H_max = 5000;
handles.dH = 1000;
handles.H = handles.H_min: handles.dH :handles.H_max;

% 本模块特有参数

handles.H0 = 5000;   % 迫降高度
handles.V0 = 28;     % 迫降速度

% Choose default command line output for EMRG
handles.output = hObject;

% Update handles structure
guidata(hObject, handles);

% UIWAIT makes EMRG wait for user response (see UIRESUME)
% uiwait(handles.figure1);

% 初始化显示

set ( handles.mEdit, 'String', num2str(Parameters.m) );


set ( handles.H0GlideEdit, 'String', num2str(handles.H0) );
set ( handles.V0GlideEdit, 'String', num2str(handles.V0) );

Plot_type();

% --- Outputs from this function are returned to the command line.
function varargout = EMRG_OutputFcn(hObject, eventdata, handles) 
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
xlabel('滑翔时间(h)');
ylabel('海拔高度(m)');
grid on
grid minor

handles.PlotMode = '1';
handles.Vtype = 1;
guidata(hObject, handles);

% --- Executes during object creation, after setting all properties.
function SecondaryAxes_CreateFcn(hObject, eventdata, handles)
% hObject    handle to SecondaryAxes (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: place code in OpeningFcn to populate SecondaryAxes
xlabel('滑翔距离(km)');
ylabel('海拔高度(m)');
grid on
grid minor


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
guidata(hObject, handles);
assignin('base', 'Parameters', Parameters);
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


%% 模块特有参数配置

% 迫降高度设置

function H0GlideEdit_Callback(hObject, eventdata, handles)
% hObject    handle to H0GlideEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of H0GlideEdit as text
%        str2double(get(hObject,'String')) returns contents of H0GlideEdit as a double
val = round(str2double(get(hObject,'String'))/handles.dH) * handles.dH;
if (val < 100)
    val = 100;
end
handles.H_max = val;
handles.H = handles.H_min : handles.dH : handles.H_max;
handles.height = val;
set(hObject, 'String', num2str(val));
guidata(hObject, handles);
Plot_type();

% --- Executes during object creation, after setting all properties.
function H0GlideEdit_CreateFcn(hObject, eventdata, handles)
% hObject    handle to H0GlideEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: edit controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end

% 迫降速度（当量空速）设置

function V0GlideEdit_Callback(hObject, eventdata, handles)
% hObject    handle to V0GlideEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of V0GlideEdit as text
%        str2double(get(hObject,'String')) returns contents of V0GlideEdit as a double
val = str2double(get(hObject,'String'));
if (val < 1)
    val = 1;
end
handles.V0 = val;
set(hObject, 'String', num2str(handles.V0));
guidata(hObject, handles);
Plot_type();

% --- Executes during object creation, after setting all properties.
function V0GlideEdit_CreateFcn(hObject, eventdata, handles)
% hObject    handle to V0GlideEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: edit controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end

%% 图像参数配置


% 高度分辨率切换

% --- Executes on button press in dHPushBttn.
function dHPushBttn_Callback(hObject, eventdata, handles)
% hObject    handle to dHPushBttn (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)
str = get(hObject,'String');

switch str
    case '1000'
        set(hObject, 'String', '500');
    case '500'
        set(hObject, 'String', '100');
    case '100'
        set(hObject, 'String', '1000');
end

handles.dH = str2double(get(hObject,'String'));
handles.H = handles.H_min : handles.dH : handles.H_max;

guidata(hObject, handles);
Plot_type();

% 模式选择按键

% --- Executes on button press in HSwitchPushBttn.
function HSwitchPushBttn_Callback(hObject, eventdata, handles)
% hObject    handle to HSwitchPushBttn (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)
if ( handles.PlotMode == '1' )
    handles.PlotMode = '2';
    set( hObject, 'String', '单线条');
else
    handles.PlotMode = '1';
    set( hObject, 'String', '多线条');
end
guidata(hObject, handles);

Plot_type();

%% 图像回调

% --- Executes on mouse press over axes background.
function MainAxes_ButtonDownFcn(hObject, eventdata, handles)
% hObject    handle to MainAxes (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

f = figure('Name','滑翔时间图像','Position',[1920*0.25 1080*0.25 1920*0.5 1080*0.6]);
ax = copyobj(hObject, f);
ax.Units = 'normalized';
ax.Position = [0.1300 0.1100 0.7750 0.8150];
ax.Title.String = '滑翔时间';
ax.FontSize = 16;
grid minor
legend('show')


% --- Executes on mouse press over axes background.
function SecondaryAxes_ButtonDownFcn(hObject, eventdata, handles)
% hObject    handle to SecondaryAxes (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

f = figure('Name','滑翔距离图像','Position',[1920*0.25 1080*0.25 1920*0.5 1080*0.6]);
ax = copyobj(hObject, f);
ax.Units = 'normalized';
ax.Position = [0.1300 0.1100 0.7750 0.8150];
ax.Title.String = '滑翔距离';
ax.FontSize = 16;
grid minor
legend('show')


%% 函数


%% 滑翔时间距离计算


% 对称爬升

function GlideDT()

global Parameters
handles = guidata(gcf);

% 参数赋值
W = Parameters.m;    % 质量
S = Parameters.SRef;   % 机翼参考面积

EAS = handles.V0;    % 当量空速

switch handles.PlotMode
    case '1'  % 多高度绘图
        legendstr = []; % 存储图例字符
        H_range = handles.H;
        n = length(H_range);
        
        for i = 1 : n
            [time,Distance,height] = GlideDistTime(H_range(i),EAS,W,S);

            strtemp = strcat('H = ' , num2str(H_range(i))); % 图例字符添加
            legendstr = char(legendstr , strtemp);

            plot(handles.MainAxes, time, height,'linewidth', 1.2);
            plot(handles.SecondaryAxes, Distance, height,'linewidth', 1.2);

        end
        % 添加图表元素
        axes(handles.MainAxes);
        xlabel('滑翔时间(h)');
        ylabel('海拔高度(m)');
        legend(legendstr(2:end,:), 'Location', 'northeast');
        
        axes(handles.SecondaryAxes);
        xlabel('滑翔距离(km)');
        ylabel('海拔高度(m)');
        legend(legendstr(2:end,:), 'Location', 'northeast');
   
    case '2'  % 指定高度绘图
        h = handles.height; % 指定高度
        
        [time,Distance,height] = GlideDistTime(h,EAS,W,S);

        plot(handles.MainAxes, time, height,'linewidth', 1.2);
        plot(handles.SecondaryAxes, Distance, height,'linewidth', 1.2);
    
        % 添加图表元素
        axes(handles.MainAxes);
        xlabel('滑翔时间(h)');
        ylabel('海拔高度(m)');
        legend(strcat('H = ', num2str(h)));
        
        axes(handles.SecondaryAxes);
        xlabel('滑翔距离(km)');
        ylabel('海拔高度(m)');
        legend(strcat('H = ', num2str(h)), 'Location', 'northeast');
end
guidata(gcf, handles);



%% 清除图像


% 清除爬升率爬升角图像
function ClaMainAxes()
handles = guidata(gcf);
axes(handles.MainAxes);
cla;
legend off
xlabel('滑翔时间(h)');
ylabel('海拔高度(m)');

function ClaSecondaryAxes()
handles = guidata(gcf);
axes(handles.SecondaryAxes);
cla;
legend off
xlabel('滑翔距离(km)');
ylabel('海拔高度(m)');


%% 画图判断

% 爬升类型判断&画图

function Plot_type()

% global parameters
% handles = guidata(gcf);

% 清空坐标区
ClaMainAxes();
ClaSecondaryAxes();

% 计算下滑时间和距离
GlideDT();



%% 点击即刷新

% --- Executes on button press in FreshPushBttn.
function FreshPushBttn_Callback(hObject, eventdata, handles)
% hObject    handle to FreshPushBttn (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)
global Parameters

set ( handles.mEdit, 'String', num2str(Parameters.m) );

set ( handles.H0GlideEdit, 'String', num2str(handles.H0) );
set ( handles.V0GlideEdit, 'String', num2str(handles.V0) );

Plot_type();
