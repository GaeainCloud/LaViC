function [TuneVars,OutputVars]  = getTunableGains(mdlname) 
%
% 获取mdlname的可调增益列表 

% 从model属性'Description'中获取可调增益列表
szStrList   = get_param(mdlname,'Description');
cStrList    = textscan(szStrList,'%s');
caStrList   = cStrList{1};

isGainsTunable  = 0;
j               = 1;
k               = 1;
isOutput        = 0;
OutputList      = {};
caNameList      = {};
for i = 1:length(caStrList)
    if( isGainsTunable == 0 ) 
        if(strcmp(caStrList(i),'<GainsTunable>'))
            isGainsTunable = 1;
        end
    else
        if(strcmp(caStrList(i),'</GainsTunable>'))
            isGainsTunable = 0;
        else
            caNameList{j} = caStrList{i};
            j = j + 1;
        end
    end
  	if( isOutput == 0 ) 
        if(strcmp(caStrList(i),'<OutputVariables>'))
            isOutput = 1;
        end
    else
        if(strcmp(caStrList(i),'</OutputVariables>'))
            isOutput = 0;
        else
            OutputList{k} = caStrList{i};
            k = k + 1;
        end
    end
    
end
%
% % 从model中查找与可调增益列表匹配的增益
% bwRefs = get_param(mdlname, 'ReferencedWSVars' );
% NumTunableGains = 0;
% szNameTunableGains = cell(length(caNameList),1);
% for i = 1:length(caNameList)
%     for j = 1:length(bwRefs)
%         if strcmp(bwRefs(j).Name,caNameList{i})
%             szNameTunableGains{NumTunableGains+1} = caNameList{i};
%             NumTunableGains = NumTunableGains + 1;
%         end
%     end
% end
%
TuneVars    = caNameList;
OutputVars  = OutputList;