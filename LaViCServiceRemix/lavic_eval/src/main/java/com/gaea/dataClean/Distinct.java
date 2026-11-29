package com.gaea.dataClean;

import com.gaea.common.nx2Matrix;
import org.taskflow.core.operator.IOperator;
import java.util.Set;
import java.util.HashSet;
import java.util.List;
import java.util.ArrayList;

/**
 * 去重节点
 */
public class Distinct implements IOperator<nx2Matrix, nx2Matrix> {

    @Override
    public nx2Matrix execute(nx2Matrix param) throws Exception {
        System.out.println("--------------------开始去重--------------------------");
        Set<Pair> uniquePairs = new HashSet<>();
        for (int i = 0; i < param.x.length; i++) {
            uniquePairs.add(new Pair(param.x[i], param.y[i]));
        }

        List<Pair> uniqueList = new ArrayList<>(uniquePairs);
        double[] uniqueX = new double[uniqueList.size()];
        double[] uniqueY = new double[uniqueList.size()];

        for (int i = 0; i < uniqueList.size(); i++) {
            Pair pair = uniqueList.get(i);
            uniqueX[i] = pair.x;
            uniqueY[i] = pair.y;
        }

        nx2Matrix  result= new nx2Matrix(uniqueX, uniqueY);
        System.out.println("X values: " + java.util.Arrays.toString(result.x));
        System.out.println("Y values: " + java.util.Arrays.toString(result.y));

        System.out.println("--------------------去重结束--------------------------");

        return result;
    }

    private static class Pair {
        public final double x;
        public final double y;

        public Pair(double x, double y) {
            this.x = x;
            this.y = y;
        }

        @Override
        public boolean equals(Object o) {
            if (this == o) return true;
            if (o == null || getClass() != o.getClass()) return false;
            Pair pair = (Pair) o;
            return Double.compare(pair.x, x) == 0 &&
                    Double.compare(pair.y, y) == 0;
        }

        @Override
        public int hashCode() {
            return Double.hashCode(x) * 31 + Double.hashCode(y);
        }
    }
}