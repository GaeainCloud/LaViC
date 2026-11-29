package com.gaea.util;

/**
 * @Author lrr
 * @Date 2023/4/25 16:56
 */

import java.io.File;
import java.io.FileInputStream;
import java.io.IOException;

public class SrtmElevation {

    private static final int TILE_SIZE = 1201;
    private static final int DATA_SIZE = TILE_SIZE * TILE_SIZE * 2; // 2 bytes per data point
    private static final double CELL_SIZE = 1.0 / (TILE_SIZE - 1);

    private final String dataDir;

    public SrtmElevation(String dataDir) {
        this.dataDir = dataDir;
    }


    /**
     * 跟根据经纬获取高程数据
     *
     * @param latitude
     * @param longitude
     * @return
     * @throws IOException
     */
    public double getElevation(double latitude, double longitude) throws IOException {
        File file = new File(getFileName(latitude, longitude));
        if (!file.exists()) {
            return Double.NaN;
        }

        try (FileInputStream inputStream = new FileInputStream(file)) {
            int size = (int) file.length();
            byte[] buffer = new byte[size];
            inputStream.read(buffer);

            int row = (int) Math.round((latitude - (int) latitude) / CELL_SIZE);
            int col = (int) Math.round((longitude - (int) longitude) / CELL_SIZE);

            double index = (TILE_SIZE - 1 - row) * TILE_SIZE + col;

            int intIndex = (int) index;

            System.out.println(buffer[intIndex * 2]);

            int msb = buffer[intIndex * 2] & 0xFF;
            int lsb = buffer[intIndex * 2 + 1] & 0xFF;

            System.out.println(msb);

            System.out.println("msb "+msb);
            System.out.println("lsb "+lsb);

            System.out.println(msb << 8);

            System.out.println(43712512|170778);

            int combinedBytes = (msb << 8) | lsb;

            System.out.println(combinedBytes);


            return combinedBytes;
        }
    }

    /**
     * 获取文件名
     *
     * @param latitude
     * @param longitude
     * @return
     */
    private String getFileName(double latitude, double longitude) {
        String ns = latitude >= 0 ? "N" : "S";
        String ew = longitude >= 0 ? "E" : "W";
        int latIndex = (int) Math.abs(Math.floor(latitude));
        int lonIndex = (int) Math.abs(Math.floor(longitude));
        return String.format("%s/%s%02d%s%03d.hgt", dataDir, ns, latIndex, ew, lonIndex);
    }


    /**
     * 根据经纬获取下载的压缩包文件名
     *
     * @param latitude
     * @param longitude
     * @return
     */
    public static String getGridReference(double latitude, double longitude) {
//        String col = "";
//        String raw = "";
//        String ns = latitude >= 0 ? "N" : "S";
//        String ew = longitude >= 0 ? "E" : "W";
//
//        //将纬度转化为字母列
//        if ("S".equalsIgnoreCase(ns)) {
//            int v = (int) (Math.floor(latitude - 1) / 4);
//            col += (char) (v + 'A');
//        }
//
//        if ("N".equalsIgnoreCase(ns)) {
//            int v = (int) Math.floor(latitude / 4);
//            col += (char) (v + 'A');
//        }
//
//        //将经度转化为数字行
//        if ("E".equalsIgnoreCase(ew)) {
//            raw += 31 + (int) Math.floor(longitude / 6);
//        }
//
//        if ("W".equalsIgnoreCase(ew)) {
//            raw += 30 - (int) Math.floor((longitude - 1) / 6);
//        }
//
//        //返回E49，G47表示法
//        return col + raw;

        String ns = latitude >= 0 ? "N" : "S";
        String ew = longitude >= 0 ? "E" : "W";

        int latInt = (int) Math.abs(latitude);
        int lonInt = (int) Math.abs(longitude);

        return String.format("%s%02d%s%03d.hgt", ns, latInt, ew, lonInt);
    }


//    public static void main(String[] args) throws IOException {
//        String gridReference = getGridReference(30, 103);
//        System.out.println(gridReference);
//    }
}

