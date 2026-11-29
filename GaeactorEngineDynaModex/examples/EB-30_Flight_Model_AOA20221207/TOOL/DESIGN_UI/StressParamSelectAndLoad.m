function StressParamSelectAndLoad (index1,index2,param)
global UnParamVal
    % 质量模型数据
    if index1 ==1
       UnParamVal.StressFlag = 1; 
       if index2 ==1
           UnParamVal.CG_ox(2,1) = param;
       end
       if index2 ==2
           UnParamVal.CG_oy(2,1) = param;
       end
       if index2 ==3
          UnParamVal.CG_oz(2,1) = param;
       end
    end
    
    % 旋翼模型数据
    if index1 ==2
       if index2 ==1
           UnParamVal.dClda_mr(2,1) = param;
       end
       if index2 ==2
           UnParamVal.Cd_mr(2,1) = param;
       end
       if index2 ==3
           UnParamVal.dClda_tr(2,1) = param;
       end
       if index2 ==4
           UnParamVal.Cd_tr(2,1) = param;
       end
    end
    
    % 机体模块数据
    if index1 ==3
       if index2 == 1
           UnParamVal.CFX_B(2,1) = param;
       end
       if index2 == 2
           UnParamVal.CFY_B(2,1) = param;
       end
       if index2 == 3
           UnParamVal.CFZ_B(2,1) = param;
       end
       if index2 == 4
           UnParamVal.CMX_B(2,1) = param;
       end
       if index2 == 5
           UnParamVal.CMY_B(2,1) = param;
       end
       if index2 == 6
           UnParamVal.CMZ_B(2,1) = param;
       end
       if index2 == 7
           UnParamVal.CX_H(2,1) = param;
       end
       if index2 == 8
           UnParamVal.CY_H(2,1) = param;
       end
       if index2 == 9
           UnParamVal.CZ_H(2,1) = param;
       end
       if index2 == 10
           UnParamVal.CR_H(2,1) = param;
       end
       if index2 == 11
           UnParamVal.CM_H(2,1) = param;
       end
       if index2 == 12
           UnParamVal.CN_H(2,1) = param;
       end
       if index2 == 13
           UnParamVal.CX_V(2,1) = param;
       end
       if index2 == 14
           UnParamVal.CY_V(2,1) = param;
       end
       if index2 == 15
           UnParamVal.CZ_V(2,1) = param;
       end
       if index2 == 16
           UnParamVal.CR_V(2,1) = param;
       end
       if index2 == 17
           UnParamVal.CM_V(2,1) = param;
       end
       if index2 == 18
           UnParamVal.CN_V(2,1) = param;
       end
       if index2 == 19
           UnParamVal.delta_ht(2,1) = param;
       end
       if index2 == 20
           UnParamVal.delta_vt(2,1) = param;
       end
    end
     % 发动机数据
    if index1 ==4
       if index2 ==1
           UnParamVal.FuelMass(2,1) = param;
       end
    end
    % 挂载数据
    if index1 ==5
       if index2 ==1
           UnParamVal.MissleLeftFlag = 1;
           UnParamVal.MissleMassLeft(2,1) = param;
       end
       if index2 ==2
           UnParamVal.MissleRightFlag = 1;
           UnParamVal.MissleMassRight(2,1) = param;
       end
    end
    assignin('base','UnParamVal',UnParamVal);
end

