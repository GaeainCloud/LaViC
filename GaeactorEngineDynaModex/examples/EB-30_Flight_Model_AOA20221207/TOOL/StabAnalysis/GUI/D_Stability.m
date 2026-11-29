function varargout = D_Stability(varargin)
% D_STABILITY MATLAB code for D_Stability.fig
%      D_STABILITY, by itself, creates a new D_STABILITY or raises the existing
%      singleton*.
%
%      H = D_STABILITY returns the handle to a new D_STABILITY or the handle to
%      the existing singleton*.
%
%      D_STABILITY('CALLBACK',hObject,eventData,handles,...) calls the local
%      function named CALLBACK in D_STABILITY.M with the given input arguments.
%
%      D_STABILITY('Property','Value',...) creates a new D_STABILITY or raises the
%      existing singleton*.  Starting from the left, property value pairs are
%      applied to the GUI before D_Stability_OpeningFcn gets called.  An
%      unrecognized property name or invalid value makes property application
%      stop.  All inputs are passed to D_Stability_OpeningFcn via varargin.
%
%      *See GUI Options on GUIDE's Tools menu.  Choose "GUI allows only one
%      instance to run (singleton)".
%
% See also: GUIDE, GUIDATA, GUIHANDLES

% Edit the above text to modify the response to help D_Stability

% Last Modified by GUIDE v2.5 15-Dec-2021 18:06:31

% Begin initialization code - DO NOT EDIT
gui_Singleton = 1;
gui_State = struct('gui_Name',       mfilename, ...
    'gui_Singleton',  gui_Singleton, ...
    'gui_OpeningFcn', @D_Stability_OpeningFcn, ...
    'gui_OutputFcn',  @D_Stability_OutputFcn, ...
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


% --- Executes just before D_Stability is made visible.
function D_Stability_OpeningFcn(hObject, eventdata, handles, varargin)
% This function has no output args, see OutputFcn.
% hObject    handle to figure
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)
% varargin   command line arguments to D_Stability (see VARARGIN)

set(hObject, 'Name', '动操稳分析');  % 界面名称

handles.dH = 1000;

% 固定翼包线计算
try
    [handles.Hlim_on, handles.V_min_on, handles.V_max_on] = FixedWingEnvelope(handles.dH);
    handles.Hlim = handles.Hlim_on;
    handles.V_min = handles.V_min_on;
    handles.V_max = handles.V_max_on;
catch
    handles.Hlim = 0:handles.dH:10000;
    handles.V_min = zeros(size(handles.Hlim));
    handles.V_max = handles.V_min + 100;
end
% 初始化参数配置框
idx = find(handles.Hlim == 1000);
handles.dV = 1;
handles.V = ceil(handles.V_min(idx)) : handles.dV : floor(handles.V_max(idx));
set(handles.MinVEdit, 'String', num2str(min(handles.V)));
set(handles.MaxVEdit, 'String', num2str(max(handles.V)));
set(handles.dVEdit, 'String', num2str(handles.dV));

handles.H = 0 : handles.dH : 1000;
set(handles.MinHEdit, 'String', num2str(min(handles.H)));
set(handles.MaxHEdit, 'String', num2str(max(handles.H)));

% 显示文本配置
handles.AnlysType_info = {'动稳定性','动操纵性'};
handles.Results_info2 = {'操纵功效','操纵耦合'};
handles.ManvEffect_info = {'纵向操纵功效','横向操纵功效','航向操纵功效','油门指令操纵功效'};
handles.ManvCoupling_info = {'纵向操纵耦合','横向操纵耦合','航向操纵耦合','油门指令操纵耦合'};

handles.Results_info = {'配平结果', '动稳定性','纵向模态', '横航向模态'};
handles.Trim_info = {'配平计算误差','配平姿态指令', '配平油门指令', '配平体轴系速度', '配平姿态角', '配平升力及动力'};
handles.Stab_info = {'稳定性', '阻尼'};
handles.Pitch_info = {'纵向特征根', '短周期频率','短周期阻尼比', '长周期频率', '长周期阻尼比'};
handles.RollYaw_info = {'横航向特征根', '滚转模态时间常数','最小螺旋模态倍幅时间', '荷兰滚自振频率', '荷兰滚阻尼比','荷兰滚阻尼'};

% 初始化结果图像选择框
set(handles.AnlysTypeListBox, 'String', handles.AnlysType_info);
set(handles.AnlysTypeListBox, 'Value', 1);
handles.Type = 1; % 记录当前分析类型
set(handles.ResultsSelectBox, 'String', handles.Results_info);
set(handles.ResultsSelectBox, 'Value', 1);
set(handles.FigSelectBox, 'String', handles.Trim_info);
set(handles.FigSelectedBox, 'String',handles.Trim_info{1});

% 初始化构型与飞行吗模式
handles.FlightConfig = get(handles.FlightConfigPopup, 'Value');
handles.FlightConstraint = get(handles.FlightConstraintPopup, 'Value');

% 初始化包线限制选择框，默认选择
set(handles.EnvelopeCheckBox, 'Value', 1);
% Choose default command line output for D_Stability
handles.output = hObject;

% Update handles structure
guidata(hObject, handles);

% UIWAIT makes D_Stability wait for user response (see UIRESUME)
% uiwait(handles.figure1);


% --- Outputs from this function are returned to the command line.
function varargout = D_Stability_OutputFcn(hObject, eventdata, handles)
% varargout  cell array for returning output args (see VARARGOUT);
% hObject    handle to figure
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Get default command line output from handles structure
varargout{1} = handles.output;


%% 构型选择
% --- Executes on selection change in FlightConfigPopup.
function FlightConfigPopup_Callback(hObject, eventdata, handles)
% hObject    handle to FlightConfigPopup (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: contents = cellstr(get(hObject,'String')) returns FlightConfigPopup contents as cell array
%        contents{get(hObject,'Value')} returns selected item from FlightConfigPopup
% 1为固定翼， 2为多旋翼
handles.FlightConfig = get(hObject, 'Value');
guidata(hObject, handles);

% --- Executes during object creation, after setting all properties.
function FlightConfigPopup_CreateFcn(hObject, eventdata, handles)
% hObject    handle to FlightConfigPopup (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: popupmenu controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end

%% 飞行模式选择
% --- Executes on selection change in FlightConstraintPopup.
function FlightConstraintPopup_Callback(hObject, eventdata, handles)
% hObject    handle to FlightConstraintPopup (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: contents = cellstr(get(hObject,'String')) returns FlightConstraintPopup contents as cell array
%        contents{get(hObject,'Value')} returns selected item from FlightConstraintPopup
% 1为平飞， 其它待定
handles.FlightConstraint = get(hObject, 'Value');
guidata(hObject, handles);

% --- Executes during object creation, after setting all properties.
function FlightConstraintPopup_CreateFcn(hObject, eventdata, handles)
% hObject    handle to FlightConstraintPopup (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: popupmenu controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end


%% 配平工况点配置
function MinVEdit_Callback(hObject, eventdata, handles)
% hObject    handle to MinVEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of MinVEdit as text
%        str2double(get(hObject,'String')) returns contents of MinVEdit as a double
val = round(str2double(get(hObject, 'String')));
if ( isnan( val ) )
    set(hObject, 'String', num2str(min(handles.V)));
    return
end
idx = find(handles.Hlim == max(handles.H));
if (handles.FlightConfig == 1 )
    if ( val < Vat2Vc(max(handles.H),handles.V_min(idx)) || val > max(handles.V))
        set(hObject, 'String', num2str(min(handles.V)));
        return
    end
elseif ( handles.FlightConfig == 2 )
    if ( val < 0 || val > max(handles.V))
        set(hObject, 'String', num2str(min(handles.V)));
        return
    end
else
end

set(hObject, 'String', num2str(val));
maxV = max(handles.V);
handles.dV = checkDval(handles.dV, maxV - val);
set(handles.dVEdit, 'String', num2str(handles.dV));
handles.V = val:handles.dV:maxV;

guidata(hObject, handles);

% --- Executes during object creation, after setting all properties.
function MinVEdit_CreateFcn(hObject, eventdata, handles)
% hObject    handle to MinVEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: edit controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end



function MaxVEdit_Callback(hObject, eventdata, handles)
% hObject    handle to MaxVEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of MaxVEdit as text
%        str2double(get(hObject,'String')) returns contents of MaxVEdit as a double
val = round(str2double(get(hObject, 'String')));
if ( isnan( val ) )
    set(hObject, 'String', num2str(max(handles.V)));
    return
end
idx = find(handles.Hlim == max(handles.H));
if (handles.FlightConfig == 1 )
    if ( val > Vat2Vc(max(handles.H),handles.V_max(idx)) || val < min(handles.V))
        set(hObject, 'String', num2str(max(handles.V)));
        return
    end
elseif (handles.FlightConfig == 2 )
    if ( val < 0 || val > Vat2Vc(max(handles.H),handles.V_max(idx)) || val > max(handles.V))   % 旋翼最大前飞速度接近固定翼最小平飞速度
        set(hObject, 'String', num2str(min(handles.V)));
        return
    end
else
end
set(hObject, 'String', num2str(val));
minV = min(handles.V);
handles.dV = checkDval(handles.dV, val - minV);
set(handles.dVEdit, 'String', num2str(handles.dV));
handles.V = minV:handles.dV:val;

guidata(hObject, handles);

% --- Executes during object creation, after setting all properties.
function MaxVEdit_CreateFcn(hObject, eventdata, handles)
% hObject    handle to MaxVEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: edit controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end



function dVEdit_Callback(hObject, eventdata, handles)
% hObject    handle to dVEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of dVEdit as text
%        str2double(get(hObject,'String')) returns contents of dVEdit as a double
val = round(str2double(get(hObject, 'String')));
if ( isnan( val ) )
    set(hObject, 'String', num2str(handles.dV));
    return
end
minV = min(handles.V);
maxV = max(handles.V);
handles.dV = checkDval(val, maxV - minV);

set(hObject, 'String', num2str(handles.dV));
handles.V = minV:handles.dV:maxV;
guidata(hObject, handles);

% --- Executes during object creation, after setting all properties.
function dVEdit_CreateFcn(hObject, eventdata, handles)
% hObject    handle to dVEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: edit controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end



function MinHEdit_Callback(hObject, eventdata, handles)
% hObject    handle to MinHEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of MinHEdit as text
%        str2double(get(hObject,'String')) returns contents of MinHEdit as a double
val = round(str2double(get(hObject, 'String')),-3);
if ( isnan( val ) )
    set(hObject, 'String', num2str(min(handles.H)));
    return
end
if ( val < min(handles.Hlim) || val > max(handles.H))
    set(hObject, 'String', num2str(min(handles.H)));
    return
end
set(hObject, 'String', num2str(val));

handles.H = val:handles.dH:max(handles.H);

guidata(hObject, handles);

% --- Executes during object creation, after setting all properties.
function MinHEdit_CreateFcn(hObject, eventdata, handles)
% hObject    handle to MinHEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: edit controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end


function MaxHEdit_Callback(hObject, eventdata, handles)
% hObject    handle to MaxHEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of MaxHEdit as text
%        str2double(get(hObject,'String')) returns contents of MaxHEdit as a double
val = round(str2double(get(hObject, 'String')),-3);
if ( isnan( val ) )
    set(hObject, 'String', num2str(max(handles.H)));
    return
end
if ( val > max(handles.Hlim) || val < min(handles.H))
    set(hObject, 'String', num2str(max(handles.H)));
    return
end
set(hObject, 'String', num2str(val));

handles.H = min(handles.H):handles.dH:val;

idx = find(handles.Hlim == val);

minV = min(handles.V);
maxV = max(handles.V);

if( maxV > Vat2Vc(val,handles.V_max(idx)))
    maxV = round(Vat2Vc(val,handles.V_max(idx)));
end
if( minV < Vat2Vc(val,handles.V_min(idx)) || minV > maxV)
    minV = round(Vat2Vc(val,handles.V_min(idx)));
end

handles.dV = checkDval(handles.dV, maxV - minV);
handles.V = minV : handles.dV : maxV;

set(handles.MinVEdit, 'String', num2str(minV));
set(handles.MaxVEdit, 'String', num2str(maxV));
set(handles.dVEdit, 'String', num2str(handles.dV));

guidata(hObject, handles);

% --- Executes during object creation, after setting all properties.
function MaxHEdit_CreateFcn(hObject, eventdata, handles)
% hObject    handle to MaxHEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: edit controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end

%% 包线限制勾选框

% --- Executes on button press in EnvelopeCheckBox.
function EnvelopeCheckBox_Callback(hObject, eventdata, handles)
% hObject    handle to EnvelopeCheckBox (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hint: get(hObject,'Value') returns toggle state of EnvelopeCheckBox
val = get(hObject, 'Value');
if ( val )
    handles.Hlim = handles.Hlim_on;
    handles.V_min = handles.V_min_on;
    handles.V_max = handles.V_max_on;
else
    handles.Hlim = 0:handles.dH:10000;
    handles.V_min = zeros(size(handles.Hlim));
    handles.V_max = handles.V_min + 100;
end
guidata(hObject, handles);
    

%% 计算程序调用
% --- Executes on button press in MainCalPushBttn.
function MainCalPushBttn_Callback(hObject, eventdata, handles)
% hObject    handle to MainCalPushBttn (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

h = waitbar(0.1, '参数初始化中...');

if ( handles.FlightConfig == 1)
    mdlfilename = 'FixedWingLinModel';
elseif ( handles.FlightConfig == 2)
    mdlfilename = 'MultiCopterLinModel';
else
end

flightconfig = handles.FlightConfig;    % 构型
constraint = handles.FlightConstraint;  % 飞行模式

[X,Y] = meshgrid(1:length(handles.V), 1:length(handles.H)); % 也可直接使用V、H mesh

Vat = arrayfun(@(x,y) Vc2Vat(handles.H(y), handles.V(x)) ,X,Y);  % 当量空速转换为真空速
H = handles.H(Y);

%% 配平线化
waitbar(0.5, h, '正在进行工况点的配平线化...');
global TrimCases
TrimCases = arrayfun(@(x,y) D_AnlysTrimLin(mdlfilename,Vat(y,x),H(y,x),flightconfig,constraint) ,X,Y);


%% 去除精度不够的点
% for i = 1:length(V)
%     if (TrimCases(1,i).VTrimPrs > 1e-3)
%         X= X(X~=i);Y = [Y(1:i-1),Y(i+1:end)];
%     end
% end

assignin('base', 'TrimCases', TrimCases);
waitbar(1, h, '配平线化完成！');
delete(h);
set(hObject, 'BackgroundColor', 'white');

%% 动稳定性和动操纵性结果查看选择框
% --- Executes on selection change in AnlysTypeListBox.
function AnlysTypeListBox_Callback(hObject, eventdata, handles)
% hObject    handle to AnlysTypeListBox (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: contents = cellstr(get(hObject,'String')) returns AnlysTypeListBox contents as cell array
%        contents{get(hObject,'Value')} returns selected item from AnlysTypeListBox
val = get(hObject, 'Value');
if ( isequal(val, handles.Type) ) % 如果选择不变，不执行操作
    return;
else
end
if (  val == 1 )
    set(handles.ResultsSelectBox, 'String', handles.Results_info);
    set(handles.FigSelectBox, 'String', handles.Trim_info);
else
    set(handles.ResultsSelectBox, 'String', handles.Results_info2);
    set(handles.FigSelectBox, 'String', handles.ManvEffect_info);
end
% 重新初始化选择框选择项
set(handles.ResultsSelectBox, 'Value', 1);
set(handles.FigSelectBox, 'Value', 1);
handles.Type = val; % 记录这一次的选择
guidata(hObject, handles);

% --- Executes during object creation, after setting all properties.
function AnlysTypeListBox_CreateFcn(hObject, eventdata, handles)
% hObject    handle to AnlysTypeListBox (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: listbox controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end


%% 结果查看选择框
% --- Executes on selection change in ResultsSelectBox.
function ResultsSelectBox_Callback(hObject, eventdata, handles)
% hObject    handle to ResultsSelectBox (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: contents = cellstr(get(hObject,'String')) returns ResultsSelectBox contents as cell array
%        contents{get(hObject,'Value')} returns selected item from ResultsSelectBox
val = get(hObject, 'Value');
if( get(handles.AnlysTypeListBox, 'Value') == 1)
    if ( val == 1  )
        set(handles.FigSelectBox, 'String', handles.Trim_info);
    elseif ( val == 2 )
        set(handles.FigSelectBox, 'String', handles.Stab_info);
    elseif ( val == 3 )
        set(handles.FigSelectBox, 'String', handles.Pitch_info);
    else
        set(handles.FigSelectBox, 'String', handles.RollYaw_info);
    end
else
    if( val == 1 )
        set(handles.FigSelectBox, 'String', handles.ManvEffect_info);
    else
        set(handles.FigSelectBox, 'String', handles.ManvCoupling_info);
    end
end
set(handles.FigSelectBox, 'Value', 1);
guidata(hObject, handles);
% --- Executes during object creation, after setting all properties.
function ResultsSelectBox_CreateFcn(hObject, eventdata, handles)
% hObject    handle to ResultsSelectBox (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: listbox controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end

%% 图像选择框
% --- Executes on selection change in FigSelectBox.
function FigSelectBox_Callback(hObject, eventdata, handles)
% hObject    handle to FigSelectBox (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: contents = cellstr(get(hObject,'String')) returns FigSelectBox contents as cell array
%        contents{get(hObject,'Value')} returns selected item from FigSelectBox


% --- Executes during object creation, after setting all properties.
function FigSelectBox_CreateFcn(hObject, eventdata, handles)
% hObject    handle to FigSelectBox (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: listbox controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end

%% 已选图像汇总
% --- Executes on selection change in FigSelectedBox.
function FigSelectedBox_Callback(hObject, eventdata, handles)
% hObject    handle to FigSelectedBox (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: contents = cellstr(get(hObject,'String')) returns FigSelectedBox contents as cell array
%        contents{get(hObject,'Value')} returns selected item from FigSelectedBox


% --- Executes during object creation, after setting all properties.
function FigSelectedBox_CreateFcn(hObject, eventdata, handles)
% hObject    handle to FigSelectedBox (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: listbox controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end

%% 添加图像到已选图像框
% --- Executes on button press in SelectPushBttn.
function SelectPushBttn_Callback(hObject, eventdata, handles)
% hObject    handle to SelectPushBttn (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)
contents = cellstr(get(handles.FigSelectBox, 'String'));
object = contents{get(handles.FigSelectBox, 'Value')};
objectset = cellstr(get(handles.FigSelectedBox, 'String'));
objectset_new = union(objectset, object,'stable');  %'stable'保持顺序不变
set(handles.FigSelectedBox, 'String', objectset_new);
if ( ~isequal(objectset_new, objectset) )
    set(handles.ConfirmPushBttn, 'BackgroundColor', 'red');
else
end
guidata(hObject, handles);

% --- Executes on button press in SelectSetPushBttn.
function SelectSetPushBttn_Callback(hObject, eventdata, handles)
% hObject    handle to SelectSetPushBttn (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)
object = cellstr(get(handles.FigSelectBox, 'String'));
objectset = cellstr(get(handles.FigSelectedBox, 'String'));
objectset_new = union(objectset, object,'stable');  %'stable'保持顺序不变
set(handles.FigSelectedBox, 'String', objectset_new);
if ( ~isequal(objectset_new, objectset) )
    set(handles.ConfirmPushBttn, 'BackgroundColor', 'red');
else
end
guidata(hObject, handles);

%% 选择项目上下移动

% --- Executes on button press in PosupPushBttn.
function PosupPushBttn_Callback(hObject, eventdata, handles)
% hObject    handle to PosupPushBttn (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)
val = get(handles.FigSelectedBox, 'Value');
if ( val == 1 ) %表示已在顶部
    return;
end
objectset = cellstr(get(handles.FigSelectedBox, 'String'));
temp = objectset{val - 1};
objectset{val - 1} = objectset{val};
objectset{val} = temp;
set(handles.FigSelectedBox, 'String', objectset);
set(handles.FigSelectedBox, 'Value', val - 1);
set(handles.ConfirmPushBttn, 'BackgroundColor', 'red');
guidata(hObject, handles);

% --- Executes on button press in PosDownPushBttn.
function PosDownPushBttn_Callback(hObject, eventdata, handles)
% hObject    handle to PosDownPushBttn (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)
val = get(handles.FigSelectedBox, 'Value');
objectset = cellstr(get(handles.FigSelectedBox, 'String'));
if ( val == length(objectset) ) %表示已在底部
    return;
end
temp = objectset{val + 1};
objectset{val + 1} = objectset{val};
objectset{val} = temp;
set(handles.FigSelectedBox, 'String', objectset);
set(handles.FigSelectedBox, 'Value', val + 1);
set(handles.ConfirmPushBttn, 'BackgroundColor', 'red');
guidata(hObject, handles);

%% 确认当前选择并绘图
% --- Executes on button press in ConfirmPushBttn.
function ConfirmPushBttn_Callback(hObject, eventdata, handles)
% hObject    handle to ConfirmPushBttn (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)
objectset = cellstr(get(handles.FigSelectedBox, 'String'));
if ( isempty(objectset) )
    warndlg('请至少选择一个图像！','绘图失败！','modal');
    return
else
end
try
    cellfun(@delete, handles.axset);
catch
end
SelectedFigs = cellstr(get(handles.FigSelectedBox, 'String'));
FigNum = length(SelectedFigs);
handles.axset = AutoAxes( handles.uipanel_axes, FigNum);

% 调用绘图程序
PlotResult( handles.FlightConfig, SelectedFigs, handles.axset);


% 还原默认画图参数
PlotDefault();
set(groot,'defaultAxesButtonDownFcn','');

set(hObject, 'BackgroundColor', 'white');
guidata(hObject, handles);


%% 剔除当前选择的图像
% --- Executes on button press in RemovePushBttn.
function RemovePushBttn_Callback(hObject, eventdata, handles)
% hObject    handle to RemovePushBttn (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)
val = get(handles.FigSelectedBox, 'Value');
objectset = cellstr(get(handles.FigSelectedBox, 'String'));
object = objectset{val};
objectset_new = setxor(objectset, object,'stable');
if ( val > length(objectset_new) )  % 如果选择的是最后一个，保持选择为最后一个
    val = length(objectset_new);
    if( val == 0 )
        val = 1;
    else
    end
    set(handles.FigSelectedBox, 'Value', val);
else
end
set(handles.FigSelectedBox, 'String', objectset_new);
set(handles.ConfirmPushBttn, 'BackgroundColor', 'red');
guidata(hObject, handles);

%% 移除与当前图像选择相关所有已选图像
% --- Executes on button press in RemoveSetPushBttn.
function RemoveSetPushBttn_Callback(hObject, eventdata, handles)
% hObject    handle to RemoveSetPushBttn (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)
val = get(handles.FigSelectedBox, 'Value');
objectset = cellstr(get(handles.FigSelectedBox, 'String'));
ToBeDelete = cellstr(get(handles.FigSelectBox, 'String'));
[C,ia,ib] = setxor(objectset, ToBeDelete, 'stable');
objectset_new = objectset(ia);
if ( val > length(objectset_new) )  % 如果选择的是最后一个，保持选择为最后一个
    val = length(objectset_new);
    if( val == 0 )
        val = 1;
    else
    end
    set(handles.FigSelectedBox, 'Value', val);
else
end
set(handles.FigSelectedBox, 'String', objectset_new);
if ( ~isequal(objectset_new, objectset) )
    set(handles.ConfirmPushBttn, 'BackgroundColor', 'red');
else
end
guidata(hObject, handles);

%% 移除全部已选图像
% --- Executes on button press in RemoveAllPushBttn.
function RemoveAllPushBttn_Callback(hObject, eventdata, handles)
% hObject    handle to RemoveAllPushBttn (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)
set(handles.FigSelectedBox, 'String', {});
set(handles.FigSelectedBox, 'Value', 1);
set(handles.ConfirmPushBttn, 'BackgroundColor', 'red');
guidata(hObject, handles);

%% 自定义函数


% 图像生成

function axset = AutoAxes ( hParent, FigNum )

numx = round(sqrt(FigNum));
numy = ceil(FigNum/numx);

% 配置画图参数

% factor为图像缩放系数
if ( max(numy,numx) > 3 )
    factor = 3/max(numy,numx);
else
    factor = 1;
end

% 设置上下左右边界及间隔，坐标轴宽w和高h
xl = 0.08*factor; xr = 0.03*factor; gapx = 0.08*factor; w = (1 - xl - xr - (numx - 1)*gapx)/numx;
yb = 0.07*factor; yt = 0.03*factor; gapy = 0.07*factor; h = (1 - yb - yt - (numy - 1)*gapy)/numy;

set(groot,'defaultAxesFontSize',12*factor);
set(groot,'defaultAxesFontName','TimesNewRoman');
set(groot,'defaultAxesFontWeight','bold');
set(groot,'defaultAxesNextPlot','add');
set(groot,'defaultAxesXGrid','on');
set(groot,'defaultAxesYGrid','on');
set(groot,'defaultAxesXMinorGrid','on');
set(groot,'defaultAxesYMinorGrid','on');
set(groot,'defaultAxesButtonDownFcn',@myAxeBttnDown); % 单击坐标区弹窗图像

axset = cell(1,FigNum);

for i = 1 : FigNum
    row = ceil(i/numx);
    col = mod(i,numx);
    if(col == 0 )
        col = numx;
    else
    end
    x = xl + ( col - 1 ) * ( gapx + w );
    y = 1 - yt - (row - 1) * ( gapy + h ) - h;
    axset{i} = axes('Parent', hParent, 'Position', [x y w h]);
end

% 绘制选择的图像
% 一些简单的计算过程也放在函数里面，不影响效率，后面可以将计算过程与绘图分离
function PlotResult( FlightConfig, FigSet, axset )
%% 飞机本体参数初始化
h = waitbar(0.1, '坐标轴生成中...');

global TrimCases

global mass_info fixero_info

BRef  = fixero_info.BRef;
SRef = fixero_info.SRef;
LRef = fixero_info.LRef;
rho = 1.225;

m = mass_info.m;
Ixx = mass_info.Ixx;
Iyy = mass_info.Iyy;
Izz = mass_info.Izz;


%% 线条颜色 图例配置
FigNum = length(axset);

[NumH, NumV] = size(TrimCases);
[X,Y] = meshgrid(1:NumV, 1:NumH);

color_h = jet(NumH);
color_v = jet(NumV);
legendstr_h = arrayfun(@(x) char(['海拔高度','=',num2str(TrimCases(x,1).H)]), 1:NumH,'UniformOutput', false);
color_l = lines;

% factor为图像缩放系数
if ( FigNum > 6 )
    factor = 6/FigNum;
else
    factor = 1;
end

set(groot,'defaultLineLineWidth',1.5);
set(groot,'defaultLineMarkerSize',8*factor);
fontsize_legend = 8 * factor; % 图例字体大小

%% 配平结果
waitbar(0.2, h, '结果处理中...');
% 速度
V0 = arrayfun(@(s) s.V0 ,TrimCases);

% 操纵量
delta_lat = arrayfun(@(s) s.VTrimDaCmd ,TrimCases);
delta_lon = arrayfun(@(s) s.VTrimDeCmd ,TrimCases);
delta_yaw = arrayfun(@(s) s.VTrimDrCmd ,TrimCases);
delta_ver = arrayfun(@(s) s.VTrimThrCmd ,TrimCases);

% 姿态角
phi = arrayfun(@(s) s.VTrimPhi ,TrimCases);
theta = arrayfun(@(s) s.VTrimTheta ,TrimCases);
psi = arrayfun(@(s) s.VTrimPsi ,TrimCases);

% 机身升力和旋翼拉力，竖直方向
FAero  = arrayfun(@(s) s.FAero ,TrimCases);
FMotor = arrayfun(@(s) s.FMotor ,TrimCases);

% 速度存储
u = arrayfun(@(s) s.uvw0(1) ,TrimCases);
v = arrayfun(@(s) s.uvw0(2) ,TrimCases);
w = arrayfun(@(s) s.uvw0(3) ,TrimCases);

% 指定一高度
n = 1;

V_n = V0(n,:);
% legendstr_vn = (arrayfun(@(v) char([num2str(v),'m/s']), V_n,'UniformOutput', false);
legendstr_v = arrayfun(@(v) char(['当量空速',num2str(v),'m/s']), Vat2Vc(TrimCases(n,1).H,V_n),'UniformOutput', false);

%% 稳定性
waitbar(0.3, h,  '结果处理中...');
% 稳定性导数
Mu = arrayfun(@(s) s.TA_prim(5,1) ,TrimCases);
Nv = arrayfun(@(s) s.TA_prim(6,2) ,TrimCases);
Lv = arrayfun(@(s) s.TA_prim(4,2) ,TrimCases);
Mw = arrayfun(@(s) s.TA_prim(5,3) ,TrimCases);

% 阻尼导数
Zw = arrayfun(@(s) s.TA_prim(3,3) ,TrimCases);
Lp = arrayfun(@(s) s.TA_prim(4,4) ,TrimCases);
Mq = arrayfun(@(s) s.TA_prim(5,5) ,TrimCases);
Nr = arrayfun(@(s) s.TA_prim(6,6) ,TrimCases);


%% 特征根
% 纵向通道特征根，1 2为长周期，3 4为短周期
eig_cas_lon = arrayfun(@(s) sort(s.Teig_cas_lon(:)), TrimCases, 'UniformOutput', false); 

wn_lon_s = zeros(NumH, NumV);
zeta_lon_s = wn_lon_s;
wn_lon_l = wn_lon_s;
zeta_lon_l = zeta_lon_s;
for i = 1:NumH
    temp = cell2mat(eig_cas_lon(i,:));
    % 短周期自然频率及阻尼
    [wn_lon_s(i,:), zeta_lon_s(i,:)] = pole2damp(real(temp(3,:)),imag(temp(3,:)));
    
    % 长周期自然频率及阻尼
    [wn_lon_l(i,:), zeta_lon_l(i,:)] = pole2damp(real(temp(1,:)),imag(temp(1,:)));
end


% 横向通道特征根, eig12为横滚模态和螺旋模态，eig34为荷兰滚模态
eig12 = zeros(2,NumV);eig34 = eig12;
eig_cas_lat = cell(1,NumH); % 各高度特征根

tau_lat = zeros(NumH, NumV);
tau_lat_s = tau_lat;
wn_lat = tau_lat; zeta_lat = wn_lat;
for i = 1 : NumH
    for j = 1 : NumV
        eigs = TrimCases(i,j).Teig_cas_lat(:);
        eigs = eigs(eigs~=0);  % 去除为零的那个特征根
        eig12(:,j) = sort(eigs(abs(imag(eigs)) < 1E-6));
        eig34(:,j) = setxor(eigs, eig12(:,j));     
    end
    % 滚转时间常数
    tau_lat(i,:) = 1./abs(real(eig12(1,:)));
    % 螺旋模态倍幅时间常数
    tau_lat_s(i,:) = log(2)./abs(real(eig12(2,:)));
    % 荷兰滚
    [wn_lat(i,:), zeta_lat(i,:)] = pole2damp(real(eig34(1,:)),imag(eig34(1,:)));
    eig_cas_lat(i) = num2cell([eig12;eig34],[1 2]);
end


%% 操纵性
waitbar(0.5, h, '结果处理中...');
% 垂向
Zver = arrayfun(@(s) s.TB_prim(3,4) ,TrimCases).*m;

Xver = arrayfun(@(s) s.TB_prim(1,4) ,TrimCases).*m;
Yver = arrayfun(@(s) s.TB_prim(2,4) ,TrimCases).*m;
Lver = arrayfun(@(s) s.TB_prim(4,4) ,TrimCases).*Ixx;
Mver = arrayfun(@(s) s.TB_prim(5,4) ,TrimCases).*Iyy;
Nver = arrayfun(@(s) s.TB_prim(6,4) ,TrimCases).*Izz;

% 横向
Llat = arrayfun(@(s) s.TB_prim(4,1) ,TrimCases).*Ixx;

Xlat = arrayfun(@(s) s.TB_prim(1,1) ,TrimCases).*m;
Ylat = arrayfun(@(s) s.TB_prim(2,1) ,TrimCases).*m;
Zlat = arrayfun(@(s) s.TB_prim(3,1) ,TrimCases).*m;
Mlat = arrayfun(@(s) s.TB_prim(5,1) ,TrimCases).*Iyy;
Nlat = arrayfun(@(s) s.TB_prim(6,1) ,TrimCases).*Izz;

% 纵向
Mlon = arrayfun(@(s) s.TB_prim(5,2) ,TrimCases).*Iyy;

Xlon = arrayfun(@(s) s.TB_prim(1,2) ,TrimCases).*m;
Ylon = arrayfun(@(s) s.TB_prim(2,2) ,TrimCases).*m;
Zlon = arrayfun(@(s) s.TB_prim(3,2) ,TrimCases).*m;
Llon = arrayfun(@(s) s.TB_prim(4,2) ,TrimCases).*Ixx;
Nlon = arrayfun(@(s) s.TB_prim(6,2) ,TrimCases).*Izz;

% 航向
Nyaw = arrayfun(@(s) s.TB_prim(6,3) ,TrimCases).*Izz;

Xyaw = arrayfun(@(s) s.TB_prim(1,3) ,TrimCases).*m;
Yyaw = arrayfun(@(s) s.TB_prim(2,3) ,TrimCases).*m;
Zyaw = arrayfun(@(s) s.TB_prim(3,3) ,TrimCases).*m;
Lyaw = arrayfun(@(s) s.TB_prim(4,3) ,TrimCases).*Ixx;
Myaw = arrayfun(@(s) s.TB_prim(5,3) ,TrimCases).*Iyy;

%% 绘图
waitbar(0.6, h, '正在绘图...');
for num = 1:FigNum
    waitbar(0.6+0.2*num/FigNum, h,  '正在绘图...');
    itemstr = char(FigSet{num});  % 图像名
    ax = axset{num};              % 坐标轴位置

    % 按照对应图像名绘图
    switch itemstr
        case '配平计算误差'
            arrayfun(@(x,y) plot(ax,TrimCases(y,x).V0, TrimCases(y,x).VTrimPrs, 's','Color',color_h(y,:)) ,X,Y);
            ax.XLabel.String = '前飞速度(m/s)';
            ax.YLabel.String = '计算误差';
            %         legend(ax,{legendstr},'FontSize',fontsize_legend);
        case '配平姿态指令'
            plot(ax,V_n, delta_lat(n,:), 'd-','Color',color_l(1,:));
            plot(ax,V_n, delta_lon(n,:), 'p-','Color',color_l(2,:));
            plot(ax,V_n, delta_yaw(n,:), 'v-','Color',color_l(3,:));
            
            ax.XLabel.String = '前飞速度(m/s)';
            ax.YLabel.String = '姿态控制指令';
            legend(ax,{'\it \delta_{lat}';'\it \delta_{lon}';'\it \delta_{yaw}'},'FontSize',fontsize_legend);
        case '配平油门指令'
            plot(ax,V_n, delta_ver(n,:), 's-','Color',color_l(1,:));
            ax.XLabel.String = '前飞速度(m/s)';
            ax.YLabel.String = '油门控制指令';
            legend(ax,{'\it \delta_{ver}'},'FontSize',fontsize_legend);
        case '配平体轴系速度'
            plot(ax,V_n, u(n,:), 'r-');
            plot(ax,V_n, v(n,:), 'b-');
            plot(ax,V_n, -w(n,:) ,'k-');
            
            ax.XLabel.String = '前飞速度(m/s)';
            ax.YLabel.String = '速度分量';
            legend(ax,{'\it u';'\it v';'\it -w'},'FontSize',fontsize_legend);
        case '配平姿态角'
            plot(ax,V_n, phi(n,:), 'd-','Color',color_l(1,:));
            plot(ax,V_n, theta(n,:), 'p-','Color',color_l(2,:));
            plot(ax,V_n, psi(n,:), 'v-','Color',color_l(3,:));
            
            ax.XLabel.String = '前飞速度(m/s)';
            ax.YLabel.String = '姿态角(\circ)';
            legend(ax,{'\it \phi';'\it \theta';'\it \psi'},'FontSize',fontsize_legend);
        case '配平升力及动力'
            plot(ax,V_n, FMotor(n,:), 'd-','Color',color_l(1,:));
            plot(ax,V_n, FAero(n,:),  'p-','Color',color_l(2,:));
            
            ax.XLabel.String = '前飞速度(m/s)';
            ax.YLabel.String = '力(N)';
            legend(ax,{'飞机动力';'机身升力'},'FontSize',fontsize_legend);
%             if (FlightConfig == 1)
%                 legend(ax,{'旋翼拉力';'机身升力'},'FontSize',fontsize_legend);
%             else
%                 legend(ax,{'飞机推力';'机身升力'},'FontSize',fontsize_legend);
%             end
        case '稳定性'
            plot(ax,V_n, Mu(n,:).*Iyy, 's-','Color',color_l(1,:));
            plot(ax,V_n, Nv(n,:).*Izz, 'o-','Color',color_l(2,:));
            plot(ax,V_n, Lv(n,:).*Ixx, 'p-','Color',color_l(3,:));
            plot(ax,V_n, Mw(n,:).*Iyy, 'v-','Color',color_l(4,:));
            
            ax.XLabel.String = '前飞速度(m/s)';
            ax.YLabel.String = '稳定性(N{\cdot}s^{-1})';
            legend(ax,{'\it M_u';'\it N_v';'\it L_v';'\it M_w'},'FontSize',fontsize_legend);
        case '阻尼'
            plot(ax,V_n, Zw(n,:).*m, 's-','Color',color_l(1,:));
            plot(ax,V_n, Lp(n,:).*Ixx, 'o-','Color',color_l(2,:));
            plot(ax,V_n, Mq(n,:).*Iyy, 'p-','Color',color_l(3,:));
            plot(ax,V_n, Nr(n,:).*Izz, 'v-','Color',color_l(4,:));
            
            ax.XLabel.String = '前飞速度(m/s)';
            ax.YLabel.String = '阻尼(N{\cdot}m{\cdot}s{\cdot}rad^{-1})';
            legend(ax,{'\it Z_w';'\it L_p';'\it M_q';'\it N_r'},'FontSize',fontsize_legend);
        case '纵向特征根'
            p = [];    % 存储需要图例的对象
            eig_cas_lon_n = cell2mat(eig_cas_lon(n,:)); % 纵向通道特征根，1 2为长周期，3 4为短周期
            for j = 1:NumV
                % 纵向
                p1 = plot(ax,real(eig_cas_lon_n(1:2,j)),imag(eig_cas_lon_n(1:2,j)),'^','Color',color_v(j,:));
                plot(ax,real(eig_cas_lon_n(3:4,j)),imag(eig_cas_lon_n(3:4,j)),'v','Color',color_v(j,:));
                p = [p, p1];
            end
            ax.XLabel.String = '\it Re';
            ax.YLabel.String = '\it Im';
            legend(ax,p,legendstr_v,'FontSize',fontsize_legend);
        case '短周期频率'
            for i = 1:NumH
                plot(ax,V0(i,:),wn_lon_s(i,:),'v-','Color',color_h(i,:));
            end
            ax.XLabel.String = '真空速(m/s)';
            ax.YLabel.String = '短周期自然频率\omega_{sp}';
            legend(ax,legendstr_h,'FontSize',fontsize_legend);
        case '短周期阻尼比'
            for i = 1:NumH
                plot(ax,V0(i,:),zeta_lon_s(i,:),'v-','Color',color_h(i,:));
            end
            ax.XLabel.String = '真空速(m/s)';
            ax.YLabel.String = '短周期阻尼比\zeta_{sp}';
            legend(ax,legendstr_h,'FontSize',fontsize_legend);
        case '长周期频率'
            for i = 1:NumH
                plot(ax,V0(i,:),wn_lon_l(i,:),'^-','Color',color_h(i,:));
            end
            ax.XLabel.String = '真空速(m/s)';
            ax.YLabel.String = '长周期自然频率\omega_p';
            legend(ax,legendstr_h,'FontSize',fontsize_legend);
        case '长周期阻尼比'
            for i = 1:NumH
                plot(ax,V0(i,:),zeta_lon_l(i,:),'^-','Color',color_h(i,:));
            end
            ax.XLabel.String = '真空速(m/s)';
            ax.YLabel.String = '长周期阻尼比\zeta_p';
            legend(ax,legendstr_h,'FontSize',fontsize_legend);
        case '横航向特征根'
            p = [];
            eig_cas_lat_n = cell2mat(eig_cas_lat(n));
            for j = 1:NumV
                if(~isempty(eig_cas_lat_n(1:2,:)))
                    plot(ax,real(eig_cas_lat_n(1,j)),imag(eig_cas_lat_n(1,j)),'d','Color',color_v(j,:));
                    plot(ax,real(eig_cas_lat_n(2,j)),imag(eig_cas_lat_n(2,j)),'s','Color',color_v(j,:));
                else
                end
                p1 = plot(ax,real(eig_cas_lat_n(3:4,j)),   imag(eig_cas_lat_n(3:4,j)),   '+','Color',color_v(j,:));
                p = [p, p1];
            end
            ax.XLabel.String = '\it Re';
            ax.YLabel.String = '\it Im';
            legend(ax,p,legendstr_v,'FontSize',fontsize_legend);
        case '滚转模态时间常数'
            for i = 1 : NumH
                plot(ax, V0(i,:), tau_lat(i,:), 'd-', 'Color', color_h(i,:));
            end
            ax.XLabel.String = '真空速(m/s)';
            ax.YLabel.String = '滚转模态时间常数\tau_R';
            legend(ax,legendstr_h,'FontSize',fontsize_legend);
        case '最小螺旋模态倍幅时间'
            for i = 1 : NumH
                plot(ax, V0(i,:), tau_lat_s(i,:), 's-', 'Color', color_h(i,:));
            end
            ax.XLabel.String = '真空速(m/s)';
            ax.YLabel.String = '螺旋模态倍幅时间T';
            legend(ax,legendstr_h,'FontSize',fontsize_legend);
        case '荷兰滚自振频率'
            for i = 1 : NumH
                plot(ax, V0(i,:), wn_lat(i,:), '+-', 'Color', color_h(i,:));
            end
            ax.XLabel.String = '真空速(m/s)';
            ax.YLabel.String = '荷兰滚频率\omega_{nd}';
            legend(ax,legendstr_h,'FontSize',fontsize_legend);
        case '荷兰滚阻尼比'
            for i = 1 : NumH
                plot(ax, V0(i,:), zeta_lat(i,:), '+-', 'Color', color_h(i,:));
            end
            ax.XLabel.String = '真空速(m/s)';
            ax.YLabel.String = '荷兰滚阻尼比\zeta_d';
            legend(ax,legendstr_h,'FontSize',fontsize_legend);
        case '荷兰滚阻尼'
            for i = 1 : NumH
                plot(ax, V0(i,:), zeta_lat(i,:).*wn_lat(i,:), '+-', 'Color', color_h(i,:));
            end
            ax.XLabel.String = '真空速(m/s)';
            ax.YLabel.String = '荷兰滚阻尼\zeta_d\omega_{nd}';
            legend(ax,legendstr_h,'FontSize',fontsize_legend);
        case '纵向操纵功效'
            plot(ax,V_n, Mlon(n,:), 's-');
            
            ax.XLabel.String = '前飞速度(m/s)';
            ax.YLabel.String = '纵向操纵功效(N{\cdot}m)';
            legend(ax,{'\it {\Delta}M'},'FontSize',fontsize_legend);
        case '纵向操纵耦合'
            plot(ax,V_n, Xlon(n,:), 's-');
            plot(ax,V_n, Ylon(n,:), 'o-');
            plot(ax,V_n, Zlon(n,:), 'p-');
            plot(ax,V_n, Llon(n,:), 'd--');
            plot(ax,V_n, Nlon(n,:), 'v--');
            
            ax.XLabel.String = '前飞速度(m/s)';
            ax.YLabel.String = '纵向操纵耦合(N{\cdot}m)';
            legend(ax,{'\it {\Delta}X';'\it {\Delta}Y';'\it {\Delta}Z';'\it {\Delta}L';'\it {\Delta}N'},'FontSize',fontsize_legend);
        case '横向操纵功效'
            plot(ax,V_n, Llat(n,:), 's-');
            
            ax.XLabel.String = '前飞速度(m/s)';
            ax.YLabel.String = '横向操纵功效(N{\cdot}m';
            legend(ax,{'\it {\Delta}L'},'FontSize',fontsize_legend);
        case '横向操纵耦合'
            plot(ax,V_n, Xlat(n,:), 's-');
            plot(ax,V_n, Ylat(n,:), 'o-');
            plot(ax,V_n, Zlat(n,:), 'p-');
            plot(ax,V_n, Mlat(n,:), 'd--');
            plot(ax,V_n, Nlat(n,:), 'v--');
            
            ax.XLabel.String = '前飞速度(m/s)';
            ax.YLabel.String = '横向操纵耦合(N{\cdot}m)';
            legend(ax,{'\it {\Delta}X';'\it {\Delta}Y';'\it {\Delta}Z';'\it {\Delta}M';'\it {\Delta}N'},'FontSize',fontsize_legend);
        case '航向操纵功效'
            plot(ax,V_n, Nyaw(n,:), 's-');
            
            ax.XLabel.String = '前飞速度(m/s)';
            ax.YLabel.String = '航向操纵功效(N{\cdot}m)';
            legend(ax,{'\it {\Delta}N'},'FontSize',fontsize_legend);
        case '航向操纵耦合'
            plot(ax,V_n, Xyaw(n,:), 's-');
            plot(ax,V_n, Yyaw(n,:), 'o-');
            plot(ax,V_n, Zyaw(n,:), 'p-');
            plot(ax,V_n, Lyaw(n,:), 'd--');
            plot(ax,V_n, Myaw(n,:), 'v--');
            
            ax.XLabel.String = '前飞速度(m/s)';
            ax.YLabel.String = '航向操纵耦合(N{\cdot}m)';
            legend(ax,{'\it {\Delta}X';'\it {\Delta}Y';'\it {\Delta}Z';'\it {\Delta}L';'\it {\Delta}M'},'FontSize',fontsize_legend);
        case '油门指令操纵功效'
            if ( FlightConfig == 1)
                plot(ax,V_n, Zver(n,:), 's-');
                legend(ax,{'\it {\Delta}Z'},'FontSize',fontsize_legend);
            else
                plot(ax,V_n, Xver(n,:), 's-');
                legend(ax,{'\it {\Delta}X'},'FontSize',fontsize_legend);
            end
            ax.XLabel.String = '前飞速度(m/s)';
            ax.YLabel.String = '油门指令操纵功效(N{\cdot}m)';
        case '油门指令操纵耦合'
            if ( FlightConfig == 1)
                plot(ax,V_n, Xver(n,:), 's-');
                plot(ax,V_n, Yver(n,:), 'o-');
                plot(ax,V_n, Lver(n,:), 'p--');
                plot(ax,V_n, Mver(n,:), 'd--');
                plot(ax,V_n, Nver(n,:), 'v--');
                legend(ax,{'\it {\Delta}X';'\it {\Delta}Y';'\it {\Delta}L';'\it {\Delta}M';'\it {\Delta}N'},'FontSize',fontsize_legend);
            else
                plot(ax,V_n, Yver(n,:), 's-');
                plot(ax,V_n, Zver(n,:), 'o-');
                plot(ax,V_n, Lver(n,:), 'p--');
                plot(ax,V_n, Mver(n,:), 'd--');
                plot(ax,V_n, Nver(n,:), 'v--');
                legend(ax,{'\it {\Delta}Y';'\it {\Delta}Z';'\it {\Delta}L';'\it {\Delta}M';'\it {\Delta}N'},'FontSize',fontsize_legend);
            end
            ax.XLabel.String = '前飞速度(m/s)';
            ax.YLabel.String = '油门指令操纵耦合(N{\cdot}m)';        
        otherwise
    end
end
waitbar(1, h, '结果绘制完毕！');
delete(h);



% 飞行包线
function  [Hlim, V_min, V_max] = FixedWingEnvelope(dH)
global mass_info eng_info fixero_info

% 参数赋值
W = mass_info.m;      % 飞机重量
S = fixero_info.SRef;   % 机翼参考面积

Pmax0 = eng_info.power_f_max;           % 发动机最大功率
eta = eng_info.rotor_efficiency;         % 桨效
Pelec = eng_info.power_e_load/1000;     % 发电功率

CL_max = fixero_info.CL_max;  % 最大升力系数

% 固定翼油动包线
[Hlim,~,~] = Hlimit(CL_max,W,S,Pmax0,Pelec,eta,dH);

[V_min,V_max] = FlightEnvelope(Hlim,CL_max,W,S,Pmax0,Pelec,eta);
