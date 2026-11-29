package com.gaea.service.agent.impl;

import com.fasterxml.jackson.core.type.TypeReference;
import com.fasterxml.jackson.databind.ObjectMapper;
import com.gaea.build.BuildAgent;
import com.gaea.build.Feature;
import com.gaea.cmo.pojo.Audit;
import com.gaea.cmo.util.AuditUtil;
import com.gaea.cmo.util.SnowflakeIdGenerator;
import com.gaea.service.agent.BuildService;
import com.gaea.user.pojo.LoginUser;
import com.gaea.util.DirectoryUtil;
import com.gaea.util.ExportUtil;
import com.gaea.util.VersionUtil;
import com.mongodb.client.result.DeleteResult;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.beans.factory.annotation.Value;
import org.springframework.data.domain.Page;
import org.springframework.data.domain.PageImpl;
import org.springframework.data.domain.PageRequest;
import org.springframework.data.domain.Pageable;
import org.springframework.data.mongodb.core.MongoTemplate;
import org.springframework.data.mongodb.core.query.Criteria;
import org.springframework.data.mongodb.core.query.Query;
import org.springframework.http.ResponseEntity;
import org.springframework.stereotype.Service;

import java.io.File;
import java.io.IOException;
import java.io.InputStream;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.time.LocalDateTime;
import java.time.format.DateTimeFormatter;
import java.util.ArrayList;
import java.util.List;
import java.util.Locale;
import java.util.Map;
import java.util.regex.Pattern;

/**
 * BuildServiceImpl
 * <p>
 *
 * @author LRR
 * @since 2026/1/29
 */
@Service
public class BuildServiceImpl implements BuildService {
    @Autowired
    private MongoTemplate mongoTemplate;
    @Autowired
    private ExportUtil exportUtil;
    @Autowired
    private DirectoryUtil directoryUtil;
    @Autowired
    private VersionUtil versionUtil;
    @Value("${build.geojson}")
    private String geojsonPath;

    ObjectMapper objectMapper = new ObjectMapper();


    /**
     * 添加建筑模型
     * @param build
     * @param userId
     * @return
     */
    @Override
    public BuildAgent saveBuild(BuildAgent build, String userId) {
        if (build == null) {
            return null;
        }
        com.gaea.build.Geometry sourceGeometry = build.getSourceGeometry();
        if (sourceGeometry == null) {
            return build;
        }

        class GeoJsonUtil {
            class Poly {
                List<List<Double>> outer;
                List<List<List<Double>>> holes;
                double[] bbox;
            }

            List<Poly> toPolygons(org.geojson.Geometry geometry) {
                List<Poly> polygons = new ArrayList<>();
                if (geometry instanceof org.geojson.Polygon) {
                    org.geojson.Polygon polygon = (org.geojson.Polygon) geometry;
                    appendGeoJsonPolygon(polygons, polygon.getCoordinates());
                    return polygons;
                }
                if (geometry instanceof org.geojson.MultiPolygon) {
                    org.geojson.MultiPolygon multiPolygon = (org.geojson.MultiPolygon) geometry;
                    if (multiPolygon.getCoordinates() == null) {
                        return polygons;
                    }
                    for (List<List<org.geojson.LngLatAlt>> polygon : multiPolygon.getCoordinates()) {
                        appendGeoJsonPolygon(polygons, polygon);
                    }
                    return polygons;
                }
                return polygons;
            }

            List<Poly> toPolygons(com.gaea.build.Geometry geometry) {
                List<Poly> polygons = new ArrayList<>();
                if (geometry == null || geometry.getCoordinates() == null) {
                    return polygons;
                }
                String geometryType = geometry.getType();
                Object coordinates = geometry.getCoordinates();
                if (coordinates instanceof List && ((List<?>) coordinates).isEmpty()) {
                    return polygons;
                }
                boolean multiPolygon = "MultiPolygon".equalsIgnoreCase(geometryType)
                        || ((geometryType == null || geometryType.isEmpty()) && isMultiPolygonCoordinates(coordinates));
                if (multiPolygon) {
                    appendBuildMultiPolygon(polygons, coordinates);
                } else if (geometryType == null || geometryType.isEmpty() || "Polygon".equalsIgnoreCase(geometryType)) {
                    appendBuildPolygon(polygons, coordinates);
                }
                return polygons;
            }

            private void appendGeoJsonPolygon(List<Poly> polygons, List<List<org.geojson.LngLatAlt>> rings) {
                if (rings == null || rings.isEmpty()) {
                    return;
                }
                List<List<Double>> outer = toRing(rings.get(0));
                if (outer == null || outer.size() < 3) {
                    return;
                }
                List<List<List<Double>>> holes = new ArrayList<>();
                for (int i = 1; i < rings.size(); i++) {
                    List<List<Double>> hole = toRing(rings.get(i));
                    if (hole != null && hole.size() >= 3) {
                        holes.add(hole);
                    }
                }
                Poly poly = new Poly();
                poly.outer = outer;
                poly.holes = holes;
                poly.bbox = computeBBox(outer);
                polygons.add(poly);
            }

            private void appendBuildPolygon(List<Poly> polygons, Object ringsObj) {
                List<List<List<Double>>> rings = castRings(ringsObj);
                if (rings == null || rings.isEmpty()) {
                    return;
                }
                List<List<Double>> outer = normalizeRing(rings.get(0));
                if (outer == null || outer.size() < 3) {
                    return;
                }
                List<List<List<Double>>> holes = new ArrayList<>();
                for (int i = 1; i < rings.size(); i++) {
                    List<List<Double>> hole = normalizeRing(rings.get(i));
                    if (hole != null && hole.size() >= 3) {
                        holes.add(hole);
                    }
                }
                Poly poly = new Poly();
                poly.outer = outer;
                poly.holes = holes;
                poly.bbox = computeBBox(outer);
                polygons.add(poly);
            }

            private void appendBuildMultiPolygon(List<Poly> polygons, Object polygonsObj) {
                if (!(polygonsObj instanceof List)) {
                    return;
                }
                for (Object polygonObj : (List<?>) polygonsObj) {
                    appendBuildPolygon(polygons, polygonObj);
                }
            }

            private double[] computeBBox(List<List<Double>> ring) {
                double minX = Double.POSITIVE_INFINITY;
                double minY = Double.POSITIVE_INFINITY;
                double maxX = Double.NEGATIVE_INFINITY;
                double maxY = Double.NEGATIVE_INFINITY;
                boolean hasPoint = false;
                for (List<Double> p : ring) {
                    if (p == null || p.size() < 2 || p.get(0) == null || p.get(1) == null) {
                        continue;
                    }
                    double x = p.get(0);
                    double y = p.get(1);
                    minX = Math.min(minX, x);
                    minY = Math.min(minY, y);
                    maxX = Math.max(maxX, x);
                    maxY = Math.max(maxY, y);
                    hasPoint = true;
                }
                if (!hasPoint) {
                    return null;
                }
                return new double[]{minX, minY, maxX, maxY};
            }

            private List<List<Double>> toRing(List<org.geojson.LngLatAlt> source) {
                if (source == null || source.isEmpty()) {
                    return null;
                }
                List<List<Double>> ring = new ArrayList<>(source.size());
                for (org.geojson.LngLatAlt point : source) {
                    if (point == null) {
                        continue;
                    }
                    List<Double> coords = new ArrayList<>(2);
                    coords.add(point.getLongitude());
                    coords.add(point.getLatitude());
                    ring.add(coords);
                }
                return ring;
            }

            private List<List<Double>> normalizeRing(List<List<Double>> source) {
                if (source == null || source.isEmpty()) {
                    return null;
                }
                List<List<Double>> ring = new ArrayList<>(source.size());
                for (List<Double> point : source) {
                    if (point == null || point.size() < 2 || point.get(0) == null || point.get(1) == null) {
                        continue;
                    }
                    List<Double> coords = new ArrayList<>(2);
                    coords.add(point.get(0));
                    coords.add(point.get(1));
                    ring.add(coords);
                }
                return ring;
            }

            @SuppressWarnings("unchecked")
            private List<List<List<Double>>> castRings(Object ringsObj) {
                if (!(ringsObj instanceof List)) {
                    return null;
                }
                return (List<List<List<Double>>>) ringsObj;
            }

            private boolean isMultiPolygonCoordinates(Object coordinates) {
                if (!(coordinates instanceof List)) {
                    return false;
                }
                List<?> level1 = (List<?>) coordinates;
                if (level1.isEmpty() || !(level1.get(0) instanceof List)) {
                    return false;
                }
                List<?> level2 = (List<?>) level1.get(0);
                if (level2.isEmpty() || !(level2.get(0) instanceof List)) {
                    return false;
                }
                List<?> level3 = (List<?>) level2.get(0);
                return !level3.isEmpty() && level3.get(0) instanceof List;
            }
        }

        class PolygonUtil {
            boolean pointInRing(double x, double y, List<List<Double>> ring) {
                boolean inside = false;
                int n = ring.size();
                for (int i = 0, j = n - 1; i < n; j = i++) {
                    List<Double> pi = ring.get(i);
                    List<Double> pj = ring.get(j);
                    if (pi == null || pj == null || pi.size() < 2 || pj.size() < 2) {
                        continue;
                    }
                    Double xi = pi.get(0);
                    Double yi = pi.get(1);
                    Double xj = pj.get(0);
                    Double yj = pj.get(1);
                    if (xi == null || yi == null || xj == null || yj == null) {
                        continue;
                    }
                    boolean intersect = ((yi > y) != (yj > y))
                            && (x < (xj - xi) * (y - yi) / (yj - yi + 0.0) + xi);
                    if (intersect) {
                        inside = !inside;
                    }
                }
                return inside;
            }

            boolean pointInPolygon(double x, double y, List<List<Double>> outer, List<List<List<Double>>> holes) {
                if (outer == null || outer.size() < 3) {
                    return false;
                }
                if (!pointInRing(x, y, outer)) {
                    return false;
                }
                if (holes != null) {
                    for (List<List<Double>> hole : holes) {
                        if (hole != null && hole.size() >= 3 && pointInRing(x, y, hole)) {
                            return false;
                        }
                    }
                }
                return true;
            }

            boolean edgesIntersect(List<List<Double>> ringA, List<List<Double>> ringB) {
                int aEnd = ringEndIndex(ringA);
                int bEnd = ringEndIndex(ringB);
                if (aEnd < 2 || bEnd < 2) {
                    return false;
                }
                for (int i = 0; i < aEnd; i++) {
                    double[] a1 = pointAt(ringA, i);
                    double[] a2 = pointAt(ringA, (i + 1) % aEnd);
                    if (a1 == null || a2 == null) {
                        continue;
                    }
                    for (int j = 0; j < bEnd; j++) {
                        double[] b1 = pointAt(ringB, j);
                        double[] b2 = pointAt(ringB, (j + 1) % bEnd);
                        if (b1 == null || b2 == null) {
                            continue;
                        }
                        if (segmentsIntersect(a1[0], a1[1], a2[0], a2[1], b1[0], b1[1], b2[0], b2[1])) {
                            return true;
                        }
                    }
                }
                return false;
            }

            private int ringEndIndex(List<List<Double>> ring) {
                if (ring == null || ring.size() < 2) {
                    return 0;
                }
                int size = ring.size();
                List<Double> first = ring.get(0);
                List<Double> last = ring.get(size - 1);
                if (first != null && last != null && first.size() >= 2 && last.size() >= 2
                        && first.get(0).equals(last.get(0))
                        && first.get(1).equals(last.get(1))) {
                    return size - 1;
                }
                return size;
            }

            private double[] pointAt(List<List<Double>> ring, int idx) {
                if (ring == null || idx < 0 || idx >= ring.size()) {
                    return null;
                }
                List<Double> p = ring.get(idx);
                if (p == null || p.size() < 2 || p.get(0) == null || p.get(1) == null) {
                    return null;
                }
                return new double[]{p.get(0), p.get(1)};
            }

            private boolean segmentsIntersect(double ax, double ay, double bx, double by,
                                              double cx, double cy, double dx, double dy) {
                double d1 = direction(cx, cy, dx, dy, ax, ay);
                double d2 = direction(cx, cy, dx, dy, bx, by);
                double d3 = direction(ax, ay, bx, by, cx, cy);
                double d4 = direction(ax, ay, bx, by, dx, dy);
                if (((d1 > 0 && d2 < 0) || (d1 < 0 && d2 > 0)) && ((d3 > 0 && d4 < 0) || (d3 < 0 && d4 > 0))) {
                    return true;
                }
                return d1 == 0 && onSegment(cx, cy, dx, dy, ax, ay)
                        || d2 == 0 && onSegment(cx, cy, dx, dy, bx, by)
                        || d3 == 0 && onSegment(ax, ay, bx, by, cx, cy)
                        || d4 == 0 && onSegment(ax, ay, bx, by, dx, dy);
            }

            private double direction(double ax, double ay, double bx, double by, double cx, double cy) {
                return (cx - ax) * (by - ay) - (cy - ay) * (bx - ax);
            }

            private boolean onSegment(double ax, double ay, double bx, double by, double px, double py) {
                return Math.min(ax, bx) <= px && px <= Math.max(ax, bx)
                        && Math.min(ay, by) <= py && py <= Math.max(ay, by);
            }
        }

        GeoJsonUtil geoJsonUtil = new GeoJsonUtil();
        PolygonUtil polygonUtil = new PolygonUtil();

        List<GeoJsonUtil.Poly> rangePolygons = geoJsonUtil.toPolygons(sourceGeometry);
        if (rangePolygons == null || rangePolygons.isEmpty()) {
            return build;
        }

        List<Feature> matched = new ArrayList<>();
        InputStream inputStream = null;
        try {
            if (geojsonPath != null && !geojsonPath.isEmpty()) {
                File geoFile = new File(geojsonPath);
                if (geoFile.exists()) {
                    inputStream = new java.io.FileInputStream(geoFile);
                }
            }
            if (inputStream == null) {
                inputStream = getClass().getClassLoader().getResourceAsStream(geojsonPath);
            }
            if (inputStream == null) {
                build.setFeatures(matched);
                return build;
            }
            Map<String, Object> geoJson = objectMapper.readValue(inputStream, new TypeReference<Map<String, Object>>() {
            });
            Object featuresObj = geoJson.get("features");
            if (!(featuresObj instanceof List)) {
                build.setFeatures(matched);
                return build;
            }

            List<?> featureList = (List<?>) featuresObj;
            for (Object featureObj : featureList) {
                Feature feature = objectMapper.convertValue(featureObj, Feature.class);
                if (feature == null || feature.getGeometry() == null) {
                    continue;
                }
                List<GeoJsonUtil.Poly> geoPolygons = geoJsonUtil.toPolygons(feature.getGeometry());
                if (geoPolygons == null || geoPolygons.isEmpty()) {
                    continue;
                }

                boolean matchedFeature = false;
                for (GeoJsonUtil.Poly geoPoly : geoPolygons) {
                    if (geoPoly == null || geoPoly.outer == null || geoPoly.bbox == null) {
                        continue;
                    }
                    for (GeoJsonUtil.Poly rangePoly : rangePolygons) {
                        if (rangePoly == null || rangePoly.outer == null || rangePoly.bbox == null) {
                            continue;
                        }
                        if (!(rangePoly.bbox[0] <= geoPoly.bbox[2] && rangePoly.bbox[2] >= geoPoly.bbox[0]
                                && rangePoly.bbox[1] <= geoPoly.bbox[3] && rangePoly.bbox[3] >= geoPoly.bbox[1])) {
                            continue;
                        }

                        boolean hit = false;
                        for (List<Double> p : geoPoly.outer) {
                            if (p == null || p.size() < 2 || p.get(0) == null || p.get(1) == null) {
                                continue;
                            }
                            if (polygonUtil.pointInPolygon(p.get(0), p.get(1), rangePoly.outer, rangePoly.holes)) {
                                hit = true;
                                break;
                            }
                        }
                        if (!hit) {
                            for (List<Double> p : rangePoly.outer) {
                                if (p == null || p.size() < 2 || p.get(0) == null || p.get(1) == null) {
                                    continue;
                                }
                                if (polygonUtil.pointInPolygon(p.get(0), p.get(1), geoPoly.outer, geoPoly.holes)) {
                                    hit = true;
                                    break;
                                }
                            }
                        }
                        if (!hit && polygonUtil.edgesIntersect(rangePoly.outer, geoPoly.outer)) {
                            hit = true;
                        }

                        if (hit) {
                            matchedFeature = true;
                            break;
                        }
                    }
                    if (matchedFeature) {
                        break;
                    }
                }

                if (matchedFeature) {
                    matched.add(feature);
                }
            }
            LoginUser user = getLoginUser(userId);
            Audit audit = AuditUtil.setCreateAudit(user, build.getAudit());
            build.setAudit(audit);
        } catch (IOException e) {
            matched = new ArrayList<>();
            e.printStackTrace();
        }

        build.setFeatures(matched);
        build = mongoTemplate.save(build);
        return build;
    }

    /**
     * 修改建筑模型
     * @param build
     * @param userId
     * @return
     */
    @Override
    public BuildAgent updateBuild(BuildAgent build, String userId) {
        if (build == null || build.getBuildAgentKey() == null || build.getBuildAgentKey().isEmpty()) {
            return null;
        }

        LoginUser user = getLoginUser(userId);
        Audit audit = AuditUtil.setUpdateAudit(user, build.getAudit());
        build.setAudit(audit);
        return mongoTemplate.save(build);
    }


    /**
     * 删除建筑模型
     * @param id
     * @param userId
     * @return
     */
    @Override
    public boolean deleteBuild(String id, String userId) {
        BuildAgent build = mongoTemplate.findById(id, BuildAgent.class);
        if (build == null || !isAccess(build, userId)) {
            return false;
        }
        Query query = new Query(Criteria.where("_id").is(id));
        DeleteResult result = mongoTemplate.remove(query, BuildAgent.class);
        return result.getDeletedCount() > 0;
    }


    /**
     * 获取建筑模型
     * @param id
     * @param
     * @return
     */
    @Override
    public BuildAgent getBuildById(String id) {
        BuildAgent build = mongoTemplate.findById(id, BuildAgent.class);
        return build;
    }


    /**
     * 查询建筑模型
     * @param pageNum
     * @param pageSize
     * @param modelName
     * @param createdById
     * @return
     */
    @Override
    public Page<BuildAgent> selectAllBuild(String pageNum, String pageSize, String modelName, String createdById) {
        Pageable pageable = PageRequest.of(Integer.valueOf(pageNum) - 1, Integer.valueOf(pageSize));
        Query query = new Query();
        if(createdById!=null && !createdById.isEmpty()){
            query.addCriteria(Criteria.where("audit.createdById").is(createdById));
        }
        if (modelName != null && !modelName.isEmpty()) {
            query.addCriteria(Criteria.where("name").regex(Pattern.quote(modelName)));
        }
        query.with(pageable);
        List<BuildAgent> builds = mongoTemplate.find(query, BuildAgent.class);
        long total = mongoTemplate.count(Query.of(query).limit(-1).skip(-1), BuildAgent.class);
        return new PageImpl<>(builds, pageable, total);
    }


    /**
     * 导出建筑模型
     * @param buildIds
     * @param userId
     * @return
     */
    @Override
    public ResponseEntity exportBuild(List<String> buildIds, String userId) {
        List<BuildAgent> builds = new ArrayList<>();
        for (String id : buildIds) {
            BuildAgent build = mongoTemplate.findById(id, BuildAgent.class);
            if (build != null && isAccess(build, userId)) {
                builds.add(build);
            }
        }

        DateTimeFormatter formatter = DateTimeFormatter.ofPattern("yyyy年MM月dd日HH时mm", Locale.CHINA);
        String date = LocalDateTime.now().format(formatter);
        String versionNo = versionUtil.getVersion().getVersionNo();
        String exportName = "环境模型合集" + "-" + versionNo + "-" + date;

        Path exportRoot = Paths.get(directoryUtil.agentDir).resolve("build");
        Path exportDir = exportRoot.resolve(exportName);
        if (!exportDir.toFile().exists()) {
            exportDir.toFile().mkdirs();
        }

        try {
            exportUtil.convertBuildListToFile(exportDir.toString(), builds, "build");
            exportUtil.zipFile(exportRoot.toString(), exportName);
            return exportUtil.export(exportRoot.toString(), exportName + ".zip");
        } finally {
            exportUtil.deleteFolder(exportDir.toFile());
            File zipFile = new File(exportRoot.toString(), exportName + ".zip");
            if (zipFile.exists()) {
                zipFile.delete();
            }
        }
    }


    /**
     * 导入建筑模型
     * @param userId
     * @return
     * @throws IOException
     */
    @Override
    public List<BuildAgent> importBuild(String unzipUrl, String userId) throws IOException {
        if (unzipUrl == null || unzipUrl.isEmpty()) {
            return new ArrayList<>();
        }
        File directory = new File(unzipUrl);
        if (!directory.exists()) {
            return new ArrayList<>();
        }

        class JsonFinder {
            File find(File root) {
                if (root == null || !root.exists()) {
                    return null;
                }
                if (root.isFile()) {
                    String name = root.getName().toLowerCase(Locale.ROOT);
                    return (name.endsWith(".json") || name.endsWith(".geojson")) ? root : null;
                }
                File[] files = root.listFiles();
                if (files == null) {
                    return null;
                }
                for (File f : files) {
                    if (f.isFile() && f.getName().equalsIgnoreCase("build.json")) {
                        return f;
                    }
                }
                for (File f : files) {
                    if (f.isDirectory()) {
                        File found = find(f);
                        if (found != null) {
                            return found;
                        }
                    }
                }
                for (File f : files) {
                    if (f.isFile()) {
                        String name = f.getName().toLowerCase(Locale.ROOT);
                        if (name.endsWith(".json") || name.endsWith(".geojson")) {
                            return f;
                        }
                    }
                }
                return null;
            }
        }

        File jsonFile = new JsonFinder().find(directory);
        if (jsonFile == null || !jsonFile.exists()) {
            return new ArrayList<>();
        }

        byte[] data = java.nio.file.Files.readAllBytes(jsonFile.toPath());
        List<BuildAgent> builds;
        try {
            builds = objectMapper.readValue(data, new TypeReference<List<BuildAgent>>() {
            });
        } catch (Exception e) {
            BuildAgent build = objectMapper.readValue(data, BuildAgent.class);
            builds = new ArrayList<>();
            builds.add(build);
        }
        for (BuildAgent build : builds) {
            if (build == null) {
                continue;
            }
            build.setBuildAgentKey("BuildAgent_" + SnowflakeIdGenerator.getInstance().nextId());
        }
        mongoTemplate.insertAll(builds);
        return builds;
    }



    @Override
    public boolean isAccess(BuildAgent build, String userId) {
        if (build == null || build.getAudit() == null || userId == null) {
            return false;
        }
        return userId.equals(build.getAudit().getCreatedById());
    }

    private LoginUser getLoginUser(String userId) {
        LoginUser user = mongoTemplate.findById(userId, LoginUser.class);
        assert user != null;
        return user;
    }


}








