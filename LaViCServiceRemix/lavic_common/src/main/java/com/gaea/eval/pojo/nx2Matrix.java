package com.gaea.eval.pojo;

import java.util.Arrays;

/**
 * n *2 矩阵
 */
public class nx2Matrix {
    public double[] x;
    public double[] y;

    public nx2Matrix(double[] x, double[] y) {
        this.x = x;
        this.y = y;
    }


    @Override
    public String toString() {
        return "nx2Matrix{" +
                "x=" + Arrays.toString(x) +
                ", y=" + Arrays.toString(y) +
                '}';
    }
}