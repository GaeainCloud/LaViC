package com.gaea.util;

import com.gaea.cmo.pojo.Audit;
import com.gaea.cmo.pojo.SimulationStatus;
import com.gaea.doe.pojo.SimulationRecord;
import org.junit.jupiter.api.BeforeEach;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.extension.ExtendWith;
import org.junit.jupiter.api.io.TempDir;
import org.mockito.Mock;
import org.mockito.junit.jupiter.MockitoExtension;
import org.springframework.data.mongodb.core.MongoTemplate;
import org.springframework.test.util.ReflectionTestUtils;

import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.attribute.FileTime;
import java.time.Instant;
import java.time.LocalDateTime;
import java.time.ZoneId;
import java.time.format.DateTimeFormatter;
import java.util.Collections;

import static org.junit.jupiter.api.Assertions.assertFalse;
import static org.junit.jupiter.api.Assertions.assertTrue;
import static org.mockito.ArgumentMatchers.any;
import static org.mockito.ArgumentMatchers.eq;
import static org.mockito.Mockito.never;
import static org.mockito.Mockito.verify;

@ExtendWith(MockitoExtension.class)
class SimulationRecordCleanupUtilTest {

    @TempDir
    Path retentionRoot;

    @Mock
    MongoTemplate mongoTemplate;

    private SimulationRecordCleanupUtil cleanup;

    @BeforeEach
    void setUp() {
        cleanup = new SimulationRecordCleanupUtil();
        ReflectionTestUtils.setField(cleanup, "mongoTemplate", mongoTemplate);
        ReflectionTestUtils.setField(cleanup, "dryRun", false);
    }

    @Test
    void removesOnlyAnExpiredCompletedRecordDirectory() throws Exception {
        Path recordPath = retentionRoot.resolve("20261001-sim").resolve("group-1");
        Files.createDirectories(recordPath.resolve("debugdata"));
        Files.write(recordPath.resolve("debugdata/gaeactor_data.db"), new byte[]{1, 2, 3});
        Instant oldWrite = LocalDateTime.now().minusDays(40)
                .atZone(ZoneId.systemDefault()).toInstant();
        Files.setLastModifiedTime(recordPath.resolve("debugdata/gaeactor_data.db"), FileTime.from(oldWrite));
        Files.setLastModifiedTime(recordPath.resolve("debugdata"), FileTime.from(oldWrite));
        Files.setLastModifiedTime(recordPath, FileTime.from(oldWrite));

        SimulationRecord record = record(recordPath, SimulationStatus.FINISHED, 40);
        cleanup.cleanupRecord(record, retentionRoot, LocalDateTime.now().minusDays(30),
                LocalDateTime.now().minusDays(30).atZone(ZoneId.systemDefault()).toInstant());

        assertFalse(Files.exists(recordPath));
        verify(mongoTemplate).updateFirst(any(), any(), eq(SimulationRecord.class));
    }

    @Test
    void protectsRecentlyWrittenAndRunningDirectories() throws Exception {
        Path recentPath = retentionRoot.resolve("old-batch/recent-group");
        Files.createDirectories(recentPath);
        Files.write(recentPath.resolve("active.db"), new byte[]{1});
        SimulationRecord finished = record(recentPath, SimulationStatus.FINISHED, 40);

        cleanup.cleanupRecord(finished, retentionRoot, LocalDateTime.now().minusDays(30),
                LocalDateTime.now().minusDays(30).atZone(ZoneId.systemDefault()).toInstant());
        assertTrue(Files.exists(recentPath));

        Path runningPath = retentionRoot.resolve("running-batch/group");
        Files.createDirectories(runningPath);
        SimulationRecord running = record(runningPath, SimulationStatus.RUNNING, 40);
        cleanup.cleanupRecord(running, retentionRoot, LocalDateTime.now().minusDays(30),
                LocalDateTime.now().minusDays(30).atZone(ZoneId.systemDefault()).toInstant());
        assertTrue(Files.exists(runningPath));
        verify(mongoTemplate, never()).updateFirst(any(), any(), eq(SimulationRecord.class));
    }

    @Test
    void refusesAPathOutsideTheConfiguredRoot() throws Exception {
        Path outside = Files.createTempDirectory("original-data-outside-");
        try {
            SimulationRecord record = record(outside, SimulationStatus.FINISHED, 40);
            cleanup.cleanupRecord(record, retentionRoot, LocalDateTime.now().minusDays(30),
                    LocalDateTime.now().minusDays(30).atZone(ZoneId.systemDefault()).toInstant());

            assertTrue(Files.exists(outside));
            verify(mongoTemplate, never()).updateFirst(any(), any(), eq(SimulationRecord.class));
        } finally {
            Files.deleteIfExists(outside);
        }
    }

    @Test
    void removesOldOrphanBatchesButProtectsReferencedAndRecentBatches() throws Exception {
        Instant oldWrite = LocalDateTime.now().minusDays(40)
                .atZone(ZoneId.systemDefault()).toInstant();
        Path orphan = retentionRoot.resolve("old-orphan");
        Files.createDirectories(orphan);
        Files.write(orphan.resolve("data.db"), new byte[]{1, 2});
        Files.setLastModifiedTime(orphan.resolve("data.db"), FileTime.from(oldWrite));
        Files.setLastModifiedTime(orphan, FileTime.from(oldWrite));

        Path referencedBatch = retentionRoot.resolve("old-referenced");
        Path referencedRecord = referencedBatch.resolve("record-1");
        Files.createDirectories(referencedRecord);
        Files.setLastModifiedTime(referencedRecord, FileTime.from(oldWrite));
        Files.setLastModifiedTime(referencedBatch, FileTime.from(oldWrite));
        SimulationRecord referenced = record(referencedRecord, SimulationStatus.RUNNING, 40);

        Path recentOrphan = retentionRoot.resolve("recent-orphan");
        Files.createDirectories(recentOrphan);

        cleanup.cleanupOrphanDirectories(Collections.singletonList(referenced), retentionRoot,
                LocalDateTime.now().minusDays(30).atZone(ZoneId.systemDefault()).toInstant());

        assertFalse(Files.exists(orphan));
        assertTrue(Files.exists(referencedBatch));
        assertTrue(Files.exists(recentOrphan));
    }

    private static SimulationRecord record(Path path, String status, long ageDays) {
        Audit audit = new Audit();
        audit.setStopTime(LocalDateTime.now().minusDays(ageDays)
                .format(DateTimeFormatter.ofPattern("yyyy-MM-dd HH:mm:ss")));
        return new SimulationRecord()
                .setRecordSig("sr-test-" + path.getFileName())
                .setRecordStatus(status)
                .setRootDir(path.toString())
                .setAudit(audit);
    }
}
