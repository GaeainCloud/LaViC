package com.gaea.util;

import org.springframework.beans.factory.annotation.Autowired;

import java.io.File;
import java.io.FileInputStream;
import java.io.IOException;

/**
 * The type Srtm hgt reader.
 */
public class SRTMHgtReader {


    private static final int secondsPerPx = 3;
    private static final int totalPx = 1201;
    private static String folder = "";

    private static FileInputStream srtmFd = null;
    private static int srtmLat = 255;
    private static int srtmLon = 255;
    private static byte[] srtmTile = null;

    public static void setFolder(String f) {
        File folderFile = new File(f);
        if (folderFile.exists() && folderFile.isDirectory()) {
            folder = f;
        }
    }

    public static String getFolder() {
        return folder;
    }

    private static int srtmLoadTile(int latDec, int lonDec) throws IOException {
        if (srtmLat != latDec || srtmLon != lonDec || srtmFd == null) {
            srtmLat = latDec;
            srtmLon = lonDec;

            if (srtmFd != null) {
                srtmFd.close();
                srtmFd = null;
            }

            System.out.println("路径"+folder);
            String filename = String.format("%s/%c%02d%c%03d.hgt", folder,
                    latDec > 0 ? 'N' : 'S', Math.abs(latDec),
                    lonDec > 0 ? 'E' : 'W', Math.abs(lonDec));

            System.out.println("Opening " + filename);
            srtmFd = new FileInputStream(filename);

            if (srtmTile == null) {
                srtmTile = new byte[totalPx * totalPx * 2]; // allocate only once
            }

            // read the whole tile
            srtmFd.read(srtmTile);
            return 1;
        }
        if (srtmFd == null)
            return 0;
        else
            return 1;
    }

    private static void srtmClose() throws IOException {
        if (srtmFd != null) {
            srtmFd.close();
        }

        if (srtmTile != null) {
            srtmTile = null;
        }
    }

    private static int srtmReadPx(int y, int x) {
        int row = (totalPx - 1) - y;
        int col = x;
        int pos = (row * totalPx + col) * 2;

        byte[] buff = new byte[2];
        System.arraycopy(srtmTile, pos, buff, 0, 2);

        short hgt = (short) (((buff[0] & 0xFF) << 8) | (buff[1] & 0xFF));

        if (hgt == -32768) {
            System.out.println("ERROR: Void pixel found on xy(" + x + "," + y + ") in latlon(" + srtmLat + "," + srtmLon + ") tile.");
            hgt = 0;
        }
        return hgt;
    }

    public static float srtmGetElevation(float lat, float lon) throws IOException {
        int latDec = (int) Math.floor(lat);
        int lonDec = (int) Math.floor(lon);

        float secondsLat = (lat - latDec) * 60 * 60;
        float secondsLon = (lon - lonDec) * 60 * 60;

        boolean loaded = srtmLoadTile(latDec, lonDec)>0;
        if (!loaded) {
            return Float.NaN;
        }

        int y = (int) (secondsLat / secondsPerPx);
        int x = (int) (secondsLon / secondsPerPx);

        int h2 = srtmReadPx(y, x);
        int h0 = srtmReadPx(y+1, x);
        int h3 = srtmReadPx(y, x+1);
        int h1 = srtmReadPx(y+1, x+1);

        //ratio where X lays
        float dy = (secondsLat%secondsPerPx) / secondsPerPx;
        float dx = (secondsLon % secondsPerPx) / secondsPerPx;

        return h0 * dy * (1 - dx) +
                h1 * dy * (dx) +
                h2 * (1 - dy) * (1 - dx) +
                h3 * (1 - dy) * dx;
    }

//    public static void main(String[] args) {
//        System.out.println(CommonData.hgtFile);
//
//        // 设置文件夹路径
//        setFolder(CommonData.hgtFile);
//
//        float lat = 30.3334252f;
//        float lon = 120.1495571f;
//
//        try {
//            float elevation = srtmGetElevation(lat, lon);
//            System.out.println("Elevation at (" + lat + ", " + lon + "): " + elevation);
//        } catch (IOException e) {
//            e.printStackTrace();
//        }
//    }
}
