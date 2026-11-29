package com.gaea.cmo.util;

import org.springframework.stereotype.Component;

import java.util.*;

/**
 * CopyNumUtil
 * <p>
 *
 * @author LRR
 * @since 2025/4/3
 */
public class CopyNumUtil {
    public Integer getAvailableCopyNumberOptimized(List<Integer> numbers) {
        if (numbers == null || numbers.isEmpty()) {
            return 0;
        }

        Set<Integer> numberSet = new HashSet<>(numbers);
        int maxNumber = Collections.max(numbers);

        // 从1开始查找第一个不在集合中的数字
        for (int i = 1; i <= maxNumber + 1; i++) {
            if (!numberSet.contains(i)) {
                return i;
            }
        }

        return maxNumber + 1;  // 不应该到达这里
    }


    public static void main(String[] args) {
        List<Integer> numbers = Arrays.asList();
        CopyNumUtil copyNumUtil = new CopyNumUtil();
        Integer availableCopyNumberOptimized = copyNumUtil.getAvailableCopyNumberOptimized(numbers);
        System.out.println(availableCopyNumberOptimized);

    }
}
