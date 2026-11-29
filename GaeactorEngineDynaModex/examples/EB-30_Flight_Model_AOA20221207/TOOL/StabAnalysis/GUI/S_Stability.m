function varargout = S_Stab(varargin)
% S_Stab MATLAB code for S_Stab.fig
%      S_Stab, by itself, creates a new S_Stab or raises the existing
%      singleton*.
%
%      H = S_Stab returns the handle to a new S_Stab or the handle to
%      the existing singleton*.
%
%      S_Stab('CALLBACK',hObject,eventData,handles,...) calls the local
%      function named CALLBACK in S_Stab.M with the given input arguments.
%
%      S_Stab('Property','Value',...) creates a new S_Stab or raises the
%      existing singleton*.  Starting from the left, property value pairs are
%      applied to the GUI before S_Stability_OpeningFcn gets called.  An
%      unrecognized property name or invalid value makes property application
%      stop.  All inputs are passed to S_Stability_OpeningFcn via varargin.
%
%      *See GUI Options on GUIDE's Tools menu.  Choose "GUI allows only one
%      instance to run (singleton)".
%
% See also: GUIDE, GUIDATA, GUIHANDLES

% Edit the above text to modify the response to help S_Stab

% Last Modified by GUIDE v2.5 06-Dec-2021 16:25:47

% Begin initialization code - DO NOT EDIT
gui_Singleton = 1;
gui_State = struct('gui_Name',       mfilename, ...
                   'gui_Singleton',  gui_Singleton, ...
                   'gui_OpeningFcn', @S_Stability_OpeningFcn, ...
                   'gui_OutputFcn',  @S_Stability_OutputFcn, ...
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


% --- Executes just before S_Stab is made visible.
function S_Stability_OpeningFcn(hObject, eventdata, handles, varargin)
% This function has no output args, see OutputFcn.
% hObject    handle to figure
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)
% varargin   command line arguments to S_Stab (see VARARGIN)

set(hObject, 'Name', '静稳定性分析');  % 界面名称

%% 创建鼠标右键功能
c = uicontextmenu(hObject);
set(hObject, 'UIContextMenu', c);

m1 = uimenu('Parent', c, 'Label', '绘图参数设置','Callback',@FigSetting);

%%

% Choose default command line output for S_Stab
handles.output = hObject;

% Update handles structure
guidata(hObject, handles);

%% 界面参数赋值
global fixero_info

S_Stab.dalpha = checkDval(2, max(fixero_info.CX_BETA.vx)-min(fixero_info.CX_BETA.vx));
S_Stab.dbeta  = checkDval(5, max(fixero_info.CX_BETA.vy)-min(fixero_info.CX_BETA.vy));
S_Stab.alpha = min(fixero_info.CX_BETA.vx): S_Stab.dalpha: max(fixero_info.CX_BETA.vx);
S_Stab.beta = min(fixero_info.CX_BETA.vy): S_Stab.dbeta: max(fixero_info.CX_BETA.vy);

S_Stab.dx = 0;
S_Stab.dy = 0;
S_Stab.dz = 0;

% StabAnlys.S_Stability用于保存该GUI界面参数
global StabAnlys
StabAnlys.S_Stab = S_Stab;
assignin('base','StabAnlys',StabAnlys);

%% 主程序
main_plot(hObject);

% UIWAIT makes S_Stab wait for user response (see UIRESUME)
% uiwait(handles.figure1);

% --- Outputs from this function are returned to the command line.
function varargout = S_Stability_OutputFcn(hObject, eventdata, handles) 
% varargout  cell array for returning output args (see VARARGOUT);
% hObject    handle to figure
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Get default command line output from handles structure
varargout{1} = handles.output;


%% 模块主函数

function main_plot(hObject)

handles = guidata(hObject);

h = waitbar(0.2, '正在初始化...');
% 初始化坐标组
try
    delete(handles.axset1);handles.axset1 = [];
    delete(handles.axset2);handles.axset2 = [];
    delete(handles.axset3);handles.axset3 = [];
    guidata(hObject, handles);
catch
end

global S_Stab
S_Stab = evalin('base','StabAnlys.S_Stab');

waitbar(0.5, h, '正在计算...');
[CD,CL,CMX,CMY,CMZ] = simmodel( 'S_Stability_mdl' ); %跑模型效率低，但方便后期修改维护


% 纵向静安定裕度

dCMYda = gradient(CMY,S_Stab.dalpha);
dCLda  = gradient(CL,S_Stab.dalpha);

SA = - 100 * dCMYda./dCLda;

% 滚转力矩系数导数

dCMXdb = (gradient(CMX',S_Stab.dbeta))';

% 偏航力矩系数导数

dCMZdb = (gradient(CMZ',S_Stab.dbeta))';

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

% 俯仰方向
plotfig( hObject, S_Stab.alpha, CMY, S_Stab.beta, '迎角\alpha(deg)', '俯仰力矩系数Cm', '\beta', '1');
plotfig( hObject, S_Stab.alpha, dCMYda, S_Stab.beta, '迎角\alpha(deg)', 'Cm_\alpha', '\beta', '1');
plotfig( hObject, S_Stab.alpha, SA, S_Stab.beta, '迎角\alpha(deg)', '静安定裕度SA(%)', '\beta', '1');

% 滚转方向
plotfig( hObject, S_Stab.alpha, CMX, S_Stab.beta, '迎角\alpha(deg)', '滚转力矩系数Cl', '\beta', '2'); 
plotfig( hObject, S_Stab.beta, CMX', S_Stab.alpha, '侧滑角\beta(deg)', '滚转力矩系数Cl', '\alpha', '2');
plotfig( hObject, S_Stab.beta, dCMXdb', S_Stab.alpha, '侧滑角\beta(deg)', 'Cl_{\beta}', '\alpha', '2');

% 偏航方向
plotfig( hObject, S_Stab.alpha, CMZ, S_Stab.beta, '迎角\alpha(deg)', '偏航力矩系数Cn', '\beta', '3');
plotfig( hObject, S_Stab.beta, CMZ', S_Stab.alpha, '侧滑角\beta(deg)', '偏航力矩系数Cn', '\alpha', '3');
plotfig( hObject, S_Stab.beta, dCMZdb', S_Stab.alpha, '侧滑角\beta(deg)', 'Cn_{\beta}', '\alpha', '3');

% 还原默认画图参数
PlotDefault();
set(groot,'defaultAxesButtonDownFcn','');

waitbar(1, h, '计算结果绘制完成！');
delete(h);


%% 调用函数

% 模型运行
function [mCD,mCL,mCMX,mCMY,mCMZ] = simmodel( mdl )
warning off

global mass_info fixero_info

global S_Stab

% 数组大小
[X, Y] = meshgrid(S_Stab.alpha, S_Stab.beta);

mCD = zeros(size(X));
mCL = mCD;
mCMX = mCL;
mCMY = mCMX;
mCMZ = mCMY;

[r, c] = size(X);

for i = 1:r
    for j = 1:c
        S_Stab.Alpha = X(i,j);
        S_Stab.Beta = Y(i,j);
        out = sim( mdl, 'SrcWorkspace', 'current' );
        mCD(i,j) = out.get('CD');
        mCL(i,j) = out.get('CL');
        mCMX(i,j) = out.get('CMX');
        mCMY(i,j) = out.get('CMY');
        mCMZ(i,j) = out.get('CMZ');
    end
end

% 坐标轴建立， hObject为GUI句柄，posflag为创建坐标轴位置，分为'1','2','3'
function [ax] = createaxe( hObject, posflag)

handles = guidata(hObject);
ax = axes('Parent',handles.figure1);

xl = 0.05; xr = 0.03; gapx = 0.05; w = (1 - xl - xr - 2*gapx)/3;
yb = 0.06; yt = 0.03; gapy = 0.055;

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


%% 右键函数
function FigSetting(source, callbackdata)
[h, IsChanged] = FigSettingsForS_Stab;
if( IsChanged )
    main_plot(source);
else
end
