package com.gaea.service.gantt.impl;


import com.gaea.gantt.Flight;
import com.gaea.gantt.FlightSchedule;
import com.gaea.service.gantt.FlightScheduleService;
import com.gaea.simulation.pojo.Simulation;
import com.gaea.simulation.pojo.SimulationImport;
import com.gaea.util.model.ModelMinioUtils;
import com.mongodb.client.result.DeleteResult;
import org.apache.poi.ss.usermodel.Cell;
import org.apache.poi.ss.usermodel.Row;
import org.apache.poi.ss.usermodel.Sheet;
import org.apache.poi.ss.usermodel.Workbook;
import org.apache.poi.xssf.usermodel.XSSFWorkbook;
import org.jetbrains.annotations.NotNull;
import org.springframework.beans.BeanUtils;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.beans.factory.annotation.Value;
import org.springframework.data.domain.*;
import org.springframework.data.mongodb.core.MongoTemplate;
import org.springframework.data.mongodb.core.query.Criteria;
import org.springframework.data.mongodb.core.query.Query;
import org.springframework.stereotype.Component;
import org.springframework.stereotype.Service;

import java.io.FileOutputStream;
import java.io.IOException;
import java.time.LocalDateTime;
import java.time.format.DateTimeFormatter;
import java.util.ArrayList;
import java.util.List;

@Component
@Service
public class FlightScheduleServiceImpl implements FlightScheduleService {

    @Value("${file.excelSavePath}")
    private String excelSavePath;

    @Autowired
    private MongoTemplate mongoTemplate;

    @Autowired
    private ModelMinioUtils minioUtils;
    @Value("${minio.bucketName}")
    private String bucketName;




    /**
     * 保存航班计划表数据
     * @param flightSchedule
     * @return
     */
    @Override
    public FlightSchedule saveFlightSchedule(FlightSchedule flightSchedule) {
        List<Flight> flights = flightSchedule.getFlights();
        String flightScheduleId = flightSchedule.getFlightScheduleId();
        for (Flight flight:flights
             ) {
            flight.setParentId(flightScheduleId);
            // 保存到指定的集合中
            mongoTemplate.save(flight,"Flight");
        }


        flightSchedule.setFlights(null);
        return mongoTemplate.save(flightSchedule,"FlightSchedule");
    }

    /**
     * 根据id删除航班计划表数据，返回删除多少条数据
     * @param flightScheduleId
     * @return
     */
    @Override
    public int deleteFlightScheduleById(String flightScheduleId) {
        Query query = new Query(Criteria.where("_id").is(flightScheduleId));
        DeleteResult result = mongoTemplate.remove(query, FlightSchedule.class);
        int deleteCount = (int) result.getDeletedCount();
        return deleteCount;
    }

    /**
     * 分页查询，根据航班计划表名查询航班
     * @param pageNum
     * @param pageSize
     * @param flightScheduleName
     * @return
     */
    @Override
    public Page<FlightSchedule> getFlightScheduleList(String pageNum, String pageSize, String flightScheduleName) {
        try {
            int pageNumber = Integer.parseInt(pageNum); // 将页码转换为整数
            int pageSizeNumber = Integer.parseInt(pageSize); // 将每页大小转换为整数
            Pageable pageable = PageRequest.of(pageNumber - 1, pageSizeNumber, Sort.by(Sort.Direction.DESC, "updatedTime")); // 创建Pageable对象，并添加排序条件

            Query query = new Query();

            if (flightScheduleName != null && !flightScheduleName.isEmpty()) {
                // 如果提供了flightScheduleName参数，添加到查询条件中
                query.addCriteria(Criteria.where("flightScheduleName").is(flightScheduleName));
            }

            // 查询总记录数
            long count = mongoTemplate.count(query, FlightSchedule.class, "FlightSchedule");

            // 执行分页查询
            List<FlightSchedule> flightSchedules = mongoTemplate.find(query.with(pageable), FlightSchedule.class, "FlightSchedule");

            // 构建并返回分页对象
            return new PageImpl<>(flightSchedules, pageable, count);
        } catch (NumberFormatException e) {
            // 处理页码或每页大小转换异常
            throw new IllegalArgumentException("页码和每页大小必须是有效的整数");
        }
    }

    /**
     * 修改航班计划表数据
     * @param flightSchedule
     * @return
     */
    @Override
    public FlightSchedule updateFlightSchedule(FlightSchedule flightSchedule) {
        // 获取要修改数据的id
        String flightScheduleId = flightSchedule.getFlightScheduleId();

        // 将数据进行替换，检查字段值有没有数据，有的话就重新赋值，没有就不赋值
        FlightSchedule flightScheduleById = mongoTemplate.findById(flightScheduleId, FlightSchedule.class);

        if (flightScheduleById == null) {
            throw new RuntimeException("航班计划 id=" + flightScheduleId + " 不存在");
        }

        // 更新航班计划的字段
        if (flightSchedule.getFlightScheduleName() != null) {
            flightScheduleById.setFlightScheduleName(flightSchedule.getFlightScheduleName());
        }
        if (flightSchedule.getAirportName() != null){
            flightScheduleById.setAirportName(flightSchedule.getAirportName());
        }
        if (flightSchedule.getUrlExcel() != null){
            flightScheduleById.setUrlExcel(flightSchedule.getUrlExcel());
        }



        // 保存更新后的航班计划到数据库
        mongoTemplate.save(flightScheduleById);

        return flightScheduleById;
    }

    /**
     * 根据parentId查询flight数据
     * @param parentId
     * @return
     */
    @Override
    public List<Flight> getFlightByParentId(String parentId) {

        // 创建Query对象并添加查询条件
        Query query = new Query();
        query.addCriteria(Criteria.where("parentId").is(parentId));

        // 查询MongoDB数据，获取Flight对象列表
        List<Flight> flights = mongoTemplate.find(query, Flight.class);

        // 返回排序后的Flight对象列表
        return flights;
    }

    /**
     * 根据id获取航班计划表数据
     * @param id
     * @return
     */
    @Override
    public FlightSchedule getFlightScheduleById(String id) {
        // 创建Query对象并添加查询条件
        Query query = new Query();
        query.addCriteria(Criteria.where("_id").is(id));
        FlightSchedule one = mongoTemplate.findOne(query, FlightSchedule.class);
        return one;
    }

    /**
     * 根据parentId和flightId获取一条flight数据
     * @param parentId
     * @param flightId
     * @return
     */
    @Override
    public Flight getFlightByParentIdAndFlightId(String parentId, String flightId) {

        // 创建Query对象并添加查询条件
        Query query = new Query();
        query.addCriteria(Criteria.where("parentId").is(parentId)
                .and("_id").is(flightId));

        // 使用MongoTemplate执行查询
        Flight flight = mongoTemplate.findOne(query, Flight.class);

        // 返回查询结果
        return flight;
    }

    /**
     * 修改航班计划名
     * @param flightScheduleId
     * @return
     */
    @Override
    public FlightSchedule updateFlightScheduleNameById(String flightScheduleId, String flightScheduleName) {
        FlightSchedule flightSchedule = mongoTemplate.findById(flightScheduleId, FlightSchedule.class);
        if (flightSchedule != null) {
            flightSchedule.setFlightScheduleName(flightScheduleName);
            if(flightSchedule.getUpdateUser() != null){
                flightSchedule.setUpdateUser(flightSchedule.getUpdateUser());
            }
            LocalDateTime now = LocalDateTime.now();
            DateTimeFormatter formatter = DateTimeFormatter.ofPattern("yyyy年MM月dd日 HH:mm:ss");
            String formattedDateTime = now.format(formatter);
            flightSchedule.setUpdatedTime(formattedDateTime);


            mongoTemplate.save(flightSchedule);
        } else {
            // 如果没有找到对应的航班时间表，可以选择抛出异常或者返回null
            throw new RuntimeException("FlightSchedule not found with id: " + flightScheduleId);
        }
        return flightSchedule;

    }

    /**
     * 修改航班时刻表数据
     * @param flight
     * @return
     */
    @Override
    public Flight updateFlightByFlightId(Flight flight) {

        // 定义查询条件
        Query query = new Query();
        query.addCriteria(Criteria.where("flightId").is(flight.getFlightId())
                .and("parentId").is(flight.getParentId()));


        Flight updatedFlight = mongoTemplate.findOne(query, Flight.class);
        if (updatedFlight != null) {
            // 将传入的 flight 对象的属性复制到查询到的 updatedFlight 对象中
            BeanUtils.copyProperties(flight, updatedFlight, "id"); // 假设你不想覆盖 id 属性
        }

        // 保存更新后的对象到数据库
        mongoTemplate.save(updatedFlight);

        /*
        注意excel保存在minio中没有后缀
        1、然后获取指定parentId，下的所有数据，将这些数据转为excel数据
        2、然后保存到minio中，然后获取这个保存后的链接
        3、更改getFlightScheduleList这个接口获取的数据的urlExcel的值，修改mongo数据库中的值
        4、此时还要修改getAllSysOfSysStep这个接口查出来的数据，supportData对应的值改为新的链接
        5、删除原先在minio中保存的excel数据
         */
        Query query1 = new Query();
        query1.addCriteria(Criteria.where("parentId").is(flight.getParentId()));
        List<Flight> flightList = mongoTemplate.find(query1, Flight.class);
        List<String> flightHeaders = getStrings();

        // 创建工作簿
        Workbook workbook = new XSSFWorkbook();
        // 创建工作表
        Sheet sheet = workbook.createSheet("航班信息");

        // 创建表头行
        Row headerRow = sheet.createRow(0);
        for (int i = 0; i < flightHeaders.size(); i++) {
            Cell cell = headerRow.createCell(i);
            cell.setCellValue(flightHeaders.get(i));
        }
        // 填充数据行
        for (int i = 0; i < flightList.size(); i++) {
            Flight flightExl = flightList.get(i);
            Row dataRow = sheet.createRow(i + 1);
            dataRow.createCell(0).setCellValue(flightExl.getDate());
            dataRow.createCell(1).setCellValue(flightExl.getFlightNumber());
            dataRow.createCell(2).setCellValue(flightExl.getDepArrFlag());
            dataRow.createCell(3).setCellValue(flightExl.getPlaneNum());
            dataRow.createCell(4).setCellValue(flightExl.getPlaneType());
            dataRow.createCell(5).setCellValue(flightExl.getFlightClass());
            dataRow.createCell(6).setCellValue(flightExl.getFlightLeg());
            dataRow.createCell(7).setCellValue(flightExl.getFlightStartPlace());
            dataRow.createCell(8).setCellValue(flightExl.getFlightEndPlace());
            dataRow.createCell(9).setCellValue(flightExl.getPlanDateTimeTakeOff());
            dataRow.createCell(10).setCellValue(flightExl.getExpectedDateTimeTakeOff());
            dataRow.createCell(11).setCellValue(flightExl.getRealityDateTimeTakeOff());
            dataRow.createCell(12).setCellValue(flightExl.getPlanDateTimeLanding());
            dataRow.createCell(13).setCellValue(flightExl.getExpectedDateTimeLanding());
            dataRow.createCell(14).setCellValue(flightExl.getRealityDateTimeLanding());
            dataRow.createCell(15).setCellValue(flightExl.getDelay());
            dataRow.createCell(16).setCellValue(flightExl.getSeat());
            dataRow.createCell(17).setCellValue(flightExl.getTerminal());
            dataRow.createCell(18).setCellValue(flightExl.getRunway());
            dataRow.createCell(19).setCellValue(flightExl.getFlightId());
        }

        // 保存Excel文件
        try (FileOutputStream outputStream = new FileOutputStream(excelSavePath)) {
            workbook.write(outputStream);
            System.out.println("航班信息已成功保存到Excel文件！");

        } catch (IOException e) {
            e.printStackTrace();
        } finally {
            try {
                workbook.close();
            } catch (IOException e) {
                e.printStackTrace();
            }
        }
        String link = minioUtils.uploadFileToMinIOAndGetLink(excelSavePath,bucketName);

        if (link!= null) {
            System.out.println("文件在MinIO中的链接：" + link);
        } else {
            System.out.println("文件上传失败");
        }
        // 修改航班计划表中的excel数据
        FlightSchedule flightScheduleById = mongoTemplate.findById(flight.getParentId(), FlightSchedule.class);
        String sourceUrlExcel = flightScheduleById.getUrlExcel();
        System.out.println("原先在minio中保存的excel数据："+sourceUrlExcel);
        flightScheduleById.setUrlExcel(link);
        mongoTemplate.save(flightScheduleById);

        // 修改想定数据中的excel链接
        Simulation simulationByFlightScheduleId = mongoTemplate.findOne(Query.query(Criteria.where("flightScheduleId").is(flightScheduleById.getFlightScheduleId())), Simulation.class);
        if(simulationByFlightScheduleId!=null) {
            SimulationImport simulationImport = simulationByFlightScheduleId.getSimulationImport();
            List<String> supportData = simulationImport.getSupportData();
            supportData.set(0,link);
            simulationByFlightScheduleId.setSimulationImport(simulationImport);
            mongoTemplate.save(simulationByFlightScheduleId);
        }


        // 删除minio中原先的excel数据
        String bucketName = sourceUrlExcel.split("/")[3];
        String objectName = sourceUrlExcel.split("/", 4)[3];

        // 删除对象
        minioUtils.deleteFile(bucketName, objectName);
        System.out.println("删除minio原先的excel数据结束");


        return updatedFlight;


    }

    // 添加航班时刻表数据
    @Override
    public Flight insertFlight(Flight flight) {
        return mongoTemplate.insert(flight);
    }

    @NotNull
    private static List<String> getStrings() {
        List<String> flightHeaders = new ArrayList<>();
        flightHeaders.add("计划日期");
        flightHeaders.add("航班号");
        flightHeaders.add("起降标识");
        flightHeaders.add("机号");
        flightHeaders.add("机型");
        flightHeaders.add("航班分类");
        flightHeaders.add("航段");
        flightHeaders.add("始发地");
        flightHeaders.add("应试到达地");
        flightHeaders.add("计划起飞");
        flightHeaders.add("预计起飞");
        flightHeaders.add("实际起飞");
        flightHeaders.add("计划落地");
        flightHeaders.add("预计落地");
        flightHeaders.add("实际落地");
        flightHeaders.add("航班延误标识");
        flightHeaders.add("机位");
        flightHeaders.add("航站楼");
        flightHeaders.add("跑道");
        flightHeaders.add("编号");
        return flightHeaders;
    }








}
