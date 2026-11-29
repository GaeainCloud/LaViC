function myAxeBttnDown( src,evt )
%myAxeBttnDown 单击坐标区弹窗显示图像
%   src为对应坐标轴handle

f = figure('Name',src.YLabel.String, 'Units', 'normalized', 'Position',[0.25 0.25 0.5 0.6]);
ax = copyobj(src, f);

ax.Units = 'normalized';
ax.Position = [0.1300 0.1100 0.7750 0.8150];
% ax.Title.String = src.YLabel.String;
ax.FontSize = 16;
ax.FontName = 'TimesNewRoman';
ax.FontWeight = 'bold';

Lines = ax.Children;
for i = 1:length(Lines)
    set(Lines(i),'LineWidth',2,'MarkerSize',8);
end


grid on
grid minor
legend('show')

end

