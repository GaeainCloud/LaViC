function varargout = S_Maneuverability(varargin)
% S_Manv MATLAB code for S_Manv.fig
%      S_Manv, by itself, creates a new S_Manv or raises the existing
%      singleton*.
%
%      H = S_Manv returns the handle to a new S_Manv or the handle to
%      the existing singleton*.
%
%      S_Manv('CALLBACK',hObject,eventData,handles,...) calls the local
%      function named CALLBACK in S_Manv.M with the given input arguments.
%
%      S_Manv('Property','Value',...) creates a new S_Manv or raises the
%      existing singleton*.  Starting from the left, property value pairs are
%      applied to the GUI before S_Maneuverability_OpeningFcn gets called.  An
%      unrecognized property name or invalid value makes property application
%      stop.  All inputs are passed to S_Maneuverability_OpeningFcn via varargin.
%
%      *See GUI Options on GUIDE's Tools menu.  Choose "GUI allows only one
%      instance to run (singleton)".
%
% See also: GUIDE, GUIDATA, GUIHANDLES

% Edit the above text to modify the response to help S_Manv

% Last Modified by GUIDE v2.5 06-Dec-2021 17:09:02

% Begin initialization code - DO NOT EDIT
gui_Singleton = 1;
gui_State = struct('gui_Name',       mfilename, ...
                   'gui_Singleton',  gui_Singleton, ...
                   'gui_OpeningFcn', @S_Maneuverability_OpeningFcn, ...
                   'gui_OutputFcn',  @S_Maneuverability_OutputFcn, ...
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


% --- Executes just before S_Manv is made visible.
function S_Maneuverability_OpeningFcn(hObject, eventdata, handles, varargin)
% This function has no output args, see OutputFcn.
% hObject    handle to figure
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)
% varargin   command line arguments to S_Manv (see VARARGIN)

set(hObject, 'Name', '静操纵性分析');  % 界面名称

% Choose default command line output for S_Manv
handles.output = hObject;

% Update handles structure
guidata(hObject, handles);

%% 界面参数赋值(初始化）
global fixero_info mass_info

[S_Manv.Da_info, S_Manv.De_info, S_Manv.Dr_info] = FindRudderData( fixero_info );

S_Manv.dx = 0;
S_Manv.dy = 0;
S_Manv.dz = 0;

S_Manv.dde = 5;
S_Manv.dda = 5;
S_Manv.ddr = 5;

var = eval(['fixero_info.','CX_',char(S_Manv.De_info(1))]);
S_Manv.de = min(var.vy):S_Manv.dde:max(var.vy);
S_Manv.de_selected = S_Manv.De_info(1);

S_Manv.dalpha = checkDval(2, max(var.vx)-min(var.vx));
S_Manv.dbeta  = checkDval(5, max(fixero_info.CX_BETA.vy)-min(fixero_info.CX_BETA.vy));
S_Manv.alpha = min(var.vx):S_Manv.dalpha:max(var.vx);
S_Manv.beta = min(fixero_info.CX_BETA.vy): S_Manv.dbeta: max(fixero_info.CX_BETA.vy);

var = eval(['fixero_info.','CX_',char(S_Manv.Da_info(1))]);
S_Manv.da = min(var.vy):S_Manv.dda:max(var.vy);
S_Manv.da_selected = S_Manv.Da_info(1);

var = eval(['fixero_info.','CX_',char(S_Manv.Dr_info(1))]);
S_Manv.dr = min(var.vy):S_Manv.ddr:max(var.vy);
S_Manv.dr_selected = S_Manv.Dr_info(1);

% 重心参数
S_Manv.dCGx = 0.02;
S_Manv.CGx = -0.05 : S_Manv.dCGx : 0.05;
S_Manv.dCGy = 0.02;
S_Manv.CGy = -0.05 : S_Manv.dCGy : 0.05;

% z轴偏差暂不分析

% StabAnlys.S_Maneuverability用于保存该GUI界面参数
global StabAnlys
StabAnlys.S_Manv = S_Manv;
assignin('base','StabAnlys',StabAnlys);

%% 创建鼠标右键功能
c = uicontextmenu(hObject);
set(hObject, 'UIContextMenu', c);

m1 = uimenu('Parent', c, 'Label', '绘图参数设置','Callback',@FigSetting);


%% 设置ui显示当前选择舵面文本

handles.text_de_selected = uicontrol('Style', 'text', 'Parent', hObject, 'Tag', 'text_de_selected',...
                                     'Units', 'normalized', 'Position', [0.1 0.92 0.25 0.07],...
                                     'FontName', 'TimesNewRoman', 'FontWeight', 'bold','FontSize', 11,...
                                     'HorizontalAlignment', 'left', 'String', {'当前选择升降舵:',FormatRudders(S_Manv.de_selected)});
handles.text_da_selected = uicontrol('Style', 'text', 'Parent', hObject, 'Tag', 'text_da_selected',...
                                     'Units', 'normalized', 'Position', [0.4 0.92 0.25 0.07],...
                                     'FontName', 'TimesNewRoman', 'FontWeight', 'bold','FontSize', 11,...
                                     'HorizontalAlignment', 'left', 'String', {'当前选择副翼:',FormatRudders(S_Manv.da_selected)});
handles.text_dr_selected = uicontrol('Style', 'text', 'Parent', hObject, 'Tag', 'text_dr_selected',...
                                     'Units', 'normalized', 'Position', [0.7 0.92 0.25 0.07],...
                                     'FontName', 'TimesNewRoman', 'FontWeight', 'bold','FontSize', 11,...
                                     'HorizontalAlignment', 'left', 'String', {'当前选择方向舵:',FormatRudders(S_Manv.dr_selected)});

guidata(hObject, handles);    
%% 主程序

[h, IsChanged] = FigSettingsForS_Manv;
if( IsChanged )
    main_plot(hObject);
else
    main_plot(hObject);
end    
% main_plot(hObject);

% UIWAIT makes S_Manv wait for user response (see UIRESUME)
% uiwait(handles.figure1);


% --- Outputs from this function are returned to the command line.
function varargout = S_Maneuverability_OutputFcn(hObject, eventdata, handles) 
% varargout  cell array for returning output args (see VARARGOUT);
% hObject    handle to figure
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Get default command line output from handles structure
varargout{1} = handles.output;


%% 模块主函数

function main_plot(hObject)

handles = guidata(hObject);

h = waitbar(0.1, '正在初始化...');
% 初始化坐标组
try
    delete(handles.axset1);handles.axset1 = [];
    delete(handles.axset2);handles.axset2 = [];
    delete(handles.axset3);handles.axset3 = []; 
catch
end
guidata(hObject, handles);
global S_Manv                                  % 设为全局变量供子函数内部声明调用
S_Manv = evalin('base', 'StabAnlys.S_Manv');   % 重新从工作区赋于修改后的参数


%% 机身气动
global S_Stab
S_Stab = S_Manv;
[CMX_body, CMY_body, CMZ_body] = CoefAeroBody('S_Stability_mdl');

%% 升降舵舵效计算
waitbar(0.2, h, '正在计算升降舵舵效...');
S_Manv.deg = S_Manv.de;   % 升降舵舵偏

[~,~,~,CMY,~] = simmodel( 'S_Maneuverablity_mdl', S_Manv.de_selected);


dmda = gradient(CMY_body,S_Manv.dalpha);
dCMYde = (gradient(CMY',S_Manv.dde))';   % 俯仰力矩系数关于舵偏导数

De_trim = zeros(size(CMY_body));  % 配平舵偏
dade = zeros(size(CMY_body));       % 1°升降舵对应迎角增量
dmde = dade;

for i = 1:length(S_Manv.beta)
    for j = 1:length(S_Manv.alpha)
        try
            De_trim(i,j) = interp1(CMY(:,j), S_Manv.deg, -CMY_body(i,j));
        catch
            De_trim(i,j) = NaN;
        end
        try
            dmde(i,j) = interp1(S_Manv.deg, dCMYde(:,j), De_trim(i,j));
        catch
            dmde(i,j) = NaN;
        end
        dade(i,j) = dmde(i,j) / dmda(i,j);
    end
end

%% 副翼舵效计算
waitbar(0.4, h, '正在计算副翼舵效...');
S_Manv.deg = S_Manv.da;   % 副翼舵偏

[~,~,CMX,~,~] = simmodel( 'S_Maneuverablity_mdl', S_Manv.da_selected);

dCMXda = (gradient(CMX',S_Manv.dda))';  % 滚转力矩系数关于舵偏导数

Da_trim = zeros(size(CMX_body)); % 配平舵偏
for i = 1:length(S_Manv.beta)
    for j = 1:length(S_Manv.alpha)
        try 
            Da_trim(i,j) = interp1(CMX(:,j), S_Manv.deg, -CMX_body(i,j));
        catch
            Da_trim(i,j) = NaN; 
        end
    end
end


%% 方向舵舵效计算
waitbar(0.6, h, '正在计算方向舵舵效...');
S_Manv.deg = S_Manv.dr;   % 方向舵舵偏

[~,~,~,~,CMZ] = simmodel( 'S_Maneuverablity_mdl', S_Manv.dr_selected);

dCMZdr = (gradient(CMZ',S_Manv.ddr))';   % 偏航力矩系数关于舵偏导数

Dr_trim = zeros(size(CMZ_body));  % 配平舵偏
for i = 1:length(S_Manv.beta)
    for j = 1:length(S_Manv.alpha)
        try
            Dr_trim(i,j) = interp1(CMZ(:,j), S_Manv.deg, -CMZ_body(i,j));
        catch
            Dr_trim(i,j) = NaN;
        end
    end
end

%% 重心偏移影响
waitbar(0.7, h, '正在计算重心偏移影响...');
global mass_info
% x轴重心偏移，主要影响俯仰方向
S_Manv.deg = S_Manv.de;   % 升降舵舵偏

De_trim_cg = zeros([length(S_Manv.CGx),length(S_Manv.alpha)]);
dade_cg = De_trim_cg;
dmde_cg = dade_cg;
for i = 1 : length(S_Manv.CGx)
    
    S_Manv.dx = S_Manv.CGx(i); S_Manv.dy = 0; S_Manv.dz = 0;
    [~, CMY_body_cg, ~] = CoefAlphaBase('S_AlphaBase_mdl');

    [~,~,~,CMY_cg,~] = simmodel( 'S_Maneuverablity_mdl', S_Manv.de_selected);
    
    dmda_cg = gradient(CMY_body_cg,S_Manv.dalpha);
    dCMYde_cg = (gradient(CMY_cg',S_Manv.dde))';
        
    for j = 1:length(S_Manv.alpha)
        try
            De_trim_cg(i,j) = interp1(CMY_cg(:,j), S_Manv.deg, -CMY_body_cg(j));
        catch
            De_trim_cg(i,j) = NaN;
        end
        try
            dmde_cg(i,j) = interp1(S_Manv.deg, dCMYde_cg(:,j), De_trim_cg(i,j));
        catch
            dmde_cg(i,j) = NaN;
        end
        dade_cg(i,j) = dmde_cg(i,j) / dmda_cg(j);
    end
end

% y轴重心偏移，主要影响滚转方向
S_Manv.deg = S_Manv.da;   % 副翼舵偏

Da_trim_cg = zeros([length(S_Manv.CGy),length(S_Manv.alpha)]);

for i = 1 : length(S_Manv.CGy)
    
    S_Manv.dy = S_Manv.CGy(i); S_Manv.dx = 0; S_Manv.dz = 0;
    [CMX_body_cg, ~, ~] = CoefAlphaBase('S_AlphaBase_mdl');

    [~,~,CMX_cg,~,~] = simmodel( 'S_Maneuverablity_mdl', S_Manv.da_selected);
       
    for j = 1:length(S_Manv.alpha)
        try
            Da_trim_cg(i,j) = interp1(CMX_cg(:,j), S_Manv.deg, -CMX_body_cg(j));
        catch
            Da_trim_cg(i,j) = NaN;
        end
    end
end


%% 绘图

waitbar(0.8, h, '正在绘制图像...');
% 配置画图参数
set(groot,'defaultLineLineWidth',1.5);
set(groot,'defaultLineMarkerSize',8);
set(groot,'defaultAxesFontSize',12);
set(groot,'defaultAxesFontName','TimesNewRoman');
set(groot,'defaultAxesFontWeight','bold');
set(groot,'defaultAxesNextPlot','add');
set(groot,'defaultAxesXGrid','on');
set(groot,'defaultAxesYGrid','on');
set(groot,'defaultAxesXMinorGrid','on');
set(groot,'defaultAxesYMinorGrid','on');

set(groot,'defaultAxesButtonDownFcn',@myAxeBttnDown); % 单击坐标区弹窗图像

% 纵向
plotfig( hObject, S_Manv.de, CMY', S_Manv.alpha, '升降舵舵偏De(deg)', '俯仰力矩系数Cm', '\alpha', '1');
plotfig( hObject, S_Manv.de, dCMYde', S_Manv.alpha, '升降舵舵偏De(deg)', 'Cm_{{\delta}e}', '\alpha', '1');
plotfig( hObject, S_Manv.alpha, De_trim, S_Manv.beta, '迎角\alpha(deg)', '配平升降舵舵偏(deg)', '\beta', '1');
plotfig( hObject, S_Manv.alpha, dade, S_Manv.beta, '迎角\alpha(deg)', '1\circ舵偏对应迎角增量(deg)', '\beta', '1');
plotfig( hObject, S_Manv.alpha, De_trim_cg, S_Manv.CGx, '迎角\alpha(deg)', '配平升降舵舵偏(deg)', 'x轴重心偏移', '1');
plotfig( hObject, S_Manv.alpha, dade_cg, S_Manv.CGx, '迎角\alpha(deg)', '1\circ舵偏对应迎角增量(deg)', 'x轴重心偏移', '1');
% 横向
plotfig( hObject, S_Manv.da, CMX', S_Manv.alpha, '副翼舵偏Da(deg)', '滚转力矩系数Cl', '\alpha', '2');
plotfig( hObject, S_Manv.da, dCMXda', S_Manv.alpha, '副翼舵偏Da(deg)', 'Cl_{{\delta}a}', '\alpha', '2');
plotfig( hObject, S_Manv.alpha, Da_trim, S_Manv.beta, '迎角\alpha(deg)', '配平副翼舵偏(deg)', '\beta', '2');
plotfig( hObject, S_Manv.alpha, Da_trim_cg, S_Manv.CGy, '迎角\alpha(deg)', '配平副翼舵偏(deg)', 'y轴重心偏移', '2');
% 航向
plotfig( hObject, S_Manv.dr, CMZ', S_Manv.alpha, '方向舵舵偏Dr(deg)', '偏航力矩系数Cn', '\alpha', '3');
plotfig( hObject, S_Manv.dr, dCMZdr', S_Manv.alpha, '方向舵舵偏Dr(deg)', 'Cn_{{\delta}r}', '\alpha', '3');
plotfig( hObject, S_Manv.alpha, Dr_trim, S_Manv.beta, '迎角\alpha(deg)', '配平方向舵舵偏(deg)', '\beta', '3');

% 还原默认画图参数
PlotDefault();
set(groot,'defaultAxesButtonDownFcn','');


handles = guidata(hObject); %更新handles
% 显示当前选择的舵面
S_Manv.de_selected;
set(handles.text_de_selected, 'String', {'当前选择升降舵:',FormatRudders(S_Manv.de_selected)});
set(handles.text_da_selected, 'String', {'当前选择副翼:',FormatRudders(S_Manv.da_selected)});
set(handles.text_dr_selected, 'String', {'当前选择方向舵:',FormatRudders(S_Manv.dr_selected)});

guidata(hObject, handles);

waitbar(1, h, '计算结果绘制完成！');
delete(h);


%% 调用函数

% 模型运行
function [CD,CL,CMX,CMY,CMZ] = simmodel( mdl , ruddernames )
warning off

% ruddernames为待计算的舵在fixero中的变量名, 类型为cell

blockname = [mdl, '/Coef_Rudder'];

global mass_info fixero_info
global S_Manv
% 数组大小
[X, Y] = meshgrid(S_Manv.alpha, S_Manv.deg);

CD = zeros(size(X));
CL = CD;
CMX = CL;
CMY = CMX;
CMZ = CMY;

for n = 1 : length(ruddernames)
    rudder = char(ruddernames(n));
    
    load_system(mdl);
    RudderInterpNameChange( blockname, rudder);
    save_system(mdl);

    mCD = zeros(size(X));
    mCL = mCD;
    mCMX = mCL;
    mCMY = mCMX;
    mCMZ = mCMY;
    
    [r, c] = size(X);
    
    for i = 1:r
        for j = 1:c
            S_Manv.Alpha = X(i,j);
            S_Manv.Deg = Y(i,j);
            out = sim( mdl, 'SrcWorkspace', 'current' );
            mCD(i,j) = out.get('CD');
            mCL(i,j) = out.get('CL');
            mCMX(i,j) = out.get('CMX');
            mCMY(i,j) = out.get('CMY');
            mCMZ(i,j) = out.get('CMZ');
        end
    end
    
    CD = CD + mCD;
    CL = CL + mCL;
    CMX = CMX + mCMX;
    CMY = CMY + mCMY;
    CMZ = CMZ + mCMZ;
end

% 坐标轴建立， hObject为GUI句柄，posflag为创建坐标轴位置，分为'1','2','3'
function [ax] = createaxe( hObject, posflag)

handles = guidata(hObject);
ax = axes('Parent',handles.figure1);

xl = 0.05; xr = 0.03; gapx = 0.05; w = (1 - xl - xr - 2*gapx)/3;
yb = 0.06; yt = 0.08; gapy = 0.055;

switch posflag
    case '1'
        try
            handles.axset1 = [handles.axset1, ax];
        catch
            handles.axset1 = [ax];
        end
        
        axNum = length(handles.axset1);
        
        x = xl;
        h = (1 - yb - yt - (axNum - 1)*gapy)/axNum;
        
        for i = 1:axNum
            set(handles.axset1(i), 'Position', [x 1-yt-i*h-(i-1)*gapy w h]);
        end
        
    case '2'
        try
            handles.axset2 = [handles.axset2, ax];
        catch
            handles.axset2 = [ax];
        end
        
        axNum = length(handles.axset2);
        
        x = xl + gapx + w;
        h = (1 - yb - yt - (axNum - 1)*gapy)/axNum;
        
        for i = 1:axNum
            set(handles.axset2(i), 'Position', [x 1-yt-i*h-(i-1)*gapy w h]);
        end
    case '3'
        try
            handles.axset3 = [handles.axset3, ax];
        catch
            handles.axset3 = [ax];
        end
        
        axNum = length(handles.axset3);
        
        x = xl + 2*(gapx + w);
        h = (1 - yb - yt - (axNum - 1)*gapy)/axNum;
        
        for i = 1:axNum
            set(handles.axset3(i), 'Position', [x 1-yt-i*h-(i-1)*gapy w h]);
        end
    otherwise
        errordlg('invalid position! posflag must be one of the followings: 1 2 3 ');
end

guidata(hObject, handles);

% 画图
function plotfig( hObject, x, y, z, xlabel, ylabel, zlabel, posflag)
color_rng = jet(length(z));
legendstr = char(arrayfun(@(sz) [zlabel,'=',num2str(sz)] ,z,'UniformOutput',false));

[ax] = createaxe( hObject, posflag);
for i = 1:length(z)
    plot(ax,x,y(i,:),'Color',color_rng(i,:));
end

ax.XLabel.String = xlabel;
ax.YLabel.String = ylabel;
legend(ax,{legendstr},'FontSize',10);

% 机身带侧滑气动系数计算
function [mCMX, mCMY, mCMZ] = CoefAeroBody( mdl )

warning off;

global mass_info fixero_info
global S_Stab
% 数组大小
[X, Y] = meshgrid(S_Stab.alpha, S_Stab.beta);

% mCD = zeros(size(X));
% mCL = mCD;
mCMX = zeros(size(X));
mCMY = mCMX;
mCMZ = mCMY;

[r, c] = size(X);

for i = 1:r
    for j = 1:c
        S_Stab.Alpha = X(i,j);
        S_Stab.Beta = Y(i,j);
        out = sim( mdl, 'SrcWorkspace', 'current' );
%         mCD(i,j) = out.get('CD');
%         mCL(i,j) = out.get('CL');
        mCMX(i,j) = out.get('CMX');
        mCMY(i,j) = out.get('CMY');
        mCMZ(i,j) = out.get('CMZ');
    end
end

% 机身无侧滑气动系数计算
function [mCMX, mCMY, mCMZ] = CoefAlphaBase( mdl )

warning off;

global mass_info fixero_info
global S_Manv
% 数组大小
% mCD = zeros(size(X));
% mCL = mCD;
mCMX = zeros(size(S_Manv.alpha));
mCMY = mCMX;
mCMZ = mCMY;

[r, c] = size(S_Manv.alpha);

for i = 1:r
    for j = 1:c
        S_Manv.Alpha = S_Manv.alpha(i,j);
        out = sim( mdl, 'SrcWorkspace', 'current' );
%         mCD(i,j) = out.get('CD');
%         mCL(i,j) = out.get('CL');
        mCMX(i,j) = out.get('CMX');
        mCMY(i,j) = out.get('CMY');
        mCMZ(i,j) = out.get('CMZ');
    end
end 

% 修改指定模块中的插值对象
function RudderInterpNameChange( blockname, ruddername)
% Prelookup_alpha、prelookup_deg对应两个PreLookup， CX、CY、CZ、CMX、CMY、CMZ对应六个插值Interpolation_n-D

% 修改两个PreLookup中的插值对象

PreLks = find_system(blockname, 'BlockType', 'PreLookup');
for i = 1 : length(PreLks)
    name = char(get_param(PreLks(i), 'Name'));
    if( ~isempty(regexpi(name, 'alpha')))   % 模块名字中应含有'alpha'
        set_param(char(PreLks(i)), 'BreakpointsData', ['fixero_info.','CX_', ruddername, '.vx']);
    elseif( ~isempty(regexpi(name, 'deg'))) % 模块名字中应含有'deg'
        set_param(char(PreLks(i)), 'BreakpointsData', ['fixero_info.','CX_', ruddername, '.vy']);
    else
    end
end

Intrps = find_system(blockname, 'BlockType', 'Interpolation_n-D');
for i = 1 : length(Intrps)
    name = char(get_param(Intrps(i), 'Name')); % name 为'CX','CY','CZ','CR','CM','CN'
    set_param(char(Intrps(i)), 'Table', ['fixero_info.', name, '_', ruddername, '.data']);
end


% 取气动信息结构体中所有与Da、De、Dr相关数据
function [Da_info, De_info, Dr_info] = FindRudderData( aeroinfo )
fields = fieldnames( aeroinfo );
Da_info = [];
De_info = [];
Dr_info = [];
for i = 1:length(fields)
    temp = char(fields(i));
    if(~isempty(regexpi(temp, 'dal')))
        Da_name = regexpi(temp, '(?<=(CX_|CY_|CZ_|CR_|CM_|CN_))\w*','match');
        Da_info = [Da_info, Da_name];
    elseif(~isempty(regexpi(temp, 'de')))
        De_name = regexpi(temp, '(?<=(CX_|CY_|CZ_|CR_|CM_|CN_))\w*','match');
        De_info = [De_info, De_name];
    elseif(~isempty(regexpi(temp, 'dr')))
        Dr_name = regexpi(temp, '(?<=(CX_|CY_|CZ_|CR_|CM_|CN_))\w*','match');
        Dr_info = [Dr_info, Dr_name];
    else
    end
end

Da_info = unique(Da_info);
De_info = unique(De_info);
Dr_info = unique(Dr_info);

% 将cell中每个str以、隔开，一行排列
function [rowstr] = FormatRudders( Rudders )
% Rudders 为 cell 类型
rowstr = [];
for i = 1 : length(Rudders)
    str = char(Rudders(i));
    str = [str, '、'];
    rowstr = [rowstr, str];
end
rowstr(end) = '';


%% 右键函数
function FigSetting(source, callbackdata)
[h, IsChanged] = FigSettingsForS_Manv;
if( IsChanged )
    main_plot(source);
else
end
