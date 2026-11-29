import com.gaea.dataClean.Distinct;
import com.gaea.dataClean.FactorAnalysis;
import com.gaea.dataSource.ExcelData;
import org.junit.Test;
import org.taskflow.core.DagEngine;
import org.taskflow.core.operator.IOperator;
import org.taskflow.core.thread.pool.CustomThreadPool;
import org.taskflow.core.wrapper.OperatorWrapper;

import java.util.concurrent.ExecutorService;

public class TestFlow1 {
    ExecutorService executor = CustomThreadPool.newFixedThreadPoolWrapper(3);
    IOperator operator1 = new ExcelData();
    IOperator operator2 = new Distinct();
    IOperator operator3 = new FactorAnalysis();



    @Test
    public void test() {
        DagEngine engine = new DagEngine(executor);
        OperatorWrapper<Object, Object> wrapper1 = new OperatorWrapper<Void, Integer>()
                .id("1")
                .engine(engine)
                .operator(operator1)
                .context("D:\\AllAgent\\eval\\test.xlsx");


        OperatorWrapper<Object, Object> wrapper2 = new OperatorWrapper<Void, Integer>()
                .id("2")
                .engine(engine)
                .operator(operator2)
                .depend("1")
                .addParamFromWrapperId("1");

        OperatorWrapper<Object, Object> wrapper3 = new OperatorWrapper<Void, Integer>()
                .id("3")
                .engine(engine)
                .operator(operator3)
                .depend("1")
                .addParamFromWrapperId("2");
        engine.runAndWait(9000);
        if (engine.getEx() != null) {
            engine.getEx().printStackTrace();
        }
        System.out.println(wrapper1.getOperatorResult().getResult());


    }
}
