package com.gaea.service.elevation.impl;

import com.gaea.cmo.pojo.Audit;
import com.gaea.cmo.util.AuditUtil;
import com.gaea.elevation.pojo.ElevationAsset;
import com.gaea.elevation.pojo.ElevationBounds;
import com.gaea.service.elevation.ElevationAssetService;
import com.gaea.user.pojo.LoginUser;
import com.gaea.util.DirectoryUtil;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.domain.*;
import org.springframework.data.mongodb.core.MongoTemplate;
import org.springframework.data.mongodb.core.query.Criteria;
import org.springframework.data.mongodb.core.query.Query;
import org.springframework.stereotype.Service;
import org.springframework.web.multipart.MultipartFile;

import java.io.IOException;
import java.io.InputStream;
import java.nio.file.*;
import java.security.MessageDigest;
import java.security.NoSuchAlgorithmException;
import java.util.ArrayList;
import java.util.Collections;
import java.util.LinkedHashSet;
import java.util.List;
import java.util.Set;
import java.util.UUID;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

@Service
public class ElevationAssetServiceImpl implements ElevationAssetService {
    private static final Pattern HGT_NAME = Pattern.compile("^([NS])(\\d{2})([EW])(\\d{3})\\.hgt$", Pattern.CASE_INSENSITIVE);

    @Autowired private MongoTemplate mongoTemplate;
    @Autowired private DirectoryUtil directoryUtil;

    @Override
    public ElevationAsset saveElevationAsset(MultipartFile file, String userId) throws IOException {
        LoginUser user = requireUser(userId);
        String fileName = safeName(file == null ? null : file.getOriginalFilename());
        Tile tile = parseTile(fileName);
        Path staging = staging();
        try {
            try (InputStream input = file.getInputStream()) {
                Files.copy(input, staging, StandardCopyOption.REPLACE_EXISTING);
            }
            int sampleCount = sampleCount(staging);
            String checksum = sha256(staging);
            Path target = assetPath(fileName);
            if (Files.exists(target) && !checksum.equals(sha256(target))) {
                throw new IllegalArgumentException("同名HGT文件已存在且内容不同: " + fileName);
            }
            Query duplicate = new Query(Criteria.where("checksum").is(checksum)
                    .and("latitude").is(tile.latitude).and("longitude").is(tile.longitude)
                    .and("sampleCount").is(sampleCount));
            ElevationAsset existing = mongoTemplate.findOne(duplicate, ElevationAsset.class);
            Files.createDirectories(target.getParent());
            if (!Files.exists(target)) {
                try { Files.move(staging, target, StandardCopyOption.ATOMIC_MOVE); }
                catch (AtomicMoveNotSupportedException e) { Files.move(staging, target); }
                catch (FileAlreadyExistsException ignored) { }
            }
            if (existing != null) {
                existing.setFileName(fileName);
                existing.setRelativePath(fileName);
                existing.setFilePath(target.toString());
                existing.setFileSize(Files.size(target));
                existing.setBindTenants(mergeTenantBindings(existing.getBindTenants(), user.getTenantId()));
                return mongoTemplate.save(existing);
            }

            ElevationBounds bounds = new ElevationBounds();
            bounds.setMinLatitude(tile.latitude);
            bounds.setMaxLatitude(tile.latitude + 1D);
            bounds.setMinLongitude(tile.longitude);
            bounds.setMaxLongitude(tile.longitude + 1D);
            ElevationAsset asset = new ElevationAsset()
                    .setAssetName(fileName.substring(0, fileName.length() - 4))
                    .setFileName(fileName).setRelativePath(fileName)
                    .setFilePath(target.toString())
                    .setChecksum(checksum).setFileSize(Files.size(target))
                    .setLatitude(tile.latitude).setLongitude(tile.longitude).setBounds(bounds)
                    .setSampleCount(sampleCount).setResolutionType(sampleCount == 3601 ? "SRTM1" : "SRTM3");
            asset.setAudit(AuditUtil.setCreateAudit(user, null));
            asset.setBindTenants(copyTenantIds(user.getTenantId()));
            return mongoTemplate.save(asset);
        } finally {
            Files.deleteIfExists(staging);
        }
    }

    @Override
    public ElevationAsset updateElevationAsset(ElevationAsset request, String userId) {
        if (request == null || request.getElevationSig() == null) return null;
        LoginUser user = requireUser(userId);
        ElevationAsset existing = mongoTemplate.findById(request.getElevationSig(), ElevationAsset.class);
        if (!isAccess(existing, userId)) return null;
        existing.setAssetName(request.getAssetName());
        existing.setDescription(request.getDescription());
        existing.setStatus(request.getStatus());
        if (request.getBindTenants() != null) {
            existing.setBindTenants(allowedTenantBindings(request.getBindTenants(), user.getTenantId()));
        }
        Audit audit = existing.getAudit();
        audit = AuditUtil.setUpdateAudit(user, audit);
        existing.setAudit(audit);
        return mongoTemplate.save(existing);
    }

    @Override
    public boolean deleteElevationAsset(String elevationSig, String userId) throws IOException {
        ElevationAsset asset = mongoTemplate.findById(elevationSig, ElevationAsset.class);
        if (!isAccess(asset, userId)) return false;
        mongoTemplate.remove(asset);
        try {
            if (!mongoTemplate.exists(new Query(Criteria.where("relativePath").is(asset.getRelativePath())), ElevationAsset.class)) {
                Path object = root().resolve(asset.getRelativePath()).normalize();
                if (object.getParent() != null && object.getParent().equals(root())) Files.deleteIfExists(object);
            }
        } catch (IOException | RuntimeException e) {
            try {
                mongoTemplate.save(asset);
            } catch (RuntimeException rollbackError) {
                e.addSuppressed(rollbackError);
            }
            throw e;
        }
        return true;
    }

    @Override public ElevationAsset getElevationAssetById(String elevationSig, String userId) {
        LoginUser user = requireUser(userId);
        ElevationAsset asset = mongoTemplate.findById(elevationSig, ElevationAsset.class);
        return isVisibleTo(asset, userId, user.getTenantId()) ? asset : null;
    }

    @Override
    public Page<ElevationAsset> selectAllElevationAsset(String pageNum, String pageSize, String assetName,
                                                         String createdById, String userId) {
        LoginUser user = requireUser(userId);
        Query query = new Query();
        if (assetName != null && !assetName.trim().isEmpty())
            query.addCriteria(Criteria.where("assetName").regex(Pattern.quote(assetName.trim()), "i"));
        if (createdById != null && !createdById.trim().isEmpty())
            query.addCriteria(Criteria.where("audit.createdById").is(createdById));
        List<String> tenantIds = copyTenantIds(user.getTenantId());
        Criteria accessCriteria = new Criteria().orOperator(Criteria.where("audit.createdById").is(userId));
        if (!tenantIds.isEmpty()) {
            accessCriteria = new Criteria().orOperator(
                    Criteria.where("audit.createdById").is(userId),
                    Criteria.where("bindTenants").in(tenantIds));
        }
        query.addCriteria(accessCriteria);
        long total = mongoTemplate.count(query, ElevationAsset.class);
        int requestedPage = parsePositiveInt(pageNum, "pageNum", Integer.MAX_VALUE);
        int requestedPageSize = parsePositiveInt(pageSize, "pageSize", 1000);
        Pageable pageable = PageRequest.of(requestedPage - 1, requestedPageSize);
        query.with(pageable);
        return new PageImpl<>(mongoTemplate.find(query, ElevationAsset.class), pageable, total);
    }

    @Override public boolean isAccess(ElevationAsset asset, String userId) {
        return asset != null && asset.getAudit() != null && userId != null
                && userId.equals(asset.getAudit().getCreatedById());
    }

    private LoginUser requireUser(String userId) {
        if (userId == null || userId.trim().isEmpty()) throw new IllegalArgumentException("用户信息不能为空");
        LoginUser user = mongoTemplate.findById(userId, LoginUser.class);
        if (user == null) throw new IllegalArgumentException("用户不存在或已失效");
        return user;
    }

    static boolean isVisibleTo(ElevationAsset asset, String userId, List<String> tenantIds) {
        if (asset == null) return false;
        if (asset.getAudit() != null && userId != null && userId.equals(asset.getAudit().getCreatedById())) return true;
        if (asset.getBindTenants() == null || tenantIds == null || tenantIds.isEmpty()) return false;
        Set<String> visibleTenants = new LinkedHashSet<>(tenantIds);
        for (String tenantId : asset.getBindTenants()) {
            if (visibleTenants.contains(tenantId)) return true;
        }
        return false;
    }

    static List<String> allowedTenantBindings(List<String> requested, List<String> userTenants) {
        if (requested == null || requested.isEmpty() || userTenants == null || userTenants.isEmpty()) {
            return Collections.emptyList();
        }
        Set<String> allowed = new LinkedHashSet<>(userTenants);
        List<String> result = new ArrayList<>();
        for (String tenantId : requested) {
            if (tenantId != null && allowed.contains(tenantId) && !result.contains(tenantId)) result.add(tenantId);
        }
        return result;
    }

    static int parsePositiveInt(String value, String fieldName, int maxValue) {
        final int parsed;
        try {
            parsed = Integer.parseInt(value);
        } catch (NumberFormatException e) {
            throw new IllegalArgumentException(fieldName + "必须为正整数");
        }
        if (parsed <= 0 || parsed > maxValue) {
            throw new IllegalArgumentException(fieldName + "必须在1到" + maxValue + "之间");
        }
        return parsed;
    }

    private static List<String> mergeTenantBindings(List<String> existing, List<String> added) {
        Set<String> merged = new LinkedHashSet<>();
        if (existing != null) merged.addAll(existing);
        if (added != null) merged.addAll(added);
        merged.remove(null);
        return new ArrayList<>(merged);
    }

    private static List<String> copyTenantIds(List<String> tenantIds) {
        return tenantIds == null ? new ArrayList<>() : new ArrayList<>(tenantIds);
    }

    private String safeName(String original) {
        String name = original == null ? "" : Paths.get(original).getFileName().toString();
        if (!HGT_NAME.matcher(name).matches()) throw new IllegalArgumentException("HGT文件名必须符合N31E118.hgt格式");
        return name;
    }
    private Tile parseTile(String name) {
        Matcher m = HGT_NAME.matcher(name); m.matches();
        int lat = Integer.parseInt(m.group(2)), lon = Integer.parseInt(m.group(4));
        if ("S".equalsIgnoreCase(m.group(1))) lat = -lat;
        if ("W".equalsIgnoreCase(m.group(3))) lon = -lon;
        return new Tile(lat, lon);
    }
    private int sampleCount(Path file) throws IOException {
        long size = Files.size(file);
        if (size == 1201L * 1201L * 2L) return 1201;
        if (size == 3601L * 3601L * 2L) return 3601;
        throw new IllegalArgumentException("HGT文件大小不符合1201或3601采样规格");
    }
    private Path root() throws IOException {
        Path path = Paths.get(directoryUtil.elevationRoot).toAbsolutePath().normalize();
        Files.createDirectories(path); return path;
    }
    private Path staging() throws IOException {
        Path path = root().resolve(".staging"); Files.createDirectories(path);
        return path.resolve("asset-" + UUID.randomUUID() + ".hgt");
    }
    private Path assetPath(String fileName) throws IOException {
        Path path = root().resolve(fileName).normalize();
        if (!path.getParent().equals(root())) throw new IllegalArgumentException("非法HGT文件路径");
        return path;
    }
    private String sha256(Path file) throws IOException {
        try {
            MessageDigest digest = MessageDigest.getInstance("SHA-256");
            try (InputStream input = Files.newInputStream(file)) {
                byte[] buffer = new byte[8192]; int length;
                while ((length = input.read(buffer)) > 0) digest.update(buffer, 0, length);
            }
            StringBuilder result = new StringBuilder();
            for (byte value : digest.digest()) result.append(String.format("%02x", value));
            return result.toString();
        } catch (NoSuchAlgorithmException e) { throw new IllegalStateException(e); }
    }
    private static class Tile {
        private final int latitude, longitude;
        private Tile(int latitude, int longitude) { this.latitude = latitude; this.longitude = longitude; }
    }
}
