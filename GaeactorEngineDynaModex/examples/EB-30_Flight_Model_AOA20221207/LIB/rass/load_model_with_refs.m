%%递归加载所有的模型引用，并返回引用的模型名
function [models, modelRefCnt]= load_model_with_refs( modelName, varargin )

%初始化返回值
models = cell(0);
modelRefCnt = [];

%静态变量，标示所有的模型列表，在用于首次调用的时候初始化静态变量
persistent gModelList;
persistent gModelRefCnt;
if nargin == 1
    gModelList = cell(0);
    gModelRefCnt = [];
end

%%打开模型
gModelList = {gModelList{:}, modelName};
gModelRefCnt = [gModelRefCnt(:); 1];
load_system(modelName);

%查找当前模型所有的模型引用，并加载所有的模型引用
hmrfs = find_system(modelName, 'LookUnderMasks', 'all', 'FollowLinks', 'on', 'FindAll','on','BlockType','ModelReference');

%循环加载所有引用模型
for i_ = 1 : length(hmrfs)
    refModelName = get_param(hmrfs(i_), 'ModelName');
    
    %判断一下模型是否已经加载过了
    notExist = true;
    for index = 1:length(gModelList)
        if strcmp(refModelName, char(gModelList(index)))
            notExist = false;
            gModelRefCnt(index) = gModelRefCnt(index) +1;
        end
    end
    
    if notExist
        load_model_with_refs(refModelName, 'selfcall');
    end
end

%如果是用于调用的，那么返回数据
if nargin == 1
    models = gModelList;
    modelRefCnt = gModelRefCnt;
end
end
