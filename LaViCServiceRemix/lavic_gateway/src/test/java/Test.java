import com.gaea.config.EnforcerFactory;
import org.casbin.jcasbin.main.Enforcer;

/**
 * The type Test.
 *
 * @Author lrr
 * @Date 2023 /6/26 14:34
 */
public class Test {
    /**
     * The entry point of application.
     *
     * @param args the input arguments
     */
    public static void main(String[] args) {

        Enforcer enforcer = EnforcerFactory.getEnforcer();

        enforcer.enforce("alice", "data1", "read", "00001", "gaeaAI", "admin");
    }
}
