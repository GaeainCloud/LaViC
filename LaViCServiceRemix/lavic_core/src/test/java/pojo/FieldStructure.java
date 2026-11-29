package pojo;

import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;

import java.util.List;

@Data
@NoArgsConstructor
@AllArgsConstructor
public class FieldStructure {
    // 字段的唯一标识
    private String id;
    // 字段的类型，如 java.lang.String、java.util.List 等
    private String type;
    // 字段的修饰符，如 private、public 等
    private String modifiers;
    // 如果类型是 List，记录 List 中的具体类型
    private String genericType;
    // 嵌套字段，用于表示复杂类型的子字段
    private List<FieldStructure> nestedFields;
}