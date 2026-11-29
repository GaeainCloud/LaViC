import com.gaea.common.nx2Matrix;
import com.gaea.dataSource.XmlData;
import org.junit.jupiter.api.Test;

import static com.mongodb.assertions.Assertions.assertNotNull;

public class XmlDataTest {

    @Test
    void testExecuteWithLocalFile() throws Exception {
        // 创建XmlData对象
        XmlData xmlData = new XmlData();

        // 执行execute方法
        nx2Matrix result = xmlData.execute("C:\\Users\\LRR\\Desktop\\test.xml");

        // 验证结果
        assertNotNull(result);
//        assertArrayEquals(new double[]{1.0, 3.0}, result.x, 0.001);
//        assertArrayEquals(new double[]{2.0, 4.0}, result.y, 0.001);
    }


}