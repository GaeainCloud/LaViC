package com.gaea.util;

import com.gaea.cmo.pojo.Audit;
import com.gaea.cmo.pojo.SimulationStatus;
import com.gaea.doe.pojo.SimulationRecord;
import org.slf4j.Logger;
import org.slf4j.LoggerFactory;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.beans.factory.annotation.Value;
import org.springframework.data.mongodb.core.MongoTemplate;
import org.springframework.data.mongodb.core.query.Criteria;
import org.springframework.data.mongodb.core.query.Query;
import org.springframework.data.mongodb.core.query.Update;
import org.springframework.scheduling.annotation.Scheduled;
import org.springframework.stereotype.Component;

import java.io.IOException;
import java.nio.file.FileVisitResult;
import java.nio.file.Files;
import java.nio.file.LinkOption;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.nio.file.SimpleFileVisitor;
import java.nio.file.attribute.BasicFileAttributes;
import java.time.Instant;
import java.time.LocalDateTime;
import java.time.ZoneId;
import java.time.format.DateTimeFormatter;
import java.time.format.DateTimeParseException;
import java.util.HashSet;
import java.util.List;
import java.util.Set;
import java.util.concurrent.atomic.AtomicLong;
import java.util.stream.Collectors;

/**
 * Retains SimulationRecord metadata while reclaiming expired Gaeactor
 * OriginalData directories. Only completed/failed records are eligible.
 */
@Component
public class SimulationRecordCleanupUtil {

    private static final Logger LOGGER = LoggerFactory.getLogger(SimulationRecordCleanupUtil.class);
    private static final DateTimeFormatter RECORD_TIME_FORMAT =
            DateTimeFormatter.ofPattern("yyyy-MM-dd HH:mm:ss");

    @Autowired
    private MongoTemplate mongoTemplate;

    @Value("${Gaeactor.originalData.retention.enabled:true}")
    private boolean enabled;

    @Value("${Gaeactor.originalData.retention.days:30}")
    private int retentionDays;

    @Value("${Gaeactor.originalData.retention.dryRun:true}")
    private boolean dryRun;

    @Value("${Gaeactor.originalData.rootDir:}")
    private String configuredRootDir;

    @Scheduled(cron = "${Gaeactor.originalData.retention.cron:0 0 2 * * ?}")
    public void cleanupOldRecords() {
        if (!enabled) {
            LOGGER.debug("Gaeactor OriginalData retention is disabled");
            return;
        }
        if (retentionDays < 1) {
            LOGGER.warn("Skip OriginalData cleanup: retention days must be at least 1");
            return;
        }
        if (configuredRootDir == null || configuredRootDir.trim().isEmpty()) {
            LOGGER.warn("Skip OriginalData cleanup: Gaeactor.originalData.rootDir is not configured");
            return;
        }

        Path retentionRoot = Paths.get(configuredRootDir).toAbsolutePath().normalize();
        LocalDateTime cutoff = LocalDateTime.now().minusDays(retentionDays);
        Instant cutoffInstant = cutoff.atZone(ZoneId.systemDefault()).toInstant();
        Query query = new Query(Criteria.where("rootDir").ne(null));
        List<SimulationRecord> records = mongoTemplate.find(query, SimulationRecord.class);

        int cleaned = 0;
        int skipped = 0;
        long reclaimedBytes = 0L;
        for (SimulationRecord record : records) {
            CleanupResult result = cleanupRecord(record, retentionRoot, cutoff, cutoffInstant);
            if (result.cleaned) {
                cleaned++;
                reclaimedBytes += result.bytes;
            } else {
                skipped++;
            }
        }
        CleanupResult orphanResult = cleanupOrphanDirectories(records, retentionRoot, cutoffInstant);
        if (orphanResult.cleaned) {
            cleaned += orphanResult.items;
            reclaimedBytes += orphanResult.bytes;
        }
        LOGGER.info("OriginalData retention complete: dryRun={}, records={}, cleanedItems={}, skippedRecords={}, bytes={}",
                dryRun, records.size(), cleaned, skipped, reclaimedBytes);
    }

    CleanupResult cleanupOrphanDirectories(List<SimulationRecord> records, Path retentionRoot,
                                           Instant cutoffInstant) {
        Path normalizedRoot = retentionRoot.toAbsolutePath().normalize();
        if (!Files.isDirectory(normalizedRoot, LinkOption.NOFOLLOW_LINKS)) {
            return CleanupResult.skipped();
        }
        Set<Path> referencedPaths = records.stream()
                .map(SimulationRecord::getRootDir)
                .filter(value -> value != null && !value.trim().isEmpty())
                .map(value -> Paths.get(value).toAbsolutePath().normalize())
                .filter(path -> path.startsWith(normalizedRoot) && !path.equals(normalizedRoot))
                .collect(Collectors.toCollection(HashSet::new));

        int cleaned = 0;
        long bytes = 0L;
        try (java.util.stream.Stream<Path> children = Files.list(normalizedRoot)) {
            for (Path child : children.collect(Collectors.toList())) {
                Path candidate = child.toAbsolutePath().normalize();
                if (!Files.isDirectory(candidate, LinkOption.NOFOLLOW_LINKS)) continue;
                boolean referenced = referencedPaths.stream().anyMatch(path -> path.startsWith(candidate));
                if (referenced) continue;
                try {
                    Instant newestWrite = newestWrite(candidate);
                    if (newestWrite.isAfter(cutoffInstant)) continue;
                    long candidateBytes = directorySize(candidate);
                    if (!dryRun) deleteRecursively(candidate);
                    cleaned++;
                    bytes += candidateBytes;
                    LOGGER.info("{} orphan OriginalData: path={}, bytes={}",
                            dryRun ? "Would remove" : "Removed", candidate, candidateBytes);
                } catch (IOException error) {
                    LOGGER.warn("Failed to clean orphan OriginalData path={}", candidate, error);
                }
            }
        } catch (IOException error) {
            LOGGER.warn("Failed to scan OriginalData root={}", normalizedRoot, error);
        }
        return cleaned > 0 ? CleanupResult.cleaned(cleaned, bytes) : CleanupResult.skipped();
    }

    CleanupResult cleanupRecord(SimulationRecord record, Path retentionRoot,
                                LocalDateTime cutoff, Instant cutoffInstant) {
        if (record == null || !isCompleted(record.getRecordStatus())) {
            return CleanupResult.skipped();
        }
        LocalDateTime completedAt = recordTime(record.getAudit());
        if (completedAt == null || completedAt.isAfter(cutoff)) {
            return CleanupResult.skipped();
        }
        String rootDir = record.getRootDir();
        if (rootDir == null || rootDir.trim().isEmpty()) {
            return CleanupResult.skipped();
        }

        Path normalizedRoot = retentionRoot.toAbsolutePath().normalize();
        Path recordPath = Paths.get(rootDir).toAbsolutePath().normalize();
        if (recordPath.equals(normalizedRoot) || !recordPath.startsWith(normalizedRoot)) {
            LOGGER.warn("Skip OriginalData path outside retention root: recordSig={}, path={}, root={}",
                    record.getRecordSig(), recordPath, normalizedRoot);
            return CleanupResult.skipped();
        }
        if (!Files.exists(recordPath, LinkOption.NOFOLLOW_LINKS)) {
            clearFileReferences(record);
            return CleanupResult.cleaned(0L);
        }

        try {
            Instant newestWrite = newestWrite(recordPath);
            if (newestWrite.isAfter(cutoffInstant)) {
                LOGGER.info("Skip recently written OriginalData: recordSig={}, newestWrite={}",
                        record.getRecordSig(), newestWrite);
                return CleanupResult.skipped();
            }
            long bytes = directorySize(recordPath);
            if (!dryRun) {
                deleteRecursively(recordPath);
                removeParentIfEmpty(recordPath.getParent(), normalizedRoot);
                clearFileReferences(record);
            }
            LOGGER.info("{} OriginalData: recordSig={}, path={}, bytes={}",
                    dryRun ? "Would remove" : "Removed", record.getRecordSig(), recordPath, bytes);
            return CleanupResult.cleaned(bytes);
        } catch (IOException error) {
            LOGGER.warn("Failed to clean OriginalData for recordSig={}, path={}",
                    record.getRecordSig(), recordPath, error);
            return CleanupResult.skipped();
        }
    }

    private void clearFileReferences(SimulationRecord record) {
        if (dryRun || record.getRecordSig() == null) return;
        Query query = new Query(Criteria.where("_id").is(record.getRecordSig()));
        Update update = new Update()
                .unset("rootDir")
                .unset("processDataUrl")
                .unset("logUrl")
                .unset("reviewId")
                .set("reviewerStatus", SimulationStatus.UNSTART)
                .set("storageSize", 0D);
        mongoTemplate.updateFirst(query, update, SimulationRecord.class);
    }

    private static boolean isCompleted(String status) {
        return SimulationStatus.FINISHED.equals(status) || SimulationStatus.FAILED.equals(status);
    }

    private static LocalDateTime recordTime(Audit audit) {
        if (audit == null) return null;
        String value = audit.getStopTime();
        if (value == null || value.trim().isEmpty()) value = audit.getStartTime();
        if (value == null || value.trim().isEmpty()) return null;
        try {
            return LocalDateTime.parse(value, RECORD_TIME_FORMAT);
        } catch (DateTimeParseException error) {
            return null;
        }
    }

    private static Instant newestWrite(Path root) throws IOException {
        final Instant[] newest = {Files.getLastModifiedTime(root, LinkOption.NOFOLLOW_LINKS).toInstant()};
        Files.walkFileTree(root, new SimpleFileVisitor<Path>() {
            @Override
            public FileVisitResult visitFile(Path file, BasicFileAttributes attrs) {
                if (attrs.lastModifiedTime().toInstant().isAfter(newest[0])) {
                    newest[0] = attrs.lastModifiedTime().toInstant();
                }
                return FileVisitResult.CONTINUE;
            }

            @Override
            public FileVisitResult preVisitDirectory(Path dir, BasicFileAttributes attrs) {
                if (attrs.lastModifiedTime().toInstant().isAfter(newest[0])) {
                    newest[0] = attrs.lastModifiedTime().toInstant();
                }
                return FileVisitResult.CONTINUE;
            }
        });
        return newest[0];
    }

    private static long directorySize(Path root) throws IOException {
        AtomicLong bytes = new AtomicLong();
        Files.walkFileTree(root, new SimpleFileVisitor<Path>() {
            @Override
            public FileVisitResult visitFile(Path file, BasicFileAttributes attrs) {
                if (attrs.isRegularFile()) bytes.addAndGet(attrs.size());
                return FileVisitResult.CONTINUE;
            }
        });
        return bytes.get();
    }

    private static void deleteRecursively(Path root) throws IOException {
        Files.walkFileTree(root, new SimpleFileVisitor<Path>() {
            @Override
            public FileVisitResult visitFile(Path file, BasicFileAttributes attrs) throws IOException {
                Files.deleteIfExists(file);
                return FileVisitResult.CONTINUE;
            }

            @Override
            public FileVisitResult postVisitDirectory(Path dir, IOException error) throws IOException {
                if (error != null) throw error;
                Files.deleteIfExists(dir);
                return FileVisitResult.CONTINUE;
            }
        });
    }

    private static void removeParentIfEmpty(Path parent, Path retentionRoot) throws IOException {
        if (parent == null || parent.equals(retentionRoot) || !parent.startsWith(retentionRoot)) return;
        try (java.util.stream.Stream<Path> children = Files.list(parent)) {
            if (!children.findAny().isPresent()) Files.deleteIfExists(parent);
        }
    }

    static final class CleanupResult {
        private final boolean cleaned;
        private final int items;
        private final long bytes;

        private CleanupResult(boolean cleaned, int items, long bytes) {
            this.cleaned = cleaned;
            this.items = items;
            this.bytes = bytes;
        }

        static CleanupResult cleaned(long bytes) {
            return cleaned(1, bytes);
        }

        static CleanupResult cleaned(int items, long bytes) {
            return new CleanupResult(true, items, bytes);
        }

        static CleanupResult skipped() {
            return new CleanupResult(false, 0, 0L);
        }
    }
}
