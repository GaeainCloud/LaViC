package util;

import com.gaea.agent.pojo.Agent;
import com.google.gson.Gson;
import pojo.FieldStructure;

import java.lang.reflect.Field;
import java.lang.reflect.ParameterizedType;
import java.lang.reflect.Type;
import java.util.ArrayList;
import java.util.List;

public class ReflectionUtils {

    // 判断是否是基本类型或基本类型的包装类
    private static boolean isPrimitiveOrWrapper(Class<?> clazz) {
        return clazz.isPrimitive() ||
                clazz.equals(Byte.class) ||
                clazz.equals(Short.class) ||
                clazz.equals(Integer.class) ||
                clazz.equals(Long.class) ||
                clazz.equals(Float.class) ||
                clazz.equals(Double.class) ||
                clazz.equals(Boolean.class) ||
                clazz.equals(Character.class);
    }

    // 判断是否是不需要进一步解析的类
    private static boolean isNotFurtherParsed(Class<?> clazz) {
        return clazz.equals(String.class) || clazz.getName().startsWith("java.");
    }

    public static List<FieldStructure> getClassFields(Class<?> clazz) {
        List<FieldStructure> fields = new ArrayList<>();
        for (Field field : clazz.getDeclaredFields()) {
            FieldStructure fieldStructure = new FieldStructure();
            fieldStructure.setId(field.getName());
            fieldStructure.setType(field.getType().getName());
            fieldStructure.setModifiers(java.lang.reflect.Modifier.toString(field.getModifiers()));

            // 检查是否是 List 类型，并获取泛型类型
            if (field.getType().equals(List.class)) {
                Type genericType = field.getGenericType();
                if (genericType instanceof ParameterizedType) {
                    ParameterizedType parameterizedType = (ParameterizedType) genericType;
                    Type[] actualTypeArguments = parameterizedType.getActualTypeArguments();
                    if (actualTypeArguments.length > 0) {
                        fieldStructure.setGenericType(actualTypeArguments[0].getTypeName());

                        // 如果泛型类型是自定义类，递归获取其字段信息
                        if (actualTypeArguments[0] instanceof Class<?>) {
                            Class<?> genericClass = (Class<?>) actualTypeArguments[0];
                            if (!isPrimitiveOrWrapper(genericClass) && !isNotFurtherParsed(genericClass)) {
                                fieldStructure.setNestedFields(getClassFields(genericClass));
                            }
                        }
                    }
                }
            }

            // 如果字段不是基本类型或基本类型的包装类，并且不是 List 类型，并且不是不需要进一步解析的类，则递归处理嵌套字段
            if (!isPrimitiveOrWrapper(field.getType()) && !field.getType().equals(List.class) && !isNotFurtherParsed(field.getType())) {
                fieldStructure.setNestedFields(getClassFields(field.getType()));
            }

            fields.add(fieldStructure);
        }
        return fields;
    }

    public static void main(String[] args) {
        // 示例：获取 Agent 类的字段信息
        List<FieldStructure> fields = getClassFields(Agent.class);
        System.out.println(new Gson().toJson(fields));
//        for (FieldStructure field : fields) {
//            System.out.println(field);
//        }
    }
}