export class DynamicLabelGenerator {
    constructor () {
        const readPositiveEnvNumber = (name, fallback, minValue = 1) => {
            const raw = import.meta.env?.[name];
            const parsed = Number(raw);
            return Number.isFinite(parsed) && parsed >= minValue ? parsed : fallback;
        };

        // 初始化状态跟踪
        this.initializationTime = Date.now();
        this.isReady = false;
        
        // GPU资源管理 - 核心优化
        this.performanceMode = 'balanced'; // 'low' | 'balanced' | 'high'
        this.maxCanvases = 15; // 严格限制Canvas数量
        this.maxCanvasSize = { width: 500, height: 300 }; // 恢复较大尺寸以显示完整数据
        
        // Canvas池管理（按尺寸分类）
        this.canvasPool = new Map(); // 按尺寸分类的Canvas池
        this.activeCanvases = new Set(); // 活跃Canvas集合
        this.canvasCounter = 0;
        
        // GPU负载监控
        this.gpuLoad = 0;
        this.gpuLoadHistory = [];
        this.maxGpuLoad = 80; // GPU负载阈值
        this.lastFrameTime = performance.now();
        
        // 渲染节流控制
        this.renderQueue = new Map();
        this.isRendering = false;
        this.maxFPS = readPositiveEnvNumber('VITE_LAVIC_LABEL_RENDER_FPS', 45); // 限制渲染帧率
        this.frameProcessingLimit = Math.max(
            1,
            Math.floor(readPositiveEnvNumber('VITE_LAVIC_LABEL_RENDER_LIMIT', 4))
        ); // 每帧最多处理Canvas数量
        
        // 默认画布尺寸（恢复较大尺寸）
        this.defaultWidth = 450;
        this.defaultHeight = 180;
        
        // 脏矩形系统
        this.dirtyRegions = new Map();
        this.canvasConfigs = new Map();
        this.regionMap = new Map();
        
        // 性能统计
        this.stats = {
            totalCanvases: 0,
            peakGpuLoad: 0,
            frameDrops: 0,
            qualityDegradations: 0,
            memoryUsage: 0
        };
        
        this.initGPUMonitoring();
        this.startRenderingEngine();
        
        console.log('DynamicLabelGenerator GPU优化版本已启动 - 性能模式:', this.performanceMode);
        
        // 延迟标记准备状态，确保系统完全初始化
        setTimeout(() => {
            this.isReady = true;
            console.log('DynamicLabelGenerator已准备就绪');
        }, 200);
    }

    // 初始化GPU监控系统
    initGPUMonitoring () {
        // 启动GPU负载监控
        const monitorGPU = () => {
            const currentTime = performance.now();
            const frameTime = currentTime - this.lastFrameTime;
            this.lastFrameTime = currentTime;
            
            // 计算GPU负载（基于帧时间）
            const targetFrameTime = 1000 / 60; // 60 FPS
            this.gpuLoad = Math.min((frameTime / targetFrameTime) * 100, 100);
            
            this.gpuLoadHistory.push(this.gpuLoad);
            if (this.gpuLoadHistory.length > 10) {
                this.gpuLoadHistory.shift();
            }
            
            // 记录峰值
            this.stats.peakGpuLoad = Math.max(this.stats.peakGpuLoad, this.gpuLoad);
            
            // 动态调整性能模式
            this.adjustPerformanceMode();
            
            requestAnimationFrame(monitorGPU);
        };
        
        requestAnimationFrame(monitorGPU);
    }
    
    // 动态调整性能模式
    adjustPerformanceMode () {
        const avgLoad = this.gpuLoadHistory.reduce((a, b) => a + b, 0) / this.gpuLoadHistory.length;
        const oldMode = this.performanceMode;
        
        if (avgLoad > 80) {
            this.performanceMode = 'low';
            if (oldMode !== 'low') {
                this.stats.qualityDegradations++;
                console.warn('GPU负载过高，切换到低性能模式');
            }
        } else if (avgLoad > 50) {
            this.performanceMode = 'balanced';
        } else if (avgLoad < 30) {
            this.performanceMode = 'high';
        }
    }
    
    // 启动渲染引擎
    startRenderingEngine () {
        const processRenderQueue = () => {
            if (this.renderQueue.size > 0 && !this.isRendering) {
                this.isRendering = true;
                this.processQueuedRenders();
                this.isRendering = false;
            }
            
            setTimeout(processRenderQueue, 1000 / this.maxFPS);
        };
        
        processRenderQueue();
    }
    
    // 处理队列中的渲染任务
    processQueuedRenders () {
        let _processed = 0;
        const maxProcess = Math.min(this.frameProcessingLimit, this.renderQueue.size);
        
        const entries = Array.from(this.renderQueue.entries()).slice(0, maxProcess);
        
        entries.forEach(([labelId, updateTask]) => {
            try {
                updateTask.execute();
                this.renderQueue.delete(labelId);
                _processed++;
            } catch (error) {
                console.warn(`渲染任务执行失败 (${labelId}):`, error);
                this.renderQueue.delete(labelId);
            }
        });
        
        if (this.renderQueue.size > maxProcess) {
            this.stats.frameDrops++;
        }
    }

    // GPU优化的Canvas创建
    createCanvas (width = this.defaultWidth, height = this.defaultHeight) {
        // 优化尺寸
        const optimizedSize = this.optimizeCanvasSize(width, height);
        const sizeKey = `${optimizedSize.width}x${optimizedSize.height}`;
        
        // 检查Canvas池
        let canvas = this.getCanvasFromPool(sizeKey);
        if (canvas) {
        return canvas;
    }

        // 检查是否超过限制
        if (this.activeCanvases.size >= this.maxCanvases) {
            this.evictOldestCanvas();
        }
        
        // 创建新Canvas
        canvas = document.createElement('canvas');
        canvas.width = optimizedSize.width;
        canvas.height = optimizedSize.height;
        
        // GPU优化的上下文配置
        const ctx = canvas.getContext('2d', {
            alpha: true,
            willReadFrequently: false,
            desynchronized: this.performanceMode !== 'low', // 低性能模式使用同步
            powerPreference: this.performanceMode === 'high' ? 'high-performance' : 'low-power'
        });
        
        // 性能优化设置
        if (ctx) {
            ctx.imageSmoothingEnabled = this.performanceMode !== 'low';
            if (this.performanceMode === 'high') {
                ctx.imageSmoothingQuality = 'high';
            } else if (this.performanceMode === 'balanced') {
                ctx.imageSmoothingQuality = 'medium';
            }
        }
        
        // 添加标识和跟踪
        canvas._id = `canvas_${++this.canvasCounter}_${Date.now()}`;
        canvas._created = Date.now();
        canvas._sizeKey = sizeKey;
        canvas.ctx = ctx;
        
        // 添加到活跃集合
        this.activeCanvases.add(canvas);
        this.stats.totalCanvases++;
        
        console.log(`创建GPU优化Canvas ${canvas._id} (${optimizedSize.width}x${optimizedSize.height}) 模式:${this.performanceMode}`);
        
        return canvas;
    }
    
    // 优化Canvas尺寸
    optimizeCanvasSize (requestedWidth, requestedHeight) {
        let width = Math.min(requestedWidth, this.maxCanvasSize.width);
        let height = Math.min(requestedHeight, this.maxCanvasSize.height);
        
        // 根据性能模式调整 - 减少缩小幅度
        if (this.performanceMode === 'low') {
            width = Math.floor(width * 0.9); // 从0.8改为0.9
            height = Math.floor(height * 0.9);
        } else if (this.performanceMode === 'balanced') {
            // balanced模式不再缩小尺寸，保持原始尺寸
        }
        
        // 确保合适的最小尺寸
        width = Math.max(width, 400); // 增加最小宽度
        height = Math.max(height, 150); // 增加最小高度
        
        return { width, height };
    }
    
    // 从Canvas池获取Canvas
    getCanvasFromPool (sizeKey) {
        if (!this.canvasPool.has(sizeKey)) {
            return null;
        }
        
        const pool = this.canvasPool.get(sizeKey);
        if (pool.length > 0) {
            const canvas = pool.pop();
        this.activeCanvases.add(canvas);
            
            // 清除Canvas内容
            const ctx = canvas.getContext('2d');
            if (ctx) {
                ctx.clearRect(0, 0, canvas.width, canvas.height);
            }
            
        return canvas;
    }

        return null;
    }
    
    // 释放Canvas到池中
    releaseCanvas (canvas) {
        if (!canvas || !canvas._sizeKey) return;
        
            this.activeCanvases.delete(canvas);
            
        if (!this.canvasPool.has(canvas._sizeKey)) {
            this.canvasPool.set(canvas._sizeKey, []);
        }
        
        const pool = this.canvasPool.get(canvas._sizeKey);
        
        // 限制池大小
        if (pool.length < 3) {
            // 清理Canvas
            const ctx = canvas.getContext('2d');
            if (ctx) {
            ctx.clearRect(0, 0, canvas.width, canvas.height);
            }
            pool.push(canvas);
        } else {
            // 销毁多余的Canvas
            this.destroyCanvas(canvas);
        }
    }
    
    // 淘汰最旧的Canvas
    evictOldestCanvas () {
        let oldestCanvas = null;
        let oldestTime = Date.now();
        
        this.activeCanvases.forEach(canvas => {
            if (canvas._created < oldestTime) {
                oldestTime = canvas._created;
                oldestCanvas = canvas;
            }
        });
        
        if (oldestCanvas) {
            this.releaseCanvas(oldestCanvas);
            console.log(`淘汰旧Canvas: ${oldestCanvas._id}`);
        }
    }
    
    // 销毁Canvas
    destroyCanvas (canvas) {
        if (!canvas) return;
        
        try {
            const ctx = canvas.getContext('2d');
            if (ctx) {
                ctx.clearRect(0, 0, canvas.width, canvas.height);
            }
            
            // 重置尺寸释放内存
            canvas.width = 1;
            canvas.height = 1;
            
            this.activeCanvases.delete(canvas);
        } catch (error) {
            console.warn('销毁Canvas失败:', error);
        }
    }

    // GPU优化的纹理生成
    async generateTexture (config) {
        // 检查系统是否已准备就绪
        if (!this.isReady) {
            console.warn('标牌生成器尚未准备就绪，等待初始化完成...');
            // 等待最多2秒
            const maxWaitTime = 2000;
            const waitStart = Date.now();
            
            while (!this.isReady && (Date.now() - waitStart) < maxWaitTime) {
                await new Promise(resolve => setTimeout(resolve, 50));
            }
            
            if (!this.isReady) {
                console.error('标牌生成器初始化超时');
                return null;
            }
        }
        
        return new Promise((resolve, reject) => {
            // 添加到渲染队列进行节流处理
            const labelId = this.generateLabelId(config);
            
            const renderTask = {
                execute: async () => {
                    try {
                        const texture = await this.createOptimizedTexture(config);
                        resolve(texture);
                    } catch (error) {
                        console.error('GPU优化纹理生成失败:', error);
                        reject(error);
                    }
                }
            };
            
            // 如果GPU负载过高，延迟处理
            if (this.gpuLoad > this.maxGpuLoad) {
                this.renderQueue.set(labelId, renderTask);
            } else {
                // 直接执行
                renderTask.execute();
            }
        });
    }
    
    // 生成标签ID
    generateLabelId (config) {
        const keyData = {
            title: config.title || '',
            width: config.width || this.defaultWidth,
            height: config.height || this.defaultHeight
        };
        return `label_${JSON.stringify(keyData).replace(/[^a-zA-Z0-9]/g, '_')}`;
    }
    
    // 创建GPU优化的纹理
    async createOptimizedTexture (config) {
        try {
        const texture = await this.createTexture(config);
        
            if (texture && texture.canvas) {
                // 为Canvas添加GPU优化标记
                Object.defineProperty(texture.canvas, '_gpuOptimized', {
                    value: true,
                    writable: false,
                    enumerable: false,
                    configurable: false
                });
                
                console.log(`GPU优化纹理创建成功: ${texture.canvas.width}x${texture.canvas.height}, 模式:${this.performanceMode}`);
                
                return {
                    ...texture,
                    type: 'canvas'
                };
            }
        
        return texture;
        } catch (error) {
            console.error('GPU优化纹理创建失败:', error);
            return null;
        }
    }

    // 创建纹理 - 核心绘制逻辑
    async createTexture (config) {
        const {
            title = '实例名称',
            subtitle = '',
            customParams = [],
            status = 'normal',
            style = 'modern',
            width = this.defaultWidth,
            height = this.defaultHeight,
            iconUrl = null,
            autoHeight = true
        } = config;

        // 计算动态高度
        let finalHeight = height;
        if (autoHeight) {
            finalHeight = this.calculateDynamicHeight(config);
        }

        // 创建全新Canvas
        const canvas = this.createCanvas(width, finalHeight);
        if (!canvas || !canvas.ctx) {
            console.error('无法创建Canvas');
            return null;
        }

        try {
            const ctx = canvas.ctx;
            
            // 初始化Canvas状态
            ctx.save();
            ctx.clearRect(0, 0, canvas.width, canvas.height);
            
            // 加载图片（如果有）
            let iconImage = null;
            if (iconUrl) {
                try {
                    iconImage = await this.loadImage(iconUrl);
                } catch (loadError) {
                    console.warn('加载图片失败，使用默认图标:', loadError);
                    iconImage = null;
                }
            }

            // 根据样式绘制
            switch (style) {
                case 'modern':
                    this.drawModernStyle(ctx, canvas, { title, subtitle, customParams, status, iconImage });
                    break;
                case 'military':
                    this.drawMilitaryStyle(ctx, canvas, { title, subtitle, customParams, iconImage });
                    break;
                case 'simple':
                    this.drawSimpleStyle(ctx, canvas, { title, subtitle, customParams, iconImage });
                    break;
                default:
                    this.drawModernStyle(ctx, canvas, { title, subtitle, customParams, status, iconImage });
            }

            // 恢复Canvas状态
            ctx.restore();

            const texture = {
                canvas: canvas,
                width: canvas.width,
                height: canvas.height,
                ready: true,
                _id: canvas._id,
                type: 'canvas'
            };

            // 缓存配置以供脏矩形更新使用
            this.canvasConfigs.set(canvas._id, { ...config });

            console.log(`纹理创建成功: ${canvas._id}, 尺寸: ${canvas.width}x${canvas.height}`);
            return texture;
            
        } catch (drawError) {
            console.error('绘制纹理失败:', drawError);
            this.cleanupCanvas(canvas);
            return null;
        }
    }

    // 更新纹理 - 使用脏矩形技术优化
    async updateTexture (config, canvasId) {
        // 如果没有Canvas ID，回退到完全重新生成
        if (!canvasId || !this.canvasConfigs.has(canvasId)) {
            return await this.generateTexture(config);
        }
        
        const existingCanvas = this.getCanvasById(canvasId);
        const lastConfig = this.canvasConfigs.get(canvasId);
        
        if (!existingCanvas || !lastConfig) {
            return await this.generateTexture(config);
        }
        
        // 使用脏矩形智能更新
        const updated = await this.smartUpdate(existingCanvas, config, lastConfig);
        if (updated) {
            // 更新配置缓存
            this.canvasConfigs.set(canvasId, { ...config });
            
            return {
                canvas: existingCanvas,
                width: existingCanvas.width,
                height: existingCanvas.height,
                ready: true,
                _id: canvasId,
                type: 'canvas'
            };
        }
        
        // 如果脏矩形更新失败，回退到完全重新生成
        return await this.generateTexture(config);
    }
    
    // 脏矩形智能更新 - 核心优化功能
    async smartUpdate (canvas, newConfig, oldConfig) {
        try {
            const ctx = canvas.getContext('2d');
            if (!ctx) return false;
            
            // 分析哪些区域需要更新
            const dirtyRegions = this.calculateDirtyRegions(canvas, newConfig, oldConfig);
            
            if (dirtyRegions.length === 0) {
                console.log('无需更新，内容未发生变化');
                return true;
            }
            
            console.log(`脏矩形更新: ${dirtyRegions.length} 个区域`);
            
            // 保存Canvas状态
            ctx.save();
            
            // 逐个更新脏区域
            for (const region of dirtyRegions) {
                await this.redrawRegion(ctx, canvas, region, newConfig);
            }
            
            // 恢复Canvas状态
            ctx.restore();
            
            return true;
            
        } catch (error) {
            console.warn('脏矩形更新失败:', error);
            return false;
        }
    }
    
    // 计算脏矩形区域
    calculateDirtyRegions (canvas, newConfig, oldConfig) {
        const regions = [];
        const iconSize = 60;
        const iconPadding = 10;
        const textStartX = newConfig.iconUrl ? iconSize + iconPadding * 2 : 10;
        
        // 检查标题区域变化
        if (newConfig.title !== oldConfig.title || newConfig.subtitle !== oldConfig.subtitle) {
            regions.push({
                type: 'header',
                x: textStartX,
                y: 0,
                width: canvas.width - textStartX - 10,
                height: 40
            });
        }
        
        // 检查参数区域变化
        if (!this.areParamsEqual(newConfig.customParams, oldConfig.customParams)) {
            regions.push({
                type: 'params',
                x: textStartX,
                y: 40,
                width: canvas.width - textStartX - 10,
                height: canvas.height - 50
            });
        }
        
        // 检查图标变化
        if (newConfig.iconUrl !== oldConfig.iconUrl) {
            regions.push({
                type: 'icon',
                x: iconPadding,
                y: (canvas.height - iconSize) / 2,
                width: iconSize,
                height: iconSize
            });
        }
        
        return regions;
    }
    
    // 重绘指定区域
    async redrawRegion (ctx, canvas, region, config) {
        const { type, x, y, width, height } = region;
        
        // 清除该区域
        ctx.clearRect(x, y, width, height);
        
        // 根据区域类型重绘内容
        switch (type) {
            case 'header':
                await this.redrawHeader(ctx, x, y, width, height, config);
                break;
            case 'params':
                await this.redrawParams(ctx, x, y, width, height, config);
                break;
            case 'icon':
                await this.redrawIcon(ctx, x, y, width, height, config);
                break;
        }
    }
    
    // 重绘标题区域
    async redrawHeader (ctx, x, y, width, height, config) {
        const { title, subtitle } = config;
        
        // 绘制标题
        if (title) {
            ctx.fillStyle = '#ffffff';
            ctx.font = 'bold 14px Arial, "Microsoft YaHei"'; // 与主绘制保持一致
            ctx.textAlign = 'left';
            ctx.fillText(title, x, y + 18); // 调整位置
        }
        
        // 绘制副标题
        if (subtitle) {
            ctx.fillStyle = '#e8e8e8';
            ctx.font = '14px Arial, "Microsoft YaHei"';
            ctx.fillText(subtitle, x, y + 34); // 调整位置
        }
    }
    
    // 重绘参数区域
    async redrawParams (ctx, x, y, width, height, config) {
        const { customParams = [] } = config;
        
        ctx.fillStyle = '#ffffff';
        ctx.font = '14px Arial, "Microsoft YaHei"';
        ctx.textAlign = 'left';
        
        let yPos = y + 18;
        customParams.forEach(param => {
            if (yPos < y + height) {
                const text = `${param.name}: ${param.value}`;
                this.drawWrappedText(ctx, text, x, yPos, width - 10, 16);
                yPos += 18;
            }
        });
    }
    
    // 重绘图标区域
    async redrawIcon (ctx, x, y, width, height, config) {
        const { iconUrl } = config;
        
        if (iconUrl) {
            try {
                const iconImage = await this.loadImage(iconUrl);
                if (iconImage) {
                    // 绘制图片背景
                    ctx.fillStyle = 'rgba(255, 255, 255, 0.9)';
                    ctx.fillRect(x, y, width, height);
                    
                    // 绘制图片
                    ctx.drawImage(iconImage, x, y, width, height);
                }
            } catch (error) {
                console.warn('重绘图标失败:', error);
                // 绘制默认图标
                this.drawDefaultIcon(ctx, x + width/2, y + height/2, Math.min(width, height) * 0.6, '#666666');
            }
        }
    }
    
    // 比较参数是否相等
    areParamsEqual (params1, params2) {
        if (!params1 && !params2) return true;
        if (!params1 || !params2) return false;
        if (params1.length !== params2.length) return false;
        
        return params1.every((param1, index) => {
            const param2 = params2[index];
            return param1.name === param2.name && param1.value === param2.value;
        });
    }
    
    // 根据ID获取Canvas
    getCanvasById (canvasId) {
        for (const canvas of this.createdCanvases) {
            if (canvas._id === canvasId) {
                return canvas;
            }
        }
            return null;
    }

    // 清理单个Canvas资源
    cleanupCanvas (canvas) {
        if (canvas) {
            try {
                // 清空Canvas内容
                if (canvas.ctx) {
                    canvas.ctx.clearRect(0, 0, canvas.width, canvas.height);
                }
                
                // 重置尺寸释放内存
                canvas.width = 1;
                canvas.height = 1;
                
                // 从跟踪集合中移除
                this.createdCanvases.delete(canvas);
                
                console.log(`清理Canvas: ${canvas._id || 'unknown'}`);
            } catch (cleanError) {
                console.warn('清理Canvas失败:', cleanError);
            }
        }
    }

    // 现代风格（渐变背景 + 圆角 + 左侧图片）
    drawModernStyle (ctx, canvas, { title, subtitle, customParams, status, iconImage }) {
        const width = canvas.width;
        const height = canvas.height;
        const iconSize = 60; // 图片尺寸
        const iconPadding = 10; // 图片边距
        const textStartX = iconImage ? iconSize + iconPadding * 2 : 10; // 文字起始位置

        // 1. 绘制背景渐变（优化渐变效果）
        const colors = this.getStatusColors(status);
        
        // 创建更丰富的渐变效果
        const gradient = ctx.createLinearGradient(0, 0, width, height);
        gradient.addColorStop(0, colors.primary);
        gradient.addColorStop(0.3, colors.secondary);
        gradient.addColorStop(0.7, colors.primary);
        gradient.addColorStop(1, colors.tertiary);

        // 绘制圆角矩形背景
        this.drawRoundedRect(ctx, 0, 0, width, height, 8);
        ctx.fillStyle = gradient;
        ctx.fill();

        // 4. 绘制左侧图片
        if (iconImage) {
            try {
                // 绘制图片背景矩形
                ctx.fillStyle = 'rgba(255, 255, 255, 0.9)';
                ctx.fillRect(iconPadding, (height - iconSize) / 2, iconSize, iconSize);
                
                // 直接绘制图片（固定大小）
                ctx.drawImage(
                    iconImage, 
                    iconPadding + 2, 
                    (height - iconSize) / 2 + 2, 
                    iconSize - 4, 
                    iconSize - 4
                );
                
                // 绘制图片边框
                ctx.strokeStyle = 'rgba(255, 255, 255, 0.6)';
                ctx.lineWidth = 2;
                ctx.strokeRect(iconPadding, (height - iconSize) / 2, iconSize, iconSize);
            } catch (iconError) {
                console.warn('绘制图片失败:', iconError);
                // 如果图片绘制失败，绘制默认图标
                this.drawDefaultIcon(ctx, iconPadding, (height - iconSize) / 2, iconSize, colors.accent);
            }
        }

        // 5. 绘制标题（调整字体大小 + 自动换行）
        ctx.fillStyle = '#FFFFFF';
        ctx.font = 'bold 14px Arial, "Microsoft YaHei"'; // 调整为14px，减小标题字体
        ctx.textAlign = 'left';
        let currentY = this.drawWrappedText(ctx, title, textStartX, 26, width - textStartX - 20, 16);

        // 6. 绘制副标题（增大字体 + 自动换行）
        if (subtitle) {
            ctx.fillStyle = 'rgba(255, 255, 255, 0.8)';
            ctx.font = '16px Arial, "Microsoft YaHei"'; // 从12px增加到16px
            currentY = this.drawWrappedText(ctx, subtitle, textStartX, currentY + 5, width - textStartX - 20, 18);
        }

        // 7. 绘制自定义参数（优化显示和间距）
        if (customParams && customParams.length > 0) {
            ctx.fillStyle = 'rgba(255, 255, 255, 0.9)';
            ctx.font = '15px Arial, "Microsoft YaHei"'; // 增加到15px提高可读性
            currentY += 10; // 增加上方间距
            customParams.forEach((param) => {
                const text = `${param.name}: ${param.value}`;
                // 使用drawWrappedText确保右边距正确应用，并累积更新Y坐标
                currentY = this.drawWrappedText(ctx, text, textStartX, currentY, width - textStartX - 25, 18); // 增加行高
                currentY += 4; // 增加参数间距
            });
        }
    }

    // 军用风格（绿色主题 + 直角边框 + 左侧图片）
    drawMilitaryStyle (ctx, canvas, { title, subtitle, customParams, iconImage }) {
        const width = canvas.width;
        const height = canvas.height;
        const iconSize = 50; // 图片尺寸
        const iconPadding = 8; // 图片边距
        const textStartX = iconImage ? iconSize + iconPadding * 2 : 12; // 文字起始位置

        // 1. 军绿色背景
        ctx.fillStyle = 'rgba(45, 60, 45, 0.95)';
        ctx.fillRect(0, 0, width, height);

        // 2. 绿色边框
        ctx.strokeStyle = '#00FF00';
        ctx.lineWidth = 2;
        ctx.strokeRect(2, 2, width - 4, height - 4);

        // 3. 内边框
        ctx.strokeStyle = '#32CD32';
        ctx.lineWidth = 1;
        ctx.strokeRect(4, 4, width - 8, height - 8);

        // 4. 四角装饰
        ctx.fillStyle = '#00FF00';
        this.drawCornerDecorations(ctx, width, height);

        // 5. 绘制左侧图片
        if (iconImage) {
            try {
                // 绘制图片背景方形
                ctx.fillStyle = 'rgba(0, 255, 0, 0.2)';
                ctx.fillRect(iconPadding, (height - iconSize) / 2, iconSize, iconSize);
                
                // 绘制图片
                ctx.drawImage(
                    iconImage, 
                    iconPadding + 2, 
                    (height - iconSize) / 2 + 2, 
                    iconSize - 4, 
                    iconSize - 4
                );
            } catch (iconError) {
                console.warn('绘制图片失败:', iconError);
                // 如果图片绘制失败，绘制默认图标
                this.drawDefaultIcon(ctx, iconPadding, (height - iconSize) / 2, iconSize, '#00FF00');
            }
        }

        // 6. 军用字体标题（调整字体大小 + 自动换行）
        ctx.fillStyle = '#00FF00';
        ctx.font = 'bold 14px "Courier New", monospace'; // 调整为14px，减小标题字体
        ctx.textAlign = 'left';
        let currentY = this.drawWrappedText(ctx, title.toUpperCase(), textStartX, 26, width - textStartX - 20, 16);

        // 7. 副标题（增大字体 + 自动换行）
        if (subtitle) {
            ctx.fillStyle = '#90EE90';
            ctx.font = '14px "Courier New", monospace'; // 从11px增加到14px
            currentY = this.drawWrappedText(ctx, subtitle, textStartX, currentY + 5, width - textStartX - 20, 16);
        }

        // 8. 参数信息（优化显示和间距）
        if (customParams && customParams.length > 0) {
            ctx.fillStyle = '#90EE90';
            ctx.font = '13px "Courier New", monospace'; // 增加字体大小
            currentY += 10; // 增加上方间距
            customParams.forEach((param) => {
                const text = `${param.name.toUpperCase()}: ${param.value}`;
                // 使用drawWrappedText确保右边距正确应用，并累积更新Y坐标
                currentY = this.drawWrappedText(ctx, text, textStartX, currentY, width - textStartX - 25, 16); // 增加行高
                currentY += 4; // 增加参数间距
            });
        }
    }

    // 简洁风格（白色背景 + 细边框 + 左侧图片）
    drawSimpleStyle (ctx, canvas, { title, subtitle, customParams, iconImage }) {
        const width = canvas.width;
        const height = canvas.height;
        const iconSize = 50; // 图片尺寸
        const iconPadding = 8; // 图片边距
        const textStartX = iconImage ? iconSize + iconPadding * 2 : 12; // 文字起始位置

        // 1. 白色半透明背景
        ctx.fillStyle = 'rgba(255, 255, 255, 0.9)';
        this.drawRoundedRect(ctx, 0, 0, width, height, 6);
        ctx.fill();

        // 2. 灰色边框
        ctx.strokeStyle = 'rgba(0, 0, 0, 0.2)';
        ctx.lineWidth = 1;
        ctx.stroke();

        // 3. 阴影效果（模拟）
        ctx.fillStyle = 'rgba(0, 0, 0, 0.1)';
        this.drawRoundedRect(ctx, 2, 2, width, height, 6);
        ctx.fill();

        // 重新绘制主背景
        ctx.fillStyle = 'rgba(255, 255, 255, 0.9)';
        this.drawRoundedRect(ctx, 0, 0, width, height, 6);
        ctx.fill();

        // 4. 绘制左侧图片
        if (iconImage) {
            try {
                // 绘制图片背景矩形
                ctx.fillStyle = 'rgba(240, 240, 240, 0.9)';
                ctx.fillRect(iconPadding, (height - iconSize) / 2, iconSize, iconSize);
                
                // 直接绘制图片（固定大小）
                ctx.drawImage(
                    iconImage, 
                    iconPadding + 2, 
                    (height - iconSize) / 2 + 2, 
                    iconSize - 4, 
                    iconSize - 4
                );
                
                // 绘制图片边框
                ctx.strokeStyle = 'rgba(0, 0, 0, 0.2)';
                ctx.lineWidth = 1;
                ctx.strokeRect(iconPadding, (height - iconSize) / 2, iconSize, iconSize);
            } catch (iconError) {
                console.warn('绘制图片失败:', iconError);
                // 如果图片绘制失败，绘制默认图标
                this.drawDefaultIcon(ctx, iconPadding, (height - iconSize) / 2, iconSize, '#666666');
            }
        }

        // 6. 绘制标题（调整字体大小 + 自动换行）
        ctx.fillStyle = '#333333';
        ctx.font = 'bold 14px Arial, "Microsoft YaHei"'; // 调整为14px，减小标题字体
        ctx.textAlign = 'left';
        let currentY = this.drawWrappedText(ctx, title, textStartX, 26, width - textStartX - 20, 16);

        // 7. 副标题（增大字体 + 自动换行）
        if (subtitle) {
            ctx.fillStyle = '#666666';
            ctx.font = '14px Arial, "Microsoft YaHei"'; // 从12px增加到14px
            currentY = this.drawWrappedText(ctx, subtitle, textStartX, currentY + 5, width - textStartX - 20, 16);
        }

        // 8. 参数（优化显示和间距）
        if (customParams && customParams.length > 0) {
            ctx.fillStyle = '#555555'; // 提高对比度
            ctx.font = '13px Arial, "Microsoft YaHei"'; // 增加字体大小
            currentY += 10; // 增加上方间距
            customParams.forEach((param) => {
                const text = `${param.name}: ${param.value}`;
                // 使用drawWrappedText确保右边距正确应用，并累积更新Y坐标
                currentY = this.drawWrappedText(ctx, text, textStartX, currentY, width - textStartX - 25, 16); // 增加行高
                currentY += 4; // 增加参数间距
            });
        }
    }

    // 获取状态颜色 - 恢复蓝色主题
    getStatusColors (status) {
        const colorSchemes = {
            normal: {
                primary: 'rgba(78, 160, 255, 0.95)',
                secondary: 'rgba(98, 180, 255, 0.85)',
                tertiary: 'rgba(48, 130, 220, 0.9)',
                border: 'rgba(255, 255, 255, 0.3)',
                accent: 'rgba(255, 255, 255, 0.8)'
            },
            success: {
                primary: 'rgba(78, 160, 255, 0.95)',
                secondary: 'rgba(98, 180, 255, 0.85)',
                tertiary: 'rgba(48, 130, 220, 0.9)',
                border: 'rgba(255, 255, 255, 0.3)',
                accent: 'rgba(255, 255, 255, 0.8)'
            },
            warning: {
                primary: 'rgba(78, 160, 255, 0.95)',
                secondary: 'rgba(98, 180, 255, 0.85)',
                tertiary: 'rgba(48, 130, 220, 0.9)',
                border: 'rgba(255, 255, 255, 0.3)',
                accent: 'rgba(255, 255, 255, 0.8)'
            },
            error: {
                primary: 'rgba(78, 160, 255, 0.95)',
                secondary: 'rgba(98, 180, 255, 0.85)',
                tertiary: 'rgba(48, 130, 220, 0.9)',
                border: 'rgba(255, 255, 255, 0.3)',
                accent: 'rgba(255, 255, 255, 0.8)'
            }
        };
        return colorSchemes[status] || colorSchemes.normal;
    }

    // 绘制四角装饰
    drawCornerDecorations (ctx, width, height) {
        // 左上角
        ctx.fillRect(0, 0, 10, 2);
        ctx.fillRect(0, 0, 2, 10);
        // 右上角
        ctx.fillRect(width - 10, 0, 10, 2);
        ctx.fillRect(width - 2, 0, 2, 10);
        // 左下角
        ctx.fillRect(0, height - 2, 10, 2);
        ctx.fillRect(0, height - 10, 2, 10);
        // 右下角
        ctx.fillRect(width - 10, height - 2, 10, 2);
        ctx.fillRect(width - 2, height - 10, 2, 10);
    }

    // 绘制圆角矩形的辅助方法
    drawRoundedRect (ctx, x, y, width, height, radius) {
        ctx.beginPath();
        ctx.moveTo(x + radius, y);
        ctx.lineTo(x + width - radius, y);
        ctx.quadraticCurveTo(x + width, y, x + width, y + radius);
        ctx.lineTo(x + width, y + height - radius);
        ctx.quadraticCurveTo(x + width, y + height, x + width - radius, y + height);
        ctx.lineTo(x + radius, y + height);
        ctx.quadraticCurveTo(x, y + height, x, y + height - radius);
        ctx.lineTo(x, y + radius);
        ctx.quadraticCurveTo(x, y, x + radius, y);
        ctx.closePath();
    }

    // 绘制默认图标的辅助方法
    drawDefaultIcon (ctx, x, y, size, color) {
        const centerX = x + size / 2;
        const centerY = y + size / 2;
        const radius = size / 3;

        // 绘制圆形背景
        ctx.fillStyle = 'rgba(255, 255, 255, 0.9)';
        ctx.beginPath();
        ctx.arc(centerX, centerY, radius, 0, 2 * Math.PI);
        ctx.fill();

        // 绘制简单的图标（圆点）
        ctx.fillStyle = color;
        ctx.beginPath();
        ctx.arc(centerX, centerY, radius / 3, 0, 2 * Math.PI);
        ctx.fill();

        // 绘制边框
        ctx.strokeStyle = color;
        ctx.lineWidth = 2;
        ctx.beginPath();
        ctx.arc(centerX, centerY, radius, 0, 2 * Math.PI);
        ctx.stroke();
    }

    // 加载图片的异步方法
    async loadImage (src) {
        return new Promise((resolve, reject) => {
            const img = new Image();
            img.crossOrigin = 'anonymous'; // 支持跨域图片
            img.onload = () => resolve(img);
            img.onerror = () => reject(new Error(`Failed to load image: ${src}`));
            img.src = src;
        });
    }

    // 绘制自动换行文字
    drawWrappedText (ctx, text, x, y, maxWidth, lineHeight) {
        if (!text) return y;
        
        const words = text.split('');
        let line = '';
        let currentY = y;
        
        for (let i = 0; i < words.length; i++) {
            const testLine = line + words[i];
            const metrics = ctx.measureText(testLine);
            const testWidth = metrics.width;
            
            if (testWidth > maxWidth && i > 0) {
                // 当前行已满，绘制当前行并换行
                ctx.fillText(line, x, currentY);
                line = words[i];
                currentY += lineHeight;
            } else {
                line = testLine;
            }
        }
        
        // 绘制最后一行
        if (line) {
            ctx.fillText(line, x, currentY);
            currentY += lineHeight;
        }
        
        return currentY; // 返回下一行的Y坐标
    }

    // 计算文字所需的高度
    calculateTextHeight (ctx, text, maxWidth, lineHeight) {
        if (!text) return 0;
        
        const words = text.split('');
        let line = '';
        let lines = 1;
        
        for (let i = 0; i < words.length; i++) {
            const testLine = line + words[i];
            const metrics = ctx.measureText(testLine);
            const testWidth = metrics.width;
            
            if (testWidth > maxWidth && i > 0) {
                lines++;
                line = words[i];
            } else {
                line = testLine;
            }
        }
        
        return lines * lineHeight;
    }

    // 计算动态高度
    calculateDynamicHeight (config) {
        const {
            title = '实例名称',
            subtitle = '',
            customParams = [],
            style = 'modern',
            width = this.defaultWidth,
            iconUrl = null
        } = config;

        // 创建临时canvas来计算文字高度
        const tempCanvas = document.createElement('canvas');
        tempCanvas.width = width;
        const tempCtx = tempCanvas.getContext('2d');
        
        const iconSize = style === 'modern' ? 60 : 50;
        const iconPadding = style === 'modern' ? 10 : 8;
        const textStartX = iconUrl ? iconSize + iconPadding * 2 : 10;
        const maxTextWidth = width - textStartX - 20;
        
        let totalHeight = 20; // 基础边距
        
        // 计算标题高度
        if (title) {
            const titleFontSize = 14; // 与绘制保持一致
            tempCtx.font = `bold ${titleFontSize}px Arial, "Microsoft YaHei"`;
            const titleLineHeight = 16; // 相应调整行高
            const titleHeight = this.calculateTextHeight(tempCtx, title, maxTextWidth, titleLineHeight);
            totalHeight += titleHeight;
        }
        
        // 计算副标题高度
        if (subtitle) {
            const subtitleFontSize = style === 'modern' ? 16 : 14;
            tempCtx.font = `${subtitleFontSize}px Arial, "Microsoft YaHei"`;
            const subtitleLineHeight = style === 'modern' ? 18 : 16;
            const subtitleHeight = this.calculateTextHeight(tempCtx, subtitle, maxTextWidth, subtitleLineHeight);
            totalHeight += subtitleHeight + 5; // 额外间距
        }
        
        // 计算自定义参数高度 - 优化间距和字体
        if (customParams && customParams.length > 0) {
            const paramFontSize = style === 'modern' ? 15 : 13; // 增加字体大小
            tempCtx.font = `${paramFontSize}px Arial, "Microsoft YaHei"`;
            const paramLineHeight = style === 'modern' ? 18 : 16; // 增加行高
            
            // 处理所有自定义参数，不限制数量
            customParams.forEach((param) => {
                const text = `${param.name}: ${param.value}`;
                const paramHeight = this.calculateTextHeight(tempCtx, text, maxTextWidth, paramLineHeight);
                totalHeight += paramHeight + 4; // 增加参数间距
            });
            totalHeight += 15; // 增加额外间距
        }
        
        totalHeight += 15; // 底部边距
        
        // 确保最小高度
        const minHeight = iconUrl ? (iconSize + 20) : 80;
        return Math.max(totalHeight, minHeight);
    }

    // 清理所有资源 - 优化内存管理
    dispose () {
        console.log('开始清理DynamicLabelGenerator资源...');
        
        // 清理所有创建的Canvas
        this.createdCanvases.forEach(canvas => {
            this.cleanupCanvas(canvas);
        });
        this.createdCanvases.clear();
        
        // 清理ImageBitmap缓存
        this.bitmapCache.forEach((bitmap) => {
            if (bitmap && bitmap.close) {
                bitmap.close();
            }
        });
        this.bitmapCache.clear();
        
        // 清理脏矩形系统
        this.dirtyRegions.clear();
        this.canvasConfigs.clear();
        this.regionMap.clear();
        
        console.log('DynamicLabelGenerator资源清理完成（包括脏矩形数据）');
    }
    
    // 检查Canvas是否严重损坏（用于监控系统）- 提高检测阈值，减少误报
    isCanvasDamaged (canvas) {
        if (!canvas || !canvas.getContext) {
            return true;
        }
        
        try {
            const ctx = canvas.getContext('2d');
            if (!ctx) {
                return true;
            }
            
            // 检查Canvas基本属性
            if (canvas.width === 0 || canvas.height === 0) {
                return true;
            }
            
            // 只检查明显的损坏情况，减少误报
            try {
                // 采样检查关键区域，避免检查所有像素
                const samplePoints = [
                    { x: Math.floor(canvas.width * 0.1), y: Math.floor(canvas.height * 0.1) },
                    { x: Math.floor(canvas.width * 0.5), y: Math.floor(canvas.height * 0.5) },
                    { x: Math.floor(canvas.width * 0.9), y: Math.floor(canvas.height * 0.9) }
                ];
                
                let validPixels = 0;
                
                for (const point of samplePoints) {
                    try {
                        const imageData = ctx.getImageData(point.x, point.y, 1, 1);
                        const data = imageData.data;
                        
                        // 检查是否为透明或有内容
                        if (data[3] > 0) { // alpha通道不为0
                            validPixels++;
                        }
                    } catch (pixelError) {
                        // 单个像素检查失败不代表整个Canvas损坏
                        console.warn('像素检查失败:', pixelError);
                    }
                }
                
                // 只有当所有采样点都无效时才认为Canvas严重损坏
                return validPixels === 0;
                
            } catch (samplingError) {
                // 如果采样检查失败，进行更基础的检查
                console.warn('采样检查失败，进行基础检查:', samplingError);
                
                // 尝试绘制测试内容
                try {
                    ctx.save();
                    ctx.fillStyle = 'rgba(255, 0, 0, 0.1)';
                    ctx.fillRect(0, 0, 1, 1);
                    ctx.restore();
                    return false; // 能够绘制说明Canvas正常
                } catch {
                    return true; // 无法绘制说明Canvas损坏
                }
            }
            
                } catch (error) {
            console.warn('检查Canvas状态失败:', error);
            // 出错时不认为Canvas损坏，避免不必要的重建
            return false;
        }
    }
    
    // 修复损坏的Canvas - 不显示修复信息，直接标记需要重建
    repairCanvas (canvas) {
        if (!canvas || !canvas.getContext) {
            return false;
        }
        
        try {
            const ctx = canvas.getContext('2d');
            if (!ctx) {
                return false;
            }
            
            // 标记Canvas需要重建，而不是显示修复信息
            console.warn('Canvas损坏，需要重建内容');
            return false; // 返回false，触发重建流程
                } catch (error) {
            console.warn('检查Canvas状态失败:', error);
            return false;
        }
    }

    // 获取性能统计
    getStats () {
        return {
            // GPU优化统计
            gpuLoad: this.gpuLoad,
            avgGpuLoad: this.gpuLoadHistory.reduce((a, b) => a + b, 0) / Math.max(this.gpuLoadHistory.length, 1),
            performanceMode: this.performanceMode,
            
            // Canvas统计
            activeCanvases: this.activeCanvases.size,
            totalCanvases: this.stats.totalCanvases,
            maxCanvases: this.maxCanvases,
            canvasCounter: this.canvasCounter,
            
            // 性能统计
            peakGpuLoad: this.stats.peakGpuLoad,
            frameDrops: this.stats.frameDrops,
            qualityDegradations: this.stats.qualityDegradations,
            memoryUsage: this.stats.memoryUsage,
            
            // 渲染队列
            renderQueueSize: this.renderQueue.size,
            isRendering: this.isRendering,
            maxFPS: this.maxFPS,
            
            // Canvas池统计
            poolSizes: Object.fromEntries(
                Array.from(this.canvasPool.entries()).map(([key, pool]) => [key, pool.length])
            )
        };
    }

    // 强制清理未使用的资源
    forceCleanup () {
        const beforeCount = this.createdCanvases.size;
        
        // 清理所有Canvas (因为每个都是独立使用)
        this.createdCanvases.forEach(canvas => {
            this.cleanupCanvas(canvas);
        });
        this.createdCanvases.clear();
        
        // 清理过大的ImageBitmap缓存
        if (this.bitmapCache.size > this.maxBitmapCache) {
            const keysToDelete = [...this.bitmapCache.keys()].slice(0, this.bitmapCache.size - this.maxBitmapCache);
            keysToDelete.forEach(key => {
                const bitmap = this.bitmapCache.get(key);
                if (bitmap && bitmap.close) {
                    bitmap.close();
                }
                this.bitmapCache.delete(key);
            });
        }
        
        console.log(`强制清理: ${beforeCount} 个Canvas被清理, 当前ImageBitmap缓存: ${this.bitmapCache.size}`);
        return beforeCount;
    }

    // 健康检查
    healthCheck () {
        const stats = this.getStats();
        const report = {
            ...stats,
            issues: []
        };
        
        if (stats.totalCanvases > 100) {
            report.issues.push('Canvas创建数量过多，可能存在内存泄漏');
        }
        
        if (stats.bitmapCacheSize > this.maxBitmapCache) {
            report.issues.push('ImageBitmap缓存超过限制');
        }
        
        console.log('Canvas健康检查:', report);
        return report;
    }

    // 测试Canvas绘制方向
    testCanvasOrientation () {
        const testCanvas = this.createCanvas(100, 50);
        const ctx = testCanvas.ctx;
        
        // 清空画布
        ctx.clearRect(0, 0, 100, 50);
        
        // 绘制测试文字
        ctx.fillStyle = '#FF0000';
        ctx.font = '16px Arial';
        ctx.textAlign = 'left';
        ctx.fillText('TOP', 5, 20);
        ctx.fillText('BOTTOM', 5, 40);
        
        console.log('测试Canvas方向，尺寸:', testCanvas.width, 'x', testCanvas.height);
        
        // 清理测试Canvas
        this.cleanupCanvas(testCanvas);
        
        return testCanvas;
    }
}
