package com.gaea.cmo.util;

/**
 * @Author lrr
 * @Date 2023/4/4 15:09
 */

import java.time.Instant;
import java.util.ArrayList;
import java.util.List;
import java.util.Random;

/**
 * The type Unique code.
 */
public class UniqueCode {
    /**
     * The constant entityId.
     */
    public static List<String> entityId = new ArrayList<>();;
    private static final String ALPHANUMERIC = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
    private static final int CODE_LENGTH = 6;

    /**
     * 随机获取字母加数字
     *
     * @return string
     */
    public static String generate() {
        StringBuilder sb = new StringBuilder(CODE_LENGTH);
        Random random = new Random();

        for (int i = 0; i < CODE_LENGTH; i++) {
            int index = random.nextInt(ALPHANUMERIC.length());
            sb.append(ALPHANUMERIC.charAt(index));
        }

        // Insert dashes every second character
        for (int i = 2; i < sb.length(); i += 3) {
            sb.insert(i, "");
        }

        return sb.toString();
    }

    /**
     * 随机获取7位数
     *
     * @return the random
     */
    public static String getRandom() {
        Instant now = Instant.now();
        long l = now.toEpochMilli();
        //long epoch = System.currentTimeMillis();
        Random random = new Random(l);
        int code = 1000000 + random.nextInt(9000000);
        String formattedCode = String.format("%07d", code);
        boolean flag = entityId.contains(formattedCode);
        while (flag) {
            code = 1000000 + random.nextInt(9000000);
            formattedCode = String.format("%07d", code);
            flag = entityId.contains(formattedCode);
        }

        //System.out.println(javaCode);
        return formattedCode;
    }

    /**
     * The entry point of application.
     *
     * @param args the input arguments
     */
    public static void main(String[] args) {
        for (int i = 0; i < 100; i++) {
            System.out.println(UniqueCode.generate());
        }

    }

}

