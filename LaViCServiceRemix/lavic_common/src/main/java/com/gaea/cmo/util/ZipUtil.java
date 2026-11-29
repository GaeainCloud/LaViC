package com.gaea.cmo.util;

import java.io.*;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.util.zip.ZipEntry;
import java.util.zip.ZipInputStream;
import java.util.zip.ZipOutputStream;

/**
 * The type Zip util.
 */
public class ZipUtil {


//    /**
//     * Zip file or folder.
//     *
//     * @param source      the source
//     * @param destination the destination
//     */
//    public static  void zipFileOrFolder(String source, String destination) {
//        File sourceFile = new File(source);
//        try (FileOutputStream fos = new FileOutputStream(destination);
//             ZipOutputStream zos = new ZipOutputStream(fos)) {
//
//            if (sourceFile.isDirectory()) {
//                addFolderToZip(sourceFile, sourceFile.getName(), zos);
//            } else {
//                addFileToZip(sourceFile, zos);
//            }
//
//        } catch (IOException e) {
//            e.printStackTrace();
//        }
//
//    }

//    /**
//     * 压缩文件或文件夹
//     * @param sourcePath 源文件/文件夹路径
//     * @param zipPath 压缩文件保存路径
//     */
//    public static void zipFileOrFolder(String sourcePath, String zipPath) {
//        Path source = Paths.get(sourcePath);
//        Path zipFile = Paths.get(zipPath);
//
//        try (ZipOutputStream zos = new ZipOutputStream(new FileOutputStream(zipFile.toFile()))) {
//            if (Files.isDirectory(source)) {
//                // 如果是目录，遍历所有文件和子目录
//                Files.walk(source)
//                        .filter(path -> !Files.isDirectory(path)) // 跳过目录项
//                        .forEach(path -> {
//                            try {
//                                // 获取相对路径作为 ZIP 入口名
//                                String entryName = source.relativize(path).toString();
//                                ZipEntry zipEntry = new ZipEntry(entryName);
//                                zos.putNextEntry(zipEntry);
//
//                                // 写入文件内容
//                                Files.copy(path, zos);
//                                zos.closeEntry();
//                            } catch (IOException e) {
//                                throw new RuntimeException("Failed to add file to zip: " + path, e);
//                            }
//                        });
//            } else {
//                // 如果是单个文件，直接添加
//                String fileName = source.getFileName().toString();
//                ZipEntry zipEntry = new ZipEntry(fileName);
//                zos.putNextEntry(zipEntry);
//                Files.copy(source, zos);
//                zos.closeEntry();
//            }
//        } catch (FileNotFoundException e) {
//            throw new RuntimeException(e);
//        } catch (IOException e) {
//            throw new RuntimeException(e);
//        }
//    }

    /**
     * 压缩文件或文件夹
     * @param sourcePath 源文件/文件夹路径
     * @param zipPath 压缩文件保存路径
//     * @param zipFileName 指定压缩文件名
     */
    public static void zipFileOrFolder(String sourcePath, String zipPath) {
        Path source = Paths.get(sourcePath);
        // 确保zipPath以文件分隔符结尾
        zipPath = zipPath.endsWith(File.separator) ? zipPath : zipPath + File.separator;
        // 组合完整的zip文件路径
        Path zipFile = Paths.get(zipPath);

        // 确保目标目录存在
        try (ZipOutputStream zos = new ZipOutputStream(new FileOutputStream(zipFile.toFile()))) {
            Files.createDirectories(zipFile.getParent());
            if (Files.isDirectory(source)) {
                // 如果是目录，遍历所有文件和子目录
                Files.walk(source)
                        .filter(path -> !Files.isDirectory(path)) // 跳过目录项
                        .forEach(path -> {
                            try {
                                // 获取相对路径作为 ZIP 入口名
                                String entryName = source.relativize(path).toString();
                                ZipEntry zipEntry = new ZipEntry(entryName);
                                zos.putNextEntry(zipEntry);

                                // 写入文件内容
                                Files.copy(path, zos);
                                zos.closeEntry();
                            } catch (IOException e) {
                                throw new RuntimeException("Failed to add file to zip: " + path, e);
                            }
                        });
            } else {
                // 如果是单个文件，直接添加
                String fileName = source.getFileName().toString();
                ZipEntry zipEntry = new ZipEntry(fileName);
                zos.putNextEntry(zipEntry);
                Files.copy(source, zos);
                zos.closeEntry();
            }
        } catch (FileNotFoundException e) {
            throw new RuntimeException(e);
        } catch (IOException e) {
            throw new RuntimeException(e);
        }
    }

    private static void addFileToZip(File file, ZipOutputStream zos) throws IOException {
        try (FileInputStream fis = new FileInputStream(file)) {
            ZipEntry zipEntry = new ZipEntry(file.getName());
            zos.putNextEntry(zipEntry);

            byte[] bytes = new byte[1024];
            int length;
            while ((length = fis.read(bytes)) >= 0) {
                zos.write(bytes, 0, length);
            }
        }
    }

    private static void addFolderToZip(File folder, String parentFolder, ZipOutputStream zos) throws IOException {
        for (File file : folder.listFiles()) {
            if (file.isDirectory()) {
                addFolderToZip(file, parentFolder + File.separator + file.getName(), zos);
            } else {
                FileInputStream fis = new FileInputStream(file);
                String entryName = parentFolder + File.separator + file.getName();
                ZipEntry zipEntry = new ZipEntry(entryName);
                zos.putNextEntry(zipEntry);

                byte[] bytes = new byte[1024];
                int length;
                while ((length = fis.read(bytes)) >= 0) {
                    zos.write(bytes, 0, length);
                }

                fis.close();
            }
        }
    }

    private static void addFileToZip(File file, String parentFolder, ZipOutputStream zos) throws IOException {
        try (FileInputStream fis = new FileInputStream(file)) {
            ZipEntry zipEntry = new ZipEntry(parentFolder + "/" + file.getName());
            zos.putNextEntry(zipEntry);

            byte[] bytes = new byte[1024];
            int length;
            while ((length = fis.read(bytes)) >= 0) {
                zos.write(bytes, 0, length);
            }
        }
    }

    /**
     * 解压文件
     * zipDirectory: 压缩指定目录的文件到一个 Zip 文件中。
     * unzipFile: 解压指定 Zip 文件到指定目录。
     *
     * @param zipFilePath   the zip file path
     * @param destDirectory the dest directory
     * @throws IOException the io exception
     */
    public static void unzipWithDirectories(String zipFilePath, String destDirectory) throws IOException {
        Path destPath = Paths.get(destDirectory).toAbsolutePath();
        try (ZipInputStream zis = new ZipInputStream(new FileInputStream(zipFilePath))) {
            ZipEntry zipEntry;
            while ((zipEntry = zis.getNextEntry()) != null) {
                String entryName = zipEntry.getName();
                // 替换Windows风格的路径分隔符为Unix风格
                String fixedEntryName = entryName.replace("\\", "/");
                Path entryPath = destPath.resolve(fixedEntryName).normalize();
                if (!entryPath.startsWith(destPath)) {
                    throw new IOException("ZIP entry escapes destination directory: " + entryName);
                }

                if (!zipEntry.isDirectory()) {
                    // 创建文件的父目录
                    Files.createDirectories(entryPath.getParent());
                    // 创建文件
                    try (BufferedOutputStream dest = new BufferedOutputStream(Files.newOutputStream(entryPath))) {
                        byte[] buffer = new byte[1024];
                        int length;
                        while ((length = zis.read(buffer)) > 0) {
                            dest.write(buffer, 0, length);
                        }
                    }
                } else {
                    // 创建目录
                    Files.createDirectories(entryPath);
                }
                zis.closeEntry();
            }
        }
    }
//    public static void unzipFile(String zipFile, String destDirectory) throws IOException {
//        try {
//            byte[] buffer = new byte[1024];
//            ZipInputStream zis = new ZipInputStream(new FileInputStream(zipFile));
//            ZipEntry zipEntry = zis.getNextEntry();
//            while (zipEntry != null) {
//                String fileName = zipEntry.getName();
//                File newFile = new File(destDirectory + File.separator + fileName);
//
//                // 创建父文件夹
//                new File(newFile.getParent()).mkdirs();
//
//                FileOutputStream fos = new FileOutputStream(newFile);
//                int length;
//                while ((length = zis.read(buffer)) > 0) {
//                    fos.write(buffer, 0, length);
//                }
//                fos.close();
//                zipEntry = zis.getNextEntry();
//            }
//            zis.closeEntry();
//            zis.close();
//            System.out.println("解压完成");
//        } catch (IOException e) {
//            e.printStackTrace();
//        }
//    }

    /**
     * The entry point of application.
     *
     * @param args the input arguments
     */
    public static void main(String[] args) {
        String source = "C:\\Users\\LRR\\Downloads\\20250402014140\\20250402014140"; // 源文件或目录的路径
        String destination = "C:\\Users\\LRR\\Downloads\\20250402014140\\20250402014140.zip"; // 目标ZIP文件的路径
        zipFileOrFolder(source, destination);
    }
}
