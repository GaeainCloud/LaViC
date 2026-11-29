function varargout = StabAnalysis(varargin)
% STABANALYSIS MATLAB code for StabAnalysis.fig
%      STABANALYSIS, by itself, creates a new STABANALYSIS or raises the existing
%      singleton*.
%
%      H = STABANALYSIS returns the handle to a new STABANALYSIS or the handle to
%      the existing singleton*.
%
%      STABANALYSIS('CALLBACK',hObject,eventData,handles,...) calls the local
%      function named CALLBACK in STABANALYSIS.M with the given input arguments.
%
%      STABANALYSIS('Property','Value',...) creates a new STABANALYSIS or raises the
%      existing singleton*.  Starting from the left, property value pairs are
%      applied to the GUI before StabAnalysis_OpeningFcn gets called.  An
%      unrecognized property name or invalid value makes property application
%      stop.  All inputs are passed to StabAnalysis_OpeningFcn via varargin.
%
%      *See GUI Options on GUIDE's Tools menu.  Choose "GUI allows only one
%      instance to run (singleton)".
%
% See also: GUIDE, GUIDATA, GUIHANDLES

% Edit the above text to modify the response to help StabAnalysis

% Last Modified by GUIDE v2.5 07-Dec-2021 18:22:51

% Begin initialization code - DO NOT EDIT
gui_Singleton = 1;
gui_State = struct('gui_Name',       mfilename, ...
                   'gui_Singleton',  gui_Singleton, ...
                   'gui_OpeningFcn', @StabAnalysis_OpeningFcn, ...
                   'gui_OutputFcn',  @StabAnalysis_OutputFcn, ...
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


% --- Executes just before StabAnalysis is made visible.
function StabAnalysis_OpeningFcn(hObject, eventdata, handles, varargin)
% This function has no output args, see OutputFcn.
% hObject    handle to figure
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)
% varargin   command line arguments to StabAnalysis (see VARARGIN)



% Choose default command line output for StabAnalysis
handles.output = hObject;

% Update handles structure
guidata(hObject, handles);

% UIWAIT makes StabAnalysis wait for user response (see UIRESUME)
% uiwait(handles.figure1);

% --- Outputs from this function are returned to the command line.
function varargout = StabAnalysis_OutputFcn(hObject, eventdata, handles) 
% varargout  cell array for returning output args (see VARARGOUT);
% hObject    handle to figure
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Get default command line output from handles structure
varargout{1} = handles.output;



% --- Executes on button press in D_StabilityPushBttn.
function D_StabilityPushBttn_Callback(hObject, eventdata, handles)
% hObject    handle to D_StabilityPushBttn (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)
D_Stability;


% --- Executes when user attempts to close figure1.
function figure1_CloseRequestFcn(hObject, eventdata, handles)
% hObject    handle to figure1 (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)

% Hint: delete(hObject) closes the figure
% CloseFiguresPushBttn_Callback(handles.CloseFiguresPushBttn, eventdata, handles);
delete(hObject);


% --- Executes on button press in S_StabilityPushBttn.
function S_StabilityPushBttn_Callback(hObject, eventdata, handles)
% hObject    handle to S_StabilityPushBttn (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)
S_Stability;

% --- Executes on button press in S_ManeuverabilityPushBttn.
function S_ManeuverabilityPushBttn_Callback(hObject, eventdata, handles)
% hObject    handle to S_ManeuverabilityPushBttn (see GCBO)
% eventdata  reserved - to be defined in a future version of MATLAB
% handles    structure with handles and user data (see GUIDATA)
S_Maneuverability;
