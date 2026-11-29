import com.gaea.common.nx2Matrix;
import com.gaea.dataClean.PCA;
import org.junit.jupiter.api.Test;

import static org.junit.jupiter.api.Assertions.assertEquals;

public class PCATest {

    @Test
    public void testPerformPCA() {
        // 创建测试数据
        double[] x = {1, 2, 3, 4, 5};
        double[] y = {2, 3, 4, 5, 6};
        nx2Matrix data = new nx2Matrix(x, y);

        // 创建PCA对象
        PCA pca = new PCA();

        // 执行PCA，获取所有主成分
        int k = 1; // 假设数据点的数量为5
        nx2Matrix principalComponents = pca.execute(data);

        // 验证返回的主成分数量
        assertEquals(k, principalComponents.x.length, "Should return " + k + " principal components");

        // 打印主成分以供检查
        for (int i = 0; i < principalComponents.x.length; i++) {
            System.out.println("Principal Component " + (i + 1) + ": (" +
                    principalComponents.x[i] + ", " + principalComponents.y[i] + ")");
        }
    }
}