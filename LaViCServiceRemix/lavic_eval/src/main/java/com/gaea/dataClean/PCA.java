package com.gaea.dataClean;

import com.gaea.common.nx2Matrix;
import org.apache.commons.math3.linear.EigenDecomposition;
import org.apache.commons.math3.linear.MatrixUtils;
import org.apache.commons.math3.linear.RealMatrix;
import org.taskflow.core.operator.IOperator;

/**
 * 主成分分析
 * 主成分的数量不能超过数据的维度
 * 默认提取一个主成分
 */
public class PCA implements IOperator<nx2Matrix, nx2Matrix> {
    public nx2Matrix execute(nx2Matrix data) {
        System.out.println("--------------------主成分分析开始--------------------------");
        int k = 1;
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

        // 确保k不大于特征值的数量
        k = Math.min(k, eigenvalues.length);

        // 选择最大的k个特征值对应的特征向量
        int[] indices = sortIndices(eigenvalues);
        double[] principalComponentsX = new double[k];
        double[] principalComponentsY = new double[k];
//        for (int i = 0; i < k; i++) {
            principalComponentsX[0] = eigenvectors[indices[0]][0];
            principalComponentsY[0] = eigenvectors[indices[0]][1];
//        }


        nx2Matrix result = new nx2Matrix(principalComponentsX, principalComponentsY);
        System.out.println("X values: " + java.util.Arrays.toString(result.x));
        System.out.println("Y values: " + java.util.Arrays.toString(result.y));
        System.out.println("--------------------主成分分析结束--------------------------");
        // 将主成分转换为nx2Matrix形式
        return result;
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

    private static int[] sortIndices(double[] array) {
        int[] indices = new int[array.length];
        for (int i = 0; i < array.length; i++) {
            indices[i] = i;
        }
        for (int i = 0; i < array.length; i++) {
            for (int j = i + 1; j < array.length; j++) {
                if (array[indices[i]] < array[indices[j]]) {
                    int temp = indices[i];
                    indices[i] = indices[j];
                    indices[j] = temp;
                }
            }
        }
        return indices;
    }
}