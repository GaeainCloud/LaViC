package com.gaea.controller.eval;

import com.gaea.cmo.exception.BusinessException;
import com.gaea.cmo.exception.ErrorCode;
import com.gaea.cmo.util.ResponseResult;
import com.gaea.eval.pojo.EvalComponent;
import com.gaea.service.eval.EvalComponentService;
import com.gaea.util.DirectoryUtil;
import com.gaea.util.ExportUtil;
import io.swagger.annotations.Api;
import io.swagger.annotations.ApiOperation;
import io.swagger.annotations.ApiParam;
import org.apache.poi.ss.usermodel.Cell;
import org.apache.poi.ss.usermodel.Row;
import org.apache.poi.ss.usermodel.Sheet;
import org.apache.poi.ss.usermodel.Workbook;
import org.apache.poi.xssf.usermodel.XSSFWorkbook;
import org.slf4j.Logger;
import org.slf4j.LoggerFactory;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.http.HttpHeaders;
import org.springframework.http.MediaType;
import org.springframework.http.ResponseEntity;
import org.springframework.stereotype.Controller;
import org.springframework.web.bind.annotation.*;
import org.springframework.web.multipart.MultipartFile;

import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.net.URLEncoder;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.util.*;

@RestController
@Controller("EvalComponent")
@Api(description = "评估组件", tags = "评估组件")
public class EvalComponentController {
    private static final Logger log = LoggerFactory.getLogger(EvalComponentController.class);

    @Autowired
    private EvalComponentService evalComponentService;
    @Autowired
    private ExportUtil exportUtil;
    @Autowired
    private DirectoryUtil directoryUtil;

    /**
     * 获取所有组件
     *
     * @return
     */
    @GetMapping("/getAllComponent")
    @ApiOperation(value = "获取所有组件")
    public ResponseResult getAllComponent() {
        Map<String, List<EvalComponent>> evalComponents = evalComponentService.getAllComponent();
        return ResponseResult.success(evalComponents);

    }


    /**
     * 添加评估组件
     *
     * @param evalComponent
     * @return
     */
    @PostMapping("/saveComponent")
    @ApiOperation(value = "添加评估组件")
    public ResponseResult saveComponent(@RequestBody @ApiParam("组件对象") EvalComponent evalComponent) {
        evalComponent = evalComponentService.saveComponent(evalComponent);
        return ResponseResult.success(evalComponent);
    }


    /**
     * 上传文件到本地指定路径，并返回文件路径
     *
     * @return
     */
    @PostMapping("/updateEvalSourceFile")
    @ApiOperation("上传文件到本地指定路径")
    public ResponseResult updateEvalSourceFile(@RequestBody MultipartFile file) {
        // 定义文件保存目录
        String uploadDir = directoryUtil.agentDir;
        File dir = new File(uploadDir);
        if (!dir.exists()) {
            dir.mkdirs(); // 如果目录不存在，则创建目录
        }

        // 生成唯一的文件名
        String fileName = UUID.randomUUID().toString() + "_" + file.getOriginalFilename();
        Path filePath = Paths.get(uploadDir, fileName);

        // 保存文件
        try {
            file.transferTo(filePath);
        } catch (IOException ex) {
            throw new BusinessException(ErrorCode.SYSTEM_ERROR, "上传文件失败", ex);
        }

        // 构建返回的文件路径
        String filePathStr = filePath.toString();

        // 返回成功响应
        return ResponseResult.success(filePathStr);
    }


    /**
     * 将本地文件内容直接返回前端
     *
     * @param filePath 文件路径
     * @return
     */
    @GetMapping("/loadFile")
    public ResponseEntity loadFile(@RequestParam("filePath") String filePath) {
        Map<String, MediaType> MIME_TYPES = new HashMap<>();

        // 定义不同文件扩展名对应的MIME类型
        MIME_TYPES.put("doc", MediaType.APPLICATION_OCTET_STREAM);
        MIME_TYPES.put("docx", MediaType.APPLICATION_OCTET_STREAM);
        MIME_TYPES.put("xls", MediaType.APPLICATION_OCTET_STREAM);
        MIME_TYPES.put("xlsx", MediaType.parseMediaType("application/vnd.openxmlformats-officedocument.spreadsheetml.sheet"));
        MIME_TYPES.put("xml", MediaType.APPLICATION_XML);
        MIME_TYPES.put("json", MediaType.APPLICATION_JSON);
        MIME_TYPES.put("txt", MediaType.TEXT_PLAIN);
        // 添加更多文件类型和MIME类型

        File excelFile = new File(filePath);

        Path path = Paths.get(filePath);
        byte[] fileContent = null;
        try {
            fileContent = Files.readAllBytes(path);


            HttpHeaders headers = new HttpHeaders();
            headers.setContentDispositionFormData("inline", URLEncoder.encode(excelFile.getName(), "UTF-8"));

            // 根据文件扩展名设置Content-Type
            String fileNameLower = excelFile.getName().toLowerCase();
            int dotIndex = fileNameLower.lastIndexOf('.');
            if (dotIndex > 0) {
                String extension = fileNameLower.substring(dotIndex + 1);
                MediaType mediaType = MIME_TYPES.getOrDefault(extension, MediaType.APPLICATION_OCTET_STREAM);
                headers.setContentType(mediaType);
            } else {
                headers.setContentType(MediaType.APPLICATION_OCTET_STREAM);
            }


            // 设置 Content-Disposition 为 inline，让浏览器预览而不是下载
            headers.setContentDispositionFormData("inline", URLEncoder.encode(excelFile.getName(), StandardCharsets.UTF_8.toString()));

            // 设置Content-Type为Excel文件的MIME类型，这里假设是.xlsx格式的Excel文件
//            headers.setContentType(MediaType.parseMediaType("application/vnd.openxmlformats-officedocument.spreadsheetml.sheet"));

            // 如有需要，可设置 Access-Control-Expose-Headers
            List<String> expose = new ArrayList<>();
            expose.add("Content-Disposition");
            headers.setAccessControlExposeHeaders(expose);

            return ResponseEntity.ok()
                    .headers(headers)
                    .body(fileContent);
        } catch (IOException e) {
            throw new BusinessException(ErrorCode.SYSTEM_ERROR, "读取文件失败", e);
        }
    }


    @PostMapping("deleteRowXls")
    @ApiParam("删除excel下指定行")
    public ResponseResult deleteRowXls(@RequestParam @ApiParam("文件路径") String filePath, @RequestParam @ApiParam("行数") int rowNum) throws IOException {
        try {
            FileInputStream fis = new FileInputStream(filePath);
            Workbook workbook = new XSSFWorkbook(fis);
            Sheet sheet = workbook.getSheetAt(0); // 选择第一个工作表

            // 检查行号是否有效
            if (rowNum >= 0 && rowNum < sheet.getLastRowNum() + 1) {
                Row rowToDelete = sheet.getRow(rowNum);
                if (rowToDelete != null) {
                    // 删除行
//                    sheet.removeRow(rowToDelete);
                    sheet.shiftRows(rowNum, sheet.getLastRowNum(), -1);
                }
            } else {
                System.out.println("Invalid row number.");
            }

            FileOutputStream fos = new FileOutputStream(filePath);
            workbook.write(fos); // 将修改后的工作簿写回文件
            workbook.close();
            fis.close();
            fos.close();
        } catch (IOException e) {
            log.error("Failed to delete row from excel, filePath={}, rowNum={}", filePath, rowNum, e);
            throw new BusinessException(ErrorCode.SYSTEM_ERROR, "Failed to delete excel row", e);
        }

        return ResponseResult.success("删除成功");
    }


    @PostMapping("modifyXlsxCell")
    @ApiParam("修改excel下指定单元格")
    public ResponseResult modifyXlsxCell(@RequestParam @ApiParam("文件路径") String filePath, @RequestParam @ApiParam("行数") int rowIndex, @RequestParam @ApiParam("列数") int columnIndex, @RequestParam @ApiParam("新的值") String newValue) throws IOException {
        FileInputStream fis = new FileInputStream(filePath);
        Workbook workbook = new XSSFWorkbook(fis);
        Sheet sheet = workbook.getSheetAt(0); // 选择第一个工作表
        try  {
            // 获取指定行
            Row row = sheet.getRow(rowIndex);
            if (row == null) {
                row = sheet.createRow(rowIndex); // 如果行不存在，则创建
            }

            // 获取指定单元格
            Cell cell = row.getCell(columnIndex);
            if (cell == null) {
                cell = row.createCell(columnIndex); // 如果单元格不存在，则创建
            }

            // 修改单元格数据
            cell.setCellValue(newValue);

            // 将修改后的工作簿写回文件
            FileOutputStream fos = new FileOutputStream(filePath);
            workbook.write(fos); // 将修改后的工作簿写回文件
            workbook.close();
            fis.close();
            fos.close();
            return ResponseResult.success("修改成功");
        } catch (IOException e) {
            log.error("Failed to modify excel cell, filePath={}, rowIndex={}, columnIndex={}", filePath, rowIndex, columnIndex, e);
            throw new BusinessException(ErrorCode.SYSTEM_ERROR, "Failed to modify excel cell", e);
        }
    }


    @PostMapping("/addRowToExcel")
    public ResponseResult addRowToExcel(@RequestParam @ApiParam("文件路径") String filePath, @RequestParam @ApiParam("新增行内容") List<Object> cells) {
        try (FileInputStream fis = new FileInputStream(filePath);
             Workbook workbook = new XSSFWorkbook(fis)) {
            Sheet sheet = workbook.getSheetAt(0); // 选择第一个工作表
            Row newRow = sheet.createRow(sheet.getLastRowNum() + 1); // 创建新行

            int cellIndex = 0;
            for (Object cellData : cells) {
                Cell cell = newRow.createCell(cellIndex++);
                // 根据数据类型设置单元格值
                if (cellData instanceof String) {
                    cell.setCellValue((String) cellData);
                } else if (cellData instanceof Integer) {
                    cell.setCellValue((Integer) cellData);
                } else if (cellData instanceof Double) {
                    cell.setCellValue((Double) cellData);
                } else if (cellData instanceof Boolean) {
                    cell.setCellValue((Boolean) cellData);
                }
                // 可以根据闇€要添加更多的数据类型处理
            }

            try (FileOutputStream fos = new FileOutputStream(filePath)) {
                workbook.write(fos); // 将修改后的工作簿写回文件
            }
        } catch (IOException e) {
            log.error("Failed to add row to excel, filePath={}", filePath, e);
            throw new BusinessException(ErrorCode.SYSTEM_ERROR, "Failed to add excel row", e);
        }
        return ResponseResult.success("删除成功");
    }
}


