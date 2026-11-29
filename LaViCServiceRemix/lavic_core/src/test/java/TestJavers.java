import com.gaea.agent.pojo.Agent;

import org.javers.common.collections.Lists;
import org.javers.core.Changes;
import org.javers.core.Javers;
import org.javers.core.JaversBuilder;
import org.javers.core.changelog.SimpleTextChangeLog;
import org.javers.core.diff.Change;
import org.javers.core.diff.Diff;
import org.javers.core.diff.ListCompareAlgorithm;
import org.javers.core.diff.changetype.*;
import org.javers.core.diff.changetype.container.ContainerElementChange;
import org.javers.core.diff.changetype.container.ListChange;
import org.javers.core.metamodel.annotation.TypeName;
import org.javers.repository.jql.JqlQuery;
import org.javers.repository.jql.QueryBuilder;
import org.junit.Test;

import javax.swing.event.DocumentEvent;
import java.util.ArrayList;
import java.util.List;
import java.util.Set;

import static org.assertj.core.api.AssertionsForInterfaceTypes.assertThat;
import static org.javers.core.diff.ListCompareAlgorithm.LEVENSHTEIN_DISTANCE;

/**
 * TestJavers
 * <p>
 *
 * @author LRR
 * @since 2025/4/11
 */

public class TestJavers {
    public class Person {
        private String login;
        private String name;

        public Person(String login, String name) {
            this.login = login;
            this.name = name;
        }

        public String getLogin() {
            return login;
        }

        public String getName() {
            return name;
        }

        public void setLogin(String login) {
            this.login = login;
        }

        public void setName(String name) {
            this.name = name;
        }
    }

    @Test
    public void shouldCompareTwoEntities() {
        //given
        Javers javers = JaversBuilder.javers()
                .withListCompareAlgorithm(LEVENSHTEIN_DISTANCE)
                .build();

        Person robert = new Person("bob", "Robert Martin");
        javers.commit("user", robert);          // persist initial commit

        robert.name = "Robert C.";             // do some changes

        javers.commit("user", robert);

//        Changes changes = javers.findChanges(QueryBuilder.byClass(Person.class).build());
//
//        System.out.println("Changes prettyPrint :");
//        System.out.println(changes.prettyPrint());


        Changes changes = javers.findChanges(QueryBuilder.byClass(Person.class).build());

        System.out.println("Printing Changes grouped by commits and by objects :");
        changes.groupByCommit().forEach(byCommit -> {
            System.out.println("commit " + byCommit.getCommit().getId());
            byCommit.groupByObject().forEach(byObject -> {
                System.out.println("* changes on " + byObject.getGlobalId().value() + " : ");
                byObject.get().forEach(change -> System.out.println("  - " + change));
            });
        });
    }


    @Test
    public void shouldDeeplyCompareTwoTopLevelCollections() {
        //given
        Javers javers = JaversBuilder.javers().build();

        List<Person> oldList = Lists.asList(new Person("tommy", "Tommy Smart"), new Person("jimmy", "Jimmy Smart"));
        List<Person> newList = Lists.asList(new Person("tommy", "Tommy C. Smart"), new Person("jimmy1", "Jimmy Smart1"));

        //when
        Diff diff = javers.compareCollections(oldList, newList, Person.class);

        Changes changes = diff.getChanges();

        System.out.println(changes);

//        //then
//        //there should be one change of type {@link ValueChange}
//        List<ValueChange> changesByType = diff.getChangesByType(ValueChange.class);
//
//
//        for (ValueChange valueChange : changesByType) {
//            System.out.println(valueChange);
//        }

    }

//    @Test
//    public void shouldPrintTextChangeLog() {
//        // given:
//        Javers javers = JaversBuilder.javers().build();
//
//
//        List<FieldInfo> agentFields1 = new ArrayList<>();
//        FieldInfo fieldInfo1 = new FieldInfo("1", "String", "");
//        FieldInfo fieldInfo2 = new FieldInfo("2", "int", "");
//        agentFields1.add(fieldInfo1);
//        agentFields1.add(fieldInfo2);
//        DataStructure dataStructure1 = new DataStructure("Agent", agentFields1);
//        javers.commit("hr.manager", dataStructure1);
//
//
//        List<FieldInfo> agentFields2 = new ArrayList<>();
//        FieldInfo fieldInfo3 = new FieldInfo("1", "int", "");
//        FieldInfo fieldInfo4 = new FieldInfo("3", "String", "");
//        agentFields2.add(fieldInfo3);
//        agentFields2.add(fieldInfo4);
//        DataStructure dataStructure2 = new DataStructure("Agent", agentFields2);
//        javers.commit("hr.manager", dataStructure2);
//
//
//        Diff compare = javers.compareCollections(agentFields1, agentFields2, FieldInfo.class);
//        Changes changes = compare.getChanges();
//
//        List<ObjectRemoved> changesByType = changes.getChangesByType(ObjectRemoved.class);
//        for (ObjectRemoved objectRemoved : changesByType) {
//            System.out.println(objectRemoved);
//        }
//
//
//        System.out.println();
//
//        List<ValueChange> changesByType1 = compare.getChangesByType(ValueChange.class);
//
//        for (ValueChange valueChange : changesByType1) {
//            System.out.println(valueChange);
//        }
//
//
//
//
////        System.out.println(changes.getChangesByType(PropertyChange.class));
////        System.out.println(compare.prettyPrint());
////
////        List<PropertyChange> structure = compare.getPropertyChanges("structure");
////        for (PropertyChange propertyChange : structure) {
////            System.out.println(propertyChange);
////        }
////
////        List<ListChange> listChanges = compare.getChangesByType(ListChange.class);
////        for (ListChange listChange : listChanges) {
////            if ("structure".equals(listChange.getPropertyName())) {
////                for (ContainerElementChange elementChange : listChange.getChanges()) {
////                    System.out.println("Index: " + elementChange);
////                }
////            }
////        }
////
////
////
////        // when:
////        List<Change> changes = javers.findChanges(
////                QueryBuilder.byInstanceId("Agent", DataStructure.class)
////                        .withChildValueObjects().build());
////        String changeLog = javers.processChangeList(changes, new SimpleTextChangeLog());
////
////
////        System.out.println(changes);
//
//    }

}
