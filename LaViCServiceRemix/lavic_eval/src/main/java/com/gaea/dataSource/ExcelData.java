package com.gaea.dataSource;

import com.gaea.common.nx2Matrix;
import org.apache.poi.ss.usermodel.Cell;
import org.apache.poi.ss.usermodel.Row;
import org.apache.poi.ss.usermodel.Sheet;
import org.apache.poi.ss.usermodel.Workbook;
import org.apache.poi.xssf.usermodel.XSSFWorkbook;
import org.taskflow.core.operator.IOperator;

import java.io.File;
import java.io.FileInputStream;
import java.io.IOException;
import java.util.Iterator;

public class ExcelData implements IOperator<String, nx2Matrix> {

    @Override
    public nx2Matrix execute(String param) throws Exception {
        System.out.println("--------------------开始读取Excel文件--------------------------");
        File excelFile = new File(param);
        if (!excelFile.exists()) {
            throw new IOException("File does not exist: " + param);
        }

        try (FileInputStream fis = new FileInputStream(excelFile);
             Workbook workbook = new XSSFWorkbook(fis)) {

            Sheet sheet = workbook.getSheetAt(0); // 读取第一个工作表
            double[] x = new double[0];
            double[] y = new double[0];

            Iterator<Row> rowIterator = sheet.iterator();
            if (rowIterator.hasNext()) {
                rowIterator.next(); // 跳过标题行（如果有）
            }

            while (rowIterator.hasNext()) {
                Row row = rowIterator.next();
                Cell cellX = row.getCell(0);
                Cell cellY = row.getCell(1);
                double xValue = getCellValue(cellX);
                double yValue = getCellValue(cellY);

                x = appendToArray(x, xValue);
                y = appendToArray(y, yValue);
            }


            nx2Matrix  result= new nx2Matrix(x, y);
            System.out.println("X values: " + java.util.Arrays.toString(result.x));
            System.out.println("Y values: " + java.util.Arrays.toString(result.y));

            System.out.println("--------------------Excel文件读取成功--------------------------");

            return result;
        } catch (IOException e) {
            System.out.println("--------------------Excel文件读取失败--------------------------");
            throw new Exception("Error reading the Excel file", e);
        }
    }

    private double getCellValue(Cell cell) {
        switch (cell.getCellType()) {
            case NUMERIC:
                return cell.getNumericCellValue();
            case STRING:
                try {
                    return Double.parseDouble(cell.getStringCellValue());
                } catch (NumberFormatException e) {
                    throw new IllegalArgumentException("单元格中的字符串无法转换为数值: " + cell.getStringCellValue());
                }
            case BOOLEAN:
                return cell.getBooleanCellValue() ? 1.0 : 0.0;
            case FORMULA:
                return cell.getNumericCellValue();
            default:
                throw new IllegalArgumentException("单元格类型不支持转换为数值: " + cell.getCellType());
        }
    }

    private double[] appendToArray(double[] array, double value) {
        double[] newArray = new double[array.length + 1];
        System.arraycopy(array, 0, newArray, 0, array.length);
        newArray[array.length] = value;
        return newArray;
    }
}