package com.gaea.dataClean;

import com.gaea.common.nx2Matrix;
import org.apache.commons.math3.stat.correlation.PearsonsCorrelation;
import org.apache.commons.math3.stat.regression.OLSMultipleLinearRegression;
import org.taskflow.core.operator.IOperator;

/**
 * 数据合理性校验
 */
public class DataValidation implements IOperator<nx2Matrix, String> {

    @Override
    public String execute(nx2Matrix data) {
        System.out.println("--------------------数据合理性校验开始--------------------------");

        if (data.x.length < 2) {
            return "Insufficient data points for validation.";
        }

        double[] x = data.x;
        double[] y = data.y;
        double[][] x2D = new double[x.length][1];
        for (int i = 0; i < x.length; i++) {
            x2D[i][0] = x[i];
        }

        // 线性回归分析
        OLSMultipleLinearRegression regression = new OLSMultipleLinearRegression();
        regression.newSampleData(y, x2D);
        double rSquared = regression.calculateRSquared();

        // 相关性分析
        PearsonsCorrelation correlation = new PearsonsCorrelation();
        double correlationCoefficient = correlation.correlation(x, y);

        // 构建返回文本
        StringBuilder result = new StringBuilder();
        result.append("Linear Regression Analysis:\n");
        result.append("R² value: ").append(String.format("%.2f", rSquared)).append("\n");
        result.append("Correlation Analysis:\n");
        result.append("Pearson Correlation Coefficient: ").append(String.format("%.2f", correlationCoefficient)).append("\n");

        if (rSquared < 0.5) {
            result.append("Data may not be reasonable. Low R² value.\n");
        } else {
            result.append("Data is reasonable based on R² value.\n");
        }

        if (Math.abs(correlationCoefficient) < 0.5) {
            result.append("Warning: Low correlation coefficient.\n");
        } else {
            result.append("Correlation coefficient indicates a strong relationship.\n");
        }
        System.out.println(result.toString());

        System.out.println("--------------------数据合理性校验结束--------------------------");

        return result.toString();
    }
}