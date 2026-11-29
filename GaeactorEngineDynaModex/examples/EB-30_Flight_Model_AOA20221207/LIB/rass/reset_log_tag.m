%%复位所有的信号线的记录状态
function [] = reset_log_tag( modelName )

%加载所有的模型
modelList = load_model_with_refs(modelName);

for i = 1: length(modelList)
    ResetLogTagOfOneModel(char(modelList(i)));
end

%关闭所有模型，除了顶层模型
for i = length(modelList) : -1 : 1 
    try
        close_system(modelList(i));
    catch
        info = sprintf('Have modiy the model: %s', char(modelList(i)));
        disp(info);
        close_system(modelList(i),1);
    end
end
end

%%清除一个模型中的信号线的记录状态
function ResetLogTagOfOneModel( modelName )
ahLine  = find_system(modelName,'FindAll','on','Type','port','PortType','outport');  % n*1

for i = 1 : length(ahLine)
    set(ahLine(i),'DataLogging','off');
    set(ahLine(i),'TestPoint','off');
end
end
