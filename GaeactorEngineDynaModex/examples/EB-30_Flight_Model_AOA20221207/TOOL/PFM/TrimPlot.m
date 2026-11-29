%% ###############################函数申明#################################
% function TrimPlot
%#############################函数功能说明#################################
% 绘制配平状态曲线
%###############################输入说明###################################
% 暂无
%###############################输出说明###################################
% 
%###############################编辑信息###################################
%作者：汪超
%创建日期：2018年04月23日；
%修改日期：2018年04月23日；
%% ###########################输入检查及处理#################################
%无
%% ###############################程序正文##################################
%% 平飞配平分析
V0 = 16.8:0.2:36;
[ALF0,DE0,T0,u0,w0] = Func_TrimLong(V0,0);

for i = 1:length(V0)
    [CX(i),CY(i),CZ(i),CR(i),CM(i),CN(i)] = Func_AeroCoef(ALF0(i),0,0,0,DE0(i),DE0(i));

    DCM_wb = Func_MatTrans(0,ALF0(i)*DEG_TO_RAD,0*DEG_TO_RAD,'WB');
    temp = DCM_wb*[CX(i);CY(i);CZ(i)];
    CD(i) =-temp(1);
    CC(i) = temp(2);
    CL(i) =-temp(3);
end

clear i  DCM_wb temp;

figure
hold on
plot(V0,T0,...
    'k-',...
    'LineWidth',2,...
    'MarkerEdgeColor','k');
xlabel('表空速（m/s）');ylabel('推力（N）');
% set(gca,'position',[.05  .58  .43  .4])
grid on;box on;
legend('需用推力','Location','Best')

figure
hold on
plot(V0,ALF0,...
    'b-',...
    'LineWidth',2,...
    'MarkerEdgeColor','k');
plot(V0,DE0,...
    'g-',...
    'LineWidth',2,...
    'MarkerEdgeColor','k');
xlabel('表空速（m/s）');ylabel('角度deg');
% set(gca,'position',[.05  .58  .43  .4])
grid on;box on;
legend('迎角','升降舵偏角','Location','Best')

figure
plot(CL,DE0,...
    'g-',...
    'LineWidth',2,...
    'MarkerEdgeColor','k');
xlabel('CL');ylabel('De(deg)');
% set(gca,'position',[.05  .58  .43  .4])
grid on;box on;
%% ###########################输出检查及处理#################################

%% ################################退出操作#################################
%无