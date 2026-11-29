package com.gaea.service.doe.impl;

import com.gaea.cmo.pojo.SimulationStatus;
import com.gaea.cmo.util.GaeactorUtil;
import com.gaea.cmo.util.ResponseResult;
import com.gaea.doe.gaeactor.Review;
import com.gaea.doe.pojo.DoeResult;
import com.gaea.doe.pojo.SimulationRecord;
import com.gaea.doe.pojo.SimulationRecordResult;
import com.gaea.eval.pojo.EvalResult;
import com.gaea.service.doe.SimulationRecordService;
import com.gaea.service.eval.EvalResultService;
import com.gaea.user.vo.VersionData;
import com.gaea.util.CommonUtil;
import com.gaea.util.DirectoryUtil;
import com.gaea.util.ExportUtil;
import com.gaea.util.VersionUtil;
import com.mongodb.client.result.DeleteResult;
import org.springframework.beans.BeanUtils;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.domain.Page;
import org.springframework.data.domain.PageImpl;
import org.springframework.data.domain.PageRequest;
import org.springframework.data.domain.Pageable;
import org.springframework.data.mongodb.core.MongoTemplate;
import org.springframework.data.mongodb.core.aggregation.Aggregation;
import org.springframework.data.mongodb.core.aggregation.AggregationResults;
import org.springframework.data.mongodb.core.aggregation.GroupOperation;
import org.springframework.data.mongodb.core.query.Criteria;
import org.springframework.data.mongodb.core.query.Query;
import org.springframework.http.ResponseEntity;
import org.slf4j.Logger;
import org.slf4j.LoggerFactory;
import org.springframework.stereotype.Service;

import java.io.BufferedWriter;
import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.nio.file.StandardCopyOption;
import java.sql.*;
import java.sql.Date;
import java.time.LocalDateTime;
import java.time.format.DateTimeFormatter;
import java.util.*;
import java.util.stream.Collectors;
import java.util.zip.ZipEntry;
import java.util.zip.ZipOutputStream;
import java.util.concurrent.CompletableFuture;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;

import com.fasterxml.jackson.databind.ObjectMapper;
import org.apache.poi.ss.usermodel.*;
import org.apache.poi.xssf.streaming.SXSSFWorkbook;
import org.apache.poi.xssf.usermodel.XSSFWorkbook;
import org.springframework.web.servlet.mvc.method.annotation.SseEmitter;

/**
 * SimulationRecordServiceImpl
 * <p>
 *
 * @author LRR
 * @since 2025/5/7
 */
@Service
public class SimulationRecordServiceImpl implements SimulationRecordService {
    private static final Logger LOGGER = LoggerFactory.getLogger(SimulationRecordServiceImpl.class);

    @Autowired
    private MongoTemplate mongoTemplate;
    @Autowired
    private EvalResultService evalResultService;
    @Autowired
    private ExportUtil exportUtil;
    @Autowired
    private DirectoryUtil directoryUtil;
    @Autowired
    private VersionUtil versionUtil;
    @Autowired
    private CommonUtil commonUtil;

    private Map<String,SseEmitter> emitterMap = new HashMap<>();

    /**
     * 获取指定用户创建的的想定记录
     *
     * @param userId
     * @param status
     * @return
     */
    @Override
    public List<SimulationRecord> getRecordByUser(String userId, String status) {
        Query query = new Query(Criteria.where("audit.createdById").is(userId));

        if (status != null && !status.isEmpty()) {
            query.addCriteria(Criteria.where("recordStatus").is(status));
        }

        List<SimulationRecord> simulationRecords = mongoTemplate.find(query, SimulationRecord.class);

        return simulationRecords;
    }

    /**
     * 保存想定运行记录
     *
     * @param record
     */
    @Override
    public SimulationRecord saveSimulationRecord(SimulationRecord record) {
        return mongoTemplate.save(record);
    }


    /**
     * 根据id获取想定记录
     *
     * @param recordSig
     * @return
     */
    @Override
    public SimulationRecord getRecordById(String recordSig) {
        return mongoTemplate.findById(recordSig, SimulationRecord.class);
    }


    /**
     * 查询所有的运行记录
     *
     * @param userId
     * @param pageNum
     * @param pageSize
     * @param doeSig
     * @param simulationSig
     * @return
     */
    @Override
    public Page<SimulationRecord> getAllRecord(String userId, String pageNum, String pageSize, String doeSig, String simulationSig) {
        Query query = new Query(Criteria.where("audit.createdById").is(userId));

        if (doeSig != null && !doeSig.equals("")) {
            query.addCriteria(Criteria.where("attachedDoEConfigSig").is(doeSig));
        }

        if (simulationSig != null && !simulationSig.equals("")) {
            query.addCriteria(Criteria.where("attachedSimulationSig").is(simulationSig));
        }

        // 查询总记录数
        long total = mongoTemplate.count(query, SimulationRecord.class);

        Pageable pageable = PageRequest.of(Integer.valueOf(pageNum) - 1, Integer.valueOf(pageSize));
        query.with(pageable);

        // 查询分页数据
        List<SimulationRecord> records = mongoTemplate.find(query, SimulationRecord.class);
        markReviewAvailability(records);


        return new PageImpl<>(records, pageable, total);
    }

    private void markReviewAvailability(List<SimulationRecord> records) {
        List<Review> reviews = Collections.emptyList();
        try {
            List<Review> discoveredReviews = GaeactorUtil.getReviewList(commonUtil.reviewUrl);
            if (discoveredReviews != null) {
                reviews = discoveredReviews;
            }
        } catch (Exception e) {
            LOGGER.warn("Could not load the Gaeactor review catalog; replay actions will be hidden", e);
        }

        Set<String> availableReviewIds = reviews.stream()
                .filter(Objects::nonNull)
                .map(Review::getReviewdata)
                .filter(Objects::nonNull)
                .collect(Collectors.toSet());
        for (SimulationRecord record : records) {
            String reviewId = record.getReviewId();
            record.setReviewAvailable(reviewId != null && availableReviewIds.contains(reviewId));
        }
    }

    @Override
    public List<SimulationRecord> getRecordsByBatchSig(String batchSig) {
        Query query = new Query(Criteria.where("batchSig").is(batchSig));
        return mongoTemplate.find(query, SimulationRecord.class);
    }

    @Override
    public List<SimulationRecord> getRecordByDoe(String doeConfigSig) {
        List<String> status = new ArrayList<>();
        status.add(SimulationStatus.RUNNING);
        status.add(SimulationStatus.WAITING);
        status.add(SimulationStatus.STARTING);
        status.add(SimulationStatus.WAITING);
        Query query = new Query(Criteria.where("recordStatus").in(status).and("attachedDoEConfigSig").is(doeConfigSig));
        return mongoTemplate.find(query, SimulationRecord.class);
    }


    /**
     * 获取过程性数据
     *
     * @param recordSig
     * @return
     */
    @Override
    public ResponseEntity getRecordData(String recordSig) {
        SseEmitter sseEmitter = emitterMap.get(recordSig);

        SimulationRecord simulationRecord = mongoTemplate.findById(recordSig, SimulationRecord.class);
        if (simulationRecord == null) {
            if (sseEmitter != null) {
                sendProgress(sseEmitter, -1, "未找到运行记录");
            }
            return ResponseEntity.badRequest().body("Record not found: " + recordSig);
        }

        String dir = directoryUtil.doeDataDir;

        // 目标文件夹路径
        Path targetPath = Paths.get(dir);

        try {
            // 确保目标文件夹存在
            if (!Files.exists(targetPath)) {
                Files.createDirectories(targetPath);
            }

            //获取所有过程性数据所在的位置，处理并导出第一个文件
            Path exportFilePath = null;
            String exportFileName = null;


            String processDataUrl = simulationRecord.getProcessDataUrl();

            if (processDataUrl != null && !processDataUrl.isEmpty()) {
                // 源文件路径
                Path sourcePath = Paths.get(processDataUrl);

                // 检查源文件是否存在
                if (!Files.exists(sourcePath)) {
                    if (sseEmitter != null) {
                        sendProgress(sseEmitter, -1, "源文件不存在");
                    }
                    return ResponseEntity.badRequest().body("Source file does not exist: " + sourcePath);
                }

                // 获取源文件的扩展名
                String extension = "";
                String sourceFileName = sourcePath.getFileName().toString();
                int dotIndex = sourceFileName.lastIndexOf('.');
                if (dotIndex > 0 && dotIndex < sourceFileName.length() - 1) {
                    extension = sourceFileName.substring(dotIndex);
                }

                // 目标文件路径（重命名规则：使用记录的 ID 作为文件名）
                String newName = simulationRecord.getDoe().getScenarioName() + "_" + simulationRecord.getRecordSig() + "_" + simulationRecord.getRecordName();

                try {
                    // 如果是db格式文件，转换为CSV并打包为ZIP
                    if (".db".equalsIgnoreCase(extension)) {
                        exportFilePath = targetPath.resolve(newName + ".zip");
                        exportFileName = newName + ".zip";
                        // DB处理占90%的进度（0-90%），按表数量分配
                        convertDbToCsvZip(sourcePath.toString(), exportFilePath.toString(), sseEmitter);
                        
                        // 文件写入和导出阶段（90-100%）
                        if (sseEmitter != null) {
                            sendProgress(sseEmitter, 95, "文件处理完成，准备导出...");
                        }
                    } else {
                        // 其他格式文件直接复制
                        if (sseEmitter != null) {
                            sendProgress(sseEmitter, 0, "开始复制文件...");
                        }
                        exportFilePath = targetPath.resolve(newName + extension);
                        exportFileName = newName + extension;
                        Files.copy(sourcePath, exportFilePath, StandardCopyOption.REPLACE_EXISTING);

                        // 验证文件是否复制成功
                        if (Files.exists(exportFilePath)) {
                            if (sseEmitter != null) {
                                sendProgress(sseEmitter, 90, "文件复制完成");
                            }
                        } else {
                            if (sseEmitter != null) {
                                sendProgress(sseEmitter, -1, "文件复制失败");
                            }
                        }
                    }
                } catch (Exception e) {
                    return ResponseEntity.badRequest().body("Failed to process file: " + sourcePath + ", error: " + e.getMessage());
                }
            }


            // 如果没有找到文件，返回错误
            if (exportFilePath == null || !Files.exists(exportFilePath)) {
                if (sseEmitter != null) {
                    sendProgress(sseEmitter, -1, "未找到可导出的文件");
                }
                return ResponseEntity.badRequest().body("No process data file found");
            }
            
            // 文件导出阶段（90-100%）
            if (sseEmitter != null) {
                sendProgress(sseEmitter, 100, "文件导出完成");
            }
            
            // export方法需要directory和fileName，fileName是相对于directory的路径
            return exportUtil.export(dir, exportFileName);
        } catch (IOException e) {
            return ResponseEntity.badRequest().body("Failed to create target directory: " + targetPath);
        } finally {
            // 清理临时文件
            try {
                exportUtil.deleteFolder(targetPath.toFile());
            } catch (Exception e) {
                // 静默处理清理失败
            }
        }

    }


    /**
     * 获取结果数据
     *
     * @param recordSigs
     * @return
     */
    @Override
    public ResponseEntity getRecordResult(List<String> recordSigs) {
        Query query = new Query(Criteria.where("_id").in(recordSigs));
        List<SimulationRecord> simulationRecordData = mongoTemplate.find(query, SimulationRecord.class);


        List<SimulationRecordResult> results = new ArrayList<>();

        //获取所有的结果Id
        for (SimulationRecord simulationRecord : simulationRecordData) {
            String evalSig = simulationRecord.getEvalSig();
            SimulationRecordResult simulationRecordResult = new SimulationRecordResult();
            if (evalSig != null) {
                EvalResult evalResult = evalResultService.getEvalResultById(evalSig);
                simulationRecordResult.setEvalResult(evalResult);
            }
            BeanUtils.copyProperties(simulationRecord, simulationRecordResult);
            BeanUtils.copyProperties(simulationRecord.getDoe(), simulationRecordResult);

            results.add(simulationRecordResult);
        }


        //将AgentList转换为json文件
        DateTimeFormatter formatter = DateTimeFormatter.ofPattern("yyyy年MM月dd日HH时mm分ss秒", Locale.CHINA);
        String date = LocalDateTime.now().format(formatter);

        //根据想定获取实例和运行样式
        VersionData version = versionUtil.getVersion();
        String fileName = "仿真评估合集" + "-" + version.getVersionNo() + "-" + date;

        String path = exportUtil.convertSimulationResultListToFile(directoryUtil.doeResultDir, results, fileName);

        ResponseEntity<byte[]> responseEntity = exportUtil.export(directoryUtil.doeResultDir, fileName + ".json");

        File file = new File(path);

        file.delete();

        return responseEntity;
    }


    /**
     * 批量删除运行记录
     * @param recordSigs
     * @return
     */
    @Override
    public boolean deleteBatchRecord(List<String> recordSigs) {
        Query query = new Query(Criteria.where("recordSig").in(recordSigs));
        List<SimulationRecord> simulationRecords = mongoTemplate.find(query, SimulationRecord.class);
        //删除运行记录的过程数据和结果数据
        for (SimulationRecord record : simulationRecords) {
            try {
                String rootDir = record.getRootDir();
                Path parent = Paths.get(rootDir).getParent();
                File file = parent.toFile();
                if (file.exists()) {
                    exportUtil.deleteFolder(parent.toFile());
                }
            } catch (Exception e) {
                // 文件不存在跳过
            }
        }
        DeleteResult result = mongoTemplate.remove(query, SimulationRecord.class);
        return result.getDeletedCount() > 0;
    }


    /**
     * 按照状态分类获取运行记录数量
     * @return
     */
    @Override
    public ResponseResult getRecordCount() {
        // 定义分组操作
        GroupOperation groupOperation = Aggregation.group("recordStatus")
                .count().as("total_count");

        // 定义聚合查询
        Aggregation aggregation = Aggregation.newAggregation(groupOperation);

        // 执行聚合查询
        AggregationResults<Map> results = mongoTemplate.aggregate(aggregation, "SimulationRecord", Map.class);

        // 获取结果
        return ResponseResult.success(results.getMappedResults());
    }

    /**
     * 获取下载的进度
     * @param recordSig
     * @param sseEmitter
     */
    @Override
    public void getRecordDataProgress(String recordSig, SseEmitter sseEmitter) {
        emitterMap.put(recordSig,sseEmitter);
    }


    /**
     * 将SQLite数据库文件转换为CSV文件并打包为ZIP
     * 每个表转换为一个独立的CSV文件
     * DB处理占90%的进度（0-90%），按表数量平均分配
     *
     * @param dbFilePath SQLite数据库文件路径
     * @param zipFilePath 输出的ZIP文件路径
     * @param emitter SSE推送器，用于推送进度信息（可为null）
     * @throws Exception 转换过程中的异常
     */
    private void convertDbToCsvZip(String dbFilePath, String zipFilePath, SseEmitter emitter) throws Exception {

        // 加载SQLite JDBC驱动
        Class.forName("org.sqlite.JDBC");

        // 建立数据库连接
        String url = "jdbc:sqlite:" + dbFilePath;

        Connection conn = null;
        Path tempDir = null;
        List<Path> csvFiles = new ArrayList<>();

        try {
            conn = DriverManager.getConnection(url);
            // 获取所有表名
            List<String> tableNames = getTableNames(conn);

            if (tableNames.isEmpty()) {
                throw new Exception("数据库中没有表");
            }

            // DB处理占90%的进度（0-90%），按表数量平均分配
            int startProgress = 0; // 起始进度0%
            int totalProgressRange = 90; // 总共90%的进度范围
            double progressPerTable = totalProgressRange / (double) tableNames.size(); // 每个表占用的进度百分比

            if (emitter != null) {
                sendProgress(emitter, startProgress, "开始处理DB文件，共 " + tableNames.size() + " 个表");
            }

            // 创建临时目录存放CSV文件
            tempDir = Files.createTempDirectory("csv_export_");

            // 为每个表创建一个CSV文件
            int tableIndex = 0;
            for (String tableName : tableNames) {
                tableIndex++;
                
                // 计算当前表的进度范围
                int tableStartProgress = startProgress + (int) ((tableIndex - 1) * progressPerTable);
                int tableEndProgress = startProgress + (int) (tableIndex * progressPerTable);
                
                if (emitter != null) {
                    sendProgress(emitter, tableStartProgress, 
                            "正在处理表 " + tableIndex + "/" + tableNames.size() + ": " + tableName);
                }
                
                // 创建CSV文件
                Path csvFile = tempDir.resolve(tableName + ".csv");
                csvFiles.add(csvFile);

                // 查询表数据并写入CSV
                String sql = "SELECT * FROM " + tableName;

                try (PreparedStatement pstmt = conn.prepareStatement(sql);
                     ResultSet rs = pstmt.executeQuery();
                     BufferedWriter writer = Files.newBufferedWriter(csvFile, StandardCharsets.UTF_8)) {

                    ResultSetMetaData metaData = rs.getMetaData();
                    int columnCount = metaData.getColumnCount();

                    // 写入表头
                    StringBuilder headerLine = new StringBuilder();
                    for (int i = 1; i <= columnCount; i++) {
                        if (i > 1) {
                            headerLine.append(",");
                        }
                        headerLine.append(escapeCsvValue(metaData.getColumnName(i)));
                    }
                    writer.write(headerLine.toString());
                    writer.newLine();

                    // 写入数据行
                    int dataRowCount = 0;
                    int batchSize = 1000; // 每处理1000行输出一次进度
                    
                    // 获取表的总行数用于计算进度
                    long totalRows = getTableRowCount(conn, tableName);
                    if (totalRows == 0) {
                        totalRows = 1; // 避免除零
                    }

                    while (rs.next()) {
                        StringBuilder dataLine = new StringBuilder();
                        dataRowCount++;

                        for (int i = 1; i <= columnCount; i++) {
                            if (i > 1) {
                                dataLine.append(",");
                            }
                            Object value = rs.getObject(i);
                            dataLine.append(escapeCsvValue(value));
                        }

                        writer.write(dataLine.toString());
                        writer.newLine();

                        // 定期推送进度，避免长时间无响应
                        if (dataRowCount % batchSize == 0 || dataRowCount == totalRows) {
                            // 计算当前表内的进度
                            if (emitter != null && totalRows > 0) {
                                double tableProgress = (double) dataRowCount / totalRows;
                                int currentProgress = tableStartProgress + (int) (tableProgress * (tableEndProgress - tableStartProgress));
                                sendProgress(emitter, currentProgress, 
                                        "表 " + tableName + " 已处理 " + dataRowCount + "/" + totalRows + " 行 (" + 
                                        String.format("%.1f", tableProgress * 100) + "%)");
                            }
                        }
                    }

                    writer.flush();
                }
                
                // 表处理完成，更新进度
                if (emitter != null) {
                    sendProgress(emitter, tableEndProgress, 
                            "表 " + tableName + " 处理完成 (" + tableIndex + "/" + tableNames.size() + ")");
                }
            }

            // 将所有CSV文件打包成ZIP
            if (emitter != null) {
                sendProgress(emitter, 90, "所有表数据处理完成，开始打包ZIP...");
            }
            
            try (ZipOutputStream zos = new ZipOutputStream(new FileOutputStream(zipFilePath))) {
                for (Path csvFile : csvFiles) {
                    if (Files.exists(csvFile)) {
                        ZipEntry zipEntry = new ZipEntry(csvFile.getFileName().toString());
                        zos.putNextEntry(zipEntry);
                        Files.copy(csvFile, zos);
                        zos.closeEntry();
                    }
                }
                zos.finish();
            }
            
            // 数据处理完成，进度达到90%
            if (emitter != null) {
                sendProgress(emitter, 90, "ZIP文件打包完成");
            }
        } finally {
            // 清理临时文件
            if (tempDir != null && Files.exists(tempDir)) {
                try {
                    exportUtil.deleteFolder(tempDir.toFile());
                } catch (Exception e) {
                    // 静默处理清理失败
                }
            }
            if (conn != null) {
                try {
                    conn.close();
                } catch (SQLException e) {
                    // 静默处理关闭失败
                }
            }
        }
    }

    /**
     * 转义CSV值，处理包含逗号、引号、换行符的值
     */
    private String escapeCsvValue(Object value) {
        if (value == null) {
            return "";
        }

        String str = value.toString();

        // 如果值包含逗号、引号或换行符，需要用引号包裹，并转义内部的引号
        if (str.contains(",") || str.contains("\"") || str.contains("\n") || str.contains("\r")) {
            return "\"" + str.replace("\"", "\"\"") + "\"";
        }

        return str;
    }

    /**
     * 推送进度信息
     */
    private void sendProgress(SseEmitter emitter, int progress, String message) {
        if (emitter == null) {
            return;
        }
        try {
            Map<String, Object> progressData = new HashMap<>();
            progressData.put("progress", Math.min(100, Math.max(0, progress))); // 确保进度在0-100之间
            progressData.put("message", message);
            progressData.put("timestamp", System.currentTimeMillis());
            
            // 直接发送，不使用异步，确保立即推送
            emitter.send(SseEmitter.event()
                    .name("progress")
                    .data(progressData));
            
            // 给SSE一点时间发送数据，避免被缓冲
            Thread.sleep(10);
        } catch (InterruptedException e) {
            Thread.currentThread().interrupt();
        } catch (Exception e) {
            // 静默处理推送失败
        }
    }



    /**
     * 获取表的总行数
     */
    private long getTableRowCount(Connection conn, String tableName) throws SQLException {
        String sql = "SELECT COUNT(*) FROM " + tableName;
        try (PreparedStatement pstmt = conn.prepareStatement(sql);
             ResultSet rs = pstmt.executeQuery()) {
            if (rs.next()) {
                return rs.getLong(1);
            }
        }
        return 0;
    }

    /**
     * 获取SQLite数据库中的所有表名
     *
     * @param conn 数据库连接
     * @return 表名列表
     * @throws SQLException SQL异常
     */
    private List<String> getTableNames(Connection conn) throws SQLException {
        List<String> tableNames = new ArrayList<>();

        // SQLite查询所有表名的SQL
        String sql = "SELECT name FROM sqlite_master WHERE type='table' AND name NOT LIKE 'sqlite_%' ORDER BY name";

        try (PreparedStatement pstmt = conn.prepareStatement(sql);
             ResultSet rs = pstmt.executeQuery()) {

            while (rs.next()) {
                tableNames.add(rs.getString("name"));
            }
        }

        return tableNames;
    }
}
