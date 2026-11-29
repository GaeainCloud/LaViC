%rass模型配置脚本
function rass_config_model( modelName , os, varargin )

%os
os = lower(os);

%关闭模型标志为1
flag = 'close';
if nargin>=3
    flag = varargin{1};
end

%目标系统文件
target = 'rass';
if nargin>=4
    target = varargin{2};
end

%加载所有的模型，包括引用模型
[modelList, refCnts] = load_model_with_refs(modelName);

%存储所有的CS结构
csList = cell(0);

for i = length(modelList) : -1 : 1
    %依次模型，从下往上处理
    model = modelList{i};
    
    %%获取其配置对象
    cs = getActiveConfigSet(model);
    
    %如果是引用，那么获取其引用的配置对象
    isRefConfig = false;
    if isa(cs, 'Simulink.ConfigSetRef')
        cs = getRefConfigSet(cs);
        isRefConfig = true;
    end
    
    %判断一下CS结构是否已经修改过，如果修改过，不再做修改，特别是针对大规模的模型配置引用的情况
    csHasModified = false;
    for csi = 1 : length(csList)
        if cs == csList{csi}
            csHasModified = true;
            break;
        end
    end
    if csHasModified
        continue;
    else
        csList = {csList{:}, cs};
    end

    %按照要求生成的模型的不同，配置模型
    if i == 1
        modified = rass_config_cs(cs, os, true, 0, target);    %顶层模型，内联参数去掉
    else
        modified = rass_config_cs(cs, os, false, 0, target);   %非顶层模型，内联参数勾上
    end
    
    if modified && isRefConfig
        info = sprintf('The model: %s , use the Configuration Reference, so the configure may be lost when reload the Configuration Reference', model);
        disp(info);
    end
    
    %保存模型，不关闭,如果需要保存，保存之
    switch flag
        case 'close'
            try
                close_system(model);
            catch
                info = sprintf('Have modiy the model: %s', model);
                disp(info);
                close_system(model,1);
            end
        case 'save'
            if modified && ~isRefConfig
                %如果是引用的配置，那么不做处理，因为配置仅仅在内存中，而模型本身并未改变
                %只在文件改变的情况下保存模型
                info = sprintf('Save the model: %s', model);
                disp(info);
                save_system(model);
            end
        case 'none'
    end
end
end
