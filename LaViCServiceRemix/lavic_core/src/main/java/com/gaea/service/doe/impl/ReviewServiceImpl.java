package com.gaea.service.doe.impl;

import com.fasterxml.jackson.databind.JsonNode;
import com.fasterxml.jackson.databind.ObjectMapper;
import com.gaea.cmo.pojo.SimulationStatus;
import com.gaea.cmo.util.GaeactorUtil;
import com.gaea.cmo.util.HttpClient;
import com.gaea.cmo.util.ResponseResult;
import com.gaea.doe.gaeactor.ProgressCtrl;
import com.gaea.doe.gaeactor.Review;
import com.gaea.doe.gaeactor.ReviewDto;
import com.gaea.doe.gaeactor.SimulationCtrl;
import com.gaea.doe.pojo.ContainerPort;
import com.gaea.doe.pojo.DoeInstanceConnect;
import com.gaea.doe.pojo.SimulationRecord;
import com.gaea.service.doe.DoeInstanceConnectService;
import com.gaea.service.doe.PortService;
import com.gaea.service.doe.ReviewService;
import com.gaea.service.doe.SimulationRecordService;
import com.gaea.util.CommonUtil;
import com.gaea.util.doe.GaeactorCommand;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.domain.Page;
import org.springframework.data.domain.PageImpl;
import org.springframework.data.domain.PageRequest;
import org.springframework.data.domain.Pageable;
import org.springframework.data.mongodb.core.MongoTemplate;
import org.springframework.scheduling.annotation.Scheduled;
import org.springframework.stereotype.Service;
import org.slf4j.Logger;
import org.slf4j.LoggerFactory;

import java.nio.charset.StandardCharsets;
import java.util.*;
import java.util.stream.Collectors;

@Service
public class ReviewServiceImpl implements ReviewService {
    private static final Logger LOGGER = LoggerFactory.getLogger(ReviewServiceImpl.class);
    private static final int RUNTIME_GROUP_RECORD_PREFIX_LIMIT = 48;
    private static final int REVIEW_RANGE_READ_TIMEOUT_MS = 3000;
    private static final ObjectMapper OBJECT_MAPPER = new ObjectMapper();

    @Autowired
    private MongoTemplate mongoTemplate;
    @Autowired
    private PortService portService;
    @Autowired
    private CommonUtil commonUtil;
    @Autowired
    private GaeactorUtil gaeactorUtil;
    @Autowired
    private DoeInstanceConnectService doeInstanceConnectService;
    @Autowired
    private SimulationRecordService simulationRecordService;

    GaeactorCommand command = new GaeactorCommand();

    @Override
    public synchronized ResponseResult startReview(String recordSig, String userId) {
        if (recordSig == null || recordSig.trim().isEmpty()) {
            return ResponseResult.error("recordSig is required");
        }

        SimulationRecord record = simulationRecordService.getRecordById(recordSig);
        if (record == null) {
            return ResponseResult.error("record not found");
        }

        String reviewId = record.getReviewId();
        if (reviewId == null || reviewId.trim().isEmpty()) {
            return ResponseResult.error("review data not found");
        }
        String runtimeGroup = buildReviewRuntimeGroup(recordSig);

        DoeInstanceConnect existingConnect = doeInstanceConnectService.getConnectById(recordSig);
        if (isActiveReview(existingConnect)) {
            String existingRange = getReviewRuntimeRange(existingConnect);
            if (existingRange != null && !isReviewComplete(existingRange)) {
                updateSimStatus(record, existingConnect, existingConnect.getStatus());
                LOGGER.info("Reusing an active review runtime. recordSig={}, reviewId={}", recordSig, reviewId);
                return ResponseResult.success(existingConnect);
            }

            LOGGER.warn("Cleaning a stale review runtime before restart. recordSig={}, reviewId={}",
                    recordSig, reviewId);
            rollbackFailedStart(record, existingConnect, runtimeGroup);
        }

        DoeInstanceConnect connect = new DoeInstanceConnect();
        connect.setRecordSig(record.getRecordSig());
        connect.setRecordName(record.getRecordName());
        connect.setScenarioSig(record.getAttachedSimulationSig());
        connect.setDoeConfigSig(record.getAttachedDoEConfigSig());
        connect.setReviewSig(reviewId);

        try {
            List<ContainerPort> connectPorts = new ArrayList<>();
            Map<String, Integer> portMap = new HashMap<>();

            portService.getGaeactorPort(connectPorts, portMap);
            connect.setPorts(connectPorts);
            updateSimStatus(record, connect, SimulationStatus.STARTING);

            String url18087 = "http://" + commonUtil.privateIp + ":" + portMap.get("gaeactor_hub_http_port");
            System.out.println("gaeactor_hub_http_port  18087   " + url18087);

            String url18088 = "http://" + commonUtil.privateIp + ":" + portMap.get("gaeactor_hub_manager_http_port");
            System.out.println("gaeactor_hub_manager_http_port  18088   " + url18088);

            GaeactorCommand.GaeactorStartResult startResult =
                    command.startSimpleGaeactor(runtimeGroup, portMap, commonUtil);
            if (startResult == null || !startResult.isSuccess()) {
                rollbackFailedStart(record, connect, runtimeGroup);
                String detail = startResult == null ? "runtime start command failed" : startResult.getMessage();
                return ResponseResult.error("failed to start review runtime: " + detail);
            }

            boolean groupStatus = gaeactorUtil.getGroupStatus(url18088);

            if (groupStatus) {
                List<Review> reviewList = gaeactorUtil.getReviewList(url18088);
                if (!hasReviewData(reviewList, reviewId)) {
                    rollbackFailedStart(record, connect, runtimeGroup);
                    return ResponseResult.warn("review data is unavailable: " + reviewId);
                }
                connect = doeInstanceConnectService.saveConnect(connect);

                ReviewDto reviewDto = new ReviewDto(reviewId, "review");
                gaeactorUtil.simulationReview(reviewDto, url18088);

                SimulationCtrl reviewCtrl = new SimulationCtrl("processctrl", "start", null, null);
                gaeactorUtil.progressReviewCtrl(reviewCtrl, url18088);

                updateSimStatus(record, connect, SimulationStatus.RUNNING);

                return ResponseResult.success(connect);
            } else {
                rollbackFailedStart(record, connect, runtimeGroup);
                return ResponseResult.error("failed to get gaeactor status; startup log: " + startResult.getLogPath());
            }

        } catch (Exception e) {
            rollbackFailedStart(record, connect, runtimeGroup);
            LOGGER.error("Failed to start review. recordSig={}, reviewId={}, runtimeGroup={}",
                    recordSig, reviewId, runtimeGroup, e);
            return ResponseResult.error("failed to start review: " + safeMessage(e));
        }
    }

    @Override
    public synchronized ResponseResult stopReview(String recordSig) {
        try {
            SimulationRecord record = simulationRecordService.getRecordById(recordSig);
            if (record == null) {
                return ResponseResult.error("record not found");
            }

            String reviewId = record.getReviewId();
            String runtimeGroup = buildReviewRuntimeGroup(recordSig);
            GaeactorCommand.GaeactorStopResult stopResult = command.stopSimpleGaeactor(runtimeGroup, commonUtil);
            record.setLogUrl(stopResult.getLogPath());
            simulationRecordService.saveSimulationRecord(record);

            if (!stopResult.isSuccess()) {
                return ResponseResult.error(stopResult.getMessage());
            }

            updateSimStatus(record, null, SimulationStatus.UNSTART);

            List<DoeInstanceConnect> connect = doeInstanceConnectService.removeConnectByReview(reviewId);
            portService.setPortFalse(connect);
            return ResponseResult.success(stopResult.getMessage());
        } catch (Exception e) {
            return ResponseResult.error(e.getMessage());
        }
    }

    static String buildReviewRuntimeGroup(String recordSig) {
        if (recordSig == null || recordSig.trim().isEmpty()) {
            throw new IllegalArgumentException("recordSig is required");
        }

        String normalized = recordSig.replaceAll("[^A-Za-z0-9_.-]", "_");
        if (normalized.length() > RUNTIME_GROUP_RECORD_PREFIX_LIMIT) {
            normalized = normalized.substring(0, RUNTIME_GROUP_RECORD_PREFIX_LIMIT);
        }
        String stableSuffix = UUID.nameUUIDFromBytes(recordSig.getBytes(StandardCharsets.UTF_8))
                .toString()
                .replace("-", "")
                .substring(0, 12);
        return "review_" + normalized + "_" + stableSuffix;
    }

    static boolean hasReviewData(List<Review> reviews, String reviewId) {
        if (reviews == null || reviewId == null || reviewId.trim().isEmpty()) {
            return false;
        }
        return reviews.stream()
                .filter(Objects::nonNull)
                .anyMatch(review -> reviewId.equals(review.getReviewdata()));
    }

    static boolean isReviewComplete(String response) {
        if (response == null || response.trim().isEmpty()) {
            return false;
        }

        try {
            JsonNode range = OBJECT_MAPPER.readTree(response);
            double min = range.path("time_review_min").asDouble(Double.NaN);
            double current = range.path("time_review_cur").asDouble(Double.NaN);
            double max = range.path("time_review_max").asDouble(Double.NaN);
            if (!Double.isFinite(min) || !Double.isFinite(current) || !Double.isFinite(max) || max <= min) {
                return false;
            }

            double tolerance = Math.max(0.001D, (max - min) * 0.0001D);
            return current + tolerance >= max;
        } catch (Exception e) {
            return false;
        }
    }

    /**
     * Browser tabs can be closed before they call stopReview. Reclaim completed review groups on the
     * server as a fallback so their ports and child processes cannot accumulate inside the core container.
     */
    @Scheduled(
            fixedDelayString = "${lavic.review.cleanup.interval-ms:15000}",
            initialDelayString = "${lavic.review.cleanup.initial-delay-ms:30000}")
    public void cleanupCompletedReviews() {
        List<DoeInstanceConnect> connects;
        try {
            connects = doeInstanceConnectService.getAllConnect();
        } catch (Exception e) {
            LOGGER.warn("Could not inspect active reviews for cleanup", e);
            return;
        }

        if (connects == null) {
            return;
        }

        for (DoeInstanceConnect connect : connects) {
            if (!isActiveReview(connect)) {
                continue;
            }

            try {
                String range = fetchSimulationReviewRange(connect);
                if (isReviewComplete(range)) {
                    LOGGER.info("Review reached the end; reclaiming runtime. recordSig={}, reviewId={}",
                            connect.getRecordSig(), connect.getReviewSig());
                    ResponseResult result = stopReview(connect.getRecordSig());
                    if (result == null || result.getCode() == null || result.getCode() != 200) {
                        LOGGER.warn("Completed review cleanup failed. recordSig={}, result={}",
                                connect.getRecordSig(), result);
                    }
                }
            } catch (Exception e) {
                LOGGER.debug("Review range is temporarily unavailable. recordSig={}",
                        connect.getRecordSig(), e);
            }
        }
    }

    private boolean isActiveReview(DoeInstanceConnect connect) {
        if (connect == null
                || connect.getReviewSig() == null
                || connect.getReviewSig().trim().isEmpty()
                || connect.getStatus() == null) {
            return false;
        }
        return SimulationStatus.STARTING.equals(connect.getStatus())
                || SimulationStatus.RUNNING.equals(connect.getStatus())
                || SimulationStatus.PAUSED.equals(connect.getStatus())
                || SimulationStatus.PART_RUNNING.equals(connect.getStatus());
    }

    private String getReviewRuntimeRange(DoeInstanceConnect connect) {
        try {
            return fetchSimulationReviewRange(connect);
        } catch (Exception e) {
            return null;
        }
    }

    String fetchSimulationReviewRange(DoeInstanceConnect connect) throws Exception {
        ContainerPort review = findPort(connect, "gaeactor_hub_manager_http_port");
        if (review == null || review.getHostPort() == null) {
            return null;
        }
        String host = review.getPrivateIP();
        if (host == null || host.trim().isEmpty()) {
            host = commonUtil.privateIp;
        }
        String url = "http://" + host + ":" + review.getHostPort();
        return HttpClient.linkGaeactor(
                null,
                url + "/getSimulationReviewRange",
                "GET",
                REVIEW_RANGE_READ_TIMEOUT_MS);
    }

    private void rollbackFailedStart(SimulationRecord record, DoeInstanceConnect connect, String runtimeGroup) {
        try {
            GaeactorCommand.GaeactorStopResult stopResult = command.stopSimpleGaeactor(runtimeGroup, commonUtil);
            if (stopResult != null && !stopResult.isSuccess()) {
                LOGGER.warn("Review runtime rollback could not stop group. runtimeGroup={}, message={}",
                        runtimeGroup, stopResult.getMessage());
            }
        } catch (Exception e) {
            LOGGER.warn("Review runtime rollback failed while stopping group. runtimeGroup={}", runtimeGroup, e);
        }

        try {
            portService.setPortFalse(Collections.singletonList(connect));
        } catch (Exception e) {
            LOGGER.warn("Review runtime rollback failed while releasing ports. runtimeGroup={}", runtimeGroup, e);
        }

        try {
            doeInstanceConnectService.removeBySim(connect.getScenarioSig(), connect.getRecordSig());
        } catch (Exception e) {
            LOGGER.warn("Review runtime rollback failed while removing connection. recordSig={}",
                    connect.getRecordSig(), e);
        }

        try {
            updateSimStatus(record, null, SimulationStatus.UNSTART);
        } catch (Exception e) {
            LOGGER.warn("Review runtime rollback failed while restoring record status. recordSig={}",
                    record == null ? null : record.getRecordSig(), e);
        }
    }

    private String safeMessage(Exception e) {
        return e.getMessage() == null || e.getMessage().trim().isEmpty()
                ? e.getClass().getSimpleName()
                : e.getMessage();
    }

    @Override
    public List<DoeInstanceConnect> getReviewStatus(String reviewId) {

        List<DoeInstanceConnect> doeInstanceConnects = new ArrayList<>();
        if (reviewId == null) {
            return null;
        }

        DoeInstanceConnect doeInstanceConnect = doeInstanceConnectService.getConnectByReview(reviewId);

        if (doeInstanceConnect != null) {
            doeInstanceConnects.add(doeInstanceConnect);
        }

        return doeInstanceConnects;

    }

    @Override
    public Page<Review> getReviewList(Integer pageNum, Integer pageSize, Boolean isRunning, String doeInstSig) {
        List<Review> reviews = gaeactorUtil.getReviewList(commonUtil.reviewUrl);

        List<String> reviewIds = doeInstanceConnectService.getRunningReview();
        Set<String> reviewIdSet = new HashSet<>(reviewIds);
        if (isRunning) {
            reviews = reviews.stream()
                    .filter(review -> reviewIdSet.contains(review.getReviewdata()))
                    .filter(review -> review.getTitlename().contains(doeInstSig))
                    .collect(Collectors.toList());
        }

        reviews.stream()
                .filter(review -> reviewIdSet.contains(review.getReviewdata()))
                .forEach(review -> review.setReviewStatus(true));

        int startIndex = (pageNum - 1) * pageSize;
        int endIndex = startIndex + pageSize;

        if (startIndex >= reviews.size()) {
            return null;
        }

        endIndex = Math.min(endIndex, reviews.size());

        Pageable pageable = PageRequest.of(pageNum - 1, pageSize);
        return new PageImpl<>(reviews.subList(startIndex, endIndex), pageable, reviews.size());
    }

    @Override
    public ResponseResult pauseReviewer(String recordSig) {
        try {
            SimulationRecord record = simulationRecordService.getRecordById(recordSig);

            ProgressCtrl progressCtrl = new ProgressCtrl("processctrl", "pause", record.getAttachedSimulationSig());

            DoeInstanceConnect doeInstanceConnect = doeInstanceConnectService.getConnectById(recordSig);

            List<ContainerPort> ports = doeInstanceConnect.getPorts();
            for (ContainerPort port : ports) {
                if (port.getContainerPort() == 18088) {
                    gaeactorUtil.progressCtrl(progressCtrl, "http://" + commonUtil.privateIp + ":" + port.getHostPort());
                }
            }
            updateSimStatus(record, doeInstanceConnect, SimulationStatus.PAUSED);
        } catch (Exception e) {
            e.printStackTrace();
        }

        return ResponseResult.success("pause success");
    }

    @Override
    public ResponseResult resumeReviewer(String recordSig) {
        try {
            SimulationRecord record = simulationRecordService.getRecordById(recordSig);

            ProgressCtrl progressCtrl = new ProgressCtrl("processctrl", "resume", record.getAttachedSimulationSig());

            DoeInstanceConnect doeInstanceConnect = doeInstanceConnectService.getConnectById(recordSig);

            List<ContainerPort> ports = doeInstanceConnect.getPorts();
            for (ContainerPort port : ports) {
                if (port.getContainerPort() == 18088) {
                    gaeactorUtil.progressCtrl(progressCtrl, "http://" + commonUtil.privateIp + ":" + port.getHostPort());
                }
            }
            updateSimStatus(record, doeInstanceConnect, SimulationStatus.RUNNING);
        } catch (Exception e) {
            e.printStackTrace();
        }

        return ResponseResult.success("resume success");
    }

    @Override
    public ResponseResult getReviewPrgCtrl(String recordSig) {
        ContainerPort review = getPort(recordSig, "gaeactor_hub_manager_http_port");
        if (review == null) {
            return ResponseResult.none("please start review first");
        }
        String url = "http://" + review.getPrivateIP() + ":" + review.getHostPort();

        try {
            String response = HttpClient.linkGaeactor(null, url + "/getReviewPrgCtrl", "GET");
            return ResponseResult.success(response);
        } catch (Exception e) {
            throw new RuntimeException(e);
        }
    }

    @Override
    public ResponseResult progressReviewCtrl(SimulationCtrl reviewCtrl) {
        ContainerPort review = getPort(reviewCtrl.getRecordSig(), "gaeactor_hub_manager_http_port");
        if (review == null) {
            return ResponseResult.none("please start review first");
        }
        String url = "http://" + review.getPrivateIP() + ":" + review.getHostPort();

        try {
            String response = gaeactorUtil.progressReviewCtrl(reviewCtrl, url);
            return ResponseResult.success(response);
        } catch (Exception e) {
            LOGGER.warn("Could not update review progress. recordSig={}", reviewCtrl.getRecordSig(), e);
            return ResponseResult.error("failed to update review progress: " + safeMessage(e));
        }
    }

    @Override
    public ResponseResult getSimReviewParamCtrl(String recordSig) {
        ContainerPort review = getPort(recordSig, "gaeactor_hub_manager_http_port");
        if (review == null) {
            return ResponseResult.none("please start review first");
        }
        String url = "http://" + review.getPrivateIP() + ":" + review.getHostPort();

        try {
            String response = HttpClient.linkGaeactor(null, url + "/getSimReviewParamCtrl", "GET");
            return ResponseResult.success(response);
        } catch (Exception e) {
            throw new RuntimeException(e);
        }
    }

    @Override
    public ResponseResult getSimulationReviewRange(String recordSig) {
        DoeInstanceConnect connect = mongoTemplate.findById(recordSig, DoeInstanceConnect.class);
        if (connect == null) {
            return ResponseResult.none("review is not running");
        }

        try {
            String response = fetchSimulationReviewRange(connect);
            if (response == null) {
                return ResponseResult.none("review range is unavailable");
            }
            return ResponseResult.success(response);
        } catch (Exception e) {
            LOGGER.warn("Could not read review range. recordSig={}", recordSig, e);
            return ResponseResult.error("failed to read review range: " + safeMessage(e));
        }
    }

    private ContainerPort getPort(String recordSig, String serviceName) {
        DoeInstanceConnect connect = mongoTemplate.findById(recordSig, DoeInstanceConnect.class);
        return findPort(connect, serviceName);
    }

    private ContainerPort findPort(DoeInstanceConnect connect, String serviceName) {
        if (connect == null || connect.getPorts() == null) {
            return null;
        }
        List<ContainerPort> ports = connect.getPorts();

        return ports.stream()
                .filter(port -> serviceName.equals(port.getName()))
                .findFirst()
                .orElse(null);
    }

    private void updateSimStatus(SimulationRecord record, DoeInstanceConnect connect, String status) {
        if (connect != null) {
            connect.setStatus(status);
            doeInstanceConnectService.saveConnect(connect);
        }

        if (record != null) {
            record.setReviewerStatus(status);
            simulationRecordService.saveSimulationRecord(record);
        }
    }
}
