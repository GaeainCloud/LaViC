function varargout = Maneuverability(varargin)
% Maneuverability MATLAB code for Maneuverability.fig
%      Maneuverability, by itself, creates a new Maneuverability or raises the existing
%      singleton*.
%
%      H = Maneuverability returns the handle to a new Maneuverability or the handle to
%      the existing singleton*.
%
%      Maneuverability('CALLBACK',hObject,eventData,handles,...) calls the local
%      function named CALLBACK in Maneuverability.M with the given input arguments.
%
%      Maneuverability('Property','Value',...) creates a new Maneuverability or raises the
%      existing singleton*.  Starting from the left, property value pairs are
%      applied to the GUI before Maneuverability_OpeningFcn gets called.  An
%      unrecognized property name or invalid value makes property application
%      stop.  All inputs are passed to Maneuverability_OpeningFcn via varargin.
%
%      *See GUI Options on GUIDE's Tools menu.  Choose "GUI allows only one
%      instance to run (singleton)".
%
% See also: GUIDE, GUIDATA, GUIHANDLES

% Edit the above text to modify the response to help Maneuverability

% Last Modified by GUIDE v2.5 06-Sep-2021 18:29:22

% Begin initialization code - DO NOT EDIT
gui_Singleton = 1;
gui_State = struct('gui_Name',       mfilename, ...
                   'gui_Singleton',  gui_Singleton, ...
                   'gui_OpeningFcn', @Maneuverability_OpeningFcn, ...
                   'gui_OutputFcn',  @Maneuverability_OutputFcn, ...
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

% --- Executes just before Maneuverability is made visible.
function Maneuverability_OpeningFcn(hObject, eventdata, handles, varargin)
% This function has no output args, see OutputFcn.
% hObject    handle to figure
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)
% varargin   command line arguments to Maneuverability (see VARARGIN)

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

handles.phi_max = 30;   % 滚转角限制

% Choose default command line output for Maneuverability
handles.output = hObject;

% Update handles structure
guidata(hObject, handles);

% UIWAIT makes Maneuverability wait for user response (see UIRESUME)
% uiwait(handles.figure1);

% 初始化显示

set ( handles.mEdit, 'String', num2str(Parameters.m) );
set ( handles.PowerELoadEdit, 'String', num2str(Parameters.power_e_load) );
set ( handles.MaxPowerEdit, 'String', num2str(Parameters.power_f_max) );
set ( handles.PowerEfficiencyEdit, 'String', num2str(Parameters.rotor_efficiency) );

set ( handles.HeightMinEdit, 'String', num2str(handles.H_min) );
set ( handles.dHPushBttn, 'String', num2str(handles.dH) );
set ( handles.HeightMaxEdit, 'String', num2str(handles.H_max) );

set ( handles.heightEdit, 'String', num2str(handles.height) );
set ( handles.HeightRangeRadioBttn, 'Value', 1 );

set ( handles.PhiMaxEdit, 'String', num2str(handles.phi_max) );


AlphaKmax();
Plot_type();

% --- Outputs from this function are returned to the command line.
function varargout = Maneuverability_OutputFcn(hObject, eventdata, handles) 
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
xlabel('真空速(m/s)');
ylabel('最大爬升率(m/s)');
% title('爬升率图像')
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
xlabel('真空速(m/s)');
ylabel('最大下滑率(m/s)');
grid on
grid minor

% --- Executes during object creation, after setting all properties.
function ThirdAxes_CreateFcn(hObject, eventdata, handles)
% hObject    handle to ThirdAxes (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: place code in OpeningFcn to populate ThirdAxes
xlabel('当量空速(m/s)');
ylabel('盘旋半径(m)');
grid on
grid minor

% --- Executes during object creation, after setting all properties.
function KeyParamAxes_CreateFcn(hObject, eventdata, handles)
% hObject    handle to KeyParamAxes (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: place code in OpeningFcn to populate KeyParamAxes

xlabel('攻角/°');
ylabel('升阻比K');
grid on
grid minor

% --- Executes during object creation, after setting all properties.
function RightTopAxes_CreateFcn(hObject, eventdata, handles)
% hObject    handle to RightTopAxes (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: place code in OpeningFcn to populate RightTopAxes
xlabel('真空速(m/s)');
ylabel('海拔高度(m)');
grid on
grid minor
%% 模式选择按键

% --- Executes on button press in HeightRangeRadioBttn.
function HeightRangeRadioBttn_Callback(hObject, eventdata, handles)
% hObject    handle to HeightRangeRadioBttn (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hint: get(hObject,'Value') returns toggle state of HeightRangeRadioBttn
set(hObject, 'Value', 1);
set(handles.AssignedHeightRadioBttn, 'Value', 0);
handles.PlotMode = '1';
guidata(hObject, handles);
Plot_type();

% --- Executes on button press in AssignedHeightRadioBttn.
function AssignedHeightRadioBttn_Callback(hObject, eventdata, handles)
% hObject    handle to AssignedHeightRadioBttn (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hint: get(hObject,'Value') returns toggle state of AssignedHeightRadioBttn
set(hObject, 'Value', 1);
set(handles.HeightRangeRadioBttn, 'Value', 0);
handles.PlotMode = '2';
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
if ( isnan( val ) )
    set(hObject, 'String', num2str(Parameters.m));
    return
end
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

% 机载设备能耗

function PowerELoadEdit_Callback(hObject, eventdata, handles)
% hObject    handle to PowerELoadEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of PowerELoadEdit as text
%        str2double(get(hObject,'String')) returns contents of PowerELoadEdit as a double
global Parameters
val = str2double(get(hObject,'String'));
if ( isnan( val ) )
    set(hObject, 'String', num2str(Parameters.power_e_load));
    return
end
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
if ( isnan( val ) )
    set(hObject, 'String', num2str(Parameters.power_f_max));
    return
end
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
if ( isnan( val ) )
    set(hObject, 'String', num2str(Parameters.rotor_efficiency));
    return
end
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

% 滚转角限制

function PhiMaxEdit_Callback(hObject, eventdata, handles)
% hObject    handle to PhiMaxEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of PhiMaxEdit as text
%        str2double(get(hObject,'String')) returns contents of PhiMaxEdit as a double
val = str2double(get(hObject,'String'));
if (val < 0.1)
    val = 0.1;
end
handles.phi_max = val;
set(hObject, 'String', num2str(handles.phi_max));
guidata(hObject, handles);
ClaThirdAxes();
Hlim();
Hover();

% --- Executes during object creation, after setting all properties.
function PhiMaxEdit_CreateFcn(hObject, eventdata, handles)
% hObject    handle to PhiMaxEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: edit controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end
 

%% 图像参数配置


% 高度范围配置

function HeightMinEdit_Callback(hObject, eventdata, handles)
% hObject    handle to HeightMinEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of HeightMinEdit as text
%        str2double(get(hObject,'String')) returns contents of HeightMinEdit as a double
H_min = round(str2double(get(hObject,'String'))/handles.dH) * handles.dH;
if ( H_min > handles.H_max )
    H_min = handles.H_max - 100;
end
if ( H_min < 0 )
    H_min = 0;
end
handles.H_min = H_min;
handles.H = handles.H_min : handles.dH : handles.H_max;
set(hObject, 'String', num2str(handles.H_min));

Max = get(handles.HeightMinSlider, 'Max');

if ( H_min > Max )
    set(handles.HeightMinSlider, 'Max', H_min );
end

set(handles.HeightMaxSlider, 'Value', handles.H_max );
guidata(hObject, handles);
HeightRangeRadioBttn_Callback(handles.HeightRangeRadioBttn, eventdata, handles);

% --- Executes during object creation, after setting all properties.
function HeightMinEdit_CreateFcn(hObject, eventdata, handles)
% hObject    handle to HeightMinEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: edit controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end

% 最小高度滑块

% --- Executes on slider movement.
function HeightMinSlider_Callback(hObject, eventdata, handles)
% hObject    handle to HeightMinSlider (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'Value') returns position of slider
%        get(hObject,'Min') and get(hObject,'Max') to determine range of slider

set(hObject, 'Value', round(get(hObject, 'Value')/handles.dH)*handles.dH);
handles.H_min = get(hObject, 'Value');
set(handles.HeightMinEdit, 'String', num2str(handles.H_min));
guidata(hObject, handles);
HeightRangeRadioBttn_Callback(handles.HeightRangeRadioBttn, eventdata, handles);


% --- Executes during object creation, after setting all properties.
function HeightMinSlider_CreateFcn(hObject, eventdata, handles)
% hObject    handle to HeightMinSlider (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: slider controls usually have a light gray background.
if isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor',[.9 .9 .9]);    
end

set( hObject, 'Min' , 0 );
set( hObject, 'Max' , 6000 );
step = 1000/(6000 - 0);
set( hObject, 'SliderStep' , [step,5*step] );
set( hObject, 'Value', 1000 );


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

step = handles.dH / ( get(handles.HeightMinSlider, 'Max') - get(handles.HeightMinSlider, 'Min'));
set(handles.HeightMinSlider, 'SliderStep', [step, 5*step] );

step = handles.dH / ( get(handles.HeightMaxSlider, 'Max') - get(handles.HeightMaxSlider, 'Min'));
set(handles.HeightMaxSlider, 'SliderStep', [step, 5*step] );

guidata(hObject, handles);
HeightRangeRadioBttn_Callback(handles.HeightRangeRadioBttn, eventdata, handles);


function HeightMaxEdit_Callback(hObject, eventdata, handles)
% hObject    handle to HeightMaxEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of HeightMaxEdit as text
%        str2double(get(hObject,'String')) returns contents of HeightMaxEdit as a double
H_max = round(str2double(get(hObject,'String'))/handles.dH) * handles.dH;
if ( H_max < handles.H_min )
    H_max = handles.H_min + 100;
end
if ( H_max < 100 )
    H_max = 100;
end
handles.H_max = H_max;
handles.H = handles.H_min : handles.dH : handles.H_max;
set(hObject, 'String', num2str(handles.H_max));

Max = get(handles.HeightMaxSlider, 'Max');

if ( H_max > Max )
    set(handles.HeightMaxSlider, 'Max', H_max );
end

set(handles.HeightMaxSlider, 'Value', handles.H_max );
guidata(hObject, handles);
HeightRangeRadioBttn_Callback(handles.HeightRangeRadioBttn, eventdata, handles);

% --- Executes during object creation, after setting all properties.
function HeightMaxEdit_CreateFcn(hObject, eventdata, handles)
% hObject    handle to HeightMaxEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: edit controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end

% 最大高度滑块

% --- Executes on slider movement.
function HeightMaxSlider_Callback(hObject, eventdata, handles)
% hObject    handle to HeightMaxSlider (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'Value') returns position of slider
%        get(hObject,'Min') and get(hObject,'Max') to determine range of slider

set(hObject, 'Value', round(get(hObject, 'Value')/handles.dH)*handles.dH);
handles.H_max = get(hObject, 'Value');
set(handles.HeightMaxEdit, 'String', handles.H_max);
guidata(hObject, handles);
HeightRangeRadioBttn_Callback(handles.HeightRangeRadioBttn, eventdata, handles);

% --- Executes during object creation, after setting all properties.
function HeightMaxSlider_CreateFcn(hObject, eventdata, handles)
% hObject    handle to HeightMaxSlider (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: slider controls usually have a light gray background.
if isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor',[.9 .9 .9]);   
end

set( hObject, 'Min' , 1000 );
set( hObject, 'Max' , 10000 );
step = 1000/(10000 - 1000);
set( hObject, 'SliderStep' , [step,5*step] );
set( hObject, 'Value', 7000 );

% 指定高度配置

function heightEdit_Callback(hObject, eventdata, handles)
% hObject    handle to heightEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of heightEdit as text
%        str2double(get(hObject,'String')) returns contents of heightEdit as a double
h = round(str2double(get(hObject,'String'))/handles.dH) * handles.dH;
Max = get(handles.AssignedHeightSlider, 'Max');
Min = get(handles.AssignedHeightSlider, 'Min');
if ( h > Max )
    h = Max;
elseif ( h < Min )
    h = Min;
end
handles.height = h;
set(hObject, 'String', num2str(handles.height));
set(handles.AssignedHeightSlider, 'Value', handles.height );
guidata(hObject, handles);
AssignedHeightRadioBttn_Callback(handles.AssignedHeightRadioBttn, eventdata, handles);

% --- Executes during object creation, after setting all properties.
function heightEdit_CreateFcn(hObject, eventdata, handles)
% hObject    handle to heightEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: edit controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end

% 指定高度滑块

% --- Executes on slider movement.
function AssignedHeightSlider_Callback(hObject, eventdata, handles)
% hObject    handle to AssignedHeightSlider (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'Value') returns position of slider
%        get(hObject,'Min') and get(hObject,'Max') to determine range of slider
set(hObject, 'Value', round(get(hObject, 'Value')/handles.dH)*handles.dH);
handles.height = get(hObject, 'Value');
set(handles.heightEdit, 'String', handles.height);
guidata(hObject, handles);
AssignedHeightRadioBttn_Callback(handles.AssignedHeightRadioBttn, eventdata, handles);


% --- Executes during object creation, after setting all properties.
function AssignedHeightSlider_CreateFcn(hObject, eventdata, handles)
% hObject    handle to AssignedHeightSlider (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: slider controls usually have a light gray background.
if isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor',[.9 .9 .9]);
end

set( hObject, 'Min' , 1000 );
set( hObject, 'Max' , 7000 );
step = 1000/6000;
set( hObject, 'SliderStep' , [step,5*step] );
set( hObject, 'Value', 1000 );


%% 图像回调

% --- Executes on mouse press over axes background.
function MainAxes_ButtonDownFcn(hObject, eventdata, handles)
% hObject    handle to MainAxes (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

f = figure('Name','爬升率图像','Position',[1920*0.25 1080*0.25 1920*0.5 1080*0.6]);
ax = copyobj(hObject, f);
ax.Units = 'normalized';
ax.Position = [0.1300 0.1100 0.7750 0.8150];
ax.Title.String = '对称爬升';
ax.FontSize = 16;
grid minor
legend('show')


% --- Executes on mouse press over axes background.
function SecondaryAxes_ButtonDownFcn(hObject, eventdata, handles)
% hObject    handle to SecondaryAxes (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

f = figure('Name','下滑率图像','Position',[1920*0.25 1080*0.25 1920*0.5 1080*0.6]);
ax = copyobj(hObject, f);
ax.Units = 'normalized';
ax.Position = [0.1300 0.1100 0.7750 0.8150];
ax.Title.String = '对称下滑';
ax.FontSize = 16;
grid minor
legend('show')


% --- Executes on mouse press over axes background.
function ThirdAxes_ButtonDownFcn(hObject, eventdata, handles)
% hObject    handle to ThirdAxes (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)
f = figure('Name','盘旋飞行图像','Position',[1920*0.25 1080*0.25 1920*0.5 1080*0.6]);
ax = copyobj(hObject, f);
ax.Units = 'normalized';
ax.Position = [0.1300 0.1100 0.7750 0.8150];
ax.Title.String = '盘旋飞行';
ax.FontSize = 16;
grid minor
legend('show')


% --- Executes on mouse press over axes background.
function RightTopAxes_ButtonDownFcn(hObject, eventdata, handles)
% hObject    handle to RightTopAxes (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

f = figure('Name','飞行包线','Position',[1920*0.25 1080*0.25 1920*0.5 1080*0.6]);
ax = copyobj(hObject, f);
ax.Units = 'normalized';
ax.Position = [0.1300 0.1100 0.7750 0.8150];
ax.Title.String = '飞行包线';
ax.FontSize = 16;
grid minor


% --- Executes on mouse press over axes background.
function KeyParamAxes_ButtonDownFcn(hObject, eventdata, handles)
% hObject    handle to KeyParamAxes (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

f = figure('Name','参数查看','Position',[1920*0.25 1080*0.25 1920*0.5 1080*0.6]);
ax = copyobj(hObject, f);
ax.Units = 'normalized';
ax.Position = [0.1300 0.1100 0.7750 0.8150];
ax.Title.String = '';
ax.FontSize = 16;
grid minor
%% 函数

%% 过程关键参数计算

% 最大升阻比攻角计算

function AlphaKmax()

global Parameters
handles = guidata(gcf);

% 目标坐标区
axes(handles.KeyParamAxes); 

% 参数赋值
alphalist = Parameters.alpha;
CLlist = Parameters.CL;

% 绘制升阻比曲线
K_max = 0;       % 存储最大升阻比

n = length(alphalist);

K     = zeros(n,1);   % 升阻比数据

for i = 1:n
  
    K(i) = KCal(CLlist(i));
        
    if ( K(i) > K_max)
        K_max = K(i);
        alpha_Kmax = alphalist(i);
    end 
end

plot(alphalist, K, 'linewidth', 2);

xlabel('攻角/°');
ylabel('升阻比K');
% 关键点虚线绘制
n = 10;
plot(alpha_Kmax * ones(n+1), 0:K_max/n:K_max, 'r--');
plot(min(alphalist):(alpha_Kmax-min(alphalist))/n:alpha_Kmax, K_max * ones(n+1),'r--');

% 最大升阻比存储
handles.alpha_Kmax = alpha_Kmax;  

% xlim([min max]);
guidata(gcf, handles);


% 高程计算

function Hlim()

global Parameters
handles = guidata(gcf);

% 参数赋值
W = Parameters.m;    % 质量
S = Parameters.SRef;   % 机翼参考面积

Pmax0 = Parameters.power_f_max;           % 发动机最大功率
eta = Parameters.rotor_efficiency;         % 螺旋桨效率
Pelec = Parameters.power_e_load/1000;     % 发电效率

CL_max = Parameters.CL_max;  % 最大升力系数

dH = handles.dH;  % 高度疏密

% 计算高程
[Hlim,~,~] = Hlimit(CL_max,W,S,Pmax0,Pelec,eta,dH);

% 设定画图高度范围
Hlim = Hlim(Hlim > ( handles.H_min - 1));
Hlim = Hlim(Hlim < ( handles.H_max + 1));
handles.Hlim = Hlim;


% 调节指定高度滑块
if ( get( handles.AssignedHeightSlider, 'Value') > max(Hlim) )
    set( handles.AssignedHeightSlider, 'Value', max(Hlim))
end
if ( get( handles.AssignedHeightSlider, 'Value') < min(Hlim) )
    set( handles.AssignedHeightSlider, 'Value', min(Hlim))
end

set( handles.AssignedHeightSlider, 'Max', max(Hlim) );
set( handles.AssignedHeightSlider, 'Min', min(Hlim) );

step = handles.dH/(max(Hlim) - min(Hlim));
set( handles.AssignedHeightSlider, 'SliderStep' , [step,5*step] );

handles.height = get( handles.AssignedHeightSlider, 'Value' );
set ( handles.heightEdit, 'String', handles.height);

guidata(gcf,handles);

%% 爬升计算


% 对称爬升

function Sym_Vat()

global Parameters
handles = guidata(gcf);

% 参数赋值
W = Parameters.m;    % 质量
S = Parameters.SRef;   % 机翼参考面积

Pmax0 = Parameters.power_f_max;           % 发动机最大功率
eta = Parameters.rotor_efficiency;         % 螺旋桨效率
Pelec = Parameters.power_e_load/1000;     % 发电效率

CL_max = Parameters.CL_max;  % 最大升力系数

Hlim = handles.Hlim;

% 计算每个高度对应最小最大平飞速度
[V_min,V_max] = FlightEnvelope(Hlim,CL_max,W,S,Pmax0,Pelec,eta);

switch handles.PlotMode
    case '1'  % 多高度绘图
        legendstr = []; % 存储图例字符
        n = length(Hlim);
        
        for i = 1 : n
            
            [V_c, EAS_c, Vv_c]=Climb(Hlim,V_min,V_max,Hlim(i),S,Pmax0,Pelec,eta,W);
            [V_g, EAS_g, Vv_g]=Glide(Hlim,V_min,V_max,Hlim(i),S,W);
            strtemp = strcat('H = ' , num2str(Hlim(i))); % 图例字符添加
            legendstr = char(legendstr , strtemp);

            plot(handles.MainAxes, V_c, Vv_c,'linewidth', 1.2);
            plot(handles.SecondaryAxes, V_g, Vv_g,'linewidth', 1.2);

        end
        % 添加图表元素
        axes(handles.MainAxes);
        xlabel('真空速(m/s)');
        ylabel('最大爬升率(m/s)');
        legend(legendstr(2:end,:), 'Location', 'northeast');
        
        axes(handles.SecondaryAxes);
        xlabel('真空速(m/s)');
        ylabel('最大下滑率(m/s)');
        legend(legendstr(2:end,:), 'Location', 'northwest');
   
    case '2'  % 指定高度绘图
        h = handles.height; % 指定高度
        
        [V_c, EAS_c, Vv_c]=Climb(Hlim,V_min,V_max,h,S,Pmax0,Pelec,eta,W);
        [V_g, EAS_g, Vv_g]=Glide(Hlim,V_min,V_max,h,S,W);

        plot(handles.MainAxes, V_c, Vv_c,'linewidth', 1.2);
        plot(handles.SecondaryAxes, V_g, Vv_g,'linewidth', 1.2);
    
        % 添加图表元素
        axes(handles.MainAxes);
        xlabel('真空速(m/s)');
        ylabel('最大爬升率(m/s)');
        legend(strcat('H = ', num2str(h)));
        
        axes(handles.SecondaryAxes);
        xlabel('真空速(m/s)');
        ylabel('最大下滑率(m/s)');
        legend(strcat('H = ', num2str(h)), 'Location', 'northwest');
end
guidata(gcf, handles);

function Sym_EAS()

global Parameters
handles = guidata(gcf);

% 参数赋值
W = Parameters.m;    % 质量
S = Parameters.SRef;   % 机翼参考面积

Pmax0 = Parameters.power_f_max;           % 发动机最大功率
eta = Parameters.rotor_efficiency;         % 螺旋桨效率
Pelec = Parameters.power_e_load/1000;     % 发电效率

CL_max = Parameters.CL_max;  % 最大升力系数

Hlim = handles.Hlim;

% 计算每个高度对应最小最大平飞速度
[V_min,V_max] = FlightEnvelope(Hlim,CL_max,W,S,Pmax0,Pelec,eta);

switch handles.PlotMode
    case '1'  % 多高度绘图
        legendstr = []; % 存储图例字符
        n = length(Hlim);
        
        for i = 1 : n
            
            [V_c, EAS_c, Vv_c]=Climb(Hlim,V_min,V_max,Hlim(i),S,Pmax0,Pelec,eta,W);
            [V_g, EAS_g, Vv_g]=Glide(Hlim,V_min,V_max,Hlim(i),S,W);
            strtemp = strcat('H = ' , num2str(Hlim(i))); % 图例字符添加
            legendstr = char(legendstr , strtemp);
            
            plot(handles.MainAxes, EAS_c, Vv_c,'linewidth', 1.2);
            plot(handles.SecondaryAxes, EAS_g, Vv_g,'linewidth', 1.2);
        end
        % 添加图表元素
        axes(handles.MainAxes);
        xlabel('当量空速(m/s)');
        ylabel('最大爬升率(m/s)');
        legend(legendstr(2:end,:), 'Location', 'northeast');
        
        axes(handles.SecondaryAxes);
        xlabel('当量空速(m/s)');
        ylabel('最大下滑率(m/s)');
        legend(legendstr(2:end,:), 'Location', 'northwest');
   
    case '2'  % 指定高度绘图
        h = handles.height; % 指定高度
        
        [V_c, EAS_c, Vv_c]=Climb(Hlim,V_min,V_max,h,S,Pmax0,Pelec,eta,W);
        [V_g, EAS_g, Vv_g]=Glide(Hlim,V_min,V_max,h,S,W);

        plot(handles.MainAxes, EAS_c, Vv_c,'linewidth', 1.2);
        plot(handles.SecondaryAxes, EAS_g, Vv_g,'linewidth', 1.2);

        
        % 添加图表元素
        axes(handles.MainAxes);
        xlabel('当量空速(m/s)');
        ylabel('最大爬升率(m/s)');
        legend(strcat('H = ', num2str(h)));
        
        axes(handles.SecondaryAxes);
        xlabel('当量空速(m/s)');
        ylabel('最大下滑率(m/s)');
        legend(strcat('H = ', num2str(h)), 'Location', 'northwest');
end
guidata(gcf, handles);
%% 盘旋

function Hover()

global Parameters
handles = guidata(gcf);

% 参数赋值
W = Parameters.m;    % 质量
S = Parameters.SRef;   % 机翼参考面积

Pmax0 = Parameters.power_f_max;           % 发动机最大功率
eta = Parameters.rotor_efficiency;         % 螺旋桨效率
Pelec = Parameters.power_e_load/1000;     % 发电效率

CL_max = Parameters.CL_max;  % 最大升力系数
phi = handles.phi_max;    % 滚转角限制
Hlim = handles.Hlim;

switch handles.PlotMode
    case '1'  % 多高度绘图
        legendstr = []; % 存储图例字符
        n = length(Hlim);
        
        for i = 1 : n
            [EAS,R] = Turn(Hlim(i),CL_max,W,S,Pmax0,Pelec,eta,phi);
            
            strtemp = strcat('H = ' , num2str(Hlim(i))); % 图例字符添加
            legendstr = char(legendstr , strtemp);
            
            plot(handles.ThirdAxes, EAS, R,'linewidth', 1.2);
        end
        % 添加图表元素
        axes(handles.ThirdAxes);
        xlabel('当量空速(m/s)');
        ylabel('盘旋半径(m)');
        legend(legendstr(2:end,:), 'Location', 'southeast');
        
    case '2'  % 指定高度绘图
        h = handles.height; % 指定高度
        
        [EAS,R] = Turn(h,CL_max,W,S,Pmax0,Pelec,eta,phi);
        
        plot(handles.ThirdAxes, EAS, R,'linewidth', 1.2);
        
        % 添加图表元素
        axes(handles.ThirdAxes);
        xlabel('当量空速(m/s)');
        ylabel('盘旋半径(m)');
        legend(strcat('H = ', num2str(h)),'Location', 'southeast');       
end

guidata(gcf, handles);

%% 飞行包线

function Envelope()

global Parameters
handles = guidata(gcf);

% 参数赋值
W = Parameters.m;      % 飞机重量
S = Parameters.SRef;   % 机翼参考面积

Pmax0 = Parameters.power_f_max;           % 发动机最大功率
eta = Parameters.rotor_efficiency;         % 桨效
Pelec = Parameters.power_e_load/1000;     % 发电功率

CL_max = Parameters.CL_max;  % 最大升力系数


dH = handles.dH;


[Hlim,~,~] = Hlimit(CL_max,W,S,Pmax0,Pelec,eta,dH);

[V_min,V_max] = FlightEnvelope(Hlim,CL_max,W,S,Pmax0,Pelec,eta);

% 存储包线数据
Parameters.Hlimit = Hlim;
Parameters.V_min = V_min;
Parameters.V_max = V_max;

assignin('base', 'Parameters', Parameters);

ax = handles.RightTopAxes;  % 目标坐标区
axes(ax); 

plot(V_max(1:end), Hlim(1:end),'-','LineWidth', 1.4);
plot(V_min(1:end), Hlim(1:end),'-','LineWidth', 1.4);

plot([V_min(end),V_max(end)], [Hlim(end), Hlim(end)],'LineWidth', 1.4);

ax.YLim = [Hlim(1), Hlim(end) + 1000];

text( 0.5 * (V_min(end) + V_max(end)), Hlim(end) + 300, num2str(Hlim(end)), 'FontSize', 14, 'HorizontalAlignment', 'center');

xlabel('真空速(m/s)');
ylabel('海拔高度(m)');


guidata(gcf, handles);

%% 清除图像


% 清除爬升率爬升角图像
function ClaMainAxes()
handles = guidata(gcf);
axes(handles.MainAxes);
cla;
legend off
% title('爬升率图像')
xlabel('真空速(m/s)');
ylabel('最大爬升率(m/s)');

function ClaSecondaryAxes()
handles = guidata(gcf);
axes(handles.SecondaryAxes);
cla;
legend off
xlabel('真空速(m/s)');
ylabel('最大下滑率(m/s)');

function ClaThirdAxes()
handles = guidata(gcf);
axes(handles.ThirdAxes);
cla;
legend off
xlabel('当量空速(m/s)');
ylabel('盘旋半径(m)');

function ClaRightTopAxes()
handles = guidata(gcf);
axes(handles.RightTopAxes);
cla;
legend off
xlabel('空速(m/s)');
ylabel('海拔高度(m)');


%% 画图判断

% 爬升类型判断&画图

function Plot_type()

handles = guidata(gcf);

% 清空坐标区
ClaMainAxes();
ClaSecondaryAxes();
ClaThirdAxes();
ClaRightTopAxes()

% 先算高程
Hlim();

% 计算对称爬升率和下滑率
if( handles.Vtype )
    Sym_Vat();
else
    Sym_EAS();
end

% 包线绘制

Envelope();

% 计算盘旋半径
Hover();


%% 图像切换按钮

% --- Executes on button press in VSwitchPushBttn.
function VSwitchPushBttn_Callback(hObject, eventdata, handles)
% hObject    handle to VSwitchPushBttn (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)
if (handles.Vtype)
    handles.Vtype = 0;
    set(hObject, 'String', '表空速');
else
    handles.Vtype = 1;
    set(hObject, 'String', '真空速');
end
guidata(hObject, handles);
Plot_type();

%% 点击即刷新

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

set ( handles.HeightMinEdit, 'String', num2str(handles.H_min) );
set ( handles.dHPushBttn, 'String', num2str(handles.dH) );
set ( handles.HeightMaxEdit, 'String', num2str(handles.H_max) );

set ( handles.heightEdit, 'String', num2str(handles.height) );

set ( handles.PhiMaxEdit, 'String', num2str(handles.phi_max) );


AlphaKmax();
Plot_type();
