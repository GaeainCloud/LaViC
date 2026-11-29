function varargout = TrimLim_UI(varargin)
% TRIMLIM_UI MATLAB code for TrimLim_UI.fig
%      TRIMLIM_UI, by itself, creates a new TRIMLIM_UI or raises the existing
%      singleton*.
%
%      H = TRIMLIM_UI returns the handle to a new TRIMLIM_UI or the handle to
%      the existing singleton*.
%
%      TRIMLIM_UI('CALLBACK',hObject,eventData,handles,...) calls the local
%      function named CALLBACK in TRIMLIM_UI.M with the given input arguments.
%
%      TRIMLIM_UI('Property','Value',...) creates a new TRIMLIM_UI or raises the
%      existing singleton*.  Starting from the left, property value pairs are
%      applied to the GUI before TrimLim_UI_OpeningFcn gets called.  An
%      unrecognized property name or invalid value makes property application
%      stop.  All inputs are passed to TrimLim_UI_OpeningFcn via varargin.
%
%      *See GUI Options on GUIDE's Tools menu.  Choose "GUI allows only one
%      instance to run (singleton)".
%
% See also: GUIDE, GUIDATA, GUIHANDLES

% Edit the above text to modify the response to help TrimLim_UI

% Last Modified by GUIDE v2.5 26-Nov-2021 16:20:24

% Begin initialization code - DO NOT EDIT
gui_Singleton = 1;
gui_State = struct('gui_Name',       mfilename, ...
                   'gui_Singleton',  gui_Singleton, ...
                   'gui_OpeningFcn', @TrimLim_UI_OpeningFcn, ...
                   'gui_OutputFcn',  @TrimLim_UI_OutputFcn, ...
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

% 2021/09/07 黄思策 添加了包线计算函数//修改了警告弹窗信息

% --- Executes just before TrimLim_UI is made visible.
function TrimLim_UI_OpeningFcn(hObject, eventdata, handles, varargin)
% This function has no output args, see OutputFcn.
% hObject    handle to figure
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)
% varargin   command line arguments to TrimLim_UI (see VARARGIN)

% Choose default command line output for TrimLim_UI
handles.output = hObject;

% Update handles structure
guidata(hObject, handles);

% UIWAIT makes TrimLim_UI wait for user response (see UIRESUME)
% uiwait(handles.figure1);
%% 全局变量申明
% 状态控制变量
global TrmLn trimlin_states CtrlDev_State
% 飞行器目标路径
global vehicle_path gui_path 
% 飞行器参数与性能计算结果
global mass_info rotor_info fixero_info eng_info over_all_info globals
% 绘制图形句柄
global FigHdl
% 飞行阶段配置
global FlightPhaseConfig
if (isempty(trimlin_states) || trimlin_states==0)
	%若未初始化首先初始化参数
    try
        cd([vehicle_path,'\SIM']);
        XCTrimLinInit;
        cd(gui_path);
        trimlin_states   = 0;
	catch ME
        msgbox(ME.message, 'Error','error');
        cd(gui_path);
        return;
    end
end
%% 将base空间参数导入
mass_info            = evalin('base', 'mass_info');
TrmLn        	= evalin('base', 'TrmLn');
rotor_info      = evalin('base', 'rotor_info');
fixero_info          = evalin('base', 'fixero_info');
% eng_info        = evalin('base', 'eng_info');
% over_all_info   = evalin('base', 'over_all_info');
vehicle_path    = evalin('base', 'vehicle_path');
% globals         = evalin('base', 'globals');
gui_path        = evalin('base', 'gui_path');
FigHdl          = evalin('base', 'FigHdl');

%%初始化默认为人工选点0
set(handles.ManualPkRdBttn,'value',1);
set(handles.MousePkRdBttn,'value',0);
set(handles.AutoPkRdBttn,'value',0);
set(handles.TrimAltEdit,'Enable','on');
set(handles.TrimVelEdit,'Enable','on');
set(handles.TrimPtsManualBttn,'Enable','on');
set(handles.TrimPtsSlider,'Enable','off');
set(handles.TrimPtsAutoBttn,'Enable','off');
%% 强制刷新表格,不显示数据
set(handles.TrimPtsTable,'Data','');
%% 设置选择模式
if(TrmLn.PtPkMode)
    set(handles.ManualPkRdBttn,'value',1);
    set(handles.MousePkRdBttn,'value',0);
    set(handles.AutoPkRdBttn,'value',0);
    %%将控件激活或者禁用
    set(handles.TrimAltEdit,'Enable','on');
    set(handles.TrimVelEdit,'Enable','on');
    set(handles.TrimPtsManualBttn,'Enable','off'); 
    set(handles.TrimPtsSlider,'Enable','off');
    set(handles.TrimPtsAutoBttn,'Enable','off');
end
%% 设置默认飞行阶段
try 
    FlightPhaseConfig = evalin('base', 'FlightPhaseConfig');
catch
    FlightPhaseConfig.Value = get(handles.ConfMenu, 'Value');
    if(FlightPhaseConfig.Value == 1)
        FlightPhaseConfig.MultiCopterFlag = 1;
        FlightPhaseConfig.FixedWingFlag = 0;
    elseif(FlightPhaseConfig.Value == 2)
        FlightPhaseConfig.MultiCopterFlag = 1;
        FlightPhaseConfig.FixedWingFlag = 1;
    else
        FlightPhaseConfig.MultiCopterFlag = 0;
        FlightPhaseConfig.FixedWingFlag = 1;
    end
end
set(handles.ConfMenu, 'Value', FlightPhaseConfig.Value);
assignin('base','FlightPhaseConfig', FlightPhaseConfig);
%% 绘制飞行包线
UpdateEnvelope(handles);
PlotEnvelope(hObject, eventdata, handles);
%% 绘制各窗口边界
PlotBoundry(hObject, eventdata, handles);
%% 检查是否已经有历史设计点，如果有则绘制出来
if(TrmLn.NTrimPts>0)
    for i=1:TrmLn.NTrimPts
        axes(handles.EnvelopeAxes);
        FigHdl.Pts(i)      = plot(TrmLn.VVel(i),TrmLn.VAlt(i),'*');
     	if ~isnan(TrmLn.VTrimTheta(i)) 
            axes(handles.TrimThetaAxes);
            FigHdl.TrimTheta(i)= plot(i,TrmLn.VTrimTheta(i),'v');
        end
        if ~isnan(TrmLn.VTrimPhi(i)) 
            axes(handles.TrimPhiAxes);
            FigHdl.TrimPhi(i)  = plot(i,TrmLn.VTrimPhi(i),'v');
        end
        if ~isnan(TrmLn.VTrimPrs(i)) 
            axes(handles.TrimPrsAxes);
            FigHdl.TrimPrs(i)  = plot(i,TrmLn.VTrimPrs(i),'v');
        end
        if ~isnan(TrmLn.VTrimDaCmd(i)) 
            axes(handles.TrimDaCmdAxes);
            FigHdl.TrimDaCmd(i) = plot(i,TrmLn.VTrimDaCmd(i),'v');
        end
        if ~isnan(TrmLn.VTrimDeCmd(i)) 
            axes(handles.TrimDeCmdAxes);
            FigHdl.TrimDeCmd(i) = plot(i,TrmLn.VTrimDeCmd(i),'v');
        end
         if ~isnan(TrmLn.VTrimDrCmd(i)) 
            axes(handles.TrimDrCmdAxes);
            FigHdl.TrimDrCmd(i) = plot(real(TrmLn.Teig_prim(:,:,i)),...
                                    imag(TrmLn.Teig_prim(:,:,i)),'x');
         end
        if ~isnan(TrmLn.VTrimThrCmd(i)) 
            axes(handles.TrimThrCmdAxes);
            FigHdl.TrimThrCmd(i) = plot(i,TrmLn.VTrimThrCmd(i),'*');
        end
         if ~isnan(TrmLn.VTrimDaCmd(i)) 
            axes(handles.TrimPZMap);
            FigHdl.PZMap(i) = plot(real(TrmLn.Teig_prim(:,:,i)),...
                                    imag(TrmLn.Teig_prim(:,:,i)),'x');
         end
    end  
% 表格
    table_hv_data   = [TrmLn.Model(1:TrmLn.NTrimPts),...
                   TrmLn.VVel(1:TrmLn.NTrimPts),...
                   TrmLn.VAlt(1:TrmLn.NTrimPts),...
                   TrmLn.Vgamma0(1:TrmLn.NTrimPts),...
                   TrmLn.VNzw(1:TrmLn.NTrimPts),...
                   TrmLn.VBeta0(1:TrmLn.NTrimPts),...
                   TrmLn.Vr0(1:TrmLn.NTrimPts),...
                    ~isnan(TrmLn.VTrimDaCmd(1:TrmLn.NTrimPts))];

    % 添加表格内容[Vel Alt Gamma Nz]
    Colname={'配平模式','空速(m/s)','海高(m)','航迹角(deg)','法向过载','侧滑/滚转角(deg)','回转速率(deg/s)','配平状态'};
    set(handles.TrimPtsTable,'ColumnName',Colname,'Data',table_hv_data);
else
    % 添加表格内容[Vel Alt Gamma Nz]
    Colname={'配平模式','空速(m/s)','海高(m)','航迹角(deg)','法向过载','侧滑/滚转角(deg)','回转速率(deg/s)','配平状态'};
    set(handles.TrimPtsTable,'ColumnName',Colname);
end
assignin('base','FigHdl', FigHdl);
%% 更新所有点是否全部配平的状态量CtrlDev_State
CtrlDev_State = ((sum(~isnan(TrmLn.VTrimDaCmd(1:TrmLn.NTrimPts)))==TrmLn.NTrimPts)&&(TrmLn.CrntPtNum>0));
assignin('base','CtrlDev_State', CtrlDev_State);


% --- Outputs from this function are returned to the command line.
function varargout = TrimLim_UI_OutputFcn(hObject, eventdata, handles) 
% varargout  cell array for returning output args (see VARARGOUT);
% hObject    handle to figure
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Get default command line output from handles structure
varargout{1} = handles.output;


% --- Executes on selection change in ConfPopMenu.
function ConfPopMenu_Callback(hObject, eventdata, handles)
% hObject    handle to ConfPopMenu (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: contents = cellstr(get(hObject,'String')) returns ConfPopMenu contents as cell array
%        contents{get(hObject,'Value')} returns selected item from ConfPopMenu


% --- Executes during object creation, after setting all properties.
function ConfPopMenu_CreateFcn(hObject, eventdata, handles)
% hObject    handle to ConfPopMenu (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: popupmenu controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end

% --- Executes on selection change in MsslNumPopMenu.
function MsslNumPopMenu_Callback(hObject, eventdata, handles)
% hObject    handle to MsslNumPopMenu (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: contents = cellstr(get(hObject,'String')) returns MsslNumPopMenu contents as cell array
%        contents{get(hObject,'Value')} returns selected item from MsslNumPopMenu

% 暂且保留此项功能

% --- Executes during object creation, after setting all properties.
function MsslNumPopMenu_CreateFcn(hObject, eventdata, handles)
% hObject    handle to MsslNumPopMenu (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: popupmenu controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end

% --- Executes on selection change in EnergyMass.
function RocketMass_Callback(hObject, eventdata, handles)
% hObject    handle to EnergyMass (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of EnergyMass as text
%        str2double(get(hObject,'String')) returns contents of EnergyMass as a double


% --- Executes during object creation, after setting all properties.
function EnergyMass_CreateFcn(hObject, eventdata, handles)
% hObject    handle to EnergyMass (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: edit controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end


% --- Executes on button press in CfgConfirmBttn.
function CfgConfirmBttn_Callback(hObject, eventdata, handles)
% hObject    handle to CfgConfirmBttn (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)


function TrimAltEdit_Callback(hObject, eventdata, handles)
% hObject    handle to TrimAltEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of TrimAltEdit as text
%        str2double(get(hObject,'String')) returns contents of TrimAltEdit as a double


% --- Executes during object creation, after setting all properties.
function TrimAltEdit_CreateFcn(hObject, eventdata, handles)
% hObject    handle to TrimAltEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: edit controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end



function TrimVelEdit_Callback(hObject, eventdata, handles)
% hObject    handle to TrimVelEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of TrimVelEdit as text
%        str2double(get(hObject,'String')) returns contents of TrimVelEdit as a double


% --- Executes during object creation, after setting all properties.
function TrimVelEdit_CreateFcn(hObject, eventdata, handles)
% hObject    handle to TrimVelEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: edit controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end


% --- Executes on slider movement.
function TrimPtsSlider_Callback(hObject, eventdata, handles)
% hObject    handle to TrimPtsSlider (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'Value') returns position of slider
%        get(hObject,'Min') and get(hObject,'Max') to determine range of slider
global TrmLn
TrmLn.AutoPtDens    = get(hObject,'Value')*5;
assignin('base','TrmLn', TrmLn);

% --- Executes during object creation, after setting all properties.
function TrimPtsSlider_CreateFcn(hObject, eventdata, handles)
% hObject    handle to TrimPtsSlider (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: slider controls usually have a light gray background.
if isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor',[.9 .9 .9]);
end


% --- Executes on button press in TrimPtsAutoBttn.
function TrimPtsAutoBttn_Callback(hObject, eventdata, handles)
% hObject    handle to TrimPtsAutoBttn (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)
global TrmLn PFM vehicle_path gui_path FigHdl
% 每次自动选点之前都先清除历史数据
RemovePts(handles,1,TrmLn.MaxTrimPts);
% 根据密度要求计算点数
NTrimPts    	= TrmLn.MaxTrimPts * TrmLn.AutoPtDens - TrmLn.NTrimPts;
%最少5个点
if(NTrimPts<9)
    NTrimPts   = 9;
end
% 高度标准参考个数8，速度标准参考个数5
NAuto_Alt   = round(sqrt(NTrimPts));
NAuto_Vel   = ceil(NTrimPts/NAuto_Alt);

NAuto_Alt   = 8;
% NAuto_Vel   = 20;
% 临时测试
VAlt        = linspace(0,max(PFM.TAltEnvelope)-0.1,NAuto_Alt);
VVel        = linspace(0,max(PFM.TVelEnvelope),NAuto_Vel);
% 按点数生成等速压点阵
cd([vehicle_path,'\SIM']);
PFM.TempGround = 20;
TVel    = GetTblVel(VAlt,VVel,NAuto_Alt,NAuto_Vel,PFM.TempGround);
TAlt    = VAlt'*ones(1,NAuto_Vel);
cd(gui_path);
% 处理包线外点
% NEnvlp  = length(PFM.VThtEnvlp);
for j=NAuto_Vel:-1:1
    for i=NAuto_Alt:-1:1
        Alt     = TAlt(i,j);
        Vel     = TVel(i,j);
        is_inside = IsInEnvelope(Vel,Alt);
        if(~is_inside)
            TVel(i,j)   = NaN;
            TAlt(i,j)   = NaN;
        end
    end
end
%

% 更新点数
TrmLn.TVel  = TVel;
TrmLn.TAlt  = TAlt;

% 绘制设计点
axes(handles.EnvelopeAxes);
for i=1:1:NAuto_Alt
    for j=1:1:NAuto_Vel
      	Alt     = TAlt(i,j);
        Vel     = TVel(i,j);
        if(~isnan(TAlt(i,j)))
            TrmLn.NTrimPts 	= TrmLn.NTrimPts + 1;
            TrmLn.VVel(TrmLn.NTrimPts) = Vel;
            TrmLn.VAlt(TrmLn.NTrimPts) = Alt;
            TrmLn.Model(TrmLn.NTrimPts) = TrmLn.constraint;
            FigHdl.Pts(TrmLn.NTrimPts)  = plot(Vel,Alt,'*');
        end
    end
end
% 更新表格内容
table_hv_data   = [TrmLn.Model(1:TrmLn.NTrimPts),...
                   TrmLn.VVel(1:TrmLn.NTrimPts),...
                   TrmLn.VAlt(1:TrmLn.NTrimPts),...
                   TrmLn.Vgamma0(1:TrmLn.NTrimPts),...
                   TrmLn.VNzw(1:TrmLn.NTrimPts),...
                   TrmLn.VBeta0(1:TrmLn.NTrimPts),...
                   TrmLn.Vr0(1:TrmLn.NTrimPts),...
                   ~isnan(TrmLn.VTrimDaCmd(1:TrmLn.NTrimPts))];
% 添加表格内容[Vel Alt Gamma Nz]
set(handles.TrimPtsTable,'Data',table_hv_data);
assignin('base','TrmLn', TrmLn);
assignin('base','FigHdl', FigHdl);
%% 更新所有点是否全部配平的状态量CtrlDev_State
CtrlDev_State = ((sum(~isnan(TrmLn.VTrimDaCmd(1:TrmLn.NTrimPts)))==TrmLn.NTrimPts)&&(TrmLn.CrntPtNum>0));
assignin('base','CtrlDev_State', CtrlDev_State);

% --- Executes on selection change in TrimModePopMenu.
function TrimModePopMenu_Callback(hObject, eventdata, handles)
% hObject    handle to TrimModePopMenu (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: contents = cellstr(get(hObject,'String')) returns TrimModePopMenu contents as cell array
%        contents{get(hObject,'Value')} returns selected item from TrimModePopMenu
global TrmLn
% 配平模式constraint
% 1，1g平飞
% 2，俯冲
% 3，定常盘旋
TrmLn.constraint  = get(handles.TrimModePopMenu,'Value');
assignin('base','TrmLn', TrmLn);

% --- Executes during object creation, after setting all properties.
function TrimModePopMenu_CreateFcn(hObject, eventdata, handles)
% hObject    handle to TrimModePopMenu (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: popupmenu controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end


% --- Executes on button press in TrimLinSlctPushBttn.
function TrimLinSlctPushBttn_Callback(hObject, eventdata, handles)
% hObject    handle to TrimLinSlctPushBttn (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)
global TrmLn vehicle_path gui_path CtrlDev_State 
if(TrmLn.CrntPtNum<=0)
    return;
end
%% 提示信息——若速度、高度值有空数据时，提示删除设计点
% if (isnan(TrmLn.VVel(TrmLn.CrntPtNum))||isnan(TrmLn.VAlt(TrmLn.CrntPtNum)))    
%    warndlg('高度值或速度值是空数据，请删除该设计点','警告','modal');
%    return;
% end
%% 配平提示进度
TrimLinSglwait       = waitbar(0.5,'正在对选定点进行配平线化，请稍等...');
%% 调用TrimLin函数
cd([vehicle_path,'\SIM']);
AHtrimlin(TrmLn.CrntPtNum);
cd(gui_path);
%
waitbar(1,TrimLinSglwait,'已完成配平线化，等待绘图!');
pause(1.0);
%% 调用更新结果绘图
PlotTrimResult(hObject, eventdata, handles);
PlotBoundry(hObject, eventdata, handles);
close(TrimLinSglwait);
%% 更新控制器设计阶段为配平完成
CtrlDev_State = ((sum(~isnan(TrmLn.VTrimDaCmd(1:TrmLn.NTrimPts)))==TrmLn.NTrimPts)&&(TrmLn.CrntPtNum>0));
% 更新表格内容
table_hv_data   = [TrmLn.Model(1:TrmLn.NTrimPts),...
                   TrmLn.VVel(1:TrmLn.NTrimPts),...
                   TrmLn.VAlt(1:TrmLn.NTrimPts),...
                   TrmLn.Vgamma0(1:TrmLn.NTrimPts),...
                   TrmLn.VNzw(1:TrmLn.NTrimPts),...
                   TrmLn.VBeta0(1:TrmLn.NTrimPts),...
                   TrmLn.Vr0(1:TrmLn.NTrimPts),...
                    ~isnan(TrmLn.VTrimDaCmd(1:TrmLn.NTrimPts))];
% 添加表格内容[Vel Alt Gamma Nz]
set(handles.TrimPtsTable,'Data',table_hv_data);
%%
assignin('base','CtrlDev_State', CtrlDev_State);

% --- Executes on button press in TrimLinAllPushBttn.
function TrimLinAllPushBttn_Callback(hObject, eventdata, handles)
% hObject    handle to TrimLinAllPushBttn (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)
global TrmLn vehicle_path gui_path CtrlDev_State
if(TrmLn.CrntPtNum<=0)
    return;
end
disp('正在批量配平线化....');
% 配平提示进度
TrimLinAllwait       = waitbar(0.1,'正在批量配平线化处理，请稍等...');
%
cd([vehicle_path,'\SIM']);
for i=1:TrmLn.NTrimPts
    %只配平未配平点
    if(isnan(TrmLn.VTrimDaCmd(i)))
        TrmLn.CrntPtNum     = i;
        AHtrimlin(TrmLn.CrntPtNum);
        waitbar(max(0.1,i/TrmLn.NTrimPts),TrimLinAllwait,'正在批量配平线化处理，请稍等...');
    end
end
cd(gui_path);
%
waitbar(1,TrimLinAllwait,'已完成批量配平线化，等待绘图!');
pause(0.5);
%% 调用更新结果绘图
PlotBoundry(hObject, eventdata, handles);
%
close(TrimLinAllwait);
disp('完成批量配平线化！');
%% 更新控制器设计阶段为配平完成
CtrlDev_State = ((sum(~isnan(TrmLn.VTrimDaCmd(1:TrmLn.NTrimPts)))==TrmLn.NTrimPts)&&(TrmLn.CrntPtNum>0));
%%
assignin('base','CtrlDev_State', CtrlDev_State);


function TrimMaxPtEdit_Callback(~, eventdata, handles)
% hObject    handle to TrimMaxPtEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of TrimMaxPtEdit as text
%        str2double(get(hObject,'String')) returns contents of TrimMaxPtEdit as a double
global TrmLn
MaxTrimPts  	= str2double(get(handles.TrimMaxPtEdit,'String'));
DelMaxPts       = MaxTrimPts - TrmLn.MaxTrimPts;
%
if(DelMaxPts>0)
%% 若增加则在后面增加初始申请值
   AddSpace(handles,DelMaxPts,MaxTrimPts);
elseif(DelMaxPts<0)
%% 若减少则弹出对话框询问，若要删除则由后向前删除，否则无操作
% 删除相应的矩阵与显示Remove(）函数 
    RemoveSpace(handles,MaxTrimPts);
else
    return;
end
TrmLn.MaxTrimPts =  MaxTrimPts;
assignin('base','TrmLn', TrmLn);

% --- Executes during object creation, after setting all properties.
function TrimMaxPtEdit_CreateFcn(hObject, eventdata, handles)
% hObject    handle to TrimMaxPtEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: edit controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end
%---------------------------------------------------------------------

%%  ---------- 绘制飞行包线----------------------------------------------------2021/09/07
function PlotEnvelope(hObject, eventdata, handles)
global PFM FlightPhaseConfig
% PFM       	= evalin('base', 'PFM');
axes(handles.EnvelopeAxes);
cla;
% Strlegend = {};
grid on;
hold on;
alpha(0.5);
plot(PFM.TVelEnvelope,PFM.TAltEnvelope,'--k','LineWidth',4);
xlabel('空速Vc(m/s)','Color',[1 0 1]);
ylabel('高度Alt(m)','Color',[1 0 1]);
title('飞行包线与设计点','FontSize',14,'FontWeight','bold');

%% ------------------------删除指定点与数据----------------------------------
function IsRemoved  = RemovePts(handles,RmvFrom,RmvTo)
global TrmLn FigHdl CtrlDev_State 
% 弹出对话框提示是否需要删除已选择或设计点
IsRemoved   = 0;
if(TrmLn.NTrimPts>0)
    qstring = '确定要删除已选择或配平点？';
    choice = questdlg(qstring,'删除询问','是','否','否');
    if(choice=='否')
        return;
    end
else
    IsRemoved   = -1;
    return;
end
if(RmvFrom>TrmLn.MaxTrimPts || RmvTo>TrmLn.MaxTrimPts || RmvFrom<1)
    display('超出数量边界限制！');
    return;
end
if(RmvFrom>RmvTo)
    display('输入移除序号顺序错误！');
    return;
end

IsRemoved   = 1;
%若删除量大于当前总量，后续操作无意义
if(RmvTo>TrmLn.NTrimPts)
    RmvTo   = TrmLn.NTrimPts;
end
% 清除指定范围内参数
for i = RmvFrom:1:RmvTo
%% 清理绘图句柄
    if(FigHdl.Pts(i)~=0)
        delete(FigHdl.Pts(i));
    end
    if(FigHdl.TrimTheta(i)~=0)
        delete(FigHdl.TrimTheta(i));
    end
    if(FigHdl.TrimPhi(i)~=0)
        delete(FigHdl.TrimPhi(i));
    end
    if(FigHdl.TrimPrs(i)~=0)
        delete(FigHdl.TrimPrs(i));
    end
    if(FigHdl.TrimDaCmd(i)~=0)
        delete(FigHdl.TrimDaCmd(i));
    end
    if(FigHdl.TrimDeCmd(i)~=0)
        delete(FigHdl.TrimDeCmd(i));
    end
    if(FigHdl.TrimDrCmd(i)~=0)
        delete(FigHdl.TrimDrCmd(i));
    end
    if(FigHdl.TrimThrCmd(i)~=0)
        delete(FigHdl.TrimThrCmd(i));
    end
    if(FigHdl.PZMap(i)~=0)
        delete(FigHdl.PZMap(i));
    end
    
    FigHdl.Pts(i)               = 0;
    FigHdl.TrimTheta(i)      	= 0;
    FigHdl.TrimPhi(i)           = 0;
    FigHdl.TrimPrs(i)           = 0;
    FigHdl.TrimDaCmd(i)      	= 0;
    FigHdl.TrimDeCmd(i)        = 0;
    FigHdl.TrimDrCmd(i)        = 0;
    FigHdl.TrimThrCmd(i)        = 0;
    FigHdl.PZMap(i)             = 0;
   
    TrmLn.Model(i)          	= 0;
    TrmLn.VVel(i)               = NaN;
    TrmLn.VAlt(i)               = NaN;
    TrmLn.Vgamma0(i)          	= 0;
    TrmLn.VNzw(i)               = 1;
    TrmLn.VBeta0(i)           	= 0;
    TrmLn.Vr0(i)                = 0;
    
   	TrmLn.VTrimPhi(i)        	= NaN;
    TrmLn.VTrimTheta(i)       	= NaN;
    TrmLn.VTrimPrs(i)          	= NaN;
    
    TrmLn.VTrimDaCmd(i)          	= NaN;
    TrmLn.VTrimDeCmd(i)          	= NaN;
    TrmLn.VTrimDrCmd(i)          	= NaN;
    TrmLn.VTrimThrCmd(i)          	= NaN;

    TrmLn.VVc0(i)               = NaN;  
    TrmLn.VAlpha0(i)        	= NaN;

    
    TrmLn.uvw(:,:,i)           = NaN(3,1);
    TrmLn.xyz(:,:,i)           = NaN(3,1);
    TrmLn.pqr(:,:,i)           = NaN(3,1);
    TrmLn.euler(:,:,i)         = NaN(3,1);
    
    TrmLn.gamma0(i)         = NaN;
    TrmLn.Alpha0(i)         = NaN;
    TrmLn.beta0(i)          = NaN;
    TrmLn.FAero(i)          = NaN;
    TrmLn.FMotor(i)         = NaN;
    TrmLn.FMotor_1(i)       = NaN;
    TrmLn.FMotor_2(i)       = NaN;
    
    
    % 申请线化结果存储空间
    TrmLn.TA_prim(:,:,i)        = zeros(9,9);
    TrmLn.Teig_prim(:,:,i)    	= NaN*ones(9,1);
    
    TrmLn.TA_cas(:,:,i)             = zeros(9,9);
    TrmLn.TB_cas(:,:,i)             = zeros(9,3);
    TrmLn.TC_cas(:,:,i)             = zeros(10,9);
    TrmLn.TD_cas(:,:,i)             = zeros(10,3);

    TrmLn.TA_cas_lon(:,:,i)	        = zeros(4,4);
    TrmLn.TB_cas_lon(:,:,i)      	= zeros(4,2);
    TrmLn.TA_cas_lat(:,:,i)	        = zeros(5,5);
    TrmLn.TB_cas_lat(:,:,i)     	= zeros(5,2);
    TrmLn.Teig_cas_lon(:,:,i)       = NaN(4,1);
    TrmLn.Teig_cas_lat(:,:,i)       = NaN(5,1);
    
    TrmLn.TA_lon(:,:,i)             = zeros(9,9);
    TrmLn.TB_lon(:,:,i)             = zeros(9,3);
    TrmLn.TC_lon(:,:,i)             = zeros(13,9);
    TrmLn.TD_lon(:,:,i)             = zeros(13,3);

    TrmLn.TA_lat(:,:,i)             = zeros(9,9);
    TrmLn.TB_lat(:,:,i)             = zeros(9,3);
    TrmLn.TC_lat(:,:,i)             = zeros(12,9);
    TrmLn.TD_lat(:,:,i)             = zeros(12,3);
    
end
% 后续部分搬移
DeltaN   = RmvTo - RmvFrom + 1;
for i = RmvTo+1:TrmLn.NTrimPts
%% 整理句柄空间、存储空间
    FigHdl.Pts(i - DeltaN)   	= FigHdl.Pts(i);
    FigHdl.Pts(i)               = 0;
    FigHdl.TrimTheta(i - DeltaN)= FigHdl.TrimTheta(i);
    FigHdl.TrimTheta(i)      	= 0;
    FigHdl.TrimPhi(i - DeltaN)  = FigHdl.TrimPhi(i);
    FigHdl.TrimPhi(i)           = 0;
    FigHdl.TrimPrs(i - DeltaN)  = FigHdl.TrimPrs(i);
    FigHdl.TrimPrs(i)           = 0;
    FigHdl.TrimDaCmd(i - DeltaN) = FigHdl.TrimDaCmd(i);
    FigHdl.TrimDaCmd(i)      	= 0;
    FigHdl.TrimDeCmd(i - DeltaN) = FigHdl.TrimDeCmd(i);
    FigHdl.TrimDeCmd(i)      	= 0;
    FigHdl.TrimDrCmd(i - DeltaN) = FigHdl.TrimDrCmd(i);
    FigHdl.TrimDrCmd(i)      	= 0;
    FigHdl.TrimThrCmd(i - DeltaN) = FigHdl.TrimThrCmd(i);
    FigHdl.TrimThrCmd(i)      	= 0;
    FigHdl.PZMap(i - DeltaN)    = FigHdl.PZMap(i);
    FigHdl.PZMap(i)             = 0;
    %
    TrmLn.Model(i - DeltaN)    	= TrmLn.Model(i);
    TrmLn.Model(i)               = 0;
    TrmLn.VVel(i - DeltaN)    	= TrmLn.VVel(i);
    TrmLn.VVel(i)               = NaN;
    TrmLn.VAlt(i - DeltaN)    	= TrmLn.VAlt(i);
    TrmLn.VAlt(i)               = NaN;
    TrmLn.Vgamma0(i - DeltaN) 	= TrmLn.Vgamma0(i);
    TrmLn.Vgamma0(i)          	= 0;
    TrmLn.VNzw(i - DeltaN)    	= TrmLn.VNzw(i);
    TrmLn.VNzw(i)               = 1;
    TrmLn.VBeta0(i - DeltaN)  	= TrmLn.VBeta0(i);
    TrmLn.VBeta0(i)           	= 0;
    TrmLn.Vr0(i - DeltaN)       = TrmLn.Vr0(i);
    TrmLn.Vr0(i)                = 0;
    %
    TrmLn.VTrimPhi(i - DeltaN) 	= TrmLn.VTrimPhi(i);
    TrmLn.VTrimPhi(i)          	= NaN;
    TrmLn.VTrimTheta(i - DeltaN)= TrmLn.VTrimTheta(i);
    TrmLn.VTrimTheta(i)         = NaN;
    TrmLn.VTrimPrs(i - DeltaN) 	= TrmLn.VTrimPrs(i);
    TrmLn.VTrimPrs(i)          	= NaN;
    %
    TrmLn.VTrimDaCmd(i - DeltaN) 	= TrmLn.VTrimDaCmd(i);
    TrmLn.VTrimDaCmd(i)          	= NaN;
    TrmLn.VTrimDeCmd(i - DeltaN) 	= TrmLn.VTrimDeCmd(i);
    TrmLn.VTrimDeCmd(i)          	= NaN;
    TrmLn.VTrimDrCmd(i - DeltaN) 	= TrmLn.VTrimDrCmd(i);
    TrmLn.VTrimDrCmd(i)          	= NaN;
    TrmLn.VTrimThrCmd(i - DeltaN) 	= TrmLn.VTrimThrCmd(i);
    TrmLn.VTrimThrCmd(i)          	= NaN;
    %
    TrmLn.VTrimDaCmd(i - DeltaN) 	= TrmLn.VTrimDaCmd(i);
    TrmLn.VTrimDaCmd(i)          	= NaN;
    TrmLn.VVc0(i - DeltaN)      = TrmLn.VVc0(i);
    TrmLn.VVc0(i)               = NaN;
    %
    TrmLn.VAlpha0(i - DeltaN)	= TrmLn.VAlpha0(i);
    TrmLn.VAlpha0(i)        	= NaN;
    %
    TrmLn.uvw(:,:,i - DeltaN)    = TrmLn.uvw(:,:,i);
    TrmLn.uvw(:,:,i)             = NaN(3,1);
    TrmLn.xyz(:,:,i - DeltaN)    = TrmLn.xyz(:,:,i);
    TrmLn.xyz(:,:,i)             = NaN(3,1);
    TrmLn.pqr(:,:,i - DeltaN)    = TrmLn.pqr(:,:,i);
    TrmLn.pqr(:,:,i)             = NaN(3,1);
    TrmLn.euler(:,:,i - DeltaN)  = TrmLn.euler(:,:,i);
    TrmLn.euler(:,:,i)           = NaN(3,1);
    %
    TrmLn.gamma0(i - DeltaN) 	= TrmLn.gamma0(i);
    TrmLn.gamma0(i)         = NaN;
    TrmLn.Alpha0(i - DeltaN) 	= TrmLn.Alpha0(i);
    TrmLn.Alpha0(i)         = NaN;
    TrmLn.beta0(i - DeltaN) 	= TrmLn.beta0(i);
    TrmLn.beta0(i)          = NaN;
    TrmLn.FAero(i - DeltaN) 	= TrmLn.FAero(i);
    TrmLn.FAero(i)          = NaN;
    TrmLn.FMotor(i - DeltaN) 	= TrmLn.FMotor(i);
    TrmLn.FMotor(i)         = NaN;
    TrmLn.FMotor_1(i - DeltaN) 	= TrmLn.FMotor_1(i);
    TrmLn.FMotor_1(i)       = NaN;
    TrmLn.FMotor_2(i - DeltaN) 	= TrmLn.FMotor_2(i);
    TrmLn.FMotor_2(i)       = NaN;
    
    
    
    % 申请线化结果存储空间
    TrmLn.TA_prim(:,:,i - DeltaN)   = TrmLn.TA_prim(:,:,i);
    TrmLn.TA_prim(:,:,i)            = zeros(9,9);
    TrmLn.TB_prim(:,:,i - DeltaN)   = TrmLn.TB_prim(:,:,i);
    TrmLn.TB_prim(:,:,i)            = zeros(9,4);
    TrmLn.Teig_prim(:,:,i - DeltaN) = TrmLn.Teig_prim(:,:,i);
    TrmLn.Teig_prim(:,:,i)          = NaN*ones(9,1);
    %
    TrmLn.TA_cas(:,:,i - DeltaN)    = TrmLn.TA_cas(:,:,i);
    TrmLn.TA_cas(:,:,i)             = zeros(9,9);
    TrmLn.TB_cas(:,:,i - DeltaN)    = TrmLn.TB_cas(:,:,i);
    TrmLn.TB_cas(:,:,i)             = zeros(9,3);
    TrmLn.TC_cas(:,:,i - DeltaN)    = TrmLn.TC_cas(:,:,i);
    TrmLn.TC_cas(:,:,i)             = zeros(10,9);
    TrmLn.TD_cas(:,:,i - DeltaN)    = TrmLn.TD_cas(:,:,i);
    TrmLn.TD_cas(:,:,i)             = zeros(10,3);
    %
    TrmLn.TA_cas_lon(:,:,i - DeltaN)    = TrmLn.TA_cas_lon(:,:,i);
    TrmLn.TA_cas_lon(:,:,i)	        = zeros(4,4);
    TrmLn.TB_cas_lon(:,:,i - DeltaN)    = TrmLn.TB_cas_lon(:,:,i);
    TrmLn.TB_cas_lon(:,:,i)      	= zeros(4,2);
    TrmLn.TA_cas_lat(:,:,i - DeltaN)    = TrmLn.TA_cas_lat(:,:,i);
    TrmLn.TA_cas_lat(:,:,i)	        = zeros(5,5);
    TrmLn.TB_cas_lat(:,:,i - DeltaN)    = TrmLn.TB_cas_lat(:,:,i);
    TrmLn.TB_cas_lat(:,:,i)     	= zeros(5,2);
    TrmLn.Teig_cas_lon(:,:,i - DeltaN)    = TrmLn.Teig_cas_lon(:,:,i);
    TrmLn.Teig_cas_lon(:,:,i)       = NaN(4,1);
    TrmLn.Teig_cas_lat(:,:,i - DeltaN)    = TrmLn.Teig_cas_lat(:,:,i);
    TrmLn.Teig_cas_lat(:,:,i)       = NaN(5,1);
    %
    TrmLn.TA_lon(:,:,i - DeltaN)    = TrmLn.TA_lon(:,:,i);
    TrmLn.TA_lon(:,:,i)             = zeros(9,9);
    TrmLn.TB_lon(:,:,i - DeltaN)    = TrmLn.TB_lon(:,:,i);
    TrmLn.TB_lon(:,:,i)             = zeros(9,3);
    TrmLn.TC_lon(:,:,i - DeltaN)    = TrmLn.TC_lon(:,:,i);
    TrmLn.TC_lon(:,:,i)             = zeros(13,9);
    TrmLn.TD_lon(:,:,i - DeltaN)    = TrmLn.TD_lon(:,:,i);
    TrmLn.TD_lon(:,:,i)             = zeros(13,3);
    %
    TrmLn.TA_lat(:,:,i - DeltaN)    = TrmLn.TA_lat(:,:,i);
    TrmLn.TA_lat(:,:,i)             = zeros(9,9);
    TrmLn.TB_lat(:,:,i - DeltaN)    = TrmLn.TB_lat(:,:,i);
    TrmLn.TB_lat(:,:,i)             = zeros(9,3);
    TrmLn.TC_lat(:,:,i - DeltaN)    = TrmLn.TC_lat(:,:,i);
    TrmLn.TC_lat(:,:,i)             = zeros(12,9);
    TrmLn.TD_lat(:,:,i - DeltaN)    = TrmLn.TD_lat(:,:,i);
    TrmLn.TD_lat(:,:,i)             = zeros(12,3);    
end
% 更新当前点
TrmLn.NTrimPts      = TrmLn.NTrimPts + (RmvFrom - RmvTo)-1;
% 删除后如果选择点比当前小应该限制在当前点上
if(TrmLn.CrntPtNum >= TrmLn.NTrimPts)
    TrmLn.CrntPtNum     = TrmLn.NTrimPts;
end
% 更新表格数据
if(TrmLn.NTrimPts>0)
    table_hv_data   = [TrmLn.Model(1:TrmLn.NTrimPts),...
                   TrmLn.VVel(1:TrmLn.NTrimPts),...
                   TrmLn.VAlt(1:TrmLn.NTrimPts),...
                   TrmLn.Vgamma0(1:TrmLn.NTrimPts),...
                   TrmLn.VNzw(1:TrmLn.NTrimPts),...
                   TrmLn.VBeta0(1:TrmLn.NTrimPts),...
                   TrmLn.Vr0(1:TrmLn.NTrimPts),...
                        ~isnan(TrmLn.VTrimDaCmd(1:TrmLn.NTrimPts))];
else
    table_hv_data   = [];
end
% 添加表格内容[Vel Alt Gamma Nz Beta]
set(handles.TrimPtsTable,'Data',table_hv_data);
%
assignin('base','TrmLn', TrmLn);
assignin('base','FigHdl', FigHdl);
%% 更新所有点是否全部配平的状态量CtrlDev_State
CtrlDev_State = ((sum(~isnan(TrmLn.VTrimDaCmd(1:TrmLn.NTrimPts)))==TrmLn.NTrimPts)&&(TrmLn.CrntPtNum>0));
assignin('base','CtrlDev_State', CtrlDev_State);

%% ---------------------------- 删除点与数据空间----------------------------------
function RemoveSpace(handles,MaxTrimPts)
global TrmLn FigHdl CtrlDev_State 
%% 清理绘图句柄
% 若当前数量大于最大数量，则清理图形句柄，并修改当前数量
    if(TrmLn.NTrimPts>MaxTrimPts)
        for i=TrmLn.NTrimPts:-1:MaxTrimPts+1
           if(FigHdl.Pts(i)~=0)
                delete(FigHdl.Pts(i));
            end
            if(FigHdl.TrimTheta(i)~=0)
                delete(FigHdl.TrimTheta(i));
            end
            if(FigHdl.TrimPhi(i)~=0)
                delete(FigHdl.TrimPhi(i));
            end
            if(FigHdl.TrimPrs(i)~=0)
                delete(FigHdl.TrimPrs(i));
            end
            if(FigHdl.TrimDaCmd(i)~=0)
                delete(FigHdl.TrimDaCmd(i));
            end
             if(FigHdl.TrimDeCmd(i)~=0)
                delete(FigHdl.TrimDeCmd(i));
             end
             if(FigHdl.TrimDrCmd(i)~=0)
                delete(FigHdl.TrimDrCmd(i));
             end
             if(FigHdl.TrimThrCmd(i)~=0)
                delete(FigHdl.TrimThrCmd(i));
            end
             if(FigHdl.PZMap(i)~=0)
                delete(FigHdl.PZMap(i));
             end
        end
        TrmLn.NTrimPts  = MaxTrimPts;
    end
%% 清理存储空间
    % 回收句柄空间
    FigHdl.Pts          = FigHdl.Pts(1:MaxTrimPts);
    FigHdl.TrimTheta    = FigHdl.TrimTheta(1:MaxTrimPts);
    FigHdl.TrimPhi      = FigHdl.TrimPhi(1:MaxTrimPts);
    FigHdl.TrimPrs      = FigHdl.TrimPrs(1:MaxTrimPts);
    FigHdl.TrimDaCmd     = FigHdl.TrimDaCmd(1:MaxTrimPts);
    FigHdl.TrimDeCmd        = FigHdl.TrimDeCmd(1:MaxTrimPts);
    FigHdl.TrimDrCmd        = FigHdl.TrimDrCmd(1:MaxTrimPts);
    FigHdl.TrimThrCmd        = FigHdl.TrimThrCmd(1:MaxTrimPts);
    FigHdl.PZMap        = FigHdl.PZMap(1:MaxTrimPts);   
    TrmLn.Model         = TrmLn.Model(1:MaxTrimPts);
    TrmLn.VVel          = TrmLn.VVel(1:MaxTrimPts);
    TrmLn.VAlt          = TrmLn.VAlt(1:MaxTrimPts);
    TrmLn.Vgamma0     	= TrmLn.Vgamma0(1:MaxTrimPts);
    TrmLn.VNzw          = TrmLn.VNzw(1:MaxTrimPts);
    TrmLn.VBeta0     	= TrmLn.VBeta0(1:MaxTrimPts);
    TrmLn.Vr0           = TrmLn.Vr0(1:MaxTrimPts);
    % 申请配平结果存储空间
    TrmLn.VTrimPhi      = TrmLn.VTrimPhi(1:MaxTrimPts);
    TrmLn.VTrimTheta 	= TrmLn.VTrimTheta(1:MaxTrimPts);
    TrmLn.VTrimPrs   	= TrmLn.VTrimPrs(1:MaxTrimPts);
    
    TrmLn.VTrimDaCmd     = TrmLn.VTrimDaCmd(1:MaxTrimPts);
    TrmLn.VTrimDeCmd     = TrmLn.VTrimDeCmd(1:MaxTrimPts);
    TrmLn.VTrimDrCmd     = TrmLn.VTrimDrCmd(1:MaxTrimPts);
    TrmLn.VTrimThrCmd     = TrmLn.VTrimThrCmd(1:MaxTrimPts);

    TrmLn.VTrimDaCmd   	= TrmLn.VTrimDaCmd(1:MaxTrimPts);
    TrmLn.VVc0      	= TrmLn.VVc0(1:MaxTrimPts);
    % Vc0     =340*sqrt(5.*((qcops0+1.)^(2./7)-1.));
    TrmLn.VAlpha0    	= TrmLn.VAlpha0(1:MaxTrimPts);
    
    TrmLn.uvw          = TrmLn.uvw(:,:,1:MaxTrimPts);
    TrmLn.xyz          = TrmLn.xyz(:,:,1:MaxTrimPts);
    TrmLn.pqr          = TrmLn.pqr(:,:,1:MaxTrimPts);
    TrmLn.euler        = TrmLn.euler(:,:,1:MaxTrimPts);
    
    TrmLn.gamma0         = TrmLn.gamma0(1:MaxTrimPts);
    TrmLn.Alpha0         = TrmLn.Alpha0(1:MaxTrimPts);
    TrmLn.beta0          = TrmLn.beta0(1:MaxTrimPts);
    TrmLn.FAero          = TrmLn.FAero(1:MaxTrimPts);
    TrmLn.FMotor         = TrmLn.FMotor(1:MaxTrimPts);
    TrmLn.FMotor_1       = TrmLn.FMotor_1(1:MaxTrimPts);
    TrmLn.FMotor_2       = TrmLn.FMotor_2(1:MaxTrimPts);
    
    % 申请线化结果存储空间
    TrmLn.TA_prim       = TrmLn.TA_prim(:,:,1:MaxTrimPts);
    TrmLn.TB_prim       = TrmLn.TB_prim(:,:,1:MaxTrimPts);
    TrmLn.Teig_prim     = TrmLn.Teig_prim(:,:,1:MaxTrimPts);

    TrmLn.TA_cas        = TrmLn.TA_cas(:,:,1:MaxTrimPts);
    TrmLn.TB_cas        = TrmLn.TB_cas(:,:,1:MaxTrimPts);
    TrmLn.TC_cas        = TrmLn.TC_cas(:,:,1:MaxTrimPts);
    TrmLn.TD_cas        = TrmLn.TD_cas(:,:,1:MaxTrimPts);

    TrmLn.TA_cas_lon	= TrmLn.TA_cas_lon(:,:,1:MaxTrimPts);
    TrmLn.TB_cas_lon	= TrmLn.TB_cas_lon(:,:,1:MaxTrimPts);
    TrmLn.TA_cas_lat	= TrmLn.TA_cas_lat(:,:,1:MaxTrimPts);
    TrmLn.TB_cas_lat	= TrmLn.TB_cas_lat(:,:,1:MaxTrimPts);
    TrmLn.Teig_cas_lon  = TrmLn.Teig_cas_lon(:,:,1:MaxTrimPts);
    TrmLn.Teig_cas_lat  = TrmLn.Teig_cas_lat(:,:,1:MaxTrimPts);
    
    TrmLn.TA_lon        = TrmLn.TA_lon(:,:,1:MaxTrimPts);
    TrmLn.TB_lon        = TrmLn.TB_lon(:,:,1:MaxTrimPts);
    TrmLn.TC_lon        = TrmLn.TC_lon(:,:,1:MaxTrimPts);
    TrmLn.TD_lon        = TrmLn.TD_lon(:,:,1:MaxTrimPts);

    TrmLn.TA_lat        = TrmLn.TA_lat(:,:,1:MaxTrimPts);
    TrmLn.TB_lat        = TrmLn.TB_lat(:,:,1:MaxTrimPts);
    TrmLn.TC_lat        = TrmLn.TC_lat(:,:,1:MaxTrimPts);
    TrmLn.TD_lat        = TrmLn.TD_lat(:,:,1:MaxTrimPts);
% 更新表格数据
table_hv_data   = [TrmLn.Model(1:TrmLn.NTrimPts),...
                   TrmLn.VVel(1:TrmLn.NTrimPts),...
                   TrmLn.VAlt(1:TrmLn.NTrimPts),...
                   TrmLn.Vgamma0(1:TrmLn.NTrimPts),...
                   TrmLn.VNzw(1:TrmLn.NTrimPts),...
                   TrmLn.VBeta0(1:TrmLn.NTrimPts),...
                   TrmLn.Vr0(1:TrmLn.NTrimPts),...
                    ~isnan(TrmLn.VTrimDaCmd(1:TrmLn.NTrimPts))];
% 添加表格内容[Vel Alt Gamma Nz Beta]
set(handles.TrimPtsTable,'Data',table_hv_data);
%% 更新所有点是否全部配平的状态量CtrlDev_State
CtrlDev_State = ((sum(~isnan(TrmLn.VTrimDaCmd(1:TrmLn.NTrimPts)))==TrmLn.NTrimPts)&&(TrmLn.CrntPtNum>0));
assignin('base','CtrlDev_State', CtrlDev_State);

% 删除后如果选择点比当前小应该限制在当前点上
if(TrmLn.CrntPtNum >= TrmLn.NTrimPts)
    TrmLn.CrntPtNum     = TrmLn.NTrimPts;
end
assignin('base','TrmLn', TrmLn);
assignin('base','FigHdl', FigHdl);

%---------------------------增加存储空间------------------------------------
function AddSpace(handles,DelMaxPts,MaxTrimPts)
global TrmLn FigHdl
if(DelMaxPts<1)
    display('超出数量边界限制！');
    return;
end
%% 增加绘图空间
    FigHdl.Pts          = [FigHdl.Pts;zeros(DelMaxPts,1)];
    FigHdl.TrimTheta    = [FigHdl.TrimTheta;zeros(DelMaxPts,1)];
    FigHdl.TrimPhi      = [FigHdl.TrimPhi;zeros(DelMaxPts,1)];
    FigHdl.TrimPrs      = [FigHdl.TrimPrs;zeros(DelMaxPts,1)];
    FigHdl.TrimDaCmd     = [FigHdl.TrimDaCmd;zeros(DelMaxPts,1)];
    FigHdl.TrimDeCmd        = [FigHdl.TrimDeCmd;zeros(DelMaxPts,1)];
    FigHdl.TrimDrCmd        = [FigHdl.TrimDrCmd;zeros(DelMaxPts,1)];
    FigHdl.TrimThrCmd        = [FigHdl.TrimThrCmd;zeros(DelMaxPts,1)];
    FigHdl.PZMap        = [FigHdl.PZMap;zeros(DelMaxPts,1)];
%% 增加数据存储空间
 % 法向过载
    TrmLn.Model         = [TrmLn.Model;zeros(DelMaxPts,1)];
    TrmLn.VVel          = [TrmLn.VVel;zeros(DelMaxPts,1)];
    TrmLn.VAlt          = [TrmLn.VAlt;zeros(DelMaxPts,1)];
    TrmLn.Vgamma0     	= [TrmLn.Vgamma0;zeros(DelMaxPts,1)];
    TrmLn.VNzw          = [TrmLn.VNzw;ones(DelMaxPts,1)];
    TrmLn.VBeta0     	= [TrmLn.VBeta0;zeros(DelMaxPts,1)];
    TrmLn.Vr0           = [TrmLn.Vr0;zeros(DelMaxPts,1)];
%     TrmLn.VTrimLinState = [TrmLn.VTrimLinState;zeros(DelMaxPts,1)];
    temp                = NaN*ones(DelMaxPts,1);
    TrmLn.VTrimPhi      = [TrmLn.VTrimPhi;temp];
    TrmLn.VTrimTheta 	= [TrmLn.VTrimTheta;temp];
    TrmLn.VTrimPrs   	= [TrmLn.VTrimPrs;temp];
    %
    FigHdl.VTrimDaCmd     = [TrmLn.VTrimDaCmd;temp];
    FigHdl.VTrimDeCmd        = [TrmLn.VTrimDeCmd;temp];
    FigHdl.VTrimDrCmd        = [TrmLn.VTrimDrCmd;temp];
    FigHdl.VTrimThrCmd        = [TrmLn.VTrimThrCmd;temp];
    TrmLn.VVc0      	= [TrmLn.VVc0;temp];
    % Vc0     =340*sqrt(5.*((qcops0+1.)^(2./7)-1.));
    TrmLn.VAlpha0    	= [TrmLn.VAlpha0;temp];
    %
    TrmLn.uvw(3,1,MaxTrimPts-DelMaxPts+1:MaxTrimPts)          = NaN;
    TrmLn.xyz(3,1,MaxTrimPts-DelMaxPts+1:MaxTrimPts)          = NaN;
    TrmLn.pqr(3,1,MaxTrimPts-DelMaxPts+1:MaxTrimPts)          = NaN;
    TrmLn.euler(3,1,MaxTrimPts-DelMaxPts+1:MaxTrimPts)        = NaN;
    
    TrmLn.gamma0         = [TrmLn.gamma0;temp];
    TrmLn.Alpha0         = [TrmLn.Alpha0;temp];
    TrmLn.beta0          = [TrmLn.beta0;temp];
    TrmLn.FAero          = [TrmLn.FAero;temp];
    TrmLn.FMotor         = [TrmLn.FMotor;temp];
    TrmLn.FMotor_1       = [TrmLn.FMotor_1;temp];
    TrmLn.FMotor_2       = [TrmLn.FMotor_2;temp];
    %
    % 申请线化结果存储空间
    TrmLn.TA_prim(9,9,MaxTrimPts)     	= 0;
    TrmLn.TB_prim(9,9,MaxTrimPts)     	= 0;
    TrmLn.Teig_prim(:,:,MaxTrimPts-DelMaxPts+1:MaxTrimPts) 	= NaN;
    %
    TrmLn.TA_cas(9,9,MaxTrimPts)     	= 0;
    TrmLn.TB_cas(9,3,MaxTrimPts)     	= 0;
    TrmLn.TC_cas(10,9,MaxTrimPts)     	= 0;
    TrmLn.TD_cas(10,3,MaxTrimPts)     	= 0;
    %
    TrmLn.TA_cas_lon(4,4,MaxTrimPts)	= 0;
    TrmLn.TB_cas_lon(4,2,MaxTrimPts)	= 0;
    TrmLn.TA_cas_lat(5,5,MaxTrimPts)	= 0;
    TrmLn.TB_cas_lat(5,2,MaxTrimPts)	= 0;
    TrmLn.Teig_cas_lon(4,1,MaxTrimPts-DelMaxPts+1:MaxTrimPts)  = NaN;
    TrmLn.Teig_cas_lat(5,1,MaxTrimPts-DelMaxPts+1:MaxTrimPts)  = NaN;
    %
    TrmLn.TA_lon(9,9,MaxTrimPts)     	= 0;
    TrmLn.TB_lon(9,3,MaxTrimPts)     	= 0;
    TrmLn.TC_lon(13,9,MaxTrimPts)     	= 0;
    TrmLn.TD_lon(13,3,MaxTrimPts)     	= 0;
    %
    TrmLn.TA_lat(9,9,MaxTrimPts)     	= 0;
    TrmLn.TB_lat(9,3,MaxTrimPts)     	= 0;
    TrmLn.TC_lat(12,9,MaxTrimPts)     	= 0;
    TrmLn.TD_lat(12,3,MaxTrimPts)     	= 0; 
assignin('base','TrmLn', TrmLn);
assignin('base','FigHdl', FigHdl);

% --- Executes when selected cell(s) is changed in TrimPtsTable.
function TrimPtsTable_CellSelectionCallback(hObject, eventdata, handles)
% hObject    handle to TrimPtsTable (see GCBO)
% eventdata  structure with the following fields (see MATLAB.UI.CONTROL.TABLE)
%	Indices: row and column indices of the cell(s) currently selecteds
% handles    structure with handles and user data (see GUIDATA)
global FigHdl TrmLn CtrlDev_State TrimModelDisp FlightPhaseConfig
if(isempty(eventdata.Indices))
    return;
end
row         = eventdata.Indices(1);
col         = eventdata.Indices(2);
table_hv_data   = [TrmLn.Model(1:TrmLn.NTrimPts),...
                   TrmLn.VVel(1:TrmLn.NTrimPts),...
                   TrmLn.VAlt(1:TrmLn.NTrimPts),...
                   TrmLn.Vgamma0(1:TrmLn.NTrimPts),...
                   TrmLn.VNzw(1:TrmLn.NTrimPts),...
                   TrmLn.VBeta0(1:TrmLn.NTrimPts),...
                   TrmLn.Vr0(1:TrmLn.NTrimPts),...
                   ~isnan(TrmLn.VTrimDaCmd(1:TrmLn.NTrimPts))];
% 添加表格内容[Vel Alt Gamma Nz]
set(handles.TrimPtsTable,'Data',table_hv_data);
%
assignin('base','TrmLn', TrmLn);
%% 更新所有点是否全部配平的状态量CtrlDev_State
CtrlDev_State = ((sum(~isnan(TrmLn.VTrimDaCmd(1:TrmLn.NTrimPts)))==TrmLn.NTrimPts)&&(TrmLn.CrntPtNum>0));
assignin('base','CtrlDev_State', CtrlDev_State);
%% 加粗显示选中要素
% 随机生成加粗的颜色；
% RandColor = [0.0 0.0 0.8];
if (TrmLn.CrntPtNum ~= row)
    TrmLn.SlcColor  =  [0.0 0.0 0.8];
else
    TrmLn.SlcColor  =  [0.0 0.0 0.0];
end
RandColor  =  TrmLn.SlcColor;
if(FigHdl.Pts(row)~=0)
    axes(handles.EnvelopeAxes);
    if(TrmLn.CrntPtNum~=0)
        delete(FigHdl.Pts(TrmLn.CrntPtNum));
        FigHdl.Pts(TrmLn.CrntPtNum)= plot(TrmLn.VVel(TrmLn.CrntPtNum),TrmLn.VAlt(TrmLn.CrntPtNum),'*');
    end
    delete(FigHdl.Pts(row));
    FigHdl.Pts(row)     = plot(TrmLn.VVel(row),TrmLn.VAlt(row),'*',...
                            'LineWidth',2,'MarkerSize',10,...
                            'MarkerEdgeColor',RandColor);
end
if(TrmLn.CrntPtNum>0)
%     if(~isnan(TrmLn.VTrimDaCmd(TrmLn.CrntPtNum)))
    axes(handles.TrimThetaAxes);
    if(~isnan(TrmLn.VTrimDaCmd(TrmLn.CrntPtNum)))
        delete(FigHdl.TrimTheta(TrmLn.CrntPtNum));
        FigHdl.TrimTheta(TrmLn.CrntPtNum)= plot(TrmLn.CrntPtNum,TrmLn.VTrimTheta(TrmLn.CrntPtNum),'v');
    end
    if(FigHdl.TrimTheta(row)~=0)
        delete(FigHdl.TrimTheta(row));
        FigHdl.TrimTheta(row)= plot(row,TrmLn.VTrimTheta(row),'v',...
                                'LineWidth',2,'MarkerSize',10,...
                                'MarkerEdgeColor',RandColor);
    end
    axes(handles.TrimPhiAxes);
    if(~isnan(TrmLn.VTrimDaCmd(TrmLn.CrntPtNum)))
        delete(FigHdl.TrimPhi(TrmLn.CrntPtNum));
        FigHdl.TrimPhi(TrmLn.CrntPtNum)  = plot(TrmLn.CrntPtNum,TrmLn.VTrimPhi(TrmLn.CrntPtNum),'v');
    end
    if(FigHdl.TrimPhi(row)~=0)
        delete(FigHdl.TrimPhi(row));
        FigHdl.TrimPhi(row)= plot(row,TrmLn.VTrimPhi(row),'v',...
                                'LineWidth',2,'MarkerSize',10,...
                                'MarkerEdgeColor',RandColor);
    end
    axes(handles.TrimPrsAxes);
    if(~isnan(TrmLn.VTrimDaCmd(TrmLn.CrntPtNum)))
        delete(FigHdl.TrimPrs(TrmLn.CrntPtNum));
        FigHdl.TrimPrs(TrmLn.CrntPtNum)  = plot(TrmLn.CrntPtNum,TrmLn.VTrimPrs(TrmLn.CrntPtNum),'v');
    end
    if(FigHdl.TrimPrs(row)~=0)
        delete(FigHdl.TrimPrs(row));
        FigHdl.TrimPrs(row)= plot(row,TrmLn.VTrimPrs(row),'v',...
                                'LineWidth',2,'MarkerSize',10,...
                                'MarkerEdgeColor',RandColor);
    end
    axes(handles.TrimDaCmdAxes);
    if(~isnan(TrmLn.VTrimDaCmd(TrmLn.CrntPtNum)))
        delete(FigHdl.TrimDaCmd(TrmLn.CrntPtNum));
        FigHdl.TrimDaCmd(TrmLn.CrntPtNum)  = plot(TrmLn.CrntPtNum,TrmLn.VTrimDaCmd(TrmLn.CrntPtNum),'v');
    end
    if(FigHdl.TrimDaCmd(row)~=0)
        delete(FigHdl.TrimDaCmd(row));
        FigHdl.TrimDaCmd(row)= plot(row,TrmLn.VTrimDaCmd(row),'v',...
                                'LineWidth',2,'MarkerSize',10,...
                                'MarkerEdgeColor',RandColor);
    end
    axes(handles.TrimDeCmdAxes);
    if(~isnan(TrmLn.VTrimDaCmd(TrmLn.CrntPtNum)))
        delete(FigHdl.TrimDeCmd(TrmLn.CrntPtNum));
        FigHdl.TrimDeCmd(TrmLn.CrntPtNum)  = plot(TrmLn.CrntPtNum,TrmLn.VTrimDeCmd(TrmLn.CrntPtNum),'v');
    end
    if(FigHdl.TrimDeCmd(row)~=0)
        delete(FigHdl.TrimDeCmd(row));
        FigHdl.TrimDeCmd(row)= plot(row,TrmLn.VTrimDeCmd(row),'v',...
                                'LineWidth',2,'MarkerSize',10,...
                                'MarkerEdgeColor',RandColor);
    end
    axes(handles.TrimDrCmdAxes);
    if(~isnan(TrmLn.VTrimDaCmd(TrmLn.CrntPtNum)))
        delete(FigHdl.TrimDrCmd(TrmLn.CrntPtNum));
        FigHdl.TrimDrCmd(TrmLn.CrntPtNum)  = plot(TrmLn.CrntPtNum,TrmLn.VTrimDrCmd(TrmLn.CrntPtNum),'v');
    end
    if(FigHdl.TrimDrCmd(row)~=0)
        delete(FigHdl.TrimDrCmd(row));
        FigHdl.TrimDrCmd(row)= plot(row,TrmLn.VTrimDrCmd(row),'v',...
                                'LineWidth',2,'MarkerSize',10,...
                                'MarkerEdgeColor',RandColor);
    end
    axes(handles.TrimThrCmdAxes);
    if(~isnan(TrmLn.VTrimDaCmd(TrmLn.CrntPtNum)))
        delete(FigHdl.TrimThrCmd(TrmLn.CrntPtNum));
        FigHdl.TrimThrCmd(TrmLn.CrntPtNum)  = plot(TrmLn.CrntPtNum,TrmLn.VTrimThrCmd(TrmLn.CrntPtNum),'*');
    end
    if(FigHdl.TrimThrCmd(row)~=0)
        delete(FigHdl.TrimThrCmd(row));
        FigHdl.TrimThrCmd(row)= plot(row,TrmLn.VTrimThrCmd(row),'*',...
                                'LineWidth',2,'MarkerSize',10,...
                                'MarkerEdgeColor',RandColor);
    end
 axes(handles.TrimPZMap);
    if(FigHdl.PZMap(TrmLn.CrntPtNum)~=0)
        delete(FigHdl.PZMap(TrmLn.CrntPtNum));
        FigHdl.PZMap(TrmLn.CrntPtNum)= plot(real(TrmLn.Teig_prim(:,:,row)),...
                                imag(TrmLn.Teig_prim(:,:,row)),'x');
    end
    if(~isnan(TrmLn.VTrimDaCmd(row)))
        FigHdl.PZMap(row) = plot(real(TrmLn.Teig_prim(:,:,row)),...
                                imag(TrmLn.Teig_prim(:,:,row)),'x',...
                                 'LineWidth',2,...
                                 'MarkerEdgeColor',RandColor);
    end
end
%%
TrmLn.CrntPtNum     = row;
%% 
% 点击配平状态，弹出消息框，显示配平线性化的结果；
if (col == 8)
    if    ~isnan(TrmLn.VTrimDaCmd(row)) % 如果已经配平        
        %         hh=['配平精度：'+num2str(TrmLn.VTrimPrs(row));num2str(TrmLn.VTrimPrs(row))];
        %         msgbox(hh);  
       
       texttitle   =  ['设计点',num2str(row), '的配平结果如下：'];
        text1       =   ['俯仰角(°)：',num2str(TrmLn.VTrimTheta(row))];
        text2       =   ['滚转角(°)：',num2str(TrmLn.VTrimPhi(row))];
        text3       =   ['配平精度：',num2str(TrmLn.VTrimPrs(row))];
        if FlightPhaseConfig.Value == 1
%             text4       =   ['左前电机油门指令：',num2str(TrmLn.VTrimThrCmd(row))];
%             text5       =   ['右前电机油门指令：',num2str(TrmLn.VTrimDaCmd(row))];
%             text6       =   ['左后电机油门指令：',num2str(TrmLn.VTrimDeCmd(row))]; 
%             text7       =   ['右后电机油门指令：',num2str(TrmLn.VTrimDrCmd(row))];
            text4       =   ['高度通道油门指令：',num2str(TrmLn.VTrimThrCmd(row))];
            text5       =   ['滚转通道油门指令：',num2str(TrmLn.VTrimDaCmd(row))];
            text6       =   ['俯仰通道油门指令：',num2str(TrmLn.VTrimDeCmd(row))]; 
            text7       =   ['偏航通道油门指令：',num2str(TrmLn.VTrimDrCmd(row))];
        else
            text4       =   ['配平油门指令：',num2str(TrmLn.VTrimThrCmd(row))];
            text5       =   ['配平副翼舵偏(°)：',num2str(TrmLn.VTrimDaCmd(row)*57.3)];
            text6       =   ['配平升降舵舵偏(°)：',num2str(TrmLn.VTrimDeCmd(row)*57.3)]; 
            text7       =   ['配平方向舵舵偏(°)：',num2str(TrmLn.VTrimDrCmd(row)*57.3)];
        end
        text8       =   ['配平迎角(deg)：',num2str(TrmLn.VAlpha0(row)*57.3)];
        MsgText    = {texttitle;text1;text2;text3;text4;text5;text6;text7;text8};
        msgbox(MsgText);
    else
        msgbox('此设计点尚未完成配平！');
    end
end
%
assignin('base','TrmLn', TrmLn);
assignin('base','FigHdl', FigHdl);

% --- Executes when entered data in editable cell(s) in TrimPtsTable.
function TrimPtsTable_CellEditCallback(hObject, eventdata, handles)
% hObject    handle to TrimPtsTable (see GCBO)
% eventdata  structure with the following fields (see MATLAB.UI.CONTROL.TABLE)
%	Indices: row and column indices of the cell(s) edited
%	PreviousData: previous data for the cell(s) edited
%	EditData: string(s) entered by the user
%	NewData: EditData or its converted form set on the Data property. Empty if Data was not changed
%	Error: error string when failed to convert EditData to appropriate value for Data
% handles    structure with handles and user data (see GUIDATA)
global TrmLn FigHdl CtrlDev_State 
%% 此处若发生更改，则应清空配平结果，更新图形显示
% 取修改配平参数对应的位置；
Editrow         = eventdata.Indices(1);
Editcol         = eventdata.Indices(2);
% 弹出对话框提示是否更改配平点参数
qstring = '确定要更改配平点参数？';
choice = questdlg(qstring,'配平点参数更改','是','否','否');
if(choice=='是')
    Editflag = 1;
    % 将更改的数字写入TrmLn
    switch Editcol
    case 1
        TrmLn.Model(Editrow)    = eventdata.NewData;
    case 2
        TrmLn.VVel(Editrow)     = eventdata.NewData;
    case 3
        TrmLn.VAlt(Editrow)     = eventdata.NewData;
    case 4
        TrmLn.Vgamma0(Editrow)  = eventdata.NewData;
    case 5
        TrmLn.VNzw(Editrow)     = eventdata.NewData;
    case 6
        TrmLn.VBeta0(Editrow)   = eventdata.NewData;
    case 7
        TrmLn.Vr0(Editrow)      = eventdata.NewData;
    otherwise
        Editflag = 0;
        disp('Trim Point Table Edit Error!')
    end
    if (Editflag == 1)
        % 重新绘制配平点在飞行包中
        axes(handles.EnvelopeAxes);
        delete(FigHdl.Pts(Editrow));
        FigHdl.Pts(Editrow)  = plot(TrmLn.VVel(Editrow),TrmLn.VAlt(Editrow),'*');
        % 删除配平点绘图句柄，并初始化；
        RemovePtsTrimData(handles, Editrow);
        % 更新配平图形显示
        PlotBoundry(hObject, eventdata, handles);
    end

else
    % 显示更改前的表格数据
    table_hv_data   = [TrmLn.Model(1:TrmLn.NTrimPts),...
                    TrmLn.VVel(1:TrmLn.NTrimPts),...
                    TrmLn.VAlt(1:TrmLn.NTrimPts),...
                    TrmLn.Vgamma0(1:TrmLn.NTrimPts),...
                    TrmLn.VNzw(1:TrmLn.NTrimPts),...
                    TrmLn.VBeta0(1:TrmLn.NTrimPts),...
                    TrmLn.Vr0(1:TrmLn.NTrimPts),...
                    ~isnan(TrmLn.VTrimDaCmd(1:TrmLn.NTrimPts))];
    % 添加表格内容[Vel Alt Gamma Nz]
    set(handles.TrimPtsTable,'Data',table_hv_data);
end
%
assignin('base','TrmLn', TrmLn);
assignin('base','FigHdl', FigHdl);
%% 更新所有点是否全部配平的状态量CtrlDev_State
CtrlDev_State = ((sum(~isnan(TrmLn.VTrimDaCmd(1:TrmLn.NTrimPts)))==TrmLn.NTrimPts)&&(TrmLn.CrntPtNum>0));
assignin('base','CtrlDev_State', CtrlDev_State);


% --- Executes on button press in DelPkPtPushBttn.
function DelPkPtPushBttn_Callback(hObject, eventdata, handles)
% hObject    handle to DelPkPtPushBttn (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)
global TrmLn
RemovePts(handles,TrmLn.CrntPtNum,TrmLn.CrntPtNum);
% assignin('base','TrmLn', TrmLn);

% --- Executes on button press in DelPtsToPushBttn.
function DelPtsToPushBttn_Callback(hObject, eventdata, handles)
% hObject    handle to DelPtsToPushBttn (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)


% --- Executes on button press in DelAllPtsPushBttn.
function DelAllPtsPushBttn_Callback(hObject, eventdata, handles)
% hObject    handle to DelAllPtsPushBttn (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)
global TrmLn
RemovePts(handles,1,TrmLn.MaxTrimPts);


% --- Executes on button press in ManualPkRdBttn.
function ManualPkRdBttn_Callback(hObject, eventdata, handles)
% hObject    handle to ManualPkRdBttn (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)
global TrmLn
% Hint: get(hObject,'Value') returns toggle state of ManualPkRdBttn
% 自动选点与手动选点互斥，自动选点的时候清除所有手动点，手动选点清除所有
% 自动点，但不论自动手动选点后都可以通过表格调整编辑指定点
set(handles.ManualPkRdBttn,'value',1);
set(handles.MousePkRdBttn,'value',0);
set(handles.AutoPkRdBttn,'value',0);
%将控件激活或者禁用
set(handles.TrimAltEdit,'Enable','on');
set(handles.TrimVelEdit,'Enable','on');
set(handles.TrimPtsManualBttn,'Enable','on');
set(handles.TrimPtsSlider,'Enable','off');
set(handles.TrimPtsAutoBttn,'Enable','off');
IsRemoved   = RemovePts(handles,1,TrmLn.MaxTrimPts);
if(IsRemoved==0)
    set(handles.ManualPkRdBttn,'value',0);
    set(handles.AutoPkRdBttn,'value',1);
    set(handles.TrimAltEdit,'Enable','off');
    set(handles.TrimVelEdit,'Enable','off');
%     set(handles.TrimPtCPkPushBttn,'Enable','off');
    set(handles.TrimPtsSlider,'Enable','on');
    set(handles.TrimPtsAutoBttn,'Enable','on');
    return;
end
% 选择模式存储
TrmLn.PtPkMode  = 0;
assignin('base','TrmLn', TrmLn);

% --- Executes on button press in AutoPkRdBttn.
function AutoPkRdBttn_Callback(hObject, eventdata, handles)
% hObject    handle to AutoPkRdBttn (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)
global TrmLn
% Hint: get(hObject,'Value') returns toggle state of AutoPkRdBttn
% 自动选点与手动选点互斥，自动选点的时候清除所有手动点，手动选点清除所有
% 自动点，但不论自动手动选点后都可以通过表格调整编辑指定点
set(handles.ManualPkRdBttn,'value',0);
set(handles.MousePkRdBttn,'value',0);
set(handles.AutoPkRdBttn,'value',1);
%%将控件激活或者禁用
set(handles.TrimAltEdit,'Enable','off');
set(handles.TrimVelEdit,'Enable','off');
set(handles.TrimPtsManualBttn,'Enable','off');
set(handles.TrimPtsSlider,'Enable','on');
set(handles.TrimPtsAutoBttn,'Enable','on');
IsRemoved   = RemovePts(handles,1,TrmLn.MaxTrimPts);
if(IsRemoved==0)
    set(handles.ManualPkRdBttn,'value',1);
    set(handles.AutoPkRdBttn,'value',0);
    set(handles.TrimAltEdit,'Enable','on');
    set(handles.TrimVelEdit,'Enable','on');
    set(handles.TrimPtCPkPushBttn,'Enable','on');
    set(handles.TrimPtsSlider,'Enable','off');
    set(handles.TrimPtsAutoBttn,'Enable','off');
    return;
end
% 选择模式存储
TrmLn.PtPkMode  = 1;
assignin('base','TrmLn', TrmLn);




function PlotTrimResult(hObject, eventdata, handles)
global TrmLn FigHdl 

%% 绘制配平俯仰角
axes(handles.TrimThetaAxes);
if(FigHdl.TrimTheta(TrmLn.CrntPtNum)~=0)
    delete(FigHdl.TrimTheta(TrmLn.CrntPtNum));
end
FigHdl.TrimTheta(TrmLn.CrntPtNum)= plot(TrmLn.CrntPtNum,TrmLn.VTrimTheta(TrmLn.CrntPtNum),'v',...
                                'LineWidth',2,'MarkerSize',8,'MarkerEdgeColor','r');
xlim([0,TrmLn.NTrimPts]);
%% 绘制配平滚转角
axes(handles.TrimPhiAxes);
if(FigHdl.TrimPhi(TrmLn.CrntPtNum)~=0)
    delete(FigHdl.TrimPhi(TrmLn.CrntPtNum));
end
FigHdl.TrimPhi(TrmLn.CrntPtNum)  = plot(TrmLn.CrntPtNum,TrmLn.VTrimPhi(TrmLn.CrntPtNum),'v',...
                                'LineWidth',2,'MarkerSize',8,'MarkerEdgeColor','r');
xlim([0,TrmLn.NTrimPts]);
%% 绘制配平精度
axes(handles.TrimPrsAxes);
if(FigHdl.TrimPrs(TrmLn.CrntPtNum)~=0)
    delete(FigHdl.TrimPrs(TrmLn.CrntPtNum));
end
FigHdl.TrimPrs(TrmLn.CrntPtNum)  = plot(TrmLn.CrntPtNum,TrmLn.VTrimPrs(TrmLn.CrntPtNum),'v',...
                                'LineWidth',2,'MarkerSize',8,'MarkerEdgeColor','r');
xlim([0,TrmLn.NTrimPts]);

%% 绘制配平油门指令/左前电机油门指令
axes(handles.TrimThrCmdAxes);
if(FigHdl.TrimThrCmd(TrmLn.CrntPtNum)~=0)
    delete(FigHdl.TrimThrCmd(TrmLn.CrntPtNum));
%     FigHdl.TrimThrCmd(TrmLn.CrntPtNum) = 0;
end
FigHdl.TrimThrCmd(TrmLn.CrntPtNum) =plot(TrmLn.CrntPtNum,TrmLn.VTrimThrCmd(TrmLn.CrntPtNum),'*',...
                                'LineWidth',2,'MarkerSize',8,'MarkerEdgeColor','r');
xlim([0,TrmLn.NTrimPts]);  
                    
 %% 绘制配平副翼舵偏/右前电机油门指令
axes(handles.TrimDaCmdAxes);
if(FigHdl.TrimDaCmd(TrmLn.CrntPtNum)~=0)
    delete(FigHdl.TrimDaCmd(TrmLn.CrntPtNum));
%     FigHdl.TrimDaCmd(TrmLn.CrntPtNum) = 0;
end
FigHdl.TrimDaCmd(TrmLn.CrntPtNum) = plot(TrmLn.CrntPtNum,TrmLn.VTrimDaCmd(TrmLn.CrntPtNum),'v',...
                                'LineWidth',2,'MarkerSize',8,'MarkerEdgeColor','r');
xlim([0,TrmLn.NTrimPts]);    

%% 绘制配平升降舵舵偏/左后电机油门指令
axes(handles.TrimDeCmdAxes);
if(FigHdl.TrimDeCmd(TrmLn.CrntPtNum)~=0)
    delete(FigHdl.TrimDeCmd(TrmLn.CrntPtNum));
%     FigHdl.TrimDeCmd(TrmLn.CrntPtNum) = 0;
end
FigHdl.TrimDeCmd(TrmLn.CrntPtNum) =plot(TrmLn.CrntPtNum,TrmLn.VTrimDeCmd(TrmLn.CrntPtNum),'v',...
                                'LineWidth',2,'MarkerSize',8,'MarkerEdgeColor','r');
xlim([0,TrmLn.NTrimPts]);

%% 绘制配平方向舵舵偏/右后电机油门指令
axes(handles.TrimDrCmdAxes);
if(FigHdl.TrimDrCmd(TrmLn.CrntPtNum)~=0)
    delete(FigHdl.TrimDrCmd(TrmLn.CrntPtNum));
%     FigHdl.TrimDrCmd(TrmLn.CrntPtNum) = 0;
end
FigHdl.TrimDrCmd(TrmLn.CrntPtNum) =plot(TrmLn.CrntPtNum,TrmLn.VTrimDrCmd(TrmLn.CrntPtNum),'v',...
                                'LineWidth',2,'MarkerSize',8,'MarkerEdgeColor','r');
xlim([0,TrmLn.NTrimPts]);

%% 绘制A_Prim特征根
axes(handles.TrimPZMap);
if(FigHdl.PZMap(TrmLn.CrntPtNum)~=0)
    delete(FigHdl.PZMap(TrmLn.CrntPtNum));
    FigHdl.PZMap(TrmLn.CrntPtNum) = 0;
end
FigHdl.PZMap(TrmLn.CrntPtNum) = plot(real(TrmLn.Teig_prim(:,:,TrmLn.CrntPtNum)),...
                        imag(TrmLn.Teig_prim(:,:,TrmLn.CrntPtNum)),'x');
assignin('base','FigHdl', FigHdl);      

%---------------------------------------------------------------------------
%% 绘制窗口边界
function PlotBoundry(hObject, eventdata, handles)
global TrmLn FigHdl  PFM CtrlDev_State FlightPhaseConfig

%% 检查是否已经有历史设计点，如果有则绘制出来
    % 绘制配平俯仰角边界
    axes(handles.TrimThetaAxes);
    cla;
    grid on;
    hold on;
    plot([0,TrmLn.MaxTrimPts],[-10,-10],'r-','LineWidth',2);
    plot([0,TrmLn.MaxTrimPts],[10,10],'r-','LineWidth',2);
    xlabel('配平点号','Color',[1 0 1]);
    ylabel('配平俯仰角(°)','Color',[1 0 1]);
    xlim([0,max(TrmLn.NTrimPts, 1)]);
    
    % 绘制配平滚转角边界
    axes(handles.TrimPhiAxes);
    cla;
    grid on;
    hold on;
    plot([0,TrmLn.MaxTrimPts],[-10,-10],'r-','LineWidth',2);
    plot([0,TrmLn.MaxTrimPts],[10,10],'r-','LineWidth',2);
    xlabel('配平点号','Color',[1 0 1]);
    ylabel('配平滚转角(°)','Color',[1 0 1]);
    xlim([0,max(TrmLn.NTrimPts, 1)]);
    % 绘制配平精度边界
    axes(handles.TrimPrsAxes);
    cla;
    grid on;
    hold on;
    plot([0,TrmLn.MaxTrimPts],[-1e-6,-1e-6],'r-','LineWidth',2);
    plot([0,TrmLn.MaxTrimPts],[1e-6,1e-6],'r-','LineWidth',2);
    xlabel('配平点号','Color',[1 0 1]);
    ylabel('配平精度','Color',[1 0 1]);
    xlim([0,max(TrmLn.NTrimPts, 1)]);
    
    % 绘制配平油门指令边界/左前电机油门指令边界
    axes(handles.TrimThrCmdAxes);
    cla;
    hold on;
    grid on;  
    if FlightPhaseConfig.Value == 1
        plot([0,TrmLn.MaxTrimPts],[0,0],'r-','LineWidth',2);
        plot([0,TrmLn.MaxTrimPts],[1,1],'r-','LineWidth',2);
%         ylabel('左前电机油门指令','Color',[1 0 1]);
        ylabel('高度通道油门指令','Color',[1 0 1]);
    else
        plot([0,TrmLn.MaxTrimPts],[0,0],'r-','LineWidth',2);
        plot([0,TrmLn.MaxTrimPts],[1,1],'r-','LineWidth',2);
        ylabel('尾推电机油门指令','Color',[1 0 1]);
    end
    xlabel('配平点号','Color',[1 0 1]);
    xlim([0,max(TrmLn.NTrimPts, 1)]);
    
    % 绘制副翼配平舵偏/右前电机油门指令边界
    axes(handles.TrimDaCmdAxes);
    cla;
    hold on;
    grid on;
    if FlightPhaseConfig.Value == 1
        plot([0,TrmLn.MaxTrimPts],[0,0],'r-','LineWidth',2);
        plot([0,TrmLn.MaxTrimPts],[1,1],'r-','LineWidth',2);
%         ylabel('右前电机油门指令','Color',[1 0 1]);
        ylabel('滚转通道油门指令','Color',[1 0 1]);
    else
        plot([0,TrmLn.MaxTrimPts],[-30,-30],'r-','LineWidth',2);
        plot([0,TrmLn.MaxTrimPts],[30,30],'r-','LineWidth',2);
        ylabel('副翼偏度(°)','Color',[1 0 1]);
    end
    xlabel('配平点号','Color',[1 0 1]);
    xlim([0,max(TrmLn.NTrimPts, 1)]);
    
    % 绘制升降舵配平舵偏/左后电机油门指令边界
    axes(handles.TrimDeCmdAxes);
    cla;
    hold on;
    grid on;
    if FlightPhaseConfig.Value == 1
        plot([0,TrmLn.MaxTrimPts],[0,0],'r-','LineWidth',2);
        plot([0,TrmLn.MaxTrimPts],[1,1],'r-','LineWidth',2);
%         ylabel('左后电机油门指令','Color',[1 0 1]);
        ylabel('俯仰通道油门指令','Color',[1 0 1]);
    else
        plot([0,TrmLn.MaxTrimPts],[-30,-30],'r-','LineWidth',2);
        plot([0,TrmLn.MaxTrimPts],[30,30],'r-','LineWidth',2);
        ylabel('升降舵偏度(°)','Color',[1 0 1]);
    end
    xlabel('配平点号','Color',[1 0 1]);
    xlim([0,max(TrmLn.NTrimPts, 1)]);

    % 绘制方向舵配平舵偏/右后电机油门指令边界
    axes(handles.TrimDrCmdAxes);
    cla;
    hold on;
    grid on;
    if FlightPhaseConfig.Value == 1
        plot([0,TrmLn.MaxTrimPts],[0,0],'r-','LineWidth',2);
        plot([0,TrmLn.MaxTrimPts],[1,1],'r-','LineWidth',2);
%         ylabel('右后电机油门指令','Color',[1 0 1]);
        ylabel('偏航通道油门指令','Color',[1 0 1]);
    else
        plot([0,TrmLn.MaxTrimPts],[-30,-30],'r-','LineWidth',2);
        plot([0,TrmLn.MaxTrimPts],[30,30],'r-','LineWidth',2);
        ylabel('方向舵偏度(°)','Color',[1 0 1]);
    end
    xlabel('配平点号','Color',[1 0 1]);
    xlim([0,max(TrmLn.NTrimPts, 1)]);

% 绘制A_Prim特征根边界
    axes(handles.TrimPZMap);
    cla;
%     plot([NaN],[NaN]);
    hold on;
    grid on;
%     axis equal;
    xlabel('Re','Color',[1 0 1]);
    ylabel('Im','Color',[1 0 1]);   
    % 绘制点
    for i=1:TrmLn.NTrimPts
     	if ~isnan(TrmLn.VTrimTheta(i))
            axes(handles.TrimThetaAxes);
            FigHdl.TrimTheta(i)= plot(i,TrmLn.VTrimTheta(i),'v');
        end
        if ~isnan(TrmLn.VTrimPhi(i)) 
            axes(handles.TrimPhiAxes);
            FigHdl.TrimPhi(i)  = plot(i,TrmLn.VTrimPhi(i),'v');
        end
        if ~isnan(TrmLn.VTrimPrs(i)) 
            axes(handles.TrimPrsAxes);
            FigHdl.TrimPrs(i)  = plot(i,TrmLn.VTrimPrs(i),'v');
        end 
       if ~isnan(TrmLn.VTrimDaCmd(i)) 
            axes(handles.TrimDaCmdAxes);
            FigHdl.TrimDaCmd(i)= plot(i,TrmLn.VTrimDaCmd(i),'v');
       end
         if ~isnan(TrmLn.VTrimDeCmd(i)) 
            axes(handles.TrimDeCmdAxes);
            FigHdl.TrimDeCmd(i)= plot(i,TrmLn.VTrimDeCmd(i),'v');
         end
         if ~isnan(TrmLn.VTrimDrCmd(i)) 
            axes(handles.TrimDrCmdAxes);
            FigHdl.TrimDrCmd(i)= plot(i,TrmLn.VTrimDrCmd(i),'v');
         end
         if ~isnan(TrmLn.VTrimThrCmd(i)) 
            axes(handles.TrimThrCmdAxes);
            FigHdl.TrimThrCmd(i)= plot(i,TrmLn.VTrimThrCmd(i),'*');
         end
         if ~isnan(TrmLn.VTrimDaCmd(i))
            axes(handles.TrimPZMap);
            FigHdl.PZMap(i) = plot(real(TrmLn.Teig_prim(:,:,i)),...
                imag(TrmLn.Teig_prim(:,:,i)),'x'); 
         end
    end
    % 表格
if(TrmLn.NTrimPts>0)
    table_hv_data   = [TrmLn.Model(1:TrmLn.NTrimPts),...
                       TrmLn.VVel(1:TrmLn.NTrimPts),...
                       TrmLn.VAlt(1:TrmLn.NTrimPts),...
                       TrmLn.Vgamma0(1:TrmLn.NTrimPts),...
                       TrmLn.VNzw(1:TrmLn.NTrimPts),...
                       TrmLn.VBeta0(1:TrmLn.NTrimPts),...
                       TrmLn.Vr0(1:TrmLn.NTrimPts),...
                        ~isnan(TrmLn.VTrimDaCmd(1:TrmLn.NTrimPts))];
        % 添加表格内容[Vel Alt Gamma Nz]
        set(handles.TrimPtsTable,'Data',table_hv_data);
end
assignin('base','FigHdl', FigHdl);
%% 更新所有点是否全部配平的状态量CtrlDev_State
CtrlDev_State = ((sum(~isnan(TrmLn.VTrimDaCmd(1:TrmLn.NTrimPts)))==TrmLn.NTrimPts)&&(TrmLn.CrntPtNum>0));
assignin('base','CtrlDev_State', CtrlDev_State);

%% 
% -------------------------删除配平点数据空间-------------------------------
function RemovePtsTrimData(handles, PtsNum)
% 删除配平点的所有配平数据，但不删除配平点本身；
global TrmLn FigHdl CtrlDev_State 
%% 清理绘图句柄
% 不删除配平点在包线的绘图句柄
% if(FigHdl.Pts(PtsNum)~=0)
%     delete(FigHdl.Pts(PtsNum));
% end
if(FigHdl.TrimTheta(PtsNum)~=0)
    delete(FigHdl.TrimTheta(PtsNum));
end
if(FigHdl.TrimPhi(PtsNum)~=0)
    delete(FigHdl.TrimPhi(PtsNum));
end
if(FigHdl.TrimPrs(PtsNum)~=0)
    delete(FigHdl.TrimPrs(PtsNum));
end
if(FigHdl.TrimDaCmd(PtsNum)~=0)
    delete(FigHdl.TrimDaCmd(PtsNum));
end
if(FigHdl.TrimDeCmd(PtsNum)~=0)
    delete(FigHdl.TrimDeCmd(PtsNum));
end
if(FigHdl.TrimDrCmd(PtsNum)~=0)
    delete(FigHdl.TrimDrCmd(PtsNum));
end
if(FigHdl.TrimThrCmd(PtsNum)~=0)
    delete(FigHdl.TrimThrCmd(PtsNum));
end
if(FigHdl.PZMap(PtsNum)~=0)
    delete(FigHdl.PZMap(PtsNum));
end
% 选择点配平绘图句柄初始化
FigHdl.TrimTheta(PtsNum)   =   0;
FigHdl.TrimPhi(PtsNum)     =   0;
FigHdl.TrimPrs(PtsNum)     =   0;
FigHdl.TrimThrCmd(PtsNum)  =   0;

FigHdl.TrimDaCmd(PtsNum)    =   0;
FigHdl.TrimDeCmd(PtsNum)    =   0;
FigHdl.TrimDrCmd(PtsNum)    =   0;
FigHdl.TrimThrCmd(PtsNum)    =   0;
FigHdl.PZMap(PtsNum)         =   0;
% 初始化配平结果
TrmLn.VTrimDaCmd(PtsNum)     =    NaN; % 修改配平标志为 0
TrmLn.VTrimPhi(PtsNum)    =    NaN;
TrmLn.VTrimTheta(PtsNum)  =    NaN;
TrmLn.VTrimPrs(PtsNum)    =    NaN;
TrmLn.VTrimDaCmd(PtsNum)     =    NaN;
TrmLn.VTrimDeCmd(PtsNum)     =    NaN;
TrmLn.VTrimDrCmd(PtsNum)     =    NaN;
TrmLn.VTrimThrCmd(PtsNum)     =    NaN;
TrmLn.VVc0(PtsNum)        =    NaN;
TrmLn.VAlpha0(PtsNum)     =    NaN;

% 申请线化结果存储空间
TrmLn.TA_prim(:,:,PtsNum)            = zeros(9,9);
TrmLn.Teig_prim(:,:,PtsNum)          = NaN*ones(9,1);

TrmLn.TA_cas(:,:,PtsNum)             = zeros(9,9);
TrmLn.TB_cas(:,:,PtsNum)             = zeros(9,3);
TrmLn.TC_cas(:,:,PtsNum)             = zeros(10,9);
TrmLn.TD_cas(:,:,PtsNum)             = zeros(10,3);

TrmLn.TA_lon(:,:,PtsNum)             = zeros(9,9);
TrmLn.TB_lon(:,:,PtsNum)             = zeros(9,3);
TrmLn.TC_lon(:,:,PtsNum)             = zeros(13,9);
TrmLn.TD_lon(:,:,PtsNum)             = zeros(13,3);

TrmLn.TA_lat(:,:,PtsNum)             = zeros(9,9);
TrmLn.TB_lat(:,:,PtsNum)             = zeros(9,3);
TrmLn.TC_lat(:,:,PtsNum)             = zeros(12,9);
TrmLn.TD_lat(:,:,PtsNum)             = zeros(12,3);
% 更新表格数据
table_hv_data   = [TrmLn.Model(1:TrmLn.NTrimPts),...
                TrmLn.VVel(1:TrmLn.NTrimPts),...
                TrmLn.VAlt(1:TrmLn.NTrimPts),...
                TrmLn.Vgamma0(1:TrmLn.NTrimPts),...
                TrmLn.VNzw(1:TrmLn.NTrimPts),...
                TrmLn.VBeta0(1:TrmLn.NTrimPts),...
                TrmLn.Vr0(1:TrmLn.NTrimPts),...
                ~isnan(TrmLn.VTrimDaCmd(1:TrmLn.NTrimPts))];
% 添加表格内容[Vel Alt Gamma Nz]
set(handles.TrimPtsTable,'Data',table_hv_data);
%
assignin('base','TrmLn', TrmLn);
assignin('base','FigHdl', FigHdl);
%% 更新所有点是否全部配平的状态量CtrlDev_State
CtrlDev_State = ((sum(~isnan(TrmLn.VTrimDaCmd(1:TrmLn.NTrimPts)))==TrmLn.NTrimPts)&&(TrmLn.CrntPtNum>0));
assignin('base','CtrlDev_State', CtrlDev_State);


% --------------------------------------------------------------------
function uipanel1_ButtonDownFcn(hObject, eventdata, handles)
% hObject    handle to uipanel1 (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)


% --- Executes during object creation, after setting all properties.
function TrimLinSlctPushBttn_CreateFcn(hObject, eventdata, handles)
% hObject    handle to TrimLinSlctPushBttn (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called


% --- Executes on mouse press over axes background.
function EnvelopeAxes_ButtonDownFcn(hObject, eventdata, handles)
% hObject    handle to EnvelopeAxes (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)


function BatteryMass_Callback(hObject, eventdata, handles)
% hObject    handle to LoadMass (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of LoadMass as text
%        str2double(get(hObject,'String')) returns contents of LoadMass as a double


% --- Executes during object creation, after setting all properties.
function LoadMass_CreateFcn(hObject, eventdata, handles)
% hObject    handle to LoadMass (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: edit controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end


% --- Executes during object creation, after setting all properties.
function RocketMassEdit_CreateFcn(hObject, eventdata, handles)
% hObject    handle to RocketMassEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called



function FuelMassEdit_Callback(hObject, eventdata, handles)
% hObject    handle to BatteryMassEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of BatteryMassEdit as text
%        str2double(get(hObject,'String')) returns contents of BatteryMassEdit as a double


% --- Executes during object creation, after setting all properties.
function BatteryMassEdit_CreateFcn(hObject, eventdata, handles)
% hObject    handle to BatteryMassEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: edit controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end


% --- Executes on selection change in ConfMenu.
function ConfMenu_Callback(hObject, eventdata, handles)
% hObject    handle to ConfMenu (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: contents = cellstr(get(hObject,'String')) returns ConfMenu contents as cell array
%        contents{get(hObject,'Value')} returns selected item from ConfMenu
global FlightPhaseConfig TrmLn
if FlightPhaseConfig.Value ~= get(handles.ConfMenu, 'Value')
    IsRemoved = RemovePts(handles,1,TrmLn.MaxTrimPts);
    if(IsRemoved == -1)
        FlightPhaseConfig.Value = get(handles.ConfMenu, 'Value');
        if(FlightPhaseConfig.Value == 1) 
            FlightPhaseConfig.MultiCopterFlag = 1;
            FlightPhaseConfig.FixedWingFlag = 0;
        elseif(FlightPhaseConfig.Value == 2) 
            FlightPhaseConfig.MultiCopterFlag = 1;
            FlightPhaseConfig.FixedWingFlag = 1;
        else
            FlightPhaseConfig.MultiCopterFlag = 0;
            FlightPhaseConfig.FixedWingFlag = 1;
        end
        assignin('base','FlightPhaseConfig', FlightPhaseConfig);
        
        PlotBoundry(hObject, eventdata, handles);
    elseif(IsRemoved == 0)
        set(handles.ConfMenu, 'Value', FlightPhaseConfig.Value);
%         return;
    else
        FlightPhaseConfig.Value = get(handles.ConfMenu, 'Value');
        assignin('base','FlightPhaseConfig', FlightPhaseConfig);
        set(handles.ConfMenu, 'Value', FlightPhaseConfig.Value);
        PlotBoundry(hObject, eventdata, handles);
%         return;
    end
else
    set(handles.ConfMenu, 'Value', FlightPhaseConfig.Value);
%     return;
end
UpdateEnvelope(handles);
PlotEnvelope(hObject, eventdata, handles);

% --- Executes during object creation, after setting all properties.
function ConfMenu_CreateFcn(hObject, eventdata, handles)
% hObject    handle to ConfMenu (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: popupmenu controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end


% --- If Enable == 'on', executes on mouse press in 5 pixel border.
% --- Otherwise, executes on mouse press in 5 pixel border or over TrimPtCPkPushBttn.
function TrimPtCPkPushBttn_ButtonDownFcn(hObject, eventdata, handles)
% hObject    handle to TrimPtCPkPushBttn (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)


% --- Executes during object creation, after setting all properties.
function uipanel6_CreateFcn(hObject, eventdata, handles)
% hObject    handle to uipanel6 (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called



function LoadEdit_Callback(hObject, eventdata, handles)
% hObject    handle to LoadEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of LoadEdit as text
%        str2double(get(hObject,'String')) returns contents of LoadEdit as a double
global FlightPhaseConfig
UpdateEnvelope(handles);
PlotEnvelope(hObject, eventdata, handles);

% --- Executes during object creation, after setting all properties.
function LoadEdit_CreateFcn(hObject, eventdata, handles)
% hObject    handle to LoadEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: edit controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end



function EnergyEdit_Callback(hObject, eventdata, handles)
% hObject    handle to EnergyEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hints: get(hObject,'String') returns contents of EnergyEdit as text
%        str2double(get(hObject,'String')) returns contents of EnergyEdit as a double
UpdateEnvelope(handles);
PlotEnvelope(hObject, eventdata, handles);

% --- Executes during object creation, after setting all properties.
function EnergyEdit_CreateFcn(hObject, eventdata, handles)
% hObject    handle to EnergyEdit (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: edit controls usually have a white background on Windows.
%       See ISPC and COMPUTER.
if ispc && isequal(get(hObject,'BackgroundColor'), get(0,'defaultUicontrolBackgroundColor'))
    set(hObject,'BackgroundColor','white');
end

function UpdateEnvelope(handles)
global PFM FlightPhaseConfig Parameters

% 固定翼油动
% [Hlim, V_min, V_max] = FixedWingEnvelope(1000);

% 原函数
loadmass = str2double(get(handles.LoadEdit, 'String'));
energymass = str2double(get(handles.EnergyEdit, 'String'));
totalmass = (loadmass + energymass);
set(handles.WgtTotalText, 'String', [num2str(totalmass),'Kg']);
% set(handles.WgtTotalText, 'String', [num2str(Parameters.m),'Kg']);

Vvec =[7 7 7 7 7 15 15 15 15 15];
Avec =[0 1000 5000 12000 20000 20000 12000 5000 1000 0];

PFM.MCVelEnvelope = [0 0 10 15 25 23 ];
PFM.MCAltEnvelope = [0 4000 8000 8000 4000 0]/totalmass;
PFM.VTOLVelEnvelope = [0 0 4 22 27 30 25 ];
PFM.VTOLAltEnvelope = [0 2000 4000 6000 6000 3000 0]/totalmass;
% PFM.FWVelEnvelope = [18 22 35 40 30];
% PFM.FWAltEnvelope = [0 6000 6000 3000 0]/totalmass;
% PFM.FWVelEnvelope = [V_min(1) V_min(round(end/2)) V_min(end) V_max(end) V_max(round(end/2)) V_max(1)];
% PFM.FWAltEnvelope = [Hlim(1) Hlim(round(end/2)) Hlim(end) Hlim(end) Hlim(round(end/2)) Hlim(1)];
PFM.FWVelEnvelope = Vvec;
PFM.FWAltEnvelope = Avec;


if FlightPhaseConfig.Value == 1
    PFM.TVelEnvelope = PFM.MCVelEnvelope;
    PFM.TAltEnvelope = PFM.MCAltEnvelope;
elseif FlightPhaseConfig.Value == 2
    PFM.TVelEnvelope = PFM.VTOLVelEnvelope;
    PFM.TAltEnvelope = PFM.VTOLAltEnvelope;
else
    PFM.TVelEnvelope = PFM.FWVelEnvelope;
    PFM.TAltEnvelope = PFM.FWAltEnvelope;
end
assignin('base','PFM', PFM);

% --- Executes on button press in TrimPtsManualBttn.
function TrimPtsManualBttn_Callback(hObject, eventdata, handles)
% hObject    handle to TrimPtsManualBttn (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)
global TrmLn FigHdl CtrlDev_State 
TrmLn.MaxTrimPts=str2double(get(handles.TrimMaxPtEdit,'string'));
if(TrmLn.MaxTrimPts == TrmLn.NTrimPts)
    warndlg('设计点数已达最大，无法再添加点！','警告','modal');
    return;
end
if(str2double(get(handles.TrimMaxPtEdit,'String'))~= TrmLn.MaxTrimPts)
    TrimMaxPtEdit_Callback(hObject, eventdata, handles);
end
% 获取设计点高度值、速度值
Alt         = str2double(get(handles.TrimAltEdit,'String'));
Vel         = str2double(get(handles.TrimVelEdit,'String'));
is_inside = IsInEnvelope(Vel, Alt);
if is_inside ~=0
    % 开始图形选择
    axes(handles.EnvelopeAxes);
    % 当前已有配平点数
    TrmLn.NTrimPts 	= TrmLn.NTrimPts + 1;
    % 判断新增点是否与已有点太近，如果太近则提示，并且不增加点？？？？暂时不做该功能后续完善
    FigHdl.Pts(TrmLn.NTrimPts)  = plot(Vel,Alt,'*');
    TrmLn.VVel(TrmLn.NTrimPts) = Vel;
    TrmLn.VAlt(TrmLn.NTrimPts) = Alt;
    TrmLn.Model(TrmLn.NTrimPts) = TrmLn.constraint;
    table_hv_data   = [TrmLn.Model(1:TrmLn.NTrimPts),...
                       TrmLn.VVel(1:TrmLn.NTrimPts),...
                       TrmLn.VAlt(1:TrmLn.NTrimPts),...
                       TrmLn.Vgamma0(1:TrmLn.NTrimPts),...
                       TrmLn.VNzw(1:TrmLn.NTrimPts),...
                       TrmLn.VBeta0(1:TrmLn.NTrimPts),...
                       TrmLn.Vr0(1:TrmLn.NTrimPts),...
                        ~isnan(TrmLn.VTrimDaCmd(1:TrmLn.NTrimPts))];
    % 添加表格内容[Vel Alt Gamma Nz]
    set(handles.TrimPtsTable,'Data',table_hv_data);
    %
    assignin('base','TrmLn', TrmLn);
    assignin('base','FigHdl', FigHdl);
    %% 更新所有点是否全部配平的状态量CtrlDev_State
    CtrlDev_State = ((sum(~isnan(TrmLn.VTrimDaCmd(1:TrmLn.NTrimPts)))==TrmLn.NTrimPts)&&(TrmLn.CrntPtNum>0));
    assignin('base','CtrlDev_State', CtrlDev_State);
else
%     disp('警告，所选点位于飞行包线外！');
    warndlg('警告，所选点位于飞行包线外！');
end

% --- Executes on button press in MousePkRdBttn.
function MousePkRdBttn_Callback(hObject, eventdata, handles)
% hObject    handle to MousePkRdBttn (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hint: get(hObject,'Value') returns toggle state of MousePkRdBttn
global TrmLn CtrlDev_State
% 自动选点与手动选点和鼠标选点互斥，自动选点的时候清除所有手动点，手动选点清除所有
% 自动点，但不论自动手动选点后都可以通过表格调整编辑指定点
set(handles.ManualPkRdBttn,'value',0);
set(handles.MousePkRdBttn,'value',1);
set(handles.AutoPkRdBttn,'value',0);
%%将控件激活或者禁用
set(handles.TrimAltEdit,'Enable','off');
set(handles.TrimVelEdit,'Enable','off');
set(handles.TrimPtsManualBttn,'Enable','off');
set(handles.TrimPtsSlider,'Enable','off');
set(handles.TrimPtsAutoBttn,'Enable','off');
if(TrmLn.MaxTrimPts == TrmLn.NTrimPts)
    display('设计点数已达最大，无法再添加点！');
    return;
end
if(str2double(get(handles.TrimMaxPtEdit,'String'))~= TrmLn.MaxTrimPts)
    TrimMaxPtEdit_Callback(hObject, eventdata, handles);
end
% 开始图形选择
axes(handles.EnvelopeAxes);
[VVel,VAlt]	= my_ginput(TrmLn.MaxTrimPts - TrmLn.NTrimPts);
N           = length(VAlt);
TrmLn.VVel(TrmLn.NTrimPts-N+1:TrmLn.NTrimPts) = VVel;
TrmLn.VAlt(TrmLn.NTrimPts-N+1:TrmLn.NTrimPts) = VAlt;
TrmLn.Model(TrmLn.NTrimPts-N+1:TrmLn.NTrimPts) = TrmLn.constraint;
table_hv_data   = [TrmLn.Model(1:TrmLn.NTrimPts),...
                   TrmLn.VVel(1:TrmLn.NTrimPts),...
                   TrmLn.VAlt(1:TrmLn.NTrimPts),...
                   TrmLn.Vgamma0(1:TrmLn.NTrimPts),...
                   TrmLn.VNzw(1:TrmLn.NTrimPts),...
                   TrmLn.VBeta0(1:TrmLn.NTrimPts),...
                   TrmLn.Vr0(1:TrmLn.NTrimPts),...
                   ~isnan(TrmLn.VTrimDaCmd(1:TrmLn.NTrimPts))];
% 添加表格内容[Vel Alt Gamma Nz]
set(handles.TrimPtsTable,'Data',table_hv_data);
assignin('base','TrmLn', TrmLn);
%% 更新所有点是否全部配平的状态量CtrlDev_State
CtrlDev_State = ((sum(~isnan(TrmLn.VTrimDaCmd(1:TrmLn.NTrimPts)))==TrmLn.NTrimPts)&&(TrmLn.CrntPtNum>0));
assignin('base','CtrlDev_State', CtrlDev_State);


% --- Executes during object creation, after setting all properties.
function EnvelopeAxes_CreateFcn(hObject, eventdata, handles)
% hObject    handle to EnvelopeAxes (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: place code in OpeningFcn to populate EnvelopeAxes

%% 包线函数（非回调）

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


% --- Executes during object creation, after setting all properties.
function TrimPZMap_CreateFcn(hObject, eventdata, handles)
% hObject    handle to TrimPZMap (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    empty - handles not created until after all CreateFcns called

% Hint: place code in OpeningFcn to populate TrimPZMap
