import com.gaea.agent.pojo.Agent;
import com.google.common.collect.Lists;
import lombok.Data;
import lombok.ToString;
import org.javers.core.Changes;
import org.javers.core.Javers;
import org.javers.core.JaversBuilder;
import org.javers.core.diff.Change;
import org.javers.core.diff.Diff;
import org.javers.core.diff.changetype.NewObject;
import org.javers.core.diff.changetype.ObjectRemoved;
import org.javers.core.diff.changetype.ValueChange;
import org.junit.Test;
import org.springframework.beans.BeanUtils;
import org.springframework.context.annotation.Bean;
import org.springframework.data.annotation.Id;
import pojo.DataStructure;
import pojo.DataStructureDto;
import pojo.FieldStructure;
import util.ReflectionUtils;

import java.util.List;

import static org.javers.core.diff.ListCompareAlgorithm.LEVENSHTEIN_DISTANCE;

/**
 * TestJavers2
 * <p>
 *
 * @author LRR
 * @since 2025/4/15
 */
public class TestJavers2 {
    @Data
    @ToString
    public class Student {
        @Id
        private int id;
        private String name;
        private int age;
        List<Teacher> teachers;

        public Student(int id, String name, int age) {
            this.id = id;
            this.name = name;
            this.age = age;
        }

    }

    @Data
    public class Teacher {
        private String name;
        private String age;
    }


    /**
     * 测试修改
     * 这里我们改变的对象一边有如下三种
     *     NewObject 新增
     *     ObjectRemoved 删除
     *     PropertyChange 修改
     *
     * 其中PropertyChange又细分为：
     *     ContainerChange 集合修改
     *     MapChange map修改
     *     ReferenceChange 实体引用修改
     *     ValueChange 普通值的修改
     */
    @Test
    public void changeTest() {
        Javers javers = JaversBuilder.javers().withListCompareAlgorithm(LEVENSHTEIN_DISTANCE).build();

        Student old = new Student(1, "韩信", 22);
        Teacher teacher = new Teacher();
        teacher.setName("韩信的老师");
        teacher.setAge("33");
        old.setTeachers(Lists.newArrayList(teacher));

        Student newObj = new Student(1, "阿离", 32);
        Teacher teacher1 = new Teacher();
        teacher1.setName("阿离的老师");
        teacher1.setAge("44");
        newObj.setTeachers(Lists.newArrayList(teacher1));

        Diff diff = javers.compare(old, newObj);
        System.out.println(diff.prettyPrint());


        Changes changes = diff.getChanges();
        for (Change change : changes) {
            if ((change instanceof NewObject)) {
                System.out.println("新增改动: " + change);
//                change.getAffectedObject().ifPresent(System.out::println);
                System.out.println("新增");
            }

            if ((change instanceof ObjectRemoved)) {
                System.out.println("删除改动: " + change);
//                change.getAffectedObject().ifPresent(System.out::println);
            }

            if ((change instanceof ValueChange)) {
                System.out.println("修改改动: " + change);
//                change.getAffectedObject().ifPresent(System.out::println);
            }

        }
    }


    /**
     * 对比集合
     */
    @Test
    public void compareCollections() {
        Javers javers = JaversBuilder.javers().withListCompareAlgorithm(LEVENSHTEIN_DISTANCE).build();

        Student old = new Student(1, "韩信", 22);
        Teacher teacher = new Teacher();
        teacher.setName("韩信的老师");
        teacher.setAge("33");
        old.setTeachers(Lists.newArrayList(teacher));

        Student newObj = new Student(1, "阿离", 32);
        Teacher teacher1 = new Teacher();
        teacher1.setName("阿离的老师");
        teacher1.setAge("44");
        newObj.setTeachers(Lists.newArrayList(teacher1));

        Student newObj2 = new Student(2, "奏", 18);
        Teacher teacher2 = new Teacher();
        teacher2.setName("奏的老师");
        teacher2.setAge("22");
        newObj2.setTeachers(Lists.newArrayList(teacher2));

        Diff diff = javers.compareCollections(Lists.newArrayList(old),
                Lists.newArrayList(newObj, newObj2), Student.class);
        System.out.println(diff.prettyPrint());


        Changes changes = diff.getChanges();
        for (Change change : changes) {
            if ((change instanceof NewObject)) {
                System.out.println("新增改动: " + change);
//                change.getAffectedObject().ifPresent(System.out::println);

            }

            if ((change instanceof ObjectRemoved)) {
                System.out.println("删除改动: " + change);
//                change.getAffectedObject().ifPresent(System.out::println);
            }

            if ((change instanceof ValueChange)) {
                System.out.println("修改改动: " + change);
//                change.getAffectedObject().ifPresent(System.out::println);
            }

        }

    }


    /**
     * 对比集合
     */
    @Test
    public void compareAgent() {
        Javers javers = JaversBuilder.javers().withListCompareAlgorithm(LEVENSHTEIN_DISTANCE).build();

        List<FieldStructure> fields = ReflectionUtils.getClassFields(Agent.class);
        DataStructure dataStructure = new DataStructure("1","Agent",fields);

        DataStructureDto dataStructureDto = new DataStructureDto();
        BeanUtils.copyProperties(dataStructure,dataStructureDto);


        List<FieldStructure> fields2 = ReflectionUtils.getClassFields(Agent.class);
        fields2.get(0).setType("int");
        fields2.get(3).setType("int");
        DataStructure dataStructure2 = new DataStructure("2","Agent",fields2);

        DataStructureDto dataStructureDto2 = new DataStructureDto();
        BeanUtils.copyProperties(dataStructure2,dataStructureDto2);


        Diff diff = javers.compareCollections(Lists.newArrayList(dataStructureDto),
                Lists.newArrayList(dataStructureDto2), DataStructureDto.class);
        System.out.println(diff.prettyPrint());


        Changes changes = diff.getChanges();
        for (Change change : changes) {
            if ((change instanceof NewObject)) {
                System.out.println("新增改动: " + change);
//                change.getAffectedObject().ifPresent(System.out::println);

            }

            if ((change instanceof ObjectRemoved)) {
                System.out.println("删除改动: " + change);
//                change.getAffectedObject().ifPresent(System.out::println);
            }

            if ((change instanceof ValueChange)) {
                System.out.println("修改改动: " + change);
//                change.getAffectedObject().ifPresent(System.out::println);
            }

        }

    }





}
