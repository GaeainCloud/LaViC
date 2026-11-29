/**
 * GPU性能监控工具
 * 实时监控Canvas和GPU状态，防止黑屏问题
 */

class GPUMonitor {
    constructor() {
        this.isMonitoring = false;
        this.monitorElement = null;
        this.stats = {
            gpuLoad: 0,
            canvasCount: 0,
            memoryUsage: 0,
            frameDrops: 0,
            performanceMode: 'balanced'
        };
        
        this.thresholds = {
            gpuLoadWarning: 70,
            gpuLoadCritical: 85,
            canvasCountWarning: 10,
            canvasCountCritical: 15
        };
        
        this.alertCallbacks = new Set();
    }
    
    // 开始监控
    startMonitoring(targetElement) {
        if (this.isMonitoring) return;
        
        this.isMonitoring = true;
        this.createMonitorUI(targetElement);
        this.startDataCollection();
        
        console.log('GPU性能监控已启动');
    }
    
    // 停止监控
    stopMonitoring() {
        if (!this.isMonitoring) return;
        
        this.isMonitoring = false;
        if (this.monitorElement && this.monitorElement.parentNode) {
            this.monitorElement.parentNode.removeChild(this.monitorElement);
        }
        
        if (this.monitorInterval) {
            clearInterval(this.monitorInterval);
        }
        
        console.log('GPU性能监控已停止');
    }
    
    // 创建监控UI
    createMonitorUI(targetElement) {
        this.monitorElement = document.createElement('div');
        this.monitorElement.id = 'gpu-monitor';
        this.monitorElement.style.cssText = `
            position: fixed;
            top: 10px;
            right: 10px;
            width: 250px;
            background: rgba(0, 0, 0, 0.8);
            color: white;
            padding: 10px;
            border-radius: 5px;
            font-family: 'Courier New', monospace;
            font-size: 12px;
            z-index: 10000;
            user-select: none;
            pointer-events: none;
        `;
        
        const parentElement = targetElement || document.body;
        parentElement.appendChild(this.monitorElement);
    }
    
    // 开始数据收集
    startDataCollection() {
        this.monitorInterval = setInterval(() => {
            this.collectStats();
            this.updateUI();
            this.checkAlerts();
        }, 1000); // 每秒更新
    }
    
    // 收集统计数据
    collectStats() {
        try {
            // 从全局标牌生成器获取统计信息
            if (window.globalLabelGenerator) {
                const generatorStats = window.globalLabelGenerator.getStats();
                this.stats = {
                    gpuLoad: generatorStats.gpuLoad || 0,
                    avgGpuLoad: generatorStats.avgGpuLoad || 0,
                    canvasCount: generatorStats.activeCanvases || 0,
                    totalCanvases: generatorStats.totalCanvases || 0,
                    frameDrops: generatorStats.frameDrops || 0,
                    performanceMode: generatorStats.performanceMode || 'balanced',
                    renderQueueSize: generatorStats.renderQueueSize || 0,
                    memoryUsage: this.estimateMemoryUsage(generatorStats)
                };
            }
            
            // 从Cesium获取标牌统计（如果可用）
            if (window.getLabelStats) {
                const labelStats = window.getLabelStats();
                if (labelStats.generatorStats) {
                    this.stats = { ...this.stats, ...labelStats.generatorStats };
                }
            }
            
        } catch (error) {
            console.warn('收集GPU统计数据失败:', error);
        }
    }
    
    // 估算内存使用量
    estimateMemoryUsage(stats) {
        // 简单估算：每个Canvas约占用 width × height × 4 字节
        const avgCanvasSize = 300 * 120 * 4; // 默认Canvas尺寸
        const canvasMemory = (stats.activeCanvases || 0) * avgCanvasSize;
        
        // 转换为MB
        return Math.round(canvasMemory / (1024 * 1024) * 100) / 100;
    }
    
    // 更新监控UI
    updateUI() {
        if (!this.monitorElement) return;
        
        const { gpuLoad, avgGpuLoad, canvasCount, totalCanvases, frameDrops, performanceMode, renderQueueSize, memoryUsage } = this.stats;
        
        // 根据GPU负载确定颜色
        const getLoadColor = (load) => {
            if (load > this.thresholds.gpuLoadCritical) return '#ff4444';
            if (load > this.thresholds.gpuLoadWarning) return '#ffaa00';
            return '#44ff44';
        };
        
        // 根据Canvas数量确定颜色
        const getCanvasColor = (count) => {
            if (count > this.thresholds.canvasCountCritical) return '#ff4444';
            if (count > this.thresholds.canvasCountWarning) return '#ffaa00';
            return '#44ff44';
        };
        
        this.monitorElement.innerHTML = `
            <div style="font-weight: bold; margin-bottom: 8px;">🖥️ GPU监控</div>
            <div>GPU负载: <span style="color: ${getLoadColor(gpuLoad)}">${gpuLoad.toFixed(1)}%</span></div>
            <div>平均负载: <span style="color: ${getLoadColor(avgGpuLoad)}">${avgGpuLoad.toFixed(1)}%</span></div>
            <div>性能模式: <span style="color: ${performanceMode === 'low' ? '#ff4444' : performanceMode === 'balanced' ? '#ffaa00' : '#44ff44'}">${performanceMode}</span></div>
            <div style="margin-top: 5px;">Canvas数量: <span style="color: ${getCanvasColor(canvasCount)}">${canvasCount}</span>/${totalCanvases}</div>
            <div>内存使用: <span style="color: ${memoryUsage > 10 ? '#ffaa00' : '#44ff44'}">${memoryUsage}MB</span></div>
            <div>渲染队列: <span style="color: ${renderQueueSize > 5 ? '#ffaa00' : '#44ff44'}">${renderQueueSize}</span></div>
            <div>丢帧数: <span style="color: ${frameDrops > 0 ? '#ffaa00' : '#44ff44'}">${frameDrops}</span></div>
            <div style="margin-top: 5px; font-size: 10px;">
                <div>⚠️ 警告阈值: GPU ${this.thresholds.gpuLoadWarning}%, Canvas ${this.thresholds.canvasCountWarning}</div>
                <div>🚨 危险阈值: GPU ${this.thresholds.gpuLoadCritical}%, Canvas ${this.thresholds.canvasCountCritical}</div>
            </div>
        `;
    }
    
    // 检查警告和错误
    checkAlerts() {
        const alerts = [];
        
        if (this.stats.gpuLoad > this.thresholds.gpuLoadCritical) {
            alerts.push({
                level: 'critical',
                message: `GPU负载过高: ${this.stats.gpuLoad.toFixed(1)}%`,
                action: '建议降低渲染质量或减少标牌数量'
            });
        } else if (this.stats.gpuLoad > this.thresholds.gpuLoadWarning) {
            alerts.push({
                level: 'warning',
                message: `GPU负载较高: ${this.stats.gpuLoad.toFixed(1)}%`,
                action: '建议监控性能模式切换'
            });
        }
        
        if (this.stats.canvasCount > this.thresholds.canvasCountCritical) {
            alerts.push({
                level: 'critical',
                message: `Canvas数量过多: ${this.stats.canvasCount}`,
                action: '可能导致内存泄漏，建议清理'
            });
        } else if (this.stats.canvasCount > this.thresholds.canvasCountWarning) {
            alerts.push({
                level: 'warning',
                message: `Canvas数量较多: ${this.stats.canvasCount}`,
                action: '建议监控内存使用'
            });
        }
        
        if (this.stats.frameDrops > 10) {
            alerts.push({
                level: 'warning',
                message: `丢帧过多: ${this.stats.frameDrops}`,
                action: '建议降低更新频率'
            });
        }
        
        // 触发警告回调
        alerts.forEach(alert => {
            this.triggerAlert(alert);
        });
    }
    
    // 触发警告
    triggerAlert(alert) {
        // 控制台输出
        const logMethod = alert.level === 'critical' ? console.error : console.warn;
        logMethod(`[GPU监控] ${alert.message} - ${alert.action}`);
        
        // 通知所有注册的回调
        this.alertCallbacks.forEach(callback => {
            try {
                callback(alert);
            } catch (error) {
                console.warn('警告回调执行失败:', error);
            }
        });
    }
    
    // 注册警告回调
    onAlert(callback) {
        this.alertCallbacks.add(callback);
    }
    
    // 移除警告回调
    offAlert(callback) {
        this.alertCallbacks.delete(callback);
    }
    
    // 手动触发强制清理
    forceCleanup() {
        try {
            if (window.globalLabelGenerator && window.globalLabelGenerator.forceCleanup) {
                const cleaned = window.globalLabelGenerator.forceCleanup();
                console.log(`手动清理完成，清理了 ${cleaned} 个资源`);
                return cleaned;
            }
        } catch (error) {
            console.error('手动清理失败:', error);
        }
        return 0;
    }
    
    // 获取性能报告
    getPerformanceReport() {
        return {
            timestamp: new Date().toISOString(),
            stats: { ...this.stats },
            thresholds: { ...this.thresholds },
            recommendations: this.getRecommendations()
        };
    }
    
    // 获取性能建议
    getRecommendations() {
        const recommendations = [];
        
        if (this.stats.gpuLoad > 80) {
            recommendations.push('降低标牌更新频率');
            recommendations.push('减少同时显示的标牌数量');
            recommendations.push('启用低质量渲染模式');
        }
        
        if (this.stats.canvasCount > 10) {
            recommendations.push('清理未使用的Canvas');
            recommendations.push('启用Canvas池化');
        }
        
        if (this.stats.frameDrops > 5) {
            recommendations.push('降低渲染帧率');
            recommendations.push('启用渲染节流');
        }
        
        if (this.stats.memoryUsage > 20) {
            recommendations.push('执行内存清理');
            recommendations.push('减少Canvas尺寸');
        }
        
        return recommendations;
    }
}

// 全局实例
window.gpuMonitor = new GPUMonitor();

export { GPUMonitor }; 