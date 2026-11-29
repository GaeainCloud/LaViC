package com.gaea.rlconfig;

import com.gaea.rlconfig.pojo.ProtoField;
import com.google.gson.Gson;
import com.google.protobuf.DescriptorProtos.FileDescriptorProto;
import com.google.protobuf.DescriptorProtos.FileDescriptorSet;
import com.google.protobuf.Descriptors.*;
import java.io.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import java.util.*;
import java.util.stream.Collectors;

/**
 * 解析指定目录下全部 proto → 只取第一层字段 → 去重 → 输出 json 文件
 * 依赖：protoc 在 PATH + protobuf-java + gson
 */
public class ProtoFieldExtractor {

    /** 入口：proto 文件路径 -> 只含本文件顶层字段（不展开嵌套） */
    public static List<ProtoField> extract(String protoPath) throws Exception {
        Path start = Paths.get(protoPath);
        if (!Files.exists(start)) throw new FileNotFoundException(protoPath);

        /* 1. 收集同目录树下全部 .proto */
        Path root = start.toAbsolutePath().getParent();
        List<String> allProto = Files.walk(root)
                .filter(p -> p.toString().endsWith(".proto"))
                .map(p -> p.toAbsolutePath().toString())
                .collect(Collectors.toList());

        /* 2. 一次性生成包含所有依赖的 FileDescriptorSet */
        File descSet = File.createTempFile("desc", ".pb");
        List<String> cmd = new ArrayList<>();
        cmd.add("protoc");
        cmd.add("-I" + root.toAbsolutePath());
        cmd.add("--descriptor_set_out=" + descSet.getAbsolutePath());
        cmd.addAll(allProto);

        Process p = new ProcessBuilder(cmd).redirectErrorStream(true).start();
        p.waitFor();
        if (p.exitValue() != 0) {
            try (BufferedReader br = new BufferedReader(new InputStreamReader(p.getInputStream()))) {
                br.lines().forEach(System.out::println);
            }
            throw new RuntimeException("protoc 失败，请确认已安装 protoc 且语法正确");
        }

        FileDescriptorSet set = FileDescriptorSet.parseFrom(Files.readAllBytes(descSet.toPath()));
        descSet.delete();

        /* 3. 按依赖顺序拓扑排序 + buildFrom */
        Map<String, FileDescriptorProto> nameToProto = new HashMap<>();
        for (FileDescriptorProto fdp : set.getFileList()) {
            nameToProto.put(fdp.getName(), fdp);
        }
        List<FileDescriptorProto> ordered = new ArrayList<>();
        Set<String> visited = new HashSet<>();
        for (FileDescriptorProto fdp : set.getFileList()) {
            topo(fdp, nameToProto, visited, ordered);
        }

        Map<String, com.google.protobuf.Descriptors.FileDescriptor> pool = new HashMap<>();
        for (FileDescriptorProto fdp : ordered) {
            com.google.protobuf.Descriptors.FileDescriptor[] deps =
                    fdp.getDependencyList().stream()
                            .map(pool::get)
                            .toArray(com.google.protobuf.Descriptors.FileDescriptor[]::new);
            com.google.protobuf.Descriptors.FileDescriptor built =
                    com.google.protobuf.Descriptors.FileDescriptor.buildFrom(fdp, deps);
            pool.put(fdp.getName(), built);
        }

        /* 4. 只扫“入口文件”的顶层消息，不展开嵌套 */
        List<ProtoField> result = new ArrayList<>();
        String fileName = start.getFileName().toString();
        com.google.protobuf.Descriptors.FileDescriptor fd =
                pool.values().stream()
                        .filter(it -> it.getName().equals(fileName))
                        .findFirst()
                        .orElseThrow(() -> new RuntimeException("未找到入口文件描述符"));
        for (com.google.protobuf.Descriptors.Descriptor msgType : fd.getMessageTypes()) {
            for (FieldDescriptor field : msgType.getFields()) {
                ProtoField pf = new ProtoField();
                pf.setProto(fileName);
                pf.setField(field.getName());
                pf.setFieldType(field.getType().name());
                pf.setFieldI18n("");
                pf.setDesc("");
                result.add(pf);
            }
        }
        return result;
    }

    /** 简单拓扑排序（DFS） */
    private static void topo(FileDescriptorProto cur,
                             Map<String, FileDescriptorProto> map,
                             Set<String> visited,
                             List<FileDescriptorProto> out) {
        if (visited.contains(cur.getName())) return;
        visited.add(cur.getName());
        for (String dep : cur.getDependencyList()) {
            topo(map.get(dep), map, visited, out);
        }
        out.add(cur);
    }

    /* ------------------ main：一次性解析全部 + 写文件 ------------------ */
    public static void main(String[] args) throws Exception {
        Path base        = Paths.get("D:/java/01.software/06.idea/workspace/lavic_service_V2.0/lavic_core/src/main/resources/proto");
        Path outFile     = base.resolve("proto.json");

        List<ProtoField> all = new ArrayList<>();
        // 遍历目录下所有 proto
        Files.walk(base)
                .filter(p -> p.toString().endsWith(".proto"))
                .forEach(p -> {
                    try { all.addAll(extract(p.toString())); }
                    catch (Exception e) { throw new RuntimeException(e); }
                });

        // 去重（按 proto + 字段名）
        List<ProtoField> distinct = all.stream()
                .collect(Collectors.collectingAndThen(
                        Collectors.toCollection(() -> new TreeSet<>(
                                Comparator.comparing(ProtoField::getProto)
                                        .thenComparing(ProtoField::getField))),
                        ArrayList::new));

        Files.write(outFile, new Gson().toJson(distinct).getBytes(StandardCharsets.UTF_8),
                StandardOpenOption.CREATE, StandardOpenOption.TRUNCATE_EXISTING);

        System.out.println("已写入 " + outFile.toAbsolutePath() + "  共 " + distinct.size() + " 条");
    }
}