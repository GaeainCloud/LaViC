import com.gaea.common.nx2Matrix;
import com.gaea.dataClean.Distinct;
import org.junit.jupiter.api.Test;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertNotEquals;

class DistinctTest {

    @Test
    void testDistinct() {
        // 创建一个包含重复坐标的nx2Matrix对象
        double[] x = {1.0, 2.0, 3.0, 2.0, 1.0};
        double[] y = {1.0, 2.0, 3.0, 2.0, 1.0};
        nx2Matrix originalMatrix = new nx2Matrix(x, y);

        // 创建Distinct对象并执行去重操作
        Distinct distinctOperator = new Distinct();
        nx2Matrix distinctMatrix = null;
        try {
            distinctMatrix = distinctOperator.execute(originalMatrix);
        } catch (Exception e) {
            throw new RuntimeException(e);
        }

        // 打印原始坐标点
        System.out.println("原始坐标点:");
        for (int i = 0; i < originalMatrix.x.length; i++) {
            System.out.println("(" + originalMatrix.x[i] + ", " + originalMatrix.y[i] + ")");
        }

        // 打印去重后的坐标点
        System.out.println("去重后的坐标点:");
        for (int i = 0; i < distinctMatrix.x.length; i++) {
            System.out.println("(" + distinctMatrix.x[i] + ", " + distinctMatrix.y[i] + ")");
        }

        // 验证去重结果
        assertEquals(3, distinctMatrix.x.length);
        assertEquals(3, distinctMatrix.y.length);
        assertNotEquals(distinctMatrix.x[0], distinctMatrix.x[1]);
        assertNotEquals(distinctMatrix.x[1], distinctMatrix.x[2]);
        assertNotEquals(distinctMatrix.x[0], distinctMatrix.x[2]);
    }
}