import com.gaea.dataSource.SqliteData;
import org.junit.Assert;
import org.junit.Test;

import java.sql.Connection;
import java.sql.DriverManager;
import java.sql.ResultSet;
import java.sql.Statement;

public class SqliteDataTest {

    @Test
    public void testExecute() {
        // 创建SqliteData对象
        SqliteData sqliteData = new SqliteData("eval");

        try {
            // 执行查询
//            nx2Matrix execute = sqliteData.execute("C:\\Users\\LRR\\Downloads\\gaeactor_data.db");

            // 加载SQLite JDBC驱动
            Class.forName("org.sqlite.JDBC");

            // 建立数据库连接
            String url = "jdbc:sqlite:C:\\Users\\LRR\\Downloads\\gaeactor_data.db";
            Connection conn = DriverManager.getConnection(url);

            // 创建Statement对象
            Statement stmt = conn.createStatement();

            // 执行SQL查询语句
            String sql = "SELECT * FROM your_table_name";
            ResultSet rs = stmt.executeQuery(sql);

            // 处理查询结果
            while (rs.next()) {
                int id = rs.getInt("id");
                String name = rs.getString("name");
                System.out.println("ID: " + id + ", Name: " + name);
            }

            // 关闭资源
            rs.close();
            stmt.close();
            conn.close();

        } catch (Exception e) {
            // 异常处理
            e.printStackTrace();
            Assert.fail("查询数据库失败");
        }
    }
}