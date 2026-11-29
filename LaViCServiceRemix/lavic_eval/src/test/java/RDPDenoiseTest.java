import com.gaea.common.nx2Matrix;
import com.gaea.dataClean.RDPDenoise;
import org.junit.jupiter.api.Test;

import static org.junit.jupiter.api.Assertions.assertTrue;

class RDPDenoiseTest {

    @Test
    void testRDPDenoise() {
        // 创建一个包含一些坐标点的nx2Matrix对象
        double[] x = {0.0, 1.0, 1.5, 2.0, 3.0, 4.0, 4.5, 5.0};
        double[] y = {0.0, 0.0, 1.0, 1.0, 0.0, 0.0, 1.0, 1.0};
        nx2Matrix originalMatrix = new nx2Matrix(x, y);

        // 创建RDPDenoise对象并执行去噪操作
        RDPDenoise rdpDenoise = new RDPDenoise();
        nx2Matrix denoisedMatrix = null;
        try {
            denoisedMatrix = rdpDenoise.execute(originalMatrix);
        } catch (Exception e) {
            throw new RuntimeException(e);
        }

        // 打印原始坐标点
        System.out.println("原始坐标点:");
        for (int i = 0; i < originalMatrix.x.length; i++) {
            System.out.println("(" + originalMatrix.x[i] + ", " + originalMatrix.y[i] + ")");
        }

        // 打印去噪后的坐标点
        System.out.println("去噪后的坐标点:");
        for (int i = 0; i < denoisedMatrix.x.length; i++) {
            System.out.println("(" + denoisedMatrix.x[i] + ", " + denoisedMatrix.y[i] + ")");
        }

        // 验证去噪结果
        assertTrue(denoisedMatrix.x.length <= originalMatrix.x.length);
        assertTrue(denoisedMatrix.y.length <= originalMatrix.y.length);
    }
}