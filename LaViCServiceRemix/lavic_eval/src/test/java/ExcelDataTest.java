import com.gaea.common.nx2Matrix;
import com.gaea.dataSource.ExcelData;
import org.junit.jupiter.api.Test;

import java.io.File;

import static org.junit.jupiter.api.Assertions.assertEquals;

public class ExcelDataTest {

    @Test
    public void testExecute() throws Exception {
        // 创建一个临时的 Excel 文件用于测试
        File tempExcelFile = new File("D:\\java\\01.software\\06.idea\\workspace\\lavic-service\\lavic_eval\\src\\main\\resources\\datasource\\test.xlsx");


        // 创建 ExcelData 实例并执行
        ExcelData excelData = new ExcelData();
        nx2Matrix result = excelData.execute(tempExcelFile.getAbsolutePath());


        // 打印结果
        System.out.println("X values: " + java.util.Arrays.toString(result.x));
        System.out.println("Y values: " + java.util.Arrays.toString(result.y));

//        // 验证结果
//        double[] expectedX = {1.0, 3.0};
//        double[] expectedY = {2.0, 4.0};
//        assertArrayEquals(expectedX, result.x, 0.001);
//        assertArrayEquals(expectedY, result.y, 0.001);
    }

    // 重写 assertArrayEquals 方法以处理 double 数组
    private void assertArrayEquals(double[] expected, double[] actual, double delta) {
        assertEquals(expected.length, actual.length);
        for (int i = 0; i < expected.length; i++) {
            assertEquals(expected[i], actual[i], delta);
        }
    }
}