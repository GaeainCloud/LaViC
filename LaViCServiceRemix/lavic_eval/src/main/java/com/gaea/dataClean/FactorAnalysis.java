package com.gaea.dataClean;

import com.gaea.common.nx2Matrix;
import org.apache.commons.math3.linear.EigenDecomposition;
import org.apache.commons.math3.linear.MatrixUtils;
import org.apache.commons.math3.linear.RealMatrix;
import org.taskflow.core.operator.IOperator;


/**
 * 因子分析
 */
public class FactorAnalysis implements IOperator<nx2Matrix, nx2Matrix> {

    @Override
    public nx2Matrix execute(nx2Matrix data) {
        System.out.println("--------------------因子分析开始--------------------------");
        int numDataPoints = data.x.length;
        // 计算均值
        double meanX = mean(data.x);
        double meanY = mean(data.y);

        // 中心化数据
        double[] centeredX = center(data.x, meanX);
        double[] centeredY = center(data.y, meanY);

        // 构建协方差矩阵
        double[][] covarianceMatrix = covariance(centeredX, centeredY);

        // 使用Apache Commons Math库计算特征值和特征向量
        RealMatrix matrix = MatrixUtils.createRealMatrix(covarianceMatrix);
        EigenDecomposition eigenDecomposition = new EigenDecomposition(matrix);
        double[] eigenvalues = eigenDecomposition.getRealEigenvalues();
        double[][] eigenvectors = eigenDecomposition.getV().getData();

        // 选择最大的特征值对应的特征向量
        int maxIndex = maxIndex(eigenvalues);
        double[] firstFactor = eigenvectors[maxIndex];

        // 计算因子得分
        double[] factorScores = new double[numDataPoints];
        for (int i = 0; i < numDataPoints; i++) {
            factorScores[i] = centeredX[i] * firstFactor[0] + centeredY[i] * firstFactor[1];
        }

        nx2Matrix  result= new nx2Matrix(factorScores, factorScores);
        System.out.println("因子分析输出数据：");
        System.out.println("X values: " + java.util.Arrays.toString(result.x));
        System.out.println("Y values: " + java.util.Arrays.toString(result.y));

        System.out.println("--------------------因子分析结束--------------------------");

        // 将因子得分转换为nx2Matrix形式
        return result; // 第二维保持为0或不使用
    }

    private static double mean(double[] values) {
        double sum = 0.0;
        for (double v : values) {
            sum += v;
        }
        return sum / values.length;
    }

    private static double[] center(double[] values, double mean) {
        double[] centered = new double[values.length];
        for (int i = 0; i < values.length; i++) {
            centered[i] = values[i] - mean;
        }
        return centered;
    }

    private static double[][] covariance(double[] x, double[] y) {
        double covXY = 0.0;
        double varX = 0.0;
        double varY = 0.0;

        for (int i = 0; i < x.length; i++) {
            covXY += x[i] * y[i];
            varX += x[i] * x[i];
            varY += y[i] * y[i];
        }

        covXY /= (x.length - 1);
        varX /= (x.length - 1);
        varY /= (x.length - 1);

        double[][] covMatrix = {
                {varX, covXY},
                {covXY, varY}
        };

        return covMatrix;
    }

    private static int maxIndex(double[] array) {
        int maxIndex = 0;
        for (int i = 1; i < array.length; i++) {
            if (array[i] > array[maxIndex]) {
                maxIndex = i;
            }
        }
        return maxIndex;
    }
}