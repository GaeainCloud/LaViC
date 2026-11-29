package com.gaea.util.doe;

import org.renjin.script.RenjinScriptEngineFactory;
import org.renjin.sexp.AtomicVector;
import org.renjin.sexp.IntArrayVector;
import org.renjin.sexp.ListVector;
import org.renjin.sexp.SEXP;
import org.springframework.stereotype.Component;

import javax.script.ScriptEngine;
import javax.script.ScriptException;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;

/**
 * The type Experiment design util.
 */
@Component
public class ExperimentDesignUtil {

    /**
     * The Factory.
     */
// 创建 Renjin Script Engine
    RenjinScriptEngineFactory factory = new RenjinScriptEngineFactory();
    /**
     * The Engine.
     */
    ScriptEngine engine = factory.getScriptEngine();


    /**
     * The type Experiment.
     */
    // 实验设计结果的内部表示
    public static class Experiment {
        /**
         * The Factors.
         */
        List<Integer> factors;

        /**
         * Sets factors.
         *
         * @param factors the factors
         */
        public Experiment(List<Integer> factors) {
            this.factors = factors;
        }

        /**
         * Gets factors.
         *
         * @return the factors
         */
        public List<Integer> getFactors() {
            return factors;
        }

        /**
         * Sets factors.
         *
         * @param factors the factors
         */
        public void setFactors(List<Integer> factors) {
            this.factors = factors;
        }

        @Override
        public String toString() {
            return "Experiment{" +
                    "factors=" + factors +
                    '}';
        }
    }

    /**
     * Taguchi method list.
     *
     * @param factors the factors
     * @param levels  the levels
     * @return the list
     */
// 田口方法（使用正交表）
    public List<Experiment> taguchiMethod(int factors, int levels) {

        try {
            // 载入 DoE.base 库
            engine.eval("library(DoE.base)");

            // 使用 Renjin 执行 R 代码来生成正交表
            String script = String.format("orthogonalTable <- oa.design(nlevels=%d, nfactors=%d, randomize=FALSE)", factors, levels);
            // 执行设计函数调用
            SEXP result = (SEXP) engine.eval(script.toString());
            return printDesignTable(result);
        } catch (ScriptException e) {
            throw new RuntimeException(e);
        }

    }

    /**
     * Two level k factor method list.
     *
     * @param factors the factors
     * @return the list
     */
// 二水平K因子方法
//    public List<Experiment> twoLevelKFactorMethod(int factors) {
//        try {
//            engine.eval("library(DoE.base)");
//            //2水平K因子
//            String script = String.format(
//                    "orthogonal_array <- oa.design(nlevels=2, nfactors=%d, randomize=FALSE);",
//                    factors);
//            // 执行设计函数调用
//            SEXP result = (SEXP) engine.eval(script.toString());
//
//            return printDesignTable(result);
//        } catch (ScriptException e) {
//            throw new RuntimeException(e);
//        }
//    }

    public List<Experiment> twoLevelKFactorMethod(int factors) {
        try {
            if (factors == 1) {
                // 特殊处理单因子情况
                return handleSingleFactorCase();
            }

            engine.eval("library(DoE.base)");
            String script = String.format(
                    "orthogonal_array <- oa.design(nlevels=2, nfactors=%d, randomize=FALSE);", factors);
            SEXP result = (SEXP) engine.eval(script.toString());
            return printDesignTable(result);
        } catch (ScriptException e) {
            System.err.println("Error executing R script: " + e.getMessage());
            throw new RuntimeException("Error executing R script", e);
        }
    }

    private List<Experiment> handleSingleFactorCase() {
        List<Experiment> experiments = new ArrayList<>();
        // 二水平设计，因子数量为1时，直接生成两个实验条件
        experiments.add(new Experiment(Arrays.asList(1)));
        experiments.add(new Experiment(Arrays.asList(2)));
        return experiments;
    }


    /**
     * Full factorial method list.
     *
     * @param factors the factors
     * @param levels  the levels
     * @return the list
     */
//网格全因子方法
    public List<Experiment> fullFactorialMethod(int factors, int levels) {
        List<Experiment> experimentList = new ArrayList<>();
        StringBuilder scriptBuilder = new StringBuilder();

        try {
            // 开始构建R脚本
            scriptBuilder.append("full_factorial_array <- expand.grid(");
            for (int i = 1; i <= factors; i++) {
                scriptBuilder.append("factor").append(i).append(" = as.character(1:").append(levels).append(")");
                if (i < factors) {
                    scriptBuilder.append(", ");
                }
            }
            scriptBuilder.append(")");

            // 执行R脚本生成全因子设计矩阵
            engine.eval(scriptBuilder.toString());

            // 获取full_factorial_array的内容
            SEXP result = (SEXP) engine.get("full_factorial_array");

            return printDesignTable(result);

        } catch (Exception e) {
            throw new RuntimeException("Error generating full factorial design", e);
        }

    }


    /**
     * Print design table list.
     *
     * @param result the result
     * @return the list
     */
// 打印正交表
    public List<Experiment> printDesignTable(SEXP result) {
        List<Experiment> experimentsList = new ArrayList<>();
        if (result instanceof ListVector) {
            ListVector listVector = (ListVector) result;
            List<List<Integer>> javaList = new ArrayList<>();

            // 获取正交表的列名（因素名）
            AtomicVector names = listVector.getNames();

            // 遍历正交表的每一列（因素的每个水平）
            for (int i = 0; i < names.length(); i++) {
                String name = names.getElementAsString(i);
                SEXP value = listVector.get(name);

                if (value instanceof IntArrayVector) {
                    IntArrayVector intArray = (IntArrayVector) value;
                    int[] data = intArray.toIntArray();
                    javaList.add(Arrays.asList(Arrays.stream(data).boxed().toArray(Integer[]::new)));
                } else {
                    throw new RuntimeException("Expected integer array for element '" + name + "'");
                }
            }

            // 假设javaList的每一行都是相同长度，代表一个实验条件的所有因子水平
            // 列数等于javaList的大小，即不同实验条件的数量
            if(javaList==null && javaList.isEmpty()){
                return null;
            }
            int numberOfColumns = javaList.get(0).size();

            // 初始化一个新的List，用来存储每一条数据索引相同的值
            List<Experiment> experiments = new ArrayList<>();

            // 遍历javaList的每一行，即每个实验条件
            for (int columnIndex = 0; columnIndex < numberOfColumns; columnIndex++) {
                // 创建一个新的List，用来存储当前索引的值
                List<Integer> column = new ArrayList<>();

                // 遍历每一行，收集相同索引的值
                for (List<Integer> row : javaList) {
                    column.add(row.get(columnIndex));
                }

                // 将收集到的列添加到columnarData中
                Experiment experiment = new Experiment(column);
                experiments.add(experiment);
            }

            return experiments;
        } else {
            throw new RuntimeException("Unexpected result type from Renjin");
        }
    }


    /**
     * The entry point of application.
     *
     * @param args the input arguments
     */
    public static void main(String[] args) {
        ExperimentDesignUtil experimentDesignUtil = new ExperimentDesignUtil();
        List<Experiment> experiments = experimentDesignUtil.twoLevelKFactorMethod( 1);
        List<Experiment> experiments2 = experimentDesignUtil.fullFactorialMethod( 1,2);
//        List<Experiment> experiments3 = experimentDesignUtil.taguchiMethod( 1,2);

        System.out.println("二水平K因子结果");
        for(Experiment experiment:experiments){
            System.out.println(experiment.toString());
        }


        System.out.println("网格全因因子结果");
        for(Experiment experiment:experiments2){
            System.out.println(experiment.toString());
        }

        for(Experiment experiment:experiments2){
            System.out.println(experiment.toString());
        }
    }
}