function [IsTable,TVarName,Var]=SearchIsTable(GainName)
global cl_param CurGainInfo 
cl_param 	= evalin('base', 'cl_param');
CurGainInfo	= evalin('base', 'CurGainInfo');
IsTable     = 0;
TVarName    = ['T',GainName]; 
N   = length(cl_param.ListOfMatrix);

for i=1:N
    if(strcmp(TVarName,cl_param.ListOfMatrix{i})==1)
        IsTable     = 1;
        break;
    end
end

if(IsTable == 0)
    TVarName    = GainName;
    eval(['Var     = cl_param.',TVarName,';']);
else
%% 
    eval(['Var.tx	= cl_param.',TVarName,'.tx;']);
    eval(['Var.data = ','cl_param.',TVarName,'.data;']);
end




