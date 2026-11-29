package com.gaea.dataClean;

import com.gaea.common.nx2Matrix;
import org.taskflow.core.operator.IOperator;
import java.util.ArrayList;
import java.util.List;


/**
 * 去噪节点
 */
public class RDPDenoise implements IOperator<nx2Matrix, nx2Matrix> {
    private double epsilon = 0.5;

//    public RDPDenoise(double epsilon) {
//        this.epsilon = epsilon;
//    }

    @Override
    public nx2Matrix execute(nx2Matrix param) throws Exception {
        System.out.println("--------------------去噪开始--------------------------");
        double[] x = param.x;
        double[] y = param.y;
        List<Integer> points = new ArrayList<>();
        for (int i = 0; i < x.length; i++) {
            points.add(i);
        }

        List<Integer> remaining = rdp(points, x, y, epsilon);
        double[] newX = new double[remaining.size()];
        double[] newY = new double[remaining.size()];
        for (int i = 0; i < remaining.size(); i++) {
            int index = remaining.get(i);
            newX[i] = x[index];
            newY[i] = y[index];
        }
        nx2Matrix result = new nx2Matrix(newX, newY);

        System.out.println("X values: " + java.util.Arrays.toString(result.x));
        System.out.println("Y values: " + java.util.Arrays.toString(result.y));
        System.out.println("--------------------去噪结束--------------------------");

        return result;
    }

    private List<Integer> rdp(List<Integer> points, double[] x, double[] y, double epsilon) {
        int start = 0;
        int end = points.size() - 1;
        double dMax = 0.0;
        int index = 0;

        for (int i = start + 1; i < end; i++) {
            double d = perpendicularDistance(x[points.get(i)], y[points.get(i)], x[points.get(start)], y[points.get(start)], x[points.get(end)], y[points.get(end)]);
            if (d > dMax) {
                index = i;
                dMax = d;
            }
        }

        if (dMax > epsilon) {
            List<Integer> part1 = rdp(points.subList(0, index + 1), x, y, epsilon);
            List<Integer> part2 = rdp(points.subList(index, points.size()), x, y, epsilon);
            part1.addAll(part2);
            return part1;
        } else {
            List<Integer> integers = List.of(points.get(start), points.get(end));
            return integers;
        }
    }

    private double perpendicularDistance(double x, double y, double x1, double y1, double x2, double y2) {
        double numerator = Math.abs((y2 - y1) * x - (x2 - x1) * y + x2 * y1 - y2 * x1);
        double denominator = Math.sqrt((y2 - y1) * (y2 - y1) + (x2 - x1) * (x2 - x1));
        return numerator / denominator;
    }
}