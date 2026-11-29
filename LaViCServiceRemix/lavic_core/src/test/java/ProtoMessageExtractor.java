package com.gaea.rlconfig;

import com.gaea.rlconfig.pojo.ProtoField;
import com.google.gson.Gson;
import com.google.protobuf.DescriptorProtos.FileDescriptorProto;
import com.google.protobuf.DescriptorProtos.FileDescriptorSet;
import com.google.protobuf.Descriptors.Descriptor;
import java.io.BufferedReader;
import java.io.File;
import java.io.FileNotFoundException;
import java.io.InputStreamReader;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.nio.file.StandardOpenOption;
import java.util.ArrayList;
import java.util.Comparator;
import java.util.HashMap;
import java.util.HashSet;
import java.util.List;
import java.util.Map;
import java.util.Set;
import java.util.TreeSet;
import java.util.stream.Collectors;

/**
 * Extract message definitions from a target proto file.
 * Requires protoc in PATH and protobuf-java on classpath.
 */
public class ProtoMessageExtractor {

    /** proto file path -> message full names (top-level + nested) */
    public static List<ProtoField> extract(String protoPath) throws Exception {
        Path start = Paths.get(protoPath);
        if (!Files.exists(start)) throw new FileNotFoundException(protoPath);

        Path root = start.toAbsolutePath().getParent();
        List<String> allProto = Files.walk(root)
                .filter(p -> p.toString().endsWith(".proto"))
                .map(p -> p.toAbsolutePath().toString())
                .collect(Collectors.toList());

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
            throw new RuntimeException("protoc failed, check installation and proto syntax.");
        }

        FileDescriptorSet set = FileDescriptorSet.parseFrom(Files.readAllBytes(descSet.toPath()));
        descSet.delete();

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

        List<ProtoField> result = new ArrayList<>();
        String fileName = start.getFileName().toString();
        com.google.protobuf.Descriptors.FileDescriptor fd =
                pool.values().stream()
                        .filter(it -> it.getName().equals(fileName))
                        .findFirst()
                        .orElseThrow(() -> new RuntimeException("target proto file descriptor not found."));
        for (Descriptor msgType : fd.getMessageTypes()) {
            collectMessages(msgType, fileName, result);
        }
        return result;
    }

    private static void collectMessages(Descriptor msgType, String fileName, List<ProtoField> out) {
        ProtoField pf = new ProtoField();
        pf.setProto(fileName);
        pf.setMessage(msgType.getFullName());
        pf.setField("");
        pf.setFieldI18n("");
        pf.setFieldType("");
        pf.setDesc("");
        out.add(pf);
        for (Descriptor nested : msgType.getNestedTypes()) {
            collectMessages(nested, fileName, out);
        }
    }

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

    public static void main(String[] args) throws Exception {
        Path base = Paths.get("D:/java/01.software/06.idea/workspace/lavic_service_V2.0/lavic_core/src/main/resources/proto");
        Path outFile = base.resolve("proto-messages.json");

        List<ProtoField> all = new ArrayList<>();
        Files.walk(base)
                .filter(p -> p.toString().endsWith(".proto"))
                .forEach(p -> {
                    try { all.addAll(extract(p.toString())); }
                    catch (Exception e) { throw new RuntimeException(e); }
                });

        List<ProtoField> distinct = all.stream()
                .collect(Collectors.collectingAndThen(
                        Collectors.toCollection(() -> new TreeSet<>(
                                Comparator.comparing(ProtoField::getProto)
                                        .thenComparing(ProtoField::getMessage))),
                        ArrayList::new));
        Files.write(outFile, new Gson().toJson(distinct).getBytes(StandardCharsets.UTF_8),
                StandardOpenOption.CREATE, StandardOpenOption.TRUNCATE_EXISTING);

        System.out.println("wrote " + outFile.toAbsolutePath() + " count=" + distinct.size());
    }
}
