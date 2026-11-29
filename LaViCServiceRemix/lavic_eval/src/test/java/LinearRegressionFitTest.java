import com.gaea.common.nx2Matrix;
import com.gaea.dataClean.LinearRegression;
import org.junit.jupiter.api.Test;

import static org.junit.jupiter.api.Assertions.assertEquals;

class LinearRegressionFitTest {

    @Test
    void testLinearRegressionFit() {
        // 创建一个包含一些坐标点的nx2Matrix对象
        double[] x = {1.0, 2.0, 3.0, 4.0, 5.0};
        double[] y = {2.0, 3.0, 5.0, 7.0, 11.0};
        nx2Matrix originalMatrix = new nx2Matrix(x, y);

        // 创建LinearRegressionFit对象并执行线性回归拟合操作
        LinearRegression linearRegressionFit = new LinearRegression();
        nx2Matrix fittedMatrix = null;
        try {
            fittedMatrix = linearRegressionFit.execute(originalMatrix);
        } catch (Exception e) {
            throw new RuntimeException(e);
        }

        // 打印原始坐标点
        System.out.println("原始坐标点:");
        for (int i = 0; i < originalMatrix.x.length; i++) {
            System.out.println("(" + originalMatrix.x[i] + ", " + originalMatrix.y[i] + ")");
        }

        // 打印拟合后的坐标点
        System.out.println("拟合后的坐标点:");
        for (int i = 0; i < fittedMatrix.x.length; i++) {
            System.out.println("(" + fittedMatrix.x[i] + ", " + fittedMatrix.y[i] + ")");
        }

        // 验证拟合结果
        assertEquals(x.length, fittedMatrix.x.length);
        assertEquals(x.length, fittedMatrix.y.length);
    }
}