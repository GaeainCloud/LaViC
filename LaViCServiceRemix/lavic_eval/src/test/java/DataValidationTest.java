import com.gaea.common.nx2Matrix;
import com.gaea.dataClean.DataValidation;
import org.junit.jupiter.api.Test;

import static org.junit.jupiter.api.Assertions.assertEquals;

public class DataValidationTest {

    @Test
    public void testDataValidation() {
        // 创建测试数据
        double[] x = {1, 2, 3, 4, 5};
        double[] y = {2, 3, 4, 5, 6};
        nx2Matrix data = new nx2Matrix(x, y);

        // 创建数据合理性校验对象
        DataValidation dataValidation = new DataValidation();

        // 执行数据合理性校验
        String result = dataValidation.execute(data);

        // 打印结果
        System.out.println(result);

        // 验证结果是否为预期的合理性描述
        assertEquals("线性回归分析：\n" +
                        "R²值：1.00\n" +
                        "相关性分析：\n" +
                        "皮尔逊相关系数：1.00\n" +
                        "基于R²值，数据合理。\n" +
                        "相关系数表明变量之间有很强的关系。\n",
                result, "数据验证结果应该表明数据合理");
    }
}