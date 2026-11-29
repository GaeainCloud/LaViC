function varargout = FigSettingsForS_Manv(varargin)
% FIGSETTINGSFORS_MANV MATLAB code for FigSettingsForS_Manv.fig
%      FIGSETTINGSFORS_MANV, by itself, creates a new FIGSETTINGSFORS_MANV or raises the existing
%      singleton*.
%
%      H = FIGSETTINGSFORS_MANV returns the handle to a new FIGSETTINGSFORS_MANV or the handle to
%      the existing singleton*.
%
%      FIGSETTINGSFORS_MANV('CALLBACK',hObject,eventData,handles,...) calls the local
%      function named CALLBACK in FIGSETTINGSFORS_MANV.M with the given input arguments.
%
%      FIGSETTINGSFORS_MANV('Property','Value',...) creates a new FIGSETTINGSFORS_MANV or raises the
%      existing singleton*.  Starting from the left, property value pairs are
%      applied to the GUI before FigSettingsForS_Manv_OpeningFcn gets called.  An
%      unrecognized property name or invalid value makes property application
%      stop.  All inputs are passed to FigSettingsForS_Manv_OpeningFcn via varargin.
%
%      *See GUI Options on GUIDE's Tools menu.  Choose "GUI allows only one
%      instance to run (singleton)".
%
% See also: GUIDE, GUIDATA, GUIHANDLES

% Edit the above text to modify the response to help FigSettingsForS_Manv

% Last Modified by GUIDE v2.5 16-Dec-2021 11:48:28

% Begin initialization code - DO NOT EDIT
gui_Singleton = 1;
gui_State = struct('gui_Name',       mfilename, ...
                   'gui_Singleton',  gui_Singleton, ...
                   'gui_OpeningFcn', @FigSettingsForS_Manv_OpeningFcn, ...
                   'gui_OutputFcn',  @FigSettingsForS_Manv_OutputFcn, ...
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


% --- Executes just before FigSettingsForS_Manv is made visible.
function FigSettingsForS_Manv_OpeningFcn(hObject, eventdata, handles, varargin)
% This function has no output args, see OutputFcn.
% hObject    handle to figure
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)
% varargin   command line arguments to FigSettingsForS_Manv (see VARARGIN)

set(handles.figure1, 'Name', '绘图参数配置');  % 配置窗口名称
set(handles.figure1, 'Units', 'normalized', 'Position', [0.1 0.1 0.8 0.8]); % 设置图窗在屏幕中显示位置
% 锁定在当前窗口操作
set(handles.figure1, 'windowstyle', 'modal'); 
global fixero_info mass_info
global StabAnlys
S_Manv = StabAnlys.S_Manv;

% 划定取值范围

handles.BetaMin = min(fixero_info.CX_BETA.vy);
handles.BetaMax = max(fixero_info.CX_BETA.vy);

var = eval(['fixero_info.','CX_',char(S_Manv.De_info(1))]);
handles.DeMin = min(var.vy);
handles.DeMax = max(var.vy);

handles.AlphaMin = min(var.vx);
handles.AlphaMax = max(var.vx);

var = eval(['fixero_info.','CX_',char(S_Manv.Da_info(1))]);
handles.DaMin = min(var.vy);
handles.DaMax = max(var.vy);

var = eval(['fixero_info.','CX_',char(S_Manv.Dr_info(1))]);
handles.DrMin = min(var.vy);
handles.DrMax = max(var.vy);

handles.CGxMin = -0.1;
handles.CGxMax = 0.1;

handles.CGyMin = -0.1;
handles.CGyMax = 0.1;

% 当前值显示
set(handles.MinAlphaEdit, 'String', num2str(min(S_Manv.alpha)));
set(handles.MaxAlphaEdit, 'String', num2str(max(S_Manv.alpha)));
set(handles.dAlphaEdit, 'String', num2str(S_Manv.dalpha));
set(handles.MinBetaEdit, 'String', num2str(min(S_Manv.beta)));
set(handles.MaxBetaEdit, 'String', num2str(max(S_Manv.beta)));
set(handles.dBetaEdit, 'String', num2str(S_Manv.dbeta));

set(handles.MinDeEdit, 'String', num2str(min(S_Manv.de)));
set(handles.MaxDeEdit, 'String', num2str(max(S_Manv.de)));
set(handles.dDeEdit, 'String', num2str(S_Manv.dde));

set(handles.MinDaEdit, 'String', num2str(min(S_Manv.da)));
set(handles.MaxDaEdit, 'String', num2str(max(S_Manv.da)));
set(handles.dDaEdit, 'String', num2str(S_Manv.dda));

set(handles.MinDrEdit, 'String', num2str(min(S_Manv.dr)));
set(handles.MaxDrEdit, 'String', num2str(max(S_Manv.dr)));
set(handles.dDrEdit, 'String', num2str(S_Manv.ddr));

set(handles.MinCGxEdit, 'String', num2str(min(S_Manv.CGx)));
set(handles.MaxCGxEdit, 'String', num2str(max(S_Manv.CGx)));
set(handles.dCGxEdit, 'String', num2str(S_Manv.dCGx));

set(handles.MinCGyEdit, 'String', num2str(min(S_Manv.CGy)));
set(handles.MaxCGyEdit, 'String', num2str(max(S_Manv.CGy)));
set(handles.dCGyEdit, 'String', num2str(S_Manv.dCGy));

% 创建复选框

CreateCheckBox( handles.uipanel_de_select, S_Manv.De_info, S_Manv.de_selected);
CreateCheckBox( handles.uipanel_da_select, S_Manv.Da_info, S_Manv.da_selected);
CreateCheckBox( handles.uipanel_dr_select, S_Manv.Dr_info, S_Manv.dr_selected);

% 生成临时变量
handles.S_Manv = S_Manv;

handles.IsFigSettingChanged = 0;  %绘图参数变化标识，1为发生变化

% Choose default command line output for FigSettingsForS_Manv
handles.output = hObject;
handles.output2 = handles.IsFigSettingChanged;

% Update handles structure
guidata(hObject, handles);

% UIWAIT makes FigSettingsForS_Manv wait for user response (see UIRESUME)
uiwait(handles.figure1);


% --- Outputs from this function are returned to the command line.
function varargout = FigSettingsForS_Manv_OutputFcn(hObject, eventdata, handles) 
% varargout  cell array for returning output args (see VARARGOUT);
% hObject    handle to figure
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Get default command line output from handles structure
varargout{1} = handles.output;
varargout{2} = handles.output2;

delete(handles.figure1);  %uiresume之后 执行退出



%% 工况参数编辑框

function MinAlphaEdit_Callback(hObject, eventdata, handles)
% hObject    handle to MinAlphaEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of MinAlphaEdit as text
%        str2double(get(hObject,'String')) returns contents of MinAlphaEdit as a double
val = round(str2double(get(hObject, 'String')));
if ( isnan( val ) )
    set(hObject, 'String', num2str(min(handles.S_Manv.alpha)));
    return
end
if ( val < handles.AlphaMin || val > max(handles.S_Manv.alpha))
    set(hObject, 'String', num2str(min(handles.S_Manv.alpha)));
    return
end
set(hObject, 'String', num2str(val));
maxalpha = max(handles.S_Manv.alpha);
handles.S_Manv.dalpha = checkDval(handles.S_Manv.dalpha, maxalpha - val);
set(handles.dAlphaEdit, 'String', num2str(handles.S_Manv.dalpha));
handles.S_Manv.alpha = val:handles.S_Manv.dalpha:maxalpha;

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
    set(hObject, 'String', num2str(max(handles.S_Manv.alpha)));
    return
end
if ( val > handles.AlphaMax || val < min(handles.S_Manv.alpha))
    set(hObject, 'String', num2str(max(handles.S_Manv.alpha)));
    return
end
set(hObject, 'String', num2str(val));
minalpha = min(handles.S_Manv.alpha);
handles.S_Manv.dalpha = checkDval(handles.S_Manv.dalpha, val - minalpha);
set(handles.dAlphaEdit, 'String', num2str(handles.S_Manv.dalpha));
handles.S_Manv.alpha = minalpha:handles.S_Manv.dalpha:val;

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
    set(hObject, 'String', num2str(handles.S_Manv.dalpha));
    return
end
minalpha = min(handles.S_Manv.alpha);
maxalpha = max(handles.S_Manv.alpha);
handles.S_Manv.dalpha = checkDval(val, maxalpha - minalpha);

set(hObject, 'String', num2str(handles.S_Manv.dalpha));
handles.S_Manv.alpha = minalpha:handles.S_Manv.dalpha:maxalpha;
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
    set(hObject, 'String', num2str(min(handles.S_Manv.beta)));
    return
end
if ( val < handles.BetaMin || val > max(handles.S_Manv.beta))
    set(hObject, 'String', num2str(min(handles.S_Manv.beta)));
    return
end
set(hObject, 'String', num2str(val));
maxbeta = max(handles.S_Manv.beta);
handles.S_Manv.dbeta = checkDval(handles.S_Manv.dbeta, maxbeta - val);
set(handles.dBetaEdit, 'String', num2str(handles.S_Manv.dbeta));
handles.S_Manv.beta = val:handles.S_Manv.dbeta:maxbeta;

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
    set(hObject, 'String', num2str(max(handles.S_Manv.beta)));
    return
end
if ( val > handles.BetaMax || val < min(handles.S_Manv.beta))
    set(hObject, 'String', num2str(max(handles.S_Manv.beta)));
    return
end
set(hObject, 'String', num2str(val));
minbeta = min(handles.S_Manv.beta);
handles.S_Manv.dbeta = checkDval(handles.S_Manv.dbeta, val - minbeta);
set(handles.dBetaEdit, 'String', num2str(handles.S_Manv.dbeta));
handles.S_Manv.beta = minbeta:handles.S_Manv.dbeta:val;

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
    set(hObject, 'String', num2str(handles.S_Manv.dbeta));
    return
end
minbeta = min(handles.S_Manv.beta);
maxbeta = max(handles.S_Manv.beta);
handles.S_Manv.dbeta = checkDval(val, maxbeta - minbeta);

set(hObject, 'String', num2str(handles.S_Manv.dbeta));
handles.S_Manv.beta = minbeta:handles.S_Manv.dbeta:maxbeta;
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


%% 方向舵参数

function dDrEdit_Callback(hObject, eventdata, handles)
% hObject    handle to dDrEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of dDrEdit as text
%        str2double(get(hObject,'String')) returns contents of dDrEdit as a double
val = round(str2double(get(hObject, 'String')));
if ( isnan( val ) )
    set(hObject, 'String', num2str(handles.S_Manv.ddr));
    return
end
mindr = min(handles.S_Manv.dr);
maxdr = max(handles.S_Manv.dr);
handles.S_Manv.ddr = checkDval(val, maxdr - mindr);

set(hObject, 'String', num2str(handles.S_Manv.ddr));
handles.S_Manv.dr = mindr:handles.S_Manv.ddr:maxdr;
guidata(hObject, handles);

% --- Executes during object creation, after setting all properties.
function dDrEdit_CreateFcn(hObject, eventdata, handles)
% hObject    handle to dDrEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: edit controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end



function MaxDrEdit_Callback(hObject, eventdata, handles)
% hObject    handle to MaxDrEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of MaxDrEdit as text
%        str2double(get(hObject,'String')) returns contents of MaxDrEdit as a double
val = round(str2double(get(hObject, 'String')));
if ( isnan( val ) )
    set(hObject, 'String', num2str(max(handles.S_Manv.dr)));
    return
end
if ( val > handles.DrMax || val < min(handles.S_Manv.dr))
    set(hObject, 'String', num2str(max(handles.S_Manv.dr)));
    return
end
set(hObject, 'String', num2str(val));
mindr = min(handles.S_Manv.dr);
handles.S_Manv.ddr = checkDval(handles.S_Manv.ddr, val - mindr);
set(handles.dDrEdit, 'String', num2str(handles.S_Manv.ddr));
handles.S_Manv.dr = mindr:handles.S_Manv.ddr:val;

guidata(hObject, handles);

% --- Executes during object creation, after setting all properties.
function MaxDrEdit_CreateFcn(hObject, eventdata, handles)
% hObject    handle to MaxDrEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: edit controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end



function MinDrEdit_Callback(hObject, eventdata, handles)
% hObject    handle to MinDrEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of MinDrEdit as text
%        str2double(get(hObject,'String')) returns contents of MinDrEdit as a double
val = round(str2double(get(hObject, 'String')));
if ( isnan( val ) )
    set(hObject, 'String', num2str(min(handles.S_Manv.dr)));
    return
end
if ( val < handles.DrMin || val > max(handles.S_Manv.dr))
    set(hObject, 'String', num2str(min(handles.S_Manv.dr)));
    return
end
set(hObject, 'String', num2str(val));
maxdr = max(handles.S_Manv.dr);
handles.S_Manv.ddr = checkDval(handles.S_Manv.ddr, maxdr - val);
set(handles.dDrEdit, 'String', num2str(handles.S_Manv.ddr));
handles.S_Manv.dr = val:handles.S_Manv.ddr:maxdr;

guidata(hObject, handles);

% --- Executes during object creation, after setting all properties.
function MinDrEdit_CreateFcn(hObject, eventdata, handles)
% hObject    handle to MinDrEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: edit controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end

%% 副翼参数

function MinDaEdit_Callback(hObject, eventdata, handles)
% hObject    handle to MinDaEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of MinDaEdit as text
%        str2double(get(hObject,'String')) returns contents of MinDaEdit as a double
val = round(str2double(get(hObject, 'String')));
if ( isnan( val ) )
    set(hObject, 'String', num2str(min(handles.S_Manv.da)));
    return
end
if ( val < handles.DaMin || val > max(handles.S_Manv.da))
    set(hObject, 'String', num2str(min(handles.S_Manv.da)));
    return
end
set(hObject, 'String', num2str(val));
maxda = max(handles.S_Manv.da);
handles.S_Manv.dda = checkDval(handles.S_Manv.dda, maxda - val);
set(handles.dDaEdit, 'String', num2str(handles.S_Manv.dda));
handles.S_Manv.da = val:handles.S_Manv.dda:maxda;

guidata(hObject, handles);

% --- Executes during object creation, after setting all properties.
function MinDaEdit_CreateFcn(hObject, eventdata, handles)
% hObject    handle to MinDaEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: edit controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end



function MaxDaEdit_Callback(hObject, eventdata, handles)
% hObject    handle to MaxDaEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of MaxDaEdit as text
%        str2double(get(hObject,'String')) returns contents of MaxDaEdit as a double
val = round(str2double(get(hObject, 'String')));
if ( isnan( val ) )
    set(hObject, 'String', num2str(max(handles.S_Manv.da)));
    return
end
if ( val > handles.DaMax || val < min(handles.S_Manv.da))
    set(hObject, 'String', num2str(max(handles.S_Manv.da)));
    return
end
set(hObject, 'String', num2str(val));
minda = min(handles.S_Manv.da);
handles.S_Manv.dda = checkDval(handles.S_Manv.dda, val - minda);
set(handles.dDaEdit, 'String', num2str(handles.S_Manv.dda));
handles.S_Manv.da = minda:handles.S_Manv.dda:val;

guidata(hObject, handles);

% --- Executes during object creation, after setting all properties.
function MaxDaEdit_CreateFcn(hObject, eventdata, handles)
% hObject    handle to MaxDaEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: edit controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end



function dDaEdit_Callback(hObject, eventdata, handles)
% hObject    handle to dDaEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of dDaEdit as text
%        str2double(get(hObject,'String')) returns contents of dDaEdit as a double
val = round(str2double(get(hObject, 'String')));
if ( isnan( val ) )
    set(hObject, 'String', num2str(handles.S_Manv.dda));
    return
end
minda = min(handles.S_Manv.da);
maxda = max(handles.S_Manv.da);
handles.S_Manv.dda = checkDval(val, maxda - minda);

set(hObject, 'String', num2str(handles.S_Manv.dda));
handles.S_Manv.da = minda:handles.S_Manv.dda:maxda;
guidata(hObject, handles);

% --- Executes during object creation, after setting all properties.
function dDaEdit_CreateFcn(hObject, eventdata, handles)
% hObject    handle to dDaEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: edit controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end


%% 升降舵参数

function MinDeEdit_Callback(hObject, eventdata, handles)
% hObject    handle to MinDeEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of MinDeEdit as text
%        str2double(get(hObject,'String')) returns contents of MinDeEdit as a double
val = round(str2double(get(hObject, 'String')));
if ( isnan( val ) )
    set(hObject, 'String', num2str(min(handles.S_Manv.de)));
    return
end
if ( val < handles.DeMin || val > max(handles.S_Manv.de))
    set(hObject, 'String', num2str(min(handles.S_Manv.de)));
    return
end
set(hObject, 'String', num2str(val));
maxde = max(handles.S_Manv.de);
handles.S_Manv.dde = checkDval(handles.S_Manv.dde, maxde - val);
set(handles.dDeEdit, 'String', num2str(handles.S_Manv.dde));
handles.S_Manv.de = val:handles.S_Manv.dde:maxde;

guidata(hObject, handles);

% --- Executes during object creation, after setting all properties.
function MinDeEdit_CreateFcn(hObject, eventdata, handles)
% hObject    handle to MinDeEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: edit controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end



function MaxDeEdit_Callback(hObject, eventdata, handles)
% hObject    handle to MaxDeEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of MaxDeEdit as text
%        str2double(get(hObject,'String')) returns contents of MaxDeEdit as a double
val = round(str2double(get(hObject, 'String')));
if ( isnan( val ) )
    set(hObject, 'String', num2str(max(handles.S_Manv.de)));
    return
end
if ( val > handles.DeMax || val < min(handles.S_Manv.de))
    set(hObject, 'String', num2str(max(handles.S_Manv.de)));
    return
end
set(hObject, 'String', num2str(val));
minde = min(handles.S_Manv.de);
handles.S_Manv.dde = checkDval(handles.S_Manv.dde, val - minde);
set(handles.dDeEdit, 'String', num2str(handles.S_Manv.dde));
handles.S_Manv.de = minde:handles.S_Manv.dde:val;

guidata(hObject, handles);

% --- Executes during object creation, after setting all properties.
function MaxDeEdit_CreateFcn(hObject, eventdata, handles)
% hObject    handle to MaxDeEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: edit controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end



function dDeEdit_Callback(hObject, eventdata, handles)
% hObject    handle to dDeEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of dDeEdit as text
%        str2double(get(hObject,'String')) returns contents of dDeEdit as a double
val = round(str2double(get(hObject, 'String')));
if ( isnan( val ) )
    set(hObject, 'String', num2str(handles.S_Manv.dde));
    return
end
minde = min(handles.S_Manv.de);
maxde = max(handles.S_Manv.de);
handles.S_Manv.dde = checkDval(val, maxde - minde);

set(hObject, 'String', num2str(handles.S_Manv.dde));
handles.S_Manv.de = minde:handles.S_Manv.dde:maxde;
guidata(hObject, handles);

% --- Executes during object creation, after setting all properties.
function dDeEdit_CreateFcn(hObject, eventdata, handles)
% hObject    handle to dDeEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: edit controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end

%% 重心变化

function MinCGxEdit_Callback(hObject, eventdata, handles)
% hObject    handle to MinCGxEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of MinCGxEdit as text
%        str2double(get(hObject,'String')) returns contents of MinCGxEdit as a double
val = round(str2double(get(hObject, 'String')),2);
if ( isnan( val ) )
    set(hObject, 'String', num2str(min(handles.S_Manv.CGx)));
    return
end
if ( val < handles.CGxMin || val > max(handles.S_Manv.CGx))
    set(hObject, 'String', num2str(min(handles.S_Manv.CGx)));
    return
end
set(hObject, 'String', num2str(val));
maxCGx = max(handles.S_Manv.CGx);
handles.S_Manv.dCGx = checkDval(handles.S_Manv.dCGx, maxCGx - val);
set(handles.dCGxEdit, 'String', num2str(handles.S_Manv.dCGx));
handles.S_Manv.CGx = val:handles.S_Manv.dCGx:maxCGx;

guidata(hObject, handles);

% --- Executes during object creation, after setting all properties.
function MinCGxEdit_CreateFcn(hObject, eventdata, handles)
% hObject    handle to MinCGxEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: edit controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end



function MaxCGxEdit_Callback(hObject, eventdata, handles)
% hObject    handle to MaxCGxEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of MaxCGxEdit as text
%        str2double(get(hObject,'String')) returns contents of MaxCGxEdit as a double
val = round(str2double(get(hObject, 'String')),2);
if ( isnan( val ) )
    set(hObject, 'String', num2str(max(handles.S_Manv.CGx)));
    return
end
if ( val > handles.CGxMax || val < min(handles.S_Manv.CGx))
    set(hObject, 'String', num2str(max(handles.S_Manv.CGx)));
    return
end
set(hObject, 'String', num2str(val));
minCGx = min(handles.S_Manv.CGx);
handles.S_Manv.dCGx = checkDval(handles.S_Manv.dCGx, val - minCGx);
set(handles.dCGxEdit, 'String', num2str(handles.S_Manv.dCGx));
handles.S_Manv.CGx = minCGx:handles.S_Manv.dCGx:val;

guidata(hObject, handles);

% --- Executes during object creation, after setting all properties.
function MaxCGxEdit_CreateFcn(hObject, eventdata, handles)
% hObject    handle to MaxCGxEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: edit controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end



function dCGxEdit_Callback(hObject, eventdata, handles)
% hObject    handle to dCGxEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of dCGxEdit as text
%        str2double(get(hObject,'String')) returns contents of dCGxEdit as a double
val = str2double(get(hObject, 'String'));
if ( isnan( val ) )
    set(hObject, 'String', num2str(handles.S_Manv.dCGx));
    return
end
minCGx = min(handles.S_Manv.CGx);
maxCGx = max(handles.S_Manv.CGx);
handles.S_Manv.dCGx = checkDval(val, maxCGx - minCGx);

set(hObject, 'String', num2str(handles.S_Manv.dCGx));
handles.S_Manv.CGx = minCGx:handles.S_Manv.dCGx:maxCGx;
guidata(hObject, handles);

% --- Executes during object creation, after setting all properties.
function dCGxEdit_CreateFcn(hObject, eventdata, handles)
% hObject    handle to dCGxEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: edit controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end



function MinCGyEdit_Callback(hObject, eventdata, handles)
% hObject    handle to MinCGyEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of MinCGyEdit as text
%        str2double(get(hObject,'String')) returns contents of MinCGyEdit as a double
val = round(str2double(get(hObject, 'String')),2);
if ( isnan( val ) )
    set(hObject, 'String', num2str(min(handles.S_Manv.CGy)));
    return
end
if ( val < handles.CGyMin || val > max(handles.S_Manv.CGy))
    set(hObject, 'String', num2str(min(handles.S_Manv.CGy)));
    return
end
set(hObject, 'String', num2str(val));
maxCGy = max(handles.S_Manv.CGy);
handles.S_Manv.dCGy = checkDval(handles.S_Manv.dCGy, maxCGy - val);
set(handles.dCGyEdit, 'String', num2str(handles.S_Manv.dCGy));
handles.S_Manv.CGy = val:handles.S_Manv.dCGy:maxCGy;

guidata(hObject, handles);

% --- Executes during object creation, after setting all properties.
function MinCGyEdit_CreateFcn(hObject, eventdata, handles)
% hObject    handle to MinCGyEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: edit controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end



function MaxCGyEdit_Callback(hObject, eventdata, handles)
% hObject    handle to MaxCGyEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of MaxCGyEdit as text
%        str2double(get(hObject,'String')) returns contents of MaxCGyEdit as a double
val = round(str2double(get(hObject, 'String')),2);
if ( isnan( val ) )
    set(hObject, 'String', num2str(max(handles.S_Manv.CGy)));
    return
end
if ( val > handles.CGyMax || val < min(handles.S_Manv.CGy))
    set(hObject, 'String', num2str(max(handles.S_Manv.CGy)));
    return
end
set(hObject, 'String', num2str(val));
minCGy = min(handles.S_Manv.CGy);
handles.S_Manv.dCGy = checkDval(handles.S_Manv.dCGy, val - minCGy);
set(handles.dCGyEdit, 'String', num2str(handles.S_Manv.dCGy));
handles.S_Manv.CGy = minCGy:handles.S_Manv.dCGy:val;

guidata(hObject, handles);

% --- Executes during object creation, after setting all properties.
function MaxCGyEdit_CreateFcn(hObject, eventdata, handles)
% hObject    handle to MaxCGyEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: edit controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end



function dCGyEdit_Callback(hObject, eventdata, handles)
% hObject    handle to dCGyEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of dCGyEdit as text
%        str2double(get(hObject,'String')) returns contents of dCGyEdit as a double
val = round(str2double(get(hObject, 'String')));
if ( isnan( val ) )
    set(hObject, 'String', num2str(handles.S_Manv.dCGy));
    return
end
minCGy = min(handles.S_Manv.CGy);
maxCGy = max(handles.S_Manv.CGy);
handles.S_Manv.dCGy = checkDval(val, maxCGy - minCGy);

set(hObject, 'String', num2str(handles.S_Manv.dCGy));
handles.S_Manv.CGy = minCGy:handles.S_Manv.dCGy:maxCGy;
guidata(hObject, handles);

% --- Executes during object creation, after setting all properties.
function dCGyEdit_CreateFcn(hObject, eventdata, handles)
% hObject    handle to dCGyEdit (see GCBO)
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
if ( ~isequal(handles.S_Manv, StabAnlys.S_Manv))
    handles.IsFigSettingChanged = 1;
    StabAnlys.S_Manv = handles.S_Manv;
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

% 间隔输入检查

%% 创建复选框
function CreateCheckBox( ParentObject, rudders, selected_rudders)

num = length(rudders); %舵面数

numx = 2; numy = ceil(num/numx);

% 复选框排版， 暂定一排两个， 可动态规划
yt = 0.04; yb = 0.04;
xl = 0.1; xr = 0.02;
gapx = (1 - xl - xr)/(5*numx + 1*(numx - 1));  w = gapx * 5/1;

gapy = (1 - yt - yb)/(5*numy + 2*(numy - 1)); h = gapy * 5/2;
if ( h > 0.5*w )
    h = 0.6 * w;
    gapy = h * 2/5;
else
end

for i = 1:num
    row = ceil(i/numx);
    if( mod(i,numx) )
        col = mod(i,numx);
    else
        col = numx;
    end
    x = (1 - xl - xr)/2 + xl - (gapx + w)*(col - ((numx + 1)/2)) - w/2;  % 横向位置
    y = (1 - yt - yb)/2 + yb - (gapy + h)*(row - ((numy + 1)/2)) - h/2;  % 竖向位置
    str = char(rudders(i));
    if ( ismember(str, selected_rudders) )
        val = 1;
    else
        val = 0;
    end
    cb = uicontrol('Style', 'checkbox', 'Parent', ParentObject,'Units', 'normalized','Position', [x y w h],...
        'FontName', 'TimesNewRoman', 'FontWeight', 'bold','FontSize', 12,...
        'Tag', [str, 'CheckBox'], 'String', str, 'Value', val,...
        'Callback', @CheckBoxCallback);
end
        

% 复选框回调函数

function CheckBoxCallback(hObject, callbackdata)
handles = guidata(hObject);
str = get(hObject, 'String');
val = get(hObject, 'Value');
if ( ~isempty(regexpi(str, 'de')))
    if (val)
        handles.S_Manv.de_selected = union(handles.S_Manv.de_selected, cellstr(str));
    else
        handles.S_Manv.de_selected = setxor(handles.S_Manv.de_selected, cellstr(str));
    end
elseif ( ~isempty(regexpi(str, 'da')))
    if (val)
        handles.S_Manv.da_selected = union(handles.S_Manv.da_selected, cellstr(str));
    else
        handles.S_Manv.da_selected = setxor(handles.S_Manv.da_selected, cellstr(str));
    end
elseif ( ~isempty(regexpi(str, 'dr')))
    if (val)
        handles.S_Manv.dr_selected = union(handles.S_Manv.dr_selected, cellstr(str));
    else
        handles.S_Manv.dr_selected = setxor(handles.S_Manv.dr_selected, cellstr(str));
    end
else
end
guidata(hObject, handles);
