function [op_point,op_report,trim_prs] = YHTrim(Vt,Ze,Gama,phi0,Beta,Nzw,re0,constraint,mdlfilename)
% 目前模型有较多warning信息，为加快调试速度，暂时关掉警告信息，待模型完善后删除该语句
warning off all;    

opspec = operspec(mdlfilename);
%% 根据模式不同配平
switch constraint
    case 1
% 1g平飞配平
    %状态量约束
    %phi theta psi
    opspec.States(1).Known          = [0;0;0];
    opspec.States(1).SteadyState    = [1;1;1];
    %p,q,r 
    opspec.States(2).Known          = [1;1;1];
    opspec.States(2).SteadyState    = [1;1;1];
    %ub,vb,wb
    opspec.States(3).Known          = [0;0;0];
    opspec.States(3).SteadyState    = [1;1;1];
    %xe,ye,ze
    opspec.States(4).Known          = [0;0;0];
    opspec.States(4).SteadyState    = [0;0;0];
    
    %输入量约束
    opspec.Inputs(4).Min            = 0.0;
    opspec.Inputs(4).Max            = 4.5;
    
    %输出量约束
    opspec.Outputs(18).Known        = 1;
    opspec.Outputs(18).y            = Ze;
    opspec.Outputs(22).Known        = 1;
    opspec.Outputs(22).y            = Gama;
    opspec.Outputs(24).Known        = 1;
    opspec.Outputs(24).y            = Vt;
%     opspec.Outputs(25).Known        = 1;
%     opspec.Outputs(25).y            = 0;
%     opspec.Outputs(26).Known        = 1;
%     opspec.Outputs(26).y            = 0;
%     opspec.Outputs(27).Known        = 1;
%     opspec.Outputs(27).y            = 0;

    case 2
%     爬升
        %状态量约束
        %phi theta psi
        opspec.States(1).Known          = [0;0;0];
        opspec.States(1).SteadyState    = [1;1;1];
        %p,q,r 
        opspec.States(2).Known          = [1;1;1];
        opspec.States(2).SteadyState    = [1;1;1];
        %ub,vb,wb
        opspec.States(3).Known          = [0;0;0];
        opspec.States(3).SteadyState    = [1;1;1];
        %xe,ye,ze
%         opspec.States(4).Known          = [0;0;0];
%         opspec.States(4).SteadyState    = [0;0;0];
        
        %输入量约束
        opspec.Inputs(4).Min            = 0.0;
        opspec.Inputs(4).Max            = 4.5;

        %输出量约束
        opspec.Outputs(15).Known        = 1;
        opspec.Outputs(15).y            = 0.3;
%         opspec.Outputs(18).Known        = 1;
%         opspec.Outputs(18).y            = Ze;
%         opspec.Outputs(22).Known        = 1;
%         opspec.Outputs(22).y            = Gama;
        opspec.Outputs(24).Known        = 1;
        opspec.Outputs(24).y            = Vt;
%         opspec.Outputs(3).Known         = 1;
%         opspec.Outputs(3).y             = Nzw;
    case 3
        % 定常盘旋
        %状态量约束
        %phi theta psi
        opspec.States(1).Known          = [0;0;0];
        opspec.States(1).SteadyState    = [1;1;0];
        %p,q,r 
        opspec.States(2).Known          = [0;0;0];
        opspec.States(2).SteadyState    = [1;1;1];
        %ub,vb,wb
        opspec.States(3).Known          = [0;0;0];
        opspec.States(3).SteadyState    = [1;1;1];
        %xe,ye,ze
        opspec.States(4).Known          = [0;0;0];
        opspec.States(4).SteadyState    = [0;0;1];
        
        %输入量约束
        opspec.Inputs(4).Min            = 0.0;
        opspec.Inputs(4).Max            = 4.5;

        %输出量约束
        opspec.Outputs(18).Known        = 1;
        opspec.Outputs(18).y            = Ze;
        opspec.Outputs(10).Known        = 1;
        opspec.Outputs(10).y            = phi0;
        opspec.Outputs(24).Known        = 1;
        opspec.Outputs(24).y            = Vt;
end
%%
%get the linoptions
options = linoptions('OptimizerType','lsqnonlin');%,'DisplayReport','off'graddescent_elim

% options=linoptions;
[op_point,op_report] = findop(mdlfilename,opspec,options);
%%
switch constraint
    case 1
    %计算配平精度
    %dZe*dZe + dVt*dVt + dGama*dGama + 
    %p*p + q*q + r*r + 
    %dpdt*dpdt +dqdt*dqdt + drdt*drdt + dudt*dudt + dvdt*dvdt + dwdt*dwdt;
  	trim_prs = sqrt((op_report.Outputs(18).y-Ze)*(op_report.Outputs(18).y-Ze)+...
                   (op_report.Outputs(24).y-Vt)*(op_report.Outputs(24).y-Vt)+...
                   (op_report.Outputs(22).y-Gama)*(op_report.Outputs(22).y-Gama)+...
                   op_report.Outputs(7).y*op_report.Outputs(7).y+...
                   op_report.Outputs(8).y*op_report.Outputs(8).y+...
                   op_report.Outputs(9).y*op_report.Outputs(9).y+...
                   dot(op_report.States(3).dx',op_report.States(3).dx));
%                    (op_report.Outputs(3).y-Nzw)*(op_report.Outputs(3).y-Nzw)+...
%                    Nzw的计算方法有问题，simulink有问题，物理意义尚需明确
% Beta应该如何约束也许要讨论如何完成侧向漂移状态设计
% (op_report.Outputs(20).y-Beta)*(op_report.Outputs(20).y-Beta)+...
    case 2
    %计算配平精度
  	trim_prs    = 0;
    case 3
    %计算配平精度
  	trim_prs    = 0;
    otherwise
 	%计算配平精度
  	trim_prs    = 0;  
end
