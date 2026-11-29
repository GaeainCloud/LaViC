import com.gaea.common.nx2Matrix;
import com.gaea.dataClean.FactorAnalysis;
import org.junit.jupiter.api.Test;

import static org.junit.jupiter.api.Assertions.assertEquals;

public class FactorAnalysisTest {

    @Test
    public void testFactorAnalysis() {
        // 创建测试数据
        double[] x = {1, 2, 3, 4, 5};
        double[] y = {2, 3, 4, 5, 6};
        nx2Matrix data = new nx2Matrix(x, y);

        // 创建因子分析对象
        FactorAnalysis factorAnalysis = new FactorAnalysis();

        // 执行因子分析
        nx2Matrix factorScores = factorAnalysis.execute(data);

        // 验证返回的因子得分数量
        assertEquals(data.x.length, factorScores.x.length, "The number of factor scores should match the number of data points");

        // 打印因子得分以供检查
        for (int i = 0; i < factorScores.x.length; i++) {
            System.out.println("Factor Score for data point " + (i + 1) + ": " + factorScores.x[i]);
        }
    }
}