package com.gaea.util;

import com.gaea.user.vo.VersionData;
import lombok.extern.slf4j.Slf4j;
import org.springframework.beans.factory.annotation.Value;
import org.springframework.context.annotation.Configuration;
import org.springframework.stereotype.Component;
import org.springframework.util.StringUtils;

import javax.annotation.PostConstruct;
import java.io.File;
import java.io.FileInputStream;
import java.io.IOException;
import java.util.Properties;
import java.util.concurrent.locks.ReentrantReadWriteLock;

/**
 * @Description: 版本工具类，负责从配置文件中获取版本信息
 * @Author: lrr
 * @Date: 2023 /5/25 13:24
 */
@Slf4j
@Component
public class VersionUtil {
    /**
     * 版本配置文件路径
     */
    @Value("${version.versionPath:version.properties}")
    private String versionPath;
    
    /**
     * 版本信息缓存
     */
    private volatile VersionData versionDataCache;
    
    /**
     * 读写锁，用于保护缓存
     */
    private final ReentrantReadWriteLock lock = new ReentrantReadWriteLock();
    
    /**
     * 初始化方法，在Spring容器启动时加载版本信息
     */
    @PostConstruct
    public void init() {
        log.info("初始化版本信息，配置文件路径: {}", versionPath);
        
        // 检查配置文件路径是否为空
        if (!StringUtils.hasText(versionPath)) {
            log.warn("版本配置文件路径为空，使用默认路径: version.properties");
            versionPath = "version.properties";
        }
        
        // 检查配置文件是否存在
        File versionFile = new File(versionPath);
        if (!versionFile.exists()) {
            log.warn("版本配置文件不存在: {}，尝试从类路径加载", versionPath);
            // 尝试从类路径加载
            try {
                versionPath = getClass().getClassLoader().getResource("version.properties").getPath();
                log.info("从类路径找到版本配置文件: {}", versionPath);
            } catch (Exception e) {
                log.error("无法从类路径加载版本配置文件", e);
                // 使用默认值
                versionDataCache = createDefaultVersionData();
                return;
            }
        }
        
        loadVersionData();
    }
    
    /**
     * 获取版本信息，优先从缓存中获取
     *
     * @return 版本相关数据
     */
    public VersionData getVersion() {
        // 尝试从缓存中读取
        lock.readLock().lock();
        try {
            if (versionDataCache != null) {
                log.debug("从缓存中获取版本信息: {}", versionDataCache);
                return versionDataCache;
            }
        } finally {
            lock.readLock().unlock();
        }
        
        // 缓存未命中，重新加载
        return loadVersionData();
    }
    
    /**
     * 加载版本信息并更新缓存
     *
     * @return 版本相关数据
     */
    private VersionData loadVersionData() {
        lock.writeLock().lock();
        try {
            log.info("从配置文件加载版本信息: {}", versionPath);
            Properties properties = new Properties();
            
            try (FileInputStream fileInputStream = new FileInputStream(versionPath)) {
                properties.load(fileInputStream);
            } catch (IOException e) {
                log.error("加载版本配置文件失败: {}", versionPath, e);
                return createDefaultVersionData();
            }
            
            String versionNo = properties.getProperty("version.no", "未知");
            String releaseDate = properties.getProperty("version.release-date", "未知");
            String yearSpan = properties.getProperty("version.copyright.year-span", "未知");
            String organization = properties.getProperty("version.copyright.organization", "未知");
            
            VersionData versionData = new VersionData(versionNo, releaseDate, yearSpan, organization);
            log.info("成功加载版本信息: {}", versionData);
            
            // 更新缓存
            versionDataCache = versionData;
            return versionData;
        } finally {
            lock.writeLock().unlock();
        }
    }
    
    /**
     * 创建默认版本信息
     *
     * @return 默认版本数据
     */
    private VersionData createDefaultVersionData() {
        log.warn("使用默认版本信息");
        return new VersionData("1.0.0", "未知", "2023-2025", "LAVIC");
    }
    
    /**
     * 刷新版本信息缓存
     */
    public void refreshVersionData() {
        log.info("手动刷新版本信息");
        loadVersionData();
    }

    /**
     * The entry point of application.
     *
     * @param args the input arguments
     */
    public static void main(String[] args) {
        VersionUtil version1 = new VersionUtil();
        VersionData version = version1.getVersion();
        System.out.println(version);
    }
}
