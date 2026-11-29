import com.fasterxml.jackson.databind.JsonNode;
import com.fasterxml.jackson.databind.ObjectMapper;
import com.networknt.schema.*;
import java.io.File;
import java.io.IOException;
import java.util.*;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

public class JsonValidator {
    public static void main(String[] args) {
        try {
            // 创建 ObjectMapper 用于解析 JSON
            ObjectMapper mapper = new ObjectMapper();

            // 读取 JSON Schema 文件
            File schemaFile = new File("D:\\java\\01.software\\06.idea\\workspace\\lavic_service_V2.0\\lavic_core\\src\\main\\resources\\serviceData\\schema\\patterndata_schema.json");
            JsonNode schemaNode = mapper.readTree(schemaFile);

            // 创建 JsonSchemaFactory 实例，指定 JSON Schema 版本为 draft-07
            JsonSchemaFactory factory = JsonSchemaFactory.getInstance(SpecVersion.VersionFlag.V7);
            JsonSchema schema = factory.getSchema(schemaNode);

            // 读取要校验的 JSON 数据文件
            File dataFile = new File("D:\\java\\01.software\\06.idea\\workspace\\lavic_service_V2.0\\lavic_core\\src\\main\\resources\\agentRunPattern.json");
            JsonNode dataNode = mapper.readTree(dataFile);

            // 进行校验
            Set<ValidationMessage> errors = schema.validate(dataNode);

            // 处理校验结果
            if (errors.isEmpty()) {
                System.out.println("数据校验通过");
            } else {
                System.out.println("数据校验失败：");
                for (ValidationMessage error : errors) {
                    System.out.println(error.getMessage());

                }
            }
        } catch (IOException e) {
            e.printStackTrace();
        }
    }

}