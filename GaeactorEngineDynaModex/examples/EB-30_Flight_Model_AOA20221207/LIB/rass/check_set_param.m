%检查参数是否相同，不相同才进行设置，以免造成模型改变
function modified = check_set_param( handle, option, value )
%缺省返回值为假
modified = false;

%获取老参数
oldvalue = get_param(handle, option);

%根据老参数的类型，进行比较

%如果是字符串
if ischar(oldvalue)
    if ~strcmp(oldvalue, value)
        set_param(handle, option, value);
        modified = true;
         info = sprintf('The option has changed : %s ', option);
         disp(info);
    else
        return;
    end
end

%如果是数字
if isnumeric(oldvalue)
    if oldvalue ~= value
        set_param(handle, option, value);
        modified = true;
         info = sprintf('The option has changed : %s ', option);
         disp(info);
    else
        return;
    end
end

end