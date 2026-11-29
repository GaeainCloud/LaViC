function varargout = FigSettingsForS_Stab(varargin)
% FIGSETTINGSFORS_STAB MATLAB code for FigSettingsForS_Stab.fig
%      FIGSETTINGSFORS_STAB, by itself, creates a new FIGSETTINGSFORS_STAB or raises the existing
%      singleton*.
%
%      H = FIGSETTINGSFORS_STAB returns the handle to a new FIGSETTINGSFORS_STAB or the handle to
%      the existing singleton*.
%
%      FIGSETTINGSFORS_STAB('CALLBACK',hObject,eventData,handles,...) calls the local
%      function named CALLBACK in FIGSETTINGSFORS_STAB.M with the given input arguments.
%
%      FIGSETTINGSFORS_STAB('Property','Value',...) creates a new FIGSETTINGSFORS_STAB or raises the
%      existing singleton*.  Starting from the left, property value pairs are
%      applied to the GUI before FigSettingsForS_Stab_OpeningFcn gets called.  An
%      unrecognized property name or invalid value makes property application
%      stop.  All inputs are passed to FigSettingsForS_Stab_OpeningFcn via varargin.
%
%      *See GUI Options on GUIDE's Tools menu.  Choose "GUI allows only one
%      instance to run (singleton)".
%
% See also: GUIDE, GUIDATA, GUIHANDLES

% Edit the above text to modify the response to help FigSettingsForS_Stab

% Last Modified by GUIDE v2.5 06-Dec-2021 16:43:22

% Begin initialization code - DO NOT EDIT
gui_Singleton = 1;
gui_State = struct('gui_Name',       mfilename, ...
                   'gui_Singleton',  gui_Singleton, ...
                   'gui_OpeningFcn', @FigSettingsForS_Stab_OpeningFcn, ...
                   'gui_OutputFcn',  @FigSettingsForS_Stab_OutputFcn, ...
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


% --- Executes just before FigSettingsForS_Stab is made visible.
function FigSettingsForS_Stab_OpeningFcn(hObject, eventdata, handles, varargin)
% This function has no output args, see OutputFcn.
% hObject    handle to figure
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)
% varargin   command line arguments to FigSettingsForS_Stab (see VARARGIN)

set(handles.figure1, 'Name', '绘图参数配置');  % 配置窗口名称
set(handles.figure1, 'Units', 'normalized', 'Position', [0.4 0.275 0.2 0.45]); % 设置图窗在屏幕中显示位置
% 锁定在当前窗口操作
set(handles.figure1, 'windowstyle', 'modal'); 
global fixero_info
global StabAnlys

S_Stab = StabAnlys.S_Stab;

% 划定取值范围
handles.AlphaMin = min(fixero_info.CX_BETA.vx);
handles.AlphaMax = max(fixero_info.CX_BETA.vx);
handles.BetaMin = min(fixero_info.CX_BETA.vy);
handles.BetaMax = max(fixero_info.CX_BETA.vy);
% 当前值显示
set(handles.MinAlphaEdit, 'String', num2str(min(S_Stab.alpha)));
set(handles.MaxAlphaEdit, 'String', num2str(max(S_Stab.alpha)));
set(handles.dAlphaEdit, 'String', num2str(S_Stab.dalpha));
set(handles.MinBetaEdit, 'String', num2str(min(S_Stab.beta)));
set(handles.MaxBetaEdit, 'String', num2str(max(S_Stab.beta)));
set(handles.dBetaEdit, 'String', num2str(S_Stab.dbeta));
% 生成临时变量
handles.S_Stab = S_Stab;

handles.IsFigSettingChanged = 0;  %绘图参数变化标识，1为发生变化

% Choose default command line output for FigSettingsForS_Stab
handles.output = hObject;
handles.output2 = handles.IsFigSettingChanged;

% Update handles structure
guidata(hObject, handles);

% UIWAIT makes FigSettingsForS_Stab wait for user response (see UIRESUME)
uiwait(handles.figure1);


% --- Outputs from this function are returned to the command line.
function varargout = FigSettingsForS_Stab_OutputFcn(hObject, eventdata, handles) 
% varargout  cell array for returning output args (see VARARGOUT);
% hObject    handle to figure
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Get default command line output from handles structure
varargout{1} = handles.output;
varargout{2} = handles.output2;

delete(handles.figure1);  %uiresume之后 执行退出



function MinAlphaEdit_Callback(hObject, eventdata, handles)
% hObject    handle to MinAlphaEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of MinAlphaEdit as text
%        str2double(get(hObject,'String')) returns contents of MinAlphaEdit as a double
val = round(str2double(get(hObject, 'String')));
if ( isnan( val ) )
    set(hObject, 'String', num2str(min(handles.S_Stab.alpha)));
    return
end
if ( val < handles.AlphaMin || val > max(handles.S_Stab.alpha))
    set(hObject, 'String', num2str(min(handles.S_Stab.alpha)));
    return
end
set(hObject, 'String', num2str(val));
maxalpha = max(handles.S_Stab.alpha);
handles.S_Stab.dalpha = checkDval(handles.S_Stab.dalpha, maxalpha - val);
set(handles.dAlphaEdit, 'String', num2str(handles.S_Stab.dalpha));
handles.S_Stab.alpha = val:handles.S_Stab.dalpha:maxalpha;

guidata(hObject, handles);






% --- Executes during object creation, after setting all properties.
function MinAlphaEdit_CreateFcn(hObject, eventdata, handles)
% hObject    handle to MinAlphaEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: edit controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end



function MaxAlphaEdit_Callback(hObject, eventdata, handles)
% hObject    handle to MaxAlphaEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of MaxAlphaEdit as text
%        str2double(get(hObject,'String')) returns contents of MaxAlphaEdit as a double
val = round(str2double(get(hObject, 'String')));
if ( isnan( val ) )
    set(hObject, 'String', num2str(max(handles.S_Stab.alpha)));
    return
end
if ( val > handles.AlphaMax || val < min(handles.S_Stab.alpha))
    set(hObject, 'String', num2str(max(handles.S_Stab.alpha)));
    return
end
set(hObject, 'String', num2str(val));
minalpha = min(handles.S_Stab.alpha);
handles.S_Stab.dalpha = checkDval(handles.S_Stab.dalpha, val - minalpha);
set(handles.dAlphaEdit, 'String', num2str(handles.S_Stab.dalpha));
handles.S_Stab.alpha = minalpha:handles.S_Stab.dalpha:val;

guidata(hObject, handles);

% --- Executes during object creation, after setting all properties.
function MaxAlphaEdit_CreateFcn(hObject, eventdata, handles)
% hObject    handle to MaxAlphaEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: edit controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end



function dAlphaEdit_Callback(hObject, eventdata, handles)
% hObject    handle to dAlphaEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of dAlphaEdit as text
%        str2double(get(hObject,'String')) returns contents of dAlphaEdit as a double
val = round(str2double(get(hObject, 'String')));
if ( isnan( val ) )
    set(hObject, 'String', num2str(handles.S_Stab.dalpha));
    return
end
minalpha = min(handles.S_Stab.alpha);
maxalpha = max(handles.S_Stab.alpha);
handles.S_Stab.dalpha = checkDval(val, maxalpha - minalpha);

set(hObject, 'String', num2str(handles.S_Stab.dalpha));
handles.S_Stab.alpha = minalpha:handles.S_Stab.dalpha:maxalpha;
guidata(hObject, handles);



% --- Executes during object creation, after setting all properties.
function dAlphaEdit_CreateFcn(hObject, eventdata, handles)
% hObject    handle to dAlphaEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: edit controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end



function MinBetaEdit_Callback(hObject, eventdata, handles)
% hObject    handle to MinBetaEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of MinBetaEdit as text
%        str2double(get(hObject,'String')) returns contents of MinBetaEdit as a double
val = round(str2double(get(hObject, 'String')));
if ( isnan( val ) )
    set(hObject, 'String', num2str(min(handles.S_Stab.beta)));
    return
end
if ( val < handles.BetaMin || val > max(handles.S_Stab.beta))
    set(hObject, 'String', num2str(min(handles.S_Stab.beta)));
    return
end
set(hObject, 'String', num2str(val));
maxbeta = max(handles.S_Stab.beta);
handles.S_Stab.dbeta = checkDval(handles.S_Stab.dbeta, maxbeta - val);
set(handles.dBetaEdit, 'String', num2str(handles.S_Stab.dbeta));
handles.S_Stab.beta = val:handles.S_Stab.dbeta:maxbeta;

guidata(hObject, handles);

% --- Executes during object creation, after setting all properties.
function MinBetaEdit_CreateFcn(hObject, eventdata, handles)
% hObject    handle to MinBetaEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: edit controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end



function MaxBetaEdit_Callback(hObject, eventdata, handles)
% hObject    handle to MaxBetaEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of MaxBetaEdit as text
%        str2double(get(hObject,'String')) returns contents of MaxBetaEdit as a double
val = round(str2double(get(hObject, 'String')));
if ( isnan( val ) )
    set(hObject, 'String', num2str(max(handles.S_Stab.beta)));
    return
end
if ( val > handles.BetaMax || val < min(handles.S_Stab.beta))
    set(hObject, 'String', num2str(max(handles.S_Stab.beta)));
    return
end
set(hObject, 'String', num2str(val));
minbeta = min(handles.S_Stab.beta);
handles.S_Stab.dbeta = checkDval(handles.S_Stab.dbeta, val - minbeta);
set(handles.dBetaEdit, 'String', num2str(handles.S_Stab.dbeta));
handles.S_Stab.beta = minbeta:handles.S_Stab.dbeta:val;

guidata(hObject, handles);

% --- Executes during object creation, after setting all properties.
function MaxBetaEdit_CreateFcn(hObject, eventdata, handles)
% hObject    handle to MaxBetaEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: edit controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end



function dBetaEdit_Callback(hObject, eventdata, handles)
% hObject    handle to dBetaEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of dBetaEdit as text
%        str2double(get(hObject,'String')) returns contents of dBetaEdit as a double
val = round(str2double(get(hObject, 'String')));
if ( isnan( val ) )
    set(hObject, 'String', num2str(handles.S_Stab.dbeta));
    return
end
minbeta = min(handles.S_Stab.beta);
maxbeta = max(handles.S_Stab.beta);
handles.S_Stab.dbeta = checkDval(val, maxbeta - minbeta);

set(hObject, 'String', num2str(handles.S_Stab.dbeta));
handles.S_Stab.beta = minbeta:handles.S_Stab.dbeta:maxbeta;
guidata(hObject, handles);

% --- Executes during object creation, after setting all properties.
function dBetaEdit_CreateFcn(hObject, eventdata, handles)
% hObject    handle to dBetaEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: edit controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end

%% 确认

% --- Executes on button press in ConfirmPushBttn.
function ConfirmPushBttn_Callback(hObject, eventdata, handles)
% hObject    handle to ConfirmPushBttn (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)
global StabAnlys
if ( ~isequal(handles.S_Stab, StabAnlys.S_Stab))
    handles.IsFigSettingChanged = 1;
    StabAnlys.S_Stab = handles.S_Stab;
    assignin('base','StabAnlys',StabAnlys);
else
end
handles.output2 = handles.IsFigSettingChanged;
guidata(hObject, handles);
uiresume(handles.figure1);

%% 取消

% --- Executes on button press in CancelPushBttn.
function CancelPushBttn_Callback(hObject, eventdata, handles)
% hObject    handle to CancelPushBttn (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)
handles.output2 = handles.IsFigSettingChanged;
guidata(hObject, handles);
uiresume(handles.figure1);

%% 关闭

% --- Executes when user attempts to close figure1.
function figure1_CloseRequestFcn(hObject, eventdata, handles)
% hObject    handle to figure1 (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hint: delete(hObject) closes the figure
CancelPushBttn_Callback(hObject, eventdata, handles);

%% 自定函数

% 输入间隔检查


