%% ###############################函数申明#################################
% function SetWorkPointParam(hObject, eventdata, handles,NTrimPts)
%#############################函数功能说明#################################
% 
%###############################输入说明###################################
% 暂无
%###############################输出说明###################################
% 
%###############################编辑信息###################################
%作者：张吉
%创建日期：2020年08月27日；
%修改日期：2020年08月27日；
%% ###########################输入检查及处理#################################
%无
%% ###############################程序正文##################################

%1-该程序模块输入？？？
%2-该程序输出？？？
%3-设计思路
%4-table中显示有几个配平工况点——TrmLn.NTrimPts——m*1 
%5-每个控制器增益参数长度——1*n
%6-开辟配平工况点对应的控制器增益参数存储空间——m*n
%7-通过当前配平点调度m*n维的数据存储空间
%8-给开辟的空间位置编号——数据读取或存储
%9-选中当前配平点时，在增益列表中弹出已设置好的参数
%10-在配平点之间相互切换时，增益列表中的参数不被覆盖
%11-修改空间数据
%12-将修改完的数据放入存储空间
%13-当前配平点调用对应空间数据
%14-在修改参数后调用
%% 全局变量申明
global  LoopsLst GainsList cl_param CurGainInfo TrmLn cl_param_init
%% 将base空间参数导入
TrmLn        	= evalin('base', 'TrmLn');
cl_param        = evalin('base','cl_param');
cl_param_init        = evalin('base','cl_param_init');
CurGainInfo        = evalin('base','CurGainInfo');
% GainsList        = evalin('base','GainsList');
% LoopsLst        = evalin('base','LoopsLst');
%% 根据控制回路数量初始化增益列表
NLoops=3;
    for i=1:NLoops
        mdlfilename    = LoopsLst{i};
        eval(['load_system(''',mdlfilename,''')']);
        [GainsList{i},OutputLst{i}]= getTunableGains(mdlfilename);
        eval(['close_system(''',mdlfilename,''')']);
    end 
%% 申请控制器参数存储空间
%获取控制器增益参数长度
GainsListLength  = length(GainsList{i});
%开辟存储空间m*n——m为已配平点数，n为某配平点下所有增益参数
% CtrlParamStorageSpace  = cell(TrmLn.NTrimPts,NLoops*GainsListLength); 

%% 开辟存储空间并编号
CtrlOrderList={'CAS_PIT','CAS_ROL','CAS_YAW'};
if(strcmp(LoopsLst{1},CtrlOrderList{1}))
   CtrlParamStorageSpace_Pitch =cell(TrmLn.NTrimPts,GainsListLength);
     CtrlParamStorageSpace_Roll =cell(TrmLn.NTrimPts,GainsListLength);
        CtrlParamStorageSpace_Yaw =cell(TrmLn.NTrimPts,GainsListLength);    
   CtrlParamStorageSpace_CrntPtNum= [CtrlParamStorageSpace_Pitch CtrlParamStorageSpace_Roll CtrlParamStorageSpace_Yaw];   
for i=1:TrmLn.NTrimPts;  
   for j=1:NLoops*GainsListLength
         eval('CtrlParamStorageSpace_CrntPtNum{i,j};');
%        eval('CtrlParamStorageSpace_Pitch{i,j}');
%        eval('CtrlParamStorageSpace_Roll{i,j+1*GainsListLength}');
%        eval('CtrlParamStorageSpace_Yaw{i,j+2*GainsListLength}');
   end 
end
end

%% 读取当前控制器增益参数并赋值于对应的存储空间
Nname = 0;
GainName = cell(1, NLoops*GainsListLength);
for m=1:NLoops;
   for n=1:GainsListLength;
       Nname = Nname + 1;
       GainName{Nname} = GainsList{m}{n};
   end
   
end

% for i=1:TrmLn.NTrimPts
%      for j=1:NLoops*GainsListLength
%         eval(['CtrlParamStorageSpace_CrntPtNum(i,j)=','{cl_param.gains.',GainName{j},'};']);
%      end
% end

for i=1:TrmLn.NTrimPts
     for j=1:NLoops*GainsListLength
        eval(['CtrlParamStorageSpace_CrntPtNum(i,j)=','{cl_param_init.gains.',GainName{j},'};']);
         eval(['CtrlParamStorageSpace_CrntPtNum(TrmLn.CrntPtNum,j)=','{cl_param.gains.',GainName{j},'};']);
     end
end


%% 写入base空间
assignin('base','CtrlParamStorageSpace_CrntPtNum', CtrlParamStorageSpace_CrntPtNum);
