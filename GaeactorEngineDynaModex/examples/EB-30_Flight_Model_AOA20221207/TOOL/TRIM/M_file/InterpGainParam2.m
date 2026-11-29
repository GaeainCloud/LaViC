%% ###############################函数申明#################################
function InterpGainParam(Vc,Vt,alt_sl,DaLCmd)
% Vc  =40;
% alt_sl  = 2000;
%#############################函数功能说明#################################
% 加载控制器增益和配置参数，并对参数进行插值获取相应增益
%###############################输入说明###################################
% 暂无
%###############################输出说明###################################
% 单点增益与参数
%###############################编辑信息###################################
%作者：薛松柏
%创建日期：2017年08月31日；
%修改日期：2017年08月31日；
%% ###########################输入检查及处理#################################
%无
%% ###############################程序正文##################################
global cl_param
% 导入增益进行插值处理
cl_param   	= evalin('base', 'cl_param');
%% 根据当前状态点插值增益与参数
N   = length(cl_param.gains.ListOfMatrix);
% 目前只支持1维插值，高维插值目前没有做
if N>0
    for i=1:N
        StrTVar     = cl_param.gains.ListOfMatrix{i};
        eval(['Dim   	= ','cl_param.gains.',StrTVar,'.Dim;']);
        if(Dim == 1)
            eval(['Str_x 	= ','cl_param.gains.',StrTVar,'.tx;']);
            if(strcmp(Str_x,'Vc') || strcmp(Str_x,'Vt') || strcmp(Str_x,'alt_sl')|| strcmp(Str_x,'DaLCmd'))
                eval(['IsB = ',Str_x,'>max(cl_param.gains.',StrTVar,'.vx);']);
                eval(['IsS = ',Str_x,'<min(cl_param.gains.',StrTVar,'.vx);']);
                if(IsB)
                    eval([Str_x,'=max(cl_param.gains.',StrTVar,'.vx);']);
                end
                if(IsS)
                    eval([Str_x,'=min(cl_param.gains.',StrTVar,'.vx);']);
                end
                eval(['cl_param.gains.',StrTVar(2:end),'= interp1(cl_param.gains.',StrTVar,'.vx,cl_param.gains.',StrTVar,'.data,',Str_x,');'])
            else
                error('索引自变量超出允许范围：VC，Vt,alt_sl, DaLCmd');
            end
        elseif(Dim == 2)
            eval(['Str_x 	= ','cl_param.gains.',StrTVar,'.tx;']);
            eval(['IsB = ',Str_x,'>max(cl_param.gains.',StrTVar,'.vx);']);
            eval(['IsS = ',Str_x,'<min(cl_param.gains.',StrTVar,'.vx);']);
            if(IsB)
                eval([Str_x,'= max(cl_param.gains.',StrTVar,'.vx);']);
            end
            if(IsS)
                eval([Str_x,'=min(cl_param.gains.',StrTVar,'.vx);']);
            end
            eval(['Str_y 	= ','cl_param.gains.',StrTVar,'.ty;']);
            eval(['IsB = ',Str_y,'>max(cl_param.gains.',StrTVar,'.vy);']);
            eval(['IsS = ',Str_y,'<min(cl_param.gains.',StrTVar,'.vy);']);
            if(IsB)
                eval([Str_y,'=max(cl_param.gains.',StrTVar,'.vy);']);
            end
            if(IsS)
                eval([Str_y,'=min(cl_param.gains.',StrTVar,'.vy);']);
            end
            if((strcmp(Str_x,'Vc') || strcmp(Str_x,'Vt') || strcmp(Str_x,'alt_sl')|| strcmp(Str_x,'DaLCmd')) &&...
               (strcmp(Str_y,'Vc') || strcmp(Str_y,'Vt') || strcmp(Str_y,'alt_sl')|| strcmp(Str_y,'DaLCmd')))
                eval(['cl_param.gains.',StrTVar(2:end),'= interp2(cl_param.gains.',StrTVar,'.vy,cl_param.gains.',...
                      StrTVar,'.vx,cl_param.gains.',StrTVar,'.data,',Str_y,',',Str_x,');'])
            else
                error('索引自变量超出允许范围：VC，Vt,alt_sl, DaLCmd');
            end
        else
            error('不能支持超过两维插值！或纬度有错误');
        end
    end
end
N   = length(cl_param.params.ListOfMatrix);
if N>0
    for i=1:N
        StrTVar     = cl_param.params.ListOfMatrix{i};
        eval(['Str_x       = ','cl_param.params.',StrTVar,'.tx;']);
        eval(['cl_param.params.',StrTVar(2:end),'= interp1(cl_param.params.',StrTVar,'.vx,cl_param.params.',StrTVar,'.data,',Str_x,');'])
    end
end
%% ###########################输出检查及处理#################################
%无
assignin('base','cl_param', cl_param);
%% ################ ################退出操作#################################
%无