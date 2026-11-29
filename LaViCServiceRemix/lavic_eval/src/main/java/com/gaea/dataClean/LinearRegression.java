package com.gaea.dataClean;

import com.gaea.common.nx2Matrix;
import org.taskflow.core.operator.IOperator;

/**
 * 曲线拟合
 */
public class LinearRegression  implements IOperator<nx2Matrix, nx2Matrix> {
    @Override
    public nx2Matrix execute(nx2Matrix param) throws Exception {
        System.out.println("--------------------曲线拟合开始--------------------------");
        double[] x = param.x;
        double[] y = param.y;

        int n = x.length;
        double sumX = 0, sumY = 0, sumXY = 0, sumX2 = 0;

        // 计算总和
        for (int i = 0; i < n; i++) {
            sumX += x[i];
            sumY += y[i];
            sumXY += x[i] * y[i];
            sumX2 += x[i] * x[i];
        }

        // 计算斜率(a)和截距(b)
        double a = (n * sumXY - sumX * sumY) / (n * sumX2 - sumX * sumX);
        double b = (sumY - a * sumX) / n;

        // 生成拟合后的y值
        double[] yFit = new double[n];
        for (int i = 0; i < n; i++) {
            yFit[i] = a * x[i] + b;
        }

        nx2Matrix result = new nx2Matrix(x, yFit);
        System.out.println("X values: " + java.util.Arrays.toString(result.x));
        System.out.println("Y values: " + java.util.Arrays.toString(result.y));

        System.out.println("--------------------曲线拟合结束--------------------------");

        return result;
    }
}