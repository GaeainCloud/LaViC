package com.gaea.service.doe.impl;

import com.gaea.cmo.pojo.SimulationStatus;
import com.gaea.cmo.util.GaeactorUtil;
import com.gaea.cmo.util.ResponseResult;
import com.gaea.doe.gaeactor.Review;
import com.gaea.doe.gaeactor.SimulationCtrl;
import com.gaea.doe.pojo.ContainerPort;
import com.gaea.doe.pojo.DoeInstanceConnect;
import com.gaea.doe.pojo.SimulationRecord;
import com.gaea.service.doe.DoeInstanceConnectService;
import com.gaea.service.doe.PortService;
import com.gaea.service.doe.SimulationRecordService;
import com.gaea.util.CommonUtil;
import com.gaea.util.doe.GaeactorCommand;
import org.junit.jupiter.api.BeforeEach;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.extension.ExtendWith;
import org.mockito.ArgumentCaptor;
import org.mockito.Mock;
import org.mockito.junit.jupiter.MockitoExtension;
import org.springframework.data.mongodb.core.MongoTemplate;
import org.springframework.test.util.ReflectionTestUtils;

import java.util.Collections;
import java.util.List;
import java.util.Map;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertFalse;
import static org.junit.jupiter.api.Assertions.assertNotEquals;
import static org.junit.jupiter.api.Assertions.assertTrue;
import static org.mockito.ArgumentMatchers.any;
import static org.mockito.ArgumentMatchers.anyMap;
import static org.mockito.ArgumentMatchers.eq;
import static org.mockito.Mockito.doAnswer;
import static org.mockito.Mockito.doReturn;
import static org.mockito.Mockito.never;
import static org.mockito.Mockito.spy;
import static org.mockito.Mockito.verify;
import static org.mockito.Mockito.when;

@ExtendWith(MockitoExtension.class)
class ReviewServiceImplTest {

    private static final String RECORD_SIG = "sr_234902158090510336";
    private static final String REVIEW_ID =
            "sr_234902158090510336_202611050754_sostep_234787833702301698_场景一";

    @Mock
    private PortService portService;
    @Mock
    private GaeactorUtil gaeactorUtil;
    @Mock
    private DoeInstanceConnectService doeInstanceConnectService;
    @Mock
    private SimulationRecordService simulationRecordService;
    @Mock
    private MongoTemplate mongoTemplate;
    @Mock
    private GaeactorCommand command;
    @Mock
    private Review availableReview;

    private ReviewServiceImpl service;
    private CommonUtil commonUtil;

    @BeforeEach
    void setUp() {
        service = new ReviewServiceImpl();
        commonUtil = new CommonUtil();
        commonUtil.privateIp = "127.0.0.1";

        ReflectionTestUtils.setField(service, "portService", portService);
        ReflectionTestUtils.setField(service, "commonUtil", commonUtil);
        ReflectionTestUtils.setField(service, "gaeactorUtil", gaeactorUtil);
        ReflectionTestUtils.setField(service, "doeInstanceConnectService", doeInstanceConnectService);
        ReflectionTestUtils.setField(service, "simulationRecordService", simulationRecordService);
        ReflectionTestUtils.setField(service, "mongoTemplate", mongoTemplate);
        service.command = command;
    }

    @Test
    void buildsStableAsciiRuntimeGroupWithoutUsingLocalizedReviewId() {
        String recordSig = "sr_中文/record with spaces";

        String first = ReviewServiceImpl.buildReviewRuntimeGroup(recordSig);
        String second = ReviewServiceImpl.buildReviewRuntimeGroup(recordSig);

        assertEquals(first, second);
        assertTrue(first.matches("^[A-Za-z0-9_.-]+$"));
        assertNotEquals(recordSig, first);
    }

    @Test
    void onlyAcceptsTheRequestedReviewData() {
        when(availableReview.getReviewdata()).thenReturn(REVIEW_ID);

        assertTrue(ReviewServiceImpl.hasReviewData(
                Collections.singletonList(availableReview), REVIEW_ID));
        assertFalse(ReviewServiceImpl.hasReviewData(
                Collections.singletonList(availableReview), "another-review"));
        assertFalse(ReviewServiceImpl.hasReviewData(Collections.emptyList(), REVIEW_ID));
    }

    @Test
    void detectsCompletedReviewRangeWithSmallFloatingPointTolerance() {
        assertTrue(ReviewServiceImpl.isReviewComplete(
                "{\"time_review_min\":0,\"time_review_cur\":199.999,\"time_review_max\":200}"));
        assertFalse(ReviewServiceImpl.isReviewComplete(
                "{\"time_review_min\":0,\"time_review_cur\":150,\"time_review_max\":200}"));
        assertFalse(ReviewServiceImpl.isReviewComplete("{}"));
        assertFalse(ReviewServiceImpl.isReviewComplete("not-json"));
    }

    @Test
    void reusesReachableActiveReviewInsteadOfStartingAnotherRuntime() throws Exception {
        SimulationRecord record = record();
        DoeInstanceConnect connect = activeConnect();
        ReviewServiceImpl spyService = spy(service);

        when(simulationRecordService.getRecordById(RECORD_SIG)).thenReturn(record);
        when(doeInstanceConnectService.getConnectById(RECORD_SIG)).thenReturn(connect);
        doReturn("{\"time_review_min\":0,\"time_review_cur\":20,\"time_review_max\":200}")
                .when(spyService).fetchSimulationReviewRange(connect);

        ResponseResult result = spyService.startReview(RECORD_SIG, "user-1");

        assertEquals(200, result.getCode());
        assertEquals(connect, result.getData());
        verify(command, never()).startSimpleGaeactor(any(String.class), anyMap(), eq(commonUtil));
        verify(portService, never()).getGaeactorPort(any(), anyMap());
    }

    @Test
    void serverCleanupStopsAReviewThatReachedTheEnd() throws Exception {
        SimulationRecord record = record().setReviewerStatus(SimulationStatus.RUNNING);
        DoeInstanceConnect connect = activeConnect();
        ReviewServiceImpl spyService = spy(service);

        when(doeInstanceConnectService.getAllConnect()).thenReturn(Collections.singletonList(connect));
        doReturn("{\"time_review_min\":0,\"time_review_cur\":200,\"time_review_max\":200}")
                .when(spyService).fetchSimulationReviewRange(connect);
        when(simulationRecordService.getRecordById(RECORD_SIG)).thenReturn(record);
        when(command.stopSimpleGaeactor(any(String.class), eq(commonUtil)))
                .thenReturn(new GaeactorCommand.GaeactorStopResult(
                        true,
                        GaeactorCommand.StopStatus.STOPPED,
                        0,
                        "/tmp/review-stop.log",
                        "group stopped"));
        when(doeInstanceConnectService.removeConnectByReview(REVIEW_ID))
                .thenReturn(Collections.singletonList(connect));

        spyService.cleanupCompletedReviews();

        verify(command).stopSimpleGaeactor(
                ReviewServiceImpl.buildReviewRuntimeGroup(RECORD_SIG), commonUtil);
        verify(portService).setPortFalse(Collections.singletonList(connect));
        assertEquals(SimulationStatus.UNSTART, record.getReviewerStatus());
    }

    @Test
    void forwardsReviewProgressAsJsonThroughGaeactorUtil() throws Exception {
        DoeInstanceConnect connect = activeConnect();
        SimulationCtrl ctrl = new SimulationCtrl("processjumpctrl", "1.0", null, RECORD_SIG);
        when(mongoTemplate.findById(RECORD_SIG, DoeInstanceConnect.class)).thenReturn(connect);
        when(gaeactorUtil.progressReviewCtrl(ctrl, "http://127.0.0.1:30005"))
                .thenReturn("{\"ctrlparam_status\":\"success\"}");

        ResponseResult result = service.progressReviewCtrl(ctrl);

        assertEquals(200, result.getCode());
        assertEquals("{\"ctrlparam_status\":\"success\"}", result.getData());
        verify(gaeactorUtil).progressReviewCtrl(ctrl, "http://127.0.0.1:30005");
    }

    @Test
    void usesAsciiRuntimeGroupAndRollsBackWhenRuntimeIsNotReady() throws Exception {
        SimulationRecord record = record();
        when(simulationRecordService.getRecordById(RECORD_SIG)).thenReturn(record);
        allocateTestPorts();
        when(command.startSimpleGaeactor(any(String.class), anyMap(), eq(commonUtil)))
                .thenReturn(new GaeactorCommand.GaeactorStartResult(
                        true, "/tmp/review-start.log", "/tmp/review.pid", "started"));
        when(gaeactorUtil.getGroupStatus("http://127.0.0.1:30005")).thenReturn(false);
        when(command.stopSimpleGaeactor(any(String.class), eq(commonUtil)))
                .thenReturn(new GaeactorCommand.GaeactorStopResult(
                        true,
                        GaeactorCommand.StopStatus.ALREADY_STOPPED,
                        0,
                        "/tmp/review-stop.log",
                        "group not running"));

        ResponseResult result = service.startReview(RECORD_SIG, "user-1");

        assertEquals(502, result.getCode());
        assertEquals(SimulationStatus.UNSTART, record.getReviewerStatus());

        ArgumentCaptor<String> runtimeGroup = ArgumentCaptor.forClass(String.class);
        verify(command).startSimpleGaeactor(runtimeGroup.capture(), anyMap(), eq(commonUtil));
        assertTrue(runtimeGroup.getValue().matches("^[A-Za-z0-9_.-]+$"));
        assertNotEquals(REVIEW_ID, runtimeGroup.getValue());
        verify(command).stopSimpleGaeactor(runtimeGroup.getValue(), commonUtil);

        ArgumentCaptor<DoeInstanceConnect> savedConnect = ArgumentCaptor.forClass(DoeInstanceConnect.class);
        verify(doeInstanceConnectService).saveConnect(savedConnect.capture());
        assertEquals(REVIEW_ID, savedConnect.getValue().getReviewSig());
        verify(portService).setPortFalse(any());
        verify(doeInstanceConnectService).removeBySim("scenario-1", RECORD_SIG);
    }

    @Test
    void stopsReviewWithTheSameSafeRuntimeGroup() {
        SimulationRecord record = record();
        when(simulationRecordService.getRecordById(RECORD_SIG)).thenReturn(record);
        when(command.stopSimpleGaeactor(any(String.class), eq(commonUtil)))
                .thenReturn(new GaeactorCommand.GaeactorStopResult(
                        true,
                        GaeactorCommand.StopStatus.STOPPED,
                        0,
                        "/tmp/review-stop.log",
                        "group stopped"));
        when(doeInstanceConnectService.removeConnectByReview(REVIEW_ID))
                .thenReturn(Collections.emptyList());

        ResponseResult result = service.stopReview(RECORD_SIG);

        assertEquals(200, result.getCode());
        verify(command).stopSimpleGaeactor(
                ReviewServiceImpl.buildReviewRuntimeGroup(RECORD_SIG), commonUtil);
        assertEquals(SimulationStatus.UNSTART, record.getReviewerStatus());
    }

    private SimulationRecord record() {
        return new SimulationRecord()
                .setRecordSig(RECORD_SIG)
                .setRecordName("运行_1")
                .setAttachedSimulationSig("scenario-1")
                .setAttachedDoEConfigSig("doe-1")
                .setReviewId(REVIEW_ID)
                .setReviewerStatus(SimulationStatus.UNSTART);
    }

    private DoeInstanceConnect activeConnect() {
        ContainerPort managerPort = new ContainerPort();
        managerPort.setName("gaeactor_hub_manager_http_port");
        managerPort.setPrivateIP("127.0.0.1");
        managerPort.setHostPort(30005);

        return new DoeInstanceConnect()
                .setRecordSig(RECORD_SIG)
                .setScenarioSig("scenario-1")
                .setReviewSig(REVIEW_ID)
                .setStatus(SimulationStatus.RUNNING)
                .setPorts(Collections.singletonList(managerPort));
    }

    private void allocateTestPorts() {
        doAnswer(invocation -> {
            List<ContainerPort> ports = invocation.getArgument(0);
            Map<String, Integer> portMap = invocation.getArgument(1);
            addPort(ports, portMap, "gaeactor_hub_http_port", 30001);
            addPort(ports, portMap, "gaeactor_hub_websocket_port", 30002);
            addPort(ports, portMap, "gaeactor_hub_heartbeat_port", 30003);
            addPort(ports, portMap, "review", 30004);
            addPort(ports, portMap, "gaeactor_hub_manager_http_port", 30005);
            addPort(ports, portMap, "gaeactor_hub_manager_websocket_port", 30006);
            addPort(ports, portMap, "gaeactor_process_monitor_http_port", 30007);
            addPort(ports, portMap, "redis_port", 30008);
            return null;
        }).when(portService).getGaeactorPort(any(), anyMap());
    }

    private void addPort(List<ContainerPort> ports, Map<String, Integer> portMap, String name, int port) {
        ContainerPort containerPort = new ContainerPort();
        containerPort.setName(name);
        containerPort.setHostPort(port);
        containerPort.setPrivateIP("127.0.0.1");
        ports.add(containerPort);
        portMap.put(name, port);
    }
}
