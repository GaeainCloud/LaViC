function value = checkDval(val, Difference)
if ( Difference - 0 < 1E-6 )
    value = 1;
    return
end
digit = GetDigit( 5 , Difference);
% 带小数与不带小数
if ( digit < 0 )
    init = 10^(digit);
else
    init = 1;
end
nums = init:init:Difference;
list = nums(mod(Difference,nums)<1E-6); %所有公约数,所有可取的间隔值
temp = abs(list - val);
idx = find(temp == min(temp)); %返回最接近的公约数位置
value = list(idx(end));
end

% 返回D的十进制位数，n为起始判断位数，0会返回n
function digit = GetDigit( n, D ) 

if ( mod(D,10^n) > 1E-6)
   digit = GetDigit( n - 1, D);
else
   digit = n;
end
end