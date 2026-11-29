package com.gaea.dataSource;

import com.gaea.common.nx2Matrix;
import org.taskflow.core.operator.IOperator;
import org.w3c.dom.Document;
import org.w3c.dom.Element;
import org.w3c.dom.Node;
import org.w3c.dom.NodeList;

import javax.xml.parsers.DocumentBuilder;
import javax.xml.parsers.DocumentBuilderFactory;
import javax.xml.xpath.XPath;
import javax.xml.xpath.XPathConstants;
import javax.xml.xpath.XPathFactory;
import java.io.File;
import java.io.IOException;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;

public class XmlData implements IOperator<String, nx2Matrix> {
    @Override
    public nx2Matrix execute(String param) throws Exception {
        System.out.println("--------------------开始读取XML文件--------------------------");
        // 检查文件路径是否有效
        File xmlFile = new File(param);
        if (!xmlFile.exists()) {
            throw new IOException("File does not exist: " + param);
        }

        // 解析 XML 文件
        DocumentBuilderFactory factory = DocumentBuilderFactory.newInstance();
        DocumentBuilder builder = factory.newDocumentBuilder();
        Document document = builder.parse(xmlFile);

        // 使用XPath获取所有Row元素
        XPath xpath = XPathFactory.newInstance().newXPath();
        NodeList nodeList = (NodeList) xpath.evaluate("//Row", document, XPathConstants.NODESET);

        // 初始化列表
        List<Double> xList = new ArrayList<>();
        List<Double> yList = new ArrayList<>();

        // 解析 XML 元素并填充列表
        for (int i = 0; i < nodeList.getLength(); i++) {
            Element row = (Element) nodeList.item(i);

            // 获取行中的所有子节点
            NodeList childNodes = row.getChildNodes();
            List<Node> elementNodes = new ArrayList<>(); // 用于存储ELEMENT_NODE类型的节点

            // 过滤掉TEXT_NODE类型的节点，只保留ELEMENT_NODE
            for (int j = 0; j < childNodes.getLength(); j++) {
                Node child = childNodes.item(j);
                if (child.getNodeType() == Node.ELEMENT_NODE) {
                    elementNodes.add(child);
                }
            }

            // 确保每个Row至少有两个元素节点
            if (elementNodes.size() >= 2) {
                double xValue = Double.parseDouble(elementNodes.get(0).getTextContent().trim());
                double yValue = Double.parseDouble(elementNodes.get(1).getTextContent().trim());

                // 将xValue和yValue添加到对应的列表中
                xList.add(xValue);
                yList.add(yValue);
            } else {
                System.out.println("Warning: Row " + (i + 1) + " does not have at least two element nodes.");
            }
        }

        // 将列表转换为数组
        double[] x = new double[xList.size()];
        double[] y = new double[yList.size()];
        for (int i = 0; i < xList.size(); i++) {
            x[i] = xList.get(i);
            y[i] = yList.get(i);
        }

        // 创建nx2Matrix对象
        nx2Matrix result = new nx2Matrix(x, y);

        System.out.println("X values: " + Arrays.toString(result.x));
        System.out.println("Y values: " + Arrays.toString(result.y));

        System.out.println("--------------------XML文件读取成功--------------------------");

        // 创建并返回 nx2Matrix 对象
        return result;
    }
}