package com.gaea.util;

import com.gaea.common.EvalResultConfig;
import com.gaea.dataClean.*;
import com.gaea.dataSource.*;
import com.gaea.evalReport.ExportPdf;
import com.gaea.evalReport.ExportTxt;
import com.gaea.evalReport.ExportWord;
import com.gaea.show.DataFrame;
import org.springframework.stereotype.Component;
import org.taskflow.core.operator.IOperator;

import java.util.HashMap;
import java.util.Map;

@Component
public class CreateWrapper {

    public Map<String, IOperator> createOperator(){
        Map<String, IOperator> operators = new HashMap<String, IOperator>();

        IOperator operator1 = new ExcelData();
        IOperator operator4 = new TxtData();
        IOperator operator5 = new XmlData();

        IOperator operator6 = new DataValidation();  //数据合理性
        IOperator operator7 = new Distinct(); //去重
        IOperator operator8 = new FactorAnalysis(); //
        IOperator operator9 = new JsonExtra();
        IOperator operator10 = new LinearRegression();
        IOperator operator11 = new PCA();
        IOperator operator12 = new RDPDenoise();
        IOperator operator14 = new ExportTxt();
        IOperator operator15 = new ExportWord();
        IOperator operator16 = new ExportPdf();
        IOperator operator17 = new DataFrame();
        IOperator operator18= new ThresholdFilter();
        operators.put("ExcelData", operator1);
        operators.put("TxtData", operator4);
        operators.put("XmlData", operator5);
        operators.put("DataValidation", operator6);
        operators.put("Distinct", operator7);
        operators.put("FactorAnalysis", operator8);
        operators.put("JsonExtra", operator9);
        operators.put("LinearRegression", operator10);
        operators.put("PCA", operator11);
        operators.put("RDPDenoise", operator12);
        operators.put("ExportTxt", operator14);
        operators.put("ExportWord", operator15);
        operators.put("ExportPdf", operator16);
        operators.put("DataFrame", operator17);
        operators.put("ThresholdFilter", operator18);
        return operators;
    }

    public IOperator createTxtExtra(String regex){
        return new TxtExtra(regex);
    }

    public IOperator createSqlite(String db){
        return new SqliteData(db);
    }

    public IOperator createJsonData(String esdsrcInputData) {
        return new JsonData(esdsrcInputData);
    }
}
