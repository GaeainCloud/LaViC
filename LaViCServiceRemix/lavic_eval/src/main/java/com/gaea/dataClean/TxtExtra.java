package com.gaea.dataClean;

import org.taskflow.core.operator.IOperator;
import java.util.ArrayList;
import java.util.List;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

public class TxtExtra implements IOperator<String, List<String>> {
    private String regex = "\\d+"; // 正则表达式示例，需要根据数据特点自行修改

    public TxtExtra(String regex) {
        this.regex = regex;
    }

    @Override
    public List<String> execute(String content) throws Exception {
        System.out.println("--------------------文本提取开始--------------------------");
        List<String> matches = new ArrayList<>();
        Pattern pattern = Pattern.compile(regex);
        Matcher matcher = pattern.matcher(content); // 直接使用content参数

        while (matcher.find()) {
            matches.add(matcher.group());
        }

        System.out.println("完整性校验结果：");
        System.out.println(matches);
        System.out.println("--------------------文本提取开始--------------------------");
        return matches;
    }
}