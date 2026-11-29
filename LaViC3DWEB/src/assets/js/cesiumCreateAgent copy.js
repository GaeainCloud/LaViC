//引入vuex
import store from '../../store'  // 如果store在src/store目录下
import { DynamicLabelGenerator } from './dynamicLabelGenerator.js';

//引入store
// const store = useStore()

//使用window.$viewer中的primitive创建模型，传入id，url和经纬度对象
const createAgent = async (id, url, position, color) => {
    try {
        let useColor = store.getters.getshowColorCamp
        let hpr = new Cesium.HeadingPitchRoll(40, Cesium.Math.toRadians(90), 0); // 旋转90度
        let orientation = Cesium.Transforms.headingPitchRollToFixedFrame(position, hpr);
        // 等待模型加载完成
        const model = await Cesium.Model.fromGltfAsync({
            url: url,
            id: id,
            name: 'agentKeyModel',
            modelMatrix: orientation,
            minimumPixelSize: 64,
            maximumScale: 20000,
            ...(useColor ? { 
                color: Cesium.Color.fromCssColorString(color.campColor),
                colorBlendMode: Cesium.ColorBlendMode.REPLACE
            } : {
              color: Cesium.Color.WHITE,
              colorBlendMode: Cesium.ColorBlendMode.REPLACE
            })
        });

        // 添加到场景
        const primitive = window.$viewer.scene.primitives.add(model);
        
        // 存储到 store
        store.commit('SET_PrimitiveModel', { key: id, value: primitive });
        store.commit('SET_ModelCampColor', { key: id, value: color.campColor });
        
        return primitive;
    } catch (error) {
        console.error('Error creating agent:', error);
        return false;
    }
}

// 创建点的函数
const createPoint = (position, id, isShow) => {
    const pointPrimitives = store.getters.getPointPrimitiveColl;
    if(!isShow) {
        isShow = true
    }
    const pointWay = pointPrimitives.add({
      id: id,
      name: "agentPoint",
      position: position,
      pixelSize: 8,
      color: Cesium.Color.BLUE,
      show: isShow
    });
    store.commit('SET_PrimitiveModel', { key: id, value: pointWay });
    return pointWay;
};

// 创建任务路径上点顺序标签的函数
const createLabel = (position, index, id, name, isShow) => {
    const labelPrimitives = store.getters.getLabelPrimitiveColl;
    const label = labelPrimitives.add({
      position: position,
      text: (index + 1).toString(), // 使用索引作为编号
      fillColor: Cesium.Color.WHITE,
      backgroundColor: Cesium.Color.BLACK,
      font: '24px sans-serif',
      id: id,
      name: name,
      style: Cesium.LabelStyle.FILL_AND_OUTLINE,
      outlineWidth: 2,
      pixelOffset: new Cesium.Cartesian2(5, 10), // 调整标签位置
      show: isShow, // 根据 showLabel 的值控制显示/隐藏
    });
    store.commit('SET_PrimitiveModel', { key: id, value: label });
    return label;
};

  // 使用primitive创建线段
const createPrimitiveLine = (key, newpositions, color, isShow) => {
    let linePrimitive = store.getters.getLinePrimitiveColl;
    if(!color) {
        color = Cesium.Color.WHITE
    }
    if (!linePrimitive) {
      linePrimitive = new Cesium.PolylineCollection();
      store.commit('SET_linePrimitiveColl', linePrimitive);
    }
    const polyline = linePrimitive.add({
      positions: newpositions,
      width: 2.0,
      material: Cesium.Material.fromType('Color', {
        color: color
      }),
      id: key,
      show: isShow
    });
    // 将 polyline 存储到 Vuex
    store.commit('SET_PrimitiveModel', { key, value: polyline });
};

// 全局Canvas标牌生成器实例
let globalLabelGenerator = null;
const instanceLabels = new Map(); // 存储所有实例标牌
const labelContentCache = new Map(); // 存储标牌内容缓存，用于检测变化
const labelConfigCache = new Map(); // 存储标牌的完整配置信息

// 标牌状态管理
const labelStates = new Map(); // 存储标牌状态信息
const labelCreationLocks = new Map(); // 防止重复创建的锁
const labelUpdateThrottle = new Map(); // 更新节流控制

const readPositiveEnvNumber = (name, fallback, minValue = 1) => {
    const raw = import.meta.env?.[name];
    const parsed = Number(raw);
    return Number.isFinite(parsed) && parsed >= minValue ? parsed : fallback;
};
const LABEL_UPDATE_TARGET_FPS = readPositiveEnvNumber('VITE_LAVIC_LABEL_UPDATE_FPS', 45);
const LABEL_UPDATE_INTERVAL_MS = 1000 / LABEL_UPDATE_TARGET_FPS;
const LABEL_UPDATE_MIN_INTERVAL_MS = readPositiveEnvNumber('VITE_LAVIC_LABEL_UPDATE_MIN_INTERVAL_MS', 250, 0);

// 标牌监控和恢复系统
let labelMonitorInterval = null;
const MONITOR_INTERVAL = 120000; // 增加到2分钟检查间隔，减少不必要的检查
const labelCreationTime = new Map(); // 记录标牌创建时间
const labelCanvasRefs = new Map(); // 跟踪Canvas引用，防止被意外清理

// 内存管理
let memoryCleanupInterval = null;
const MEMORY_CLEANUP_INTERVAL = 600000; // 增加到10分钟清理一次内存

// 添加重建冷却机制，防止频繁重建
const rebuildCooldown = new Map();
const REBUILD_COOLDOWN_TIME = 30000; // 30秒重建冷却期

// 生成标牌内容的唯一键，用于检测变化
const generateLabelContentKey = (config) => {
  try {
    // 生成基于内容的唯一键
    const keyData = {
      title: config.title,
      subtitle: config.subtitle,
      customParams: config.customParams?.map(param => `${param.name}:${param.value}`).join('|') || '',
      iconUrl: config.iconUrl
    };
    return JSON.stringify(keyData);
  } catch (error) {
    console.warn('生成标牌内容键失败:', error);
    return Date.now().toString(); // 降级处理
  }
};

// 初始化全局标牌生成器
const initLabelGenerator = () => {
  if (!globalLabelGenerator && window.$viewer) {
    globalLabelGenerator = new DynamicLabelGenerator();
    
    // 启动内存清理
    startMemoryManagement();
  }
  return globalLabelGenerator;
};

// 启动内存管理
const startMemoryManagement = () => {
  if (memoryCleanupInterval) return;
  
  memoryCleanupInterval = setInterval(() => {
    try {
      if (globalLabelGenerator) {
        // 执行健康检查
        const health = globalLabelGenerator.healthCheck();
        
        // 如果有问题，执行强制清理
        if (health.issues.length > 0) {
          console.warn('检测到Canvas健康问题:', health.issues);
          const cleaned = globalLabelGenerator.forceCleanup();
          console.log(`强制清理了 ${cleaned} 个Canvas`);
        }
        
        // 定期适度清理
        globalLabelGenerator.dispose();
        
        // 手动提示垃圾回收
        if (window.gc) {
          window.gc();
        }
      }
    } catch (error) {
      console.error('内存管理出错:', error);
    }
  }, MEMORY_CLEANUP_INTERVAL);
  
  console.log('内存管理系统已启动');
};

// 停止内存管理
const stopMemoryManagement = () => {
  if (memoryCleanupInterval) {
    clearInterval(memoryCleanupInterval);
    memoryCleanupInterval = null;
    console.log('内存管理系统已停止');
  }
};

// 安全更新Billboard图像 - 支持ImageBitmap和Canvas
const safeUpdateBillboardImage = (billboard, newImageSource, labelId) => {
    try {
        if (!billboard || (billboard.isDestroyed && billboard.isDestroyed())) {
            return false;
        }
        
        // 检查图像源有效性
        if (!newImageSource) {
            console.warn(`无效的图像源，跳过更新: ${labelId}`);
            return false;
        }
        
        // 对Canvas进行额外检查
        if (newImageSource instanceof HTMLCanvasElement) {
            if (newImageSource.width === 0 || newImageSource.height === 0) {
                console.warn(`无效的Canvas尺寸，跳过更新: ${labelId}`);
                return false;
            }
        }
        
        // 立即更新Billboard图像（仅处理Canvas）
        billboard.image = newImageSource;
        
        // Canvas不需要特殊的清理逻辑，只需要确保引用正确保存
        
        // 只有Canvas需要保存引用以供监控
        if (newImageSource instanceof HTMLCanvasElement) {
            labelCanvasRefs.set(labelId, newImageSource);
        }
        
        return true;
    } catch (error) {
        console.warn(`更新Billboard图像失败 (${labelId}):`, error);
        return false;
    }
};

// 检查标牌是否正在创建中
const isLabelBeingCreated = (labelId) => {
    return labelCreationLocks.has(labelId);
};

// 设置标牌创建锁
const setLabelCreationLock = (labelId) => {
    labelCreationLocks.set(labelId, Date.now());
    // 30秒后自动释放锁，防止死锁
    setTimeout(() => {
        labelCreationLocks.delete(labelId);
    }, 30000);
};

// 释放标牌创建锁
const releaseLabelCreationLock = (labelId) => {
    labelCreationLocks.delete(labelId);
};

// 创建文字军牌的函数 - 使用Canvas动态生成
const createFllowDialog = async (insData, position, id, name, _num, imgUrl, isShow) => {
    const labelId = id + '_canvasLabel';
    
    // 检查是否正在创建中，防止重复创建
    if (isLabelBeingCreated(labelId)) {
        console.log(`标牌 ${labelId} 正在创建中，跳过重复创建`);
        return null;
    }
    
    // 检查标牌是否已存在且有效
    const existingLabel = instanceLabels.get(labelId);
    if (existingLabel && !existingLabel.isDestroyed()) {
        console.log(`标牌 ${labelId} 已存在且有效，跳过创建`);
        return existingLabel;
    }
    
    // 设置创建锁
    setLabelCreationLock(labelId);
    
    try {
        // 确保标牌生成器已初始化
        const labelGenerator = initLabelGenerator();
        if (!labelGenerator || !window.$viewer) {
            console.warn('标牌生成器或viewer未初始化');
            releaseLabelCreationLock(labelId);
            return null;
        }

        const billboardCollection = store.getters.getBillboardCollection;

        // 安全清理可能存在的旧标牌
        if (existingLabel) {
            try {
                billboardCollection.remove(existingLabel);
                instanceLabels.delete(labelId);
                labelCanvasRefs.delete(labelId);
                labelStates.delete(labelId);
                store.commit('REMOVE_PrimitiveModel', labelId);
            } catch (cleanupError) {
                console.warn(`清理旧标牌失败 (${labelId}):`, cleanupError);
            }
        }

        // 确定样式和状态
        const campName = insData.agentCamp || '';
        const style = campName.includes('红') ? 'military' : 'modern';
        const healthPoint = insData.healthPoint || 100;
        const status = healthPoint > 80 ? 'success' : 
                      healthPoint > 50 ? 'normal' : 
                      healthPoint > 20 ? 'warning' : 'error';

        // 准备自定义参数
        const customParams = [];
        
        // 添加坐标信息
        if (position) {
            const cartographic = Cesium.Cartographic.fromCartesian(position);
            const longitude = Cesium.Math.toDegrees(cartographic.longitude);
            const latitude = Cesium.Math.toDegrees(cartographic.latitude);
            const height = cartographic.height;
            
            // 格式化经纬度显示，添加方向标识
            const formatCoordinates = (longitude, latitude) => {
                const lonDir = longitude >= 0 ? 'E' : 'W';
                const latDir = latitude >= 0 ? 'N' : 'S';
                const lonStr = Math.abs(longitude).toFixed(6);
                const latStr = Math.abs(latitude).toFixed(6);
                return `${lonStr}°${lonDir}, ${latStr}°${latDir}`;
            };
            
            customParams.push(
                { name: '经纬度（°）', value: formatCoordinates(longitude, latitude) },
                { name: '高度（m）', value: Math.round(height) }
            );
        }

        // 生成标牌配置 - 增大尺寸以显示完整数据
        const labelConfig = {
            title: insData.agentName || insData.title || '未知实例',
            subtitle: insData.instanceName || '',
            customParams: customParams,
            status: status,
            style: style,
            width: 480,
            autoHeight: true,
            iconUrl: imgUrl
        };

        // 生成纹理（最多重试3次）
        let texture = null;
        let retryCount = 0;
        const maxRetries = 3;
        
        while (retryCount < maxRetries && !texture) {
            try {
                texture = await labelGenerator.generateTexture(labelConfig);
                if (!texture || !texture.ready) {
                    throw new Error('纹理生成失败或未就绪');
                }
                break;
            } catch (textureError) {
                retryCount++;
                console.warn(`纹理生成失败 (尝试 ${retryCount}/${maxRetries}):`, textureError);
                
                if (retryCount < maxRetries) {
                    // 等待一段时间后重试
                    await new Promise(resolve => setTimeout(resolve, 100 * retryCount));
                } else {
                    console.error(`标牌 ${labelId} 纹理生成彻底失败`);
                    releaseLabelCreationLock(labelId);
                    return null;
                }
            }
        }

        let imageSource = null;
        
        // 使用Canvas
        if (texture.type === 'canvas' && texture.canvas) {
            imageSource = texture.canvas;
            labelCanvasRefs.set(labelId, texture.canvas);
            console.log(`使用Canvas创建标牌 (${labelId}): ${texture.canvas.width}x${texture.canvas.height}`);
        }
        
        if (!imageSource) {
            console.error(`无法获取有效的图像源: ${labelId}`);
            releaseLabelCreationLock(labelId);
            return null;
        }

        // 创建Billboard标牌
        const billboard = billboardCollection.add({
            position: position,
            image: imageSource,
            scale: 1.0,
            pixelOffset: new Cesium.Cartesian2(0, -50),
            horizontalOrigin: Cesium.HorizontalOrigin.CENTER,
            verticalOrigin: Cesium.VerticalOrigin.BOTTOM,
            id: labelId,
            show: isShow !== false // 默认显示，除非明确设置为false
        });

        // 存储标牌引用和状态
        instanceLabels.set(labelId, billboard);
        labelConfigCache.set(labelId, labelConfig);
        labelCreationTime.set(labelId, Date.now());
        labelContentCache.set(labelId, generateLabelContentKey(labelConfig));
        
        // 设置标牌状态
        labelStates.set(labelId, {
            isHealthy: true,
            lastCheck: Date.now(),
            rebuildCount: 0,
            position: position
        });
        
        store.commit('SET_PrimitiveModel', { key: labelId, value: billboard });

        // 启动监控系统（如果还没启动）
        if (!labelMonitorInterval) {
            startLabelMonitoring();
        }

        console.log(`标牌创建成功: ${labelId}`);
        releaseLabelCreationLock(labelId);
        return billboard;

    } catch (error) {
        console.error(`创建Canvas标牌失败 (${labelId}):`, error);
        releaseLabelCreationLock(labelId);
        return null;
    }
};

// GPU优化的标牌更新系统
const updateQueue = new Map(); // 更新队列
let isProcessingUpdates = false;
const MAX_UPDATES_PER_FRAME = Math.max(
    1,
    Math.floor(readPositiveEnvNumber('VITE_LAVIC_LABEL_UPDATES_PER_FRAME', 3))
); // 每帧处理多个标牌更新，避免多实例运行时积压

// 节流更新函数 - 增强版本
const throttledUpdate = (labelId, updates) => {
    const now = Date.now();
    const lastUpdate = labelUpdateThrottle.get(labelId) || 0;
    
    // 如果更新太频繁，跳过本次更新
    if (now - lastUpdate < LABEL_UPDATE_MIN_INTERVAL_MS) {
        return;
    }
    
    labelUpdateThrottle.set(labelId, now);
    
    // 将更新请求加入队列
    updateQueue.set(labelId, {
        updates: updates,
        timestamp: now
    });
    
    // 启动处理循环
    if (!isProcessingUpdates) {
        processUpdateQueue();
    }
};

// 处理更新队列 - 优化版本
const processUpdateQueue = () => {
    if (updateQueue.size === 0) {
        isProcessingUpdates = false;
        return;
    }
    
    isProcessingUpdates = true;
    let processed = 0;
    
    // 每次处理限定数量的更新
    const entries = Array.from(updateQueue.entries()).slice(0, MAX_UPDATES_PER_FRAME);
    
    const processNext = async () => {
        if (processed >= entries.length) {
            // 继续处理剩余的更新，增加处理间隔
            setTimeout(processUpdateQueue, LABEL_UPDATE_INTERVAL_MS);
            return;
        }
        
        const [labelId, updateData] = entries[processed];
        updateQueue.delete(labelId);
        
        try {
            await performLabelUpdate(labelId, updateData.updates);
        } catch (error) {
            console.warn(`标牌更新失败 (${labelId}):`, error);
        }
        
        processed++;
        
        // 使用requestAnimationFrame确保不阻塞主线程
        requestAnimationFrame(processNext);
    };
    
    processNext();
};

// 执行实际的标牌更新 - 增强版本
const performLabelUpdate = async (fullLabelId, updates) => {
    // 检查是否正在创建中
    if (isLabelBeingCreated(fullLabelId)) {
        return;
    }
    
    const labelGenerator = initLabelGenerator();
    if (!labelGenerator) return;

    const existingLabel = instanceLabels.get(fullLabelId);
    
    if (!existingLabel || existingLabel.isDestroyed()) {
        console.warn(`标牌不存在或已销毁: ${fullLabelId}`);
        return;
    }
    
    if (updates) {
        // 获取原有配置
        const originalConfig = labelConfigCache.get(fullLabelId) || {
            style: 'modern',
            status: 'normal',
            width: 480,
            autoHeight: true
        };
        
        // 合并配置
        const updateConfig = {
            ...originalConfig,
            ...updates
        };
        
        // 检查内容变化
        const contentKey = generateLabelContentKey(updateConfig);
        const lastContentKey = labelContentCache.get(fullLabelId);
        
        // 只有内容真正变化时才更新
        if (contentKey !== lastContentKey) {
            try {
                // 使用GPU优化的纹理生成
                const texture = await labelGenerator.generateTexture(updateConfig);
                
                if (texture && texture.ready && texture.canvas) {
                    const success = safeUpdateBillboardImage(existingLabel, texture.canvas, fullLabelId);
                    
                    if (success) {
                        labelContentCache.set(fullLabelId, contentKey);
                        labelConfigCache.set(fullLabelId, updateConfig);
                        labelCreationTime.set(fullLabelId, Date.now());
                        labelCanvasRefs.set(fullLabelId, texture.canvas);
                        
                        // 更新标牌状态
                        const state = labelStates.get(fullLabelId) || {};
                        labelStates.set(fullLabelId, {
                            ...state,
                            isHealthy: true,
                            lastCheck: Date.now()
                        });
                        
                        console.log(`标牌更新成功: ${fullLabelId}`);
                    }
                } else {
                    console.warn(`GPU优化纹理生成失败 (${fullLabelId})`);
                }
            } catch (error) {
                console.warn(`GPU优化标牌更新失败 (${fullLabelId}):`, error);
                // 不删除缓存，避免频繁重试
            }
        }
    }
};

// 更新标牌内容 - GPU优化版本
const updateFllowDialog = async (id, updates) => {
    const fullLabelId = id + '_canvasLabel';
    
    // 检查标牌是否存在
    const existingLabel = instanceLabels.get(fullLabelId);
    if (!existingLabel || existingLabel.isDestroyed()) {
        console.warn(`尝试更新不存在的标牌: ${fullLabelId}`);
        return;
    }
    
    // 检查GPU负载，如果过高则使用节流
    const labelGenerator = initLabelGenerator();
    if (labelGenerator && labelGenerator.gpuLoad > 70) {
        throttledUpdate(fullLabelId, updates);
    } else {
        // GPU负载正常，但仍使用节流避免过于频繁的更新
        throttledUpdate(fullLabelId, updates);
    }
};

// 批量创建标牌
const batchCreateFllowDialog = async (instanceList) => {
    const results = [];
    for (const instance of instanceList) {
        try {
            const result = await createFllowDialog(
                instance.data,
                instance.position,
                instance.id,
                instance.name,
                0,
                instance.imgUrl,
                instance.isShow
            );
            results.push(result);
            
            // 在批量创建时添加短暂延迟，避免同时创建太多
            await new Promise(resolve => setTimeout(resolve, 10));
        } catch (error) {
            console.error(`批量创建标牌失败 (${instance.id}):`, error);
            results.push(null);
        }
    }
    return results;
};

// 清理所有标牌
const clearAllFllowDialogs = () => {
    
    const billboardCollection = store.getters.getBillboardCollection;
    
    // 清理所有标牌实例，包括ImageBitmap资源
    instanceLabels.forEach((billboard, labelId) => {
        try {
            // 清理ImageBitmap资源
            if (billboard.image instanceof ImageBitmap && billboard.image.close) {
                try {
                    billboard.image.close();
                } catch (closeError) {
                    console.warn(`释放ImageBitmap失败 (${labelId}):`, closeError);
                }
            }
            
            billboardCollection.remove(billboard);
            store.commit('REMOVE_PrimitiveModel', labelId);
        } catch (error) {
            console.warn(`清理标牌失败 (${labelId}):`, error);
        }
    });
    
    // 清理所有缓存和状态
    instanceLabels.clear();
    labelContentCache.clear();
    labelConfigCache.clear();
    labelCreationTime.clear();
    labelCanvasRefs.clear();
    labelStates.clear();
    labelCreationLocks.clear();
    labelUpdateThrottle.clear();
    rebuildCooldown.clear();
    
    // 停止监控
    stopLabelMonitoring();
    stopMemoryManagement();
    
    // 清理Canvas生成器
    if (globalLabelGenerator) {
        globalLabelGenerator.dispose();
        globalLabelGenerator = null;
    }
};

// 启动标牌监控系统 - 优化版本，减少不必要的重建
const startLabelMonitoring = () => {
    if (labelMonitorInterval) return;
    
    labelMonitorInterval = setInterval(() => {
        try {
            if (!globalLabelGenerator) return;
            
            const currentTime = Date.now();
            let rebuiltCount = 0;
            let checkedCount = 0;
        
            // 检查所有标牌，但减少检查频率
            instanceLabels.forEach((billboard, labelId) => {
                try {
                    checkedCount++;
                    
                    // 检查Billboard是否存在且有效
                    if (!billboard || (billboard.isDestroyed && billboard.isDestroyed())) {
                        return;
                    }
                    
                    // 获取标牌状态
                    const state = labelStates.get(labelId) || {};
                    
                    // 检查重建冷却期
                    const lastRebuild = rebuildCooldown.get(labelId) || 0;
                    if (currentTime - lastRebuild < REBUILD_COOLDOWN_TIME) {
                        return; // 还在冷却期内，跳过检查
                    }
                    
                    // 检查Canvas引用
                    const canvasRef = labelCanvasRefs.get(labelId);
                    if (!canvasRef) {
                        console.warn(`Canvas引用丢失: ${labelId}`);
                        // 标记需要重建，但不立即执行
                        state.needsRebuild = true;
                        labelStates.set(labelId, state);
                        return;
                    }
                    
                    // 降低损坏检测的敏感度，只检查明显的问题
                    if (globalLabelGenerator.isCanvasDamaged && globalLabelGenerator.isCanvasDamaged(canvasRef)) {
                        console.warn(`检测到Canvas严重损坏: ${labelId}`);
                        
                        // 增加重建计数
                        state.rebuildCount = (state.rebuildCount || 0) + 1;
                        
                        // 如果重建次数过多，暂停重建
                        if (state.rebuildCount > 3) {
                            console.warn(`标牌 ${labelId} 重建次数过多，暂停重建`);
                            labelStates.set(labelId, { ...state, disabled: true });
                            return;
                        }
                        
                        rebuildLabel(labelId, billboard);
                        rebuildCooldown.set(labelId, currentTime);
                        rebuiltCount++;
                    }
                    
                    // 更新健康状态
                    labelStates.set(labelId, {
                        ...state,
                        isHealthy: true,
                        lastCheck: currentTime,
                        needsRebuild: false
                    });
                    
                } catch (error) {
                    console.warn(`监控标牌时出错 (${labelId}):`, error);
                }
            });
            
            if (rebuiltCount > 0) {
                console.log(`标牌监控报告: 检查 ${checkedCount} 个标牌，重建 ${rebuiltCount} 个标牌`);
            }
            
        } catch (error) {
            console.error('标牌监控系统出错:', error);
        }
    }, MONITOR_INTERVAL);
    
    console.log('标牌监控系统已启动');
};

// 重建损坏的标牌 - 优化版本
const rebuildLabel = async (labelId, billboard) => {
    try {
        const config = labelConfigCache.get(labelId);
        if (!config || !globalLabelGenerator) {
            console.warn(`无法重建标牌 ${labelId}: 缺少配置或生成器`);
            return false;
        }
        
        console.log(`开始重建标牌 ${labelId}...`);
        
        // 确保配置包含正确的尺寸
        const rebuildConfig = {
            ...config,
            width: config.width || 480,
            autoHeight: true
        };
        
        // 重新生成纹理（带重试机制）
        let texture = null;
        let retryCount = 0;
        const maxRetries = 2;
        
        while (retryCount < maxRetries && !texture) {
            try {
                texture = await globalLabelGenerator.generateTexture(rebuildConfig);
                if (texture && texture.canvas) {
                    break;
                }
            } catch (textureError) {
                retryCount++;
                console.warn(`重建纹理失败 (尝试 ${retryCount}/${maxRetries}):`, textureError);
                if (retryCount < maxRetries) {
                    await new Promise(resolve => setTimeout(resolve, 200));
                }
            }
        }
        
        if (texture && texture.canvas) {
            const success = safeUpdateBillboardImage(billboard, texture.canvas, labelId);
            
            if (success) {
                // 更新缓存和引用
                labelConfigCache.set(labelId, rebuildConfig);
                labelCanvasRefs.set(labelId, texture.canvas);
                labelCreationTime.set(labelId, Date.now());
                
                // 更新状态
                const state = labelStates.get(labelId) || {};
                labelStates.set(labelId, {
                    ...state,
                    isHealthy: true,
                    lastCheck: Date.now(),
                    needsRebuild: false
                });
                
                console.log(`标牌重建成功: ${labelId}`);
                return true;
            }
        } else {
            console.warn(`纹理生成失败: ${labelId}`);
        }
        
    } catch (error) {
        console.error(`重建标牌失败 (${labelId}):`, error);
    }
    return false;
};

// 停止标牌监控
const stopLabelMonitoring = () => {
    if (labelMonitorInterval) {
        clearInterval(labelMonitorInterval);
        labelMonitorInterval = null;
    }
};

// 获取标牌统计信息 - 增强版本
const getLabelStats = () => {
    const stats = {
        totalLabels: instanceLabels.size,
        canvasRefs: labelCanvasRefs.size,
        contentCache: labelContentCache.size,
        configCache: labelConfigCache.size,
        monitoringActive: !!labelMonitorInterval,
        memoryManagementActive: !!memoryCleanupInterval,
        creationLocks: labelCreationLocks.size,
        updateQueue: updateQueue.size,
        throttleCache: labelUpdateThrottle.size,
        rebuildCooldowns: rebuildCooldown.size
    };
    
    // 统计标牌状态
    let healthyCount = 0;
    let unhealthyCount = 0;
    let disabledCount = 0;
    
    labelStates.forEach((state) => {
        if (state.disabled) {
            disabledCount++;
        } else if (state.isHealthy) {
            healthyCount++;
        } else {
            unhealthyCount++;
        }
    });
    
    stats.labelHealth = {
        healthy: healthyCount,
        unhealthy: unhealthyCount,
        disabled: disabledCount
    };
    
    if (globalLabelGenerator) {
        stats.generatorStats = globalLabelGenerator.getStats();
    }
    
    return stats;
};

// 测试标牌生成器 - 用于调试
const testLabelGenerator = () => {
    const labelGenerator = initLabelGenerator();
    if (labelGenerator && labelGenerator.testCanvasOrientation) {
        return labelGenerator.testCanvasOrientation();
    }
    return null;
};

// 创建简易标牌 - 使用Cesium原生标签和图标
const createSimpleInstanceLabel = (insData, position, id, imgUrl, showIcon = true, showText = true) => {
    try {
        // 保持与原标牌ID格式的兼容性
        const labelId = id + '_canvasLabel'; // 使用与原复杂标牌相同的后缀
        const iconId = id + '_icon';
        
        // 获取标签和图标集合
        const labelCollection = store.getters.getLabelPrimitiveColl;
        const billboardCollection = store.getters.getBillboardCollection;
        
        if (!labelCollection || !billboardCollection) {
            console.warn('标签或图标集合未初始化');
            return null;
        }
        
        // 计算位置信息
        let heightText = '0m';
        // let coordsText = '';
        
        // if (position) {
        //     const cartographic = Cesium.Cartographic.fromCartesian(position);
        //     const height = Math.round(cartographic.height);
        //     heightText = `${height}m`;
            
        //     const longitude = Cesium.Math.toDegrees(cartographic.longitude);
        //     const latitude = Cesium.Math.toDegrees(cartographic.latitude);
        //     coordsText = `${longitude.toFixed(4)}°, ${latitude.toFixed(4)}°`;
        // }
        
        // 构建显示文本
        const instanceName = insData.agentName || insData.agentId || '未知实例';
        const heading = '0°'; // 默认朝向
        const speed = '0 m/s'; // 默认速度
        
                 const displayText = `${instanceName}
朝向：${heading}
高度：${heightText}
速度：${speed}`;
         
         // 坐标: ${coordsText}
        
        let iconBillboard = null;
        let offsetX = 0;
        
        // 检查是否有军标图标URL，如果有则创建图标
        if (imgUrl && imgUrl !== "/public/img/undefined.png") {
            try {
                iconBillboard = billboardCollection.add({
                    position: position,
                    image: imgUrl,
                    scale: 0.3,
                    pixelOffset: new Cesium.Cartesian2(-20, -60), // 图标位置偏移
                    horizontalOrigin: Cesium.HorizontalOrigin.CENTER,
                    verticalOrigin: Cesium.VerticalOrigin.CENTER,
                    id: iconId,
                    show: showIcon // 根据参数控制图标显示
                });
                
                // 存储图标引用
                store.commit('SET_PrimitiveModel', { key: iconId, value: iconBillboard });
                
                // 有图标时，文字标签需要向右偏移
                offsetX = 20;
                
                console.log(`军标图标创建成功: ${iconId}`);
            } catch (error) {
                console.warn(`创建军标图标失败: ${iconId}`, error);
            }
        }
        
                          // 创建文字标签
         const textLabel = labelCollection.add({
             position: position,
             text: displayText,
             fillColor: Cesium.Color.fromCssColorString('#1FFFFF'),
             backgroundColor: Cesium.Color.BLACK.withAlpha(0.6),
             font: 'bold 16px Microsoft YaHei, Arial, sans-serif',
             style: Cesium.LabelStyle.FILL_AND_OUTLINE,
             outlineWidth: 1,
             outlineColor: Cesium.Color.BLACK,
             pixelOffset: new Cesium.Cartesian2(offsetX, -30), // 文字标签位置偏移
             horizontalOrigin: Cesium.HorizontalOrigin.LEFT,
             verticalOrigin: Cesium.VerticalOrigin.BOTTOM,
             id: labelId,
             show: showText, // 根据参数控制文字显示
             eyeOffset: new Cesium.Cartesian3(0, 0, -100), // 确保标签在模型前面显示
             translucencyByDistance: new Cesium.NearFarScalar(1.5e2, 1.0, 1.5e8, 0.0), // 距离透明度控制
             scaleByDistance: new Cesium.NearFarScalar(1.5e2, 1.0, 1.5e8, 0.5) // 距离缩放控制
         });
        
        // 存储标签引用
        store.commit('SET_PrimitiveModel', { key: labelId, value: textLabel });
        
        
        // 返回创建的组件
        return {
            label: textLabel,
            icon: iconBillboard,
            labelId: labelId,
            iconId: iconId
        };
        
    } catch (error) {
        console.error(`创建简易实例标签失败 (${id}):`, error);
        return null;
    }
};

// 更新简易标牌信息
const updateSimpleInstanceLabel = (id, updates) => {
    try {
        // 处理ID格式 - 如果已经包含后缀，直接使用；否则添加后缀
        let labelId, iconId;
        if (id.includes('_canvasLabel')) {
            labelId = id;
            iconId = id.replace('_canvasLabel', '_icon');
        } else if (id.includes('dialogPosition')) {
            labelId = id + '_canvasLabel';
            iconId = id + '_icon';
        } else {
            labelId = id + 'dialogPosition_canvasLabel';
            iconId = id + 'dialogPosition_icon';
        }
        
        const label = store.getters.getPrimitiveModel.get(labelId);
        
        if (!label) {
            console.warn(`标签不存在: ${labelId}`);
            return false;
        }
        
        // 更新标签文本
        if (updates.text) {
            label.text = updates.text;
        }
        
        // 更新位置
        if (updates.position) {
            label.position = updates.position;
            
            // 同时更新图标位置（如果存在）
            const icon = store.getters.getPrimitiveModel.get(iconId);
            if (icon) {
                icon.position = updates.position;
            }
        }
        
        // 更新显示状态
        if (updates.show !== undefined) {
            label.show = updates.show;
            
            // 同时更新图标显示状态（如果存在）
            const icon = store.getters.getPrimitiveModel.get(iconId);
            if (icon) {
                icon.show = updates.show;
            }
        }
        
        // 分别控制文字显示状态
        if (updates.showText !== undefined) {
            label.show = updates.showText;
        }
        
        // 分别控制图标显示状态
        if (updates.showIcon !== undefined) {
            const icon = store.getters.getPrimitiveModel.get(iconId);
            if (icon) {
                icon.show = updates.showIcon;
            }
        }
        
        return true;
        
    } catch (error) {
        console.error(`更新简易实例标签失败 (${id}):`, error);
        return false;
    }
};

// 移除简易标牌
const removeSimpleInstanceLabel = (id) => {
    try {
        const labelId = id + '_canvasLabel';
        const iconId = id + '_icon';
        
        const labelCollection = store.getters.getLabelPrimitiveColl;
        const billboardCollection = store.getters.getBillboardCollection;
        
        // 移除标签
        const label = store.getters.getPrimitiveModel.get(labelId);
        if (label && labelCollection) {
            labelCollection.remove(label);
            store.commit('REMOVE_PrimitiveModel', labelId);
        }
        
        // 移除图标
        const icon = store.getters.getPrimitiveModel.get(iconId);
        if (icon && billboardCollection) {
            billboardCollection.remove(icon);
            store.commit('REMOVE_PrimitiveModel', iconId);
        }
        
        console.log(`简易实例标签已移除: ${id}`);
        return true;
        
    } catch (error) {
        console.error(`移除简易实例标签失败 (${id}):`, error);
        return false;
    }
};

// ================== 感知域绘制相关函数 ==================

// 数学工具函数
class MathUtils {
    // 向量叉积
    static cross (a, b) {
        return [
            a[1] * b[2] - a[2] * b[1],
            a[2] * b[0] - a[0] * b[2],
            a[0] * b[1] - a[1] * b[0]
        ];
    }

    // 向量点积
    static dot (a, b) {
        return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
    }

    // 向量归一化
    static normalize (vec) {
        const length = Math.sqrt(vec[0] * vec[0] + vec[1] * vec[1] + vec[2] * vec[2]);
        if (length === 0) return [0, 0, 0];
        return [vec[0] / length, vec[1] / length, vec[2] / length];
    }

    // 向量长度
    static magnitude (vec) {
        return Math.sqrt(vec[0] * vec[0] + vec[1] * vec[1] + vec[2] * vec[2]);
    }

    // 向量加法
    static add (a, b) {
        return [a[0] + b[0], a[1] + b[1], a[2] + b[2]];
    }

    // 向量减法
    static subtract (a, b) {
        return [a[0] - b[0], a[1] - b[1], a[2] - b[2]];
    }

    // 向量数乘
    static multiply (vec, scalar) {
        return [vec[0] * scalar, vec[1] * scalar, vec[2] * scalar];
    }

    // 矩阵与向量相乘 (3x3矩阵 * 3x1向量)
    static matrixVectorMultiply (matrix, vector) {
        return [
            matrix[0][0] * vector[0] + matrix[0][1] * vector[1] + matrix[0][2] * vector[2],
            matrix[1][0] * vector[0] + matrix[1][1] * vector[1] + matrix[1][2] * vector[2],
            matrix[2][0] * vector[0] + matrix[2][1] * vector[1] + matrix[2][2] * vector[2]
        ];
    }

    // 生成线性间隔数组 (类似MATLAB的linspace)
    static linspace (start, end, num) {
        const result = [];
        const step = (end - start) / (num - 1);
        for (let i = 0; i < num; i++) {
            result.push(start + i * step);
        }
        return result;
    }

    // 球坐标转笛卡尔坐标
    static sphericalToCartesian (spherical) {
        const [phi, theta, r] = spherical; // phi: 方位角, theta: 仰角, r: 半径
        const phiRad = Cesium.Math.toRadians(phi);
        const thetaRad = Cesium.Math.toRadians(theta);
        
        return [
            r * Math.cos(thetaRad) * Math.cos(phiRad),
            r * Math.cos(thetaRad) * Math.sin(phiRad),
            r * Math.sin(thetaRad)
        ];
    }

    // 笛卡尔坐标转球坐标
    static cartesianToSpherical (cartesian) {
        const [x, y, z] = cartesian;
        const r = Math.sqrt(x * x + y * y + z * z);
        const phi = Math.atan2(y, x) * 180 / Math.PI; // 方位角(度)
        const theta = Math.asin(z / r) * 180 / Math.PI; // 仰角(度)
        
        return [phi, theta, r];
    }

    // 经纬高转笛卡尔坐标 (考虑地球半径)
    static geodeticToCartesian (longitude, latitude, height) {
        const position = Cesium.Cartesian3.fromDegrees(longitude, latitude, height);
        return [position.x, position.y, position.z];
    }

    // 笛卡尔坐标转经纬高
    static cartesianToGeodetic (cartesian) {
        const position = new Cesium.Cartesian3(cartesian[0], cartesian[1], cartesian[2]);
        const cartographic = Cesium.Cartographic.fromCartesian(position);
        return [
            Cesium.Math.toDegrees(cartographic.longitude),
            Cesium.Math.toDegrees(cartographic.latitude),
            cartographic.height
        ];
    }

    // 向量绕轴旋转 (罗德里格旋转公式)
    static rotateVector (vector, axis, angleRad) {
        const normalizedAxis = this.normalize(axis);
        const cosTheta = Math.cos(angleRad);
        const sinTheta = Math.sin(angleRad);
        
        const crossProduct = this.cross(normalizedAxis, vector);
        const dotProduct = this.dot(normalizedAxis, vector);
        
        return this.add(
            this.add(
                this.multiply(vector, cosTheta),
                this.multiply(crossProduct, sinTheta)
            ),
            this.multiply(normalizedAxis, dotProduct * (1 - cosTheta))
        );
    }
}

// 感知域射线类
class SenseRay {
    constructor () {
        this.nSegments = 0;
        this.rayLengthStart = 0;
        this.rayLengthEnd = 0;
        this.rayLengths = [];
        
        // 基础坐标相关
        this.baseRaySphPos = [0, 0, 0];
        this.baseRayCartPos = [0, 0, 0];
        this.baseRayCartPosT = [0, 0, 0]; // 转置后的行向量
        
        // 切线向量
        this.tangentU = [0, 0, 0];
        this.tangentV = [0, 0, 0];
        this.tangentW = [0, 0, 0];
        
        // 转换矩阵 (3x3)
        this.transformation = [
            [0, 0, 0],
            [0, 0, 0],
            [0, 0, 0]
        ];
        
        // 射线相关
        this.sphCoordRay = [0, 0, 0];
        this.rayLocalCoordUnit = [0, 0, 0];
        this.transformed = [0, 0, 0];
        this.rayGlobalBase = [0, 0, 0];
        
        // 结果存储
        this.spaceCartCoordsEx = [];
        this.spaceSphCoordsEx = [];
        this.spaceRayVolumeCartCoords = [];
        this.spaceRayVolumeSphCoords = [];
    }

    // 初始化事件段 (对应C++的senseStaticInitEventSegments)
    senseStaticInitEventSegments (locationSphCoord, rayLengthStart, rayLengthEnd, nSegments) {
        this.batchAllocateSpaceIndex(nSegments);
        
        // 更新射线长度参数
        if (Math.abs(this.rayLengthStart - rayLengthStart) > 1e-6 || 
            Math.abs(this.rayLengthEnd - rayLengthEnd) > 1e-6 || 
            this.nSegments !== nSegments) {
            
            this.rayLengthStart = rayLengthStart;
            this.rayLengthEnd = rayLengthEnd;
            this.rayLengths = MathUtils.linspace(rayLengthStart, rayLengthEnd, nSegments);
        }
        
        // 设置基础球坐标位置
        this.baseRaySphPos = [...locationSphCoord];
        
        // 将球坐标转换为笛卡尔坐标
        this.baseRayCartPos = MathUtils.sphericalToCartesian(this.baseRaySphPos);
        this.baseRayCartPosT = [...this.baseRayCartPos]; // 转置(在1D数组中等同于复制)
        
        // 计算切线向量
        // tangentV = cross([0,0,1], baseRayCartPos)
        this.tangentV = MathUtils.cross([0, 0, 1], this.baseRayCartPos);
        this.tangentV = MathUtils.normalize(this.tangentV);
        
        // tangentU = cross(tangentV, baseRayCartPos)
        this.tangentU = MathUtils.cross(this.tangentV, this.baseRayCartPos);
        this.tangentU = MathUtils.normalize(this.tangentU);
        
        // tangentW = baseRayCartPos (normalized)
        this.tangentW = MathUtils.normalize(this.baseRayCartPos);
        
        // 构建转换矩阵
        this.transformation[0] = [-this.tangentU[0], -this.tangentU[1], -this.tangentU[2]];
        this.transformation[1] = [-this.tangentV[0], -this.tangentV[1], -this.tangentV[2]];
        this.transformation[2] = [this.tangentW[0], this.tangentW[1], this.tangentW[2]];
    }

    // 分配空间索引 (对应C++的_batchAllocateSpaceIndex)
    batchAllocateSpaceIndex (nSegments) {
        if (this.nSegments < nSegments) {
            this.nSegments = nSegments;
            this.spaceSphCoordsEx = new Array(nSegments);
            this.spaceCartCoordsEx = new Array(nSegments);
        }
        
        // 射线体积有8个顶点
        this.spaceRayVolumeCartCoords = new Array(8);
        this.spaceRayVolumeSphCoords = new Array(8);
    }

    // 静态核心计算 (对应C++的_senseStaticCore)
    senseStaticCore (rayAzimuth, rayElevation) {
        // 构造发射线球坐标
        this.sphCoordRay[0] = -rayAzimuth;  // 注意负号
        this.sphCoordRay[1] = rayElevation;
        this.sphCoordRay[2] = 1.0;
        
        // 转换为笛卡尔坐标
        this.rayLocalCoordUnit = MathUtils.sphericalToCartesian(this.sphCoordRay);
        
        // 应用转换矩阵
        this.transformed = MathUtils.matrixVectorMultiply(this.transformation, this.rayLocalCoordUnit);
        
        // 归一化
        this.rayGlobalBase = MathUtils.normalize(this.transformed);
    }

    // 静态感知计算 (对应C++的senseStatic)
    senseStatic (rayAzimuth, rayElevation) {
        this.senseStaticCore(rayAzimuth, rayElevation);
        
        // 遍历所有段，计算每个点的坐标
        for (let i = 0; i < this.nSegments; i++) {
            // m_spaceCartCoordsExArma[i] = (t_transformed * t_ray_lengths(i) + t_baseRayCartPosT).t()
            const scaledTransformed = MathUtils.multiply(this.transformed, this.rayLengths[i]);
            this.spaceCartCoordsEx[i] = MathUtils.add(scaledTransformed, this.baseRayCartPosT);
            
            // 转换为球坐标
            this.spaceSphCoordsEx[i] = MathUtils.cartesianToSpherical(this.spaceCartCoordsEx[i]);
        }
    }

    // 动态均匀段感知 (对应C++的senseDynamicEvenSegments)
    senseDynamicEvenSegments(locationSphCoord, rayAzimuth, rayElevation, rayLengthStart, rayLengthEnd, nSegments) {
        this.senseStaticInitEventSegments(locationSphCoord, rayLengthStart, rayLengthEnd, nSegments);
        this.senseStatic(rayAzimuth, rayElevation);
    }

    // 获取空间球坐标
    getSpaceSphCoords() {
        return {
            nSegments: this.nSegments,
            coords: this.spaceSphCoordsEx
        };
    }

    // 获取空间笛卡尔坐标
    getSpaceCartCoords () {
        return {
            nSegments: this.nSegments,
            coords: this.spaceCartCoordsEx
        };
    }

    // 计算射线体积的方位角偏移
    rayAzimuthOffset (inputRayElevation, offsetAzimuth, rayAzimuthCenter) {
        const sphCoord = [rayAzimuthCenter, inputRayElevation, 1.0];
        let outputCart = MathUtils.sphericalToCartesian(sphCoord);
        outputCart = MathUtils.normalize(outputCart);
        
        const north = [0, 0, 1];
        let rotAxis1 = MathUtils.cross(outputCart, north);
        
        if (MathUtils.magnitude(rotAxis1) < 1e-6) {
            return [rayAzimuthCenter + offsetAzimuth, inputRayElevation];
        } else {
            rotAxis1 = MathUtils.normalize(rotAxis1);
            const rotAxis2 = MathUtils.normalize(MathUtils.cross(rotAxis1, outputCart));
            const rotationAngle = offsetAzimuth * Math.PI / 180.0;
            outputCart = MathUtils.rotateVector(outputCart, rotAxis2, rotationAngle);
            const outputSph = MathUtils.cartesianToSpherical(outputCart);
            return [outputSph[0], outputSph[1]];
        }
    }

    // 动态射线体积感知 (对应C++的senseDynamicRayVolume)
    senseDynamicRayVolume (locationSphCoord, rayAzimuthCenter, rayAzimuthAparture, 
                         rayElevationCenter, rayElevationAparture, rayLengthStart, rayLengthEnd) {
        
        this.senseStaticInitEventSegments(locationSphCoord, rayLengthStart, rayLengthEnd, 2);
        this.senseStaticVolume(rayAzimuthCenter, rayAzimuthAparture, rayElevationCenter, 
                              rayElevationAparture, rayLengthStart, rayLengthEnd);
    }

    // 静态体积感知 (简化版的senseStaticVolume)
    senseStaticVolume (rayAzimuthCenter, rayAzimuthAparture, rayElevationCenter, 
                     rayElevationAparture, rayLengthStart, rayLengthEnd) {
        
        // 限制孔径范围
        rayAzimuthAparture = Math.max(0, Math.min(180, Math.abs(rayAzimuthAparture)));
        rayElevationAparture = Math.max(0, Math.min(180, Math.abs(rayElevationAparture)));
        
        // 计算半孔径
        const semiAzimuth = rayAzimuthAparture / 2.0;
        const semiElevation = rayElevationAparture / 2.0;
        
        // 标准化方位角中心
        while (rayAzimuthCenter < 0) rayAzimuthCenter += 360;
        while (rayAzimuthCenter > 360) rayAzimuthCenter -= 360;
        
        // 计算仰角范围
        const rayElevationStart = rayElevationCenter - semiElevation;
        const rayElevationEnd = rayElevationCenter + semiElevation;
        
        // 计算四个边界射线
        const rayStartLow = this.rayAzimuthOffset(rayElevationStart, -semiAzimuth, rayAzimuthCenter);
        const rayEndLow = this.rayAzimuthOffset(rayElevationStart, semiAzimuth, rayAzimuthCenter);
        const rayStartHigh = this.rayAzimuthOffset(rayElevationEnd, -semiAzimuth, rayAzimuthCenter);
        const rayEndHigh = this.rayAzimuthOffset(rayElevationEnd, semiAzimuth, rayAzimuthCenter);
        
        // 计算8个体积顶点 (4条边界射线 × 2个距离点)
        const oneRay = (rayAzimuth, rayElevation, iEdge) => {
            // 处理仰角超限情况
            if (rayElevation < -90.0) {
                rayElevation = -180.0 - rayElevation;
                rayAzimuth = rayAzimuth + 180.0;
                if (rayAzimuth > 360.0) rayAzimuth -= 360.0;
            } else if (rayElevation > 90.0) {
                rayElevation = 180.0 - rayElevation;
                rayAzimuth = rayAzimuth + 180.0;
                if (rayAzimuth > 360.0) rayAzimuth -= 360.0;
            }
            
            this.senseStaticCore(rayAzimuth, rayElevation);
            
            // 计算近端和远端点
            const nearPoint = MathUtils.add(
                MathUtils.multiply(this.transformed, rayLengthStart),
                this.baseRayCartPosT
            );
            const farPoint = MathUtils.add(
                MathUtils.multiply(this.transformed, rayLengthEnd),
                this.baseRayCartPosT
            );
            
            this.spaceRayVolumeCartCoords[iEdge * 2] = nearPoint;
            this.spaceRayVolumeCartCoords[iEdge * 2 + 1] = farPoint;
            this.spaceRayVolumeSphCoords[iEdge * 2] = MathUtils.cartesianToSpherical(nearPoint);
            this.spaceRayVolumeSphCoords[iEdge * 2 + 1] = MathUtils.cartesianToSpherical(farPoint);
        };
        
        // 计算4条边界射线的体积点
        oneRay(rayStartLow[0], rayStartLow[1], 0);
        oneRay(rayStartHigh[0], rayStartHigh[1], 1);
        oneRay(rayEndHigh[0], rayEndHigh[1], 2);
        oneRay(rayEndLow[0], rayEndLow[1], 3);
    }

    // 获取射线体积的笛卡尔坐标
    getSpaceRayVolumeCartCoords () {
        return this.spaceRayVolumeCartCoords;
    }

    // 获取射线体积的球坐标
    getSpaceRayVolumeSphCoords () {
        return this.spaceRayVolumeSphCoords;
    }

    // 修复朝向的动态射线体积感知
    senseDynamicRayVolumeFixed (localOrigin, cesiumPosition, rayAzimuthCenter, rayAzimuthAparture,
                              rayElevationCenter, rayElevationAparture, rayLengthStart, rayLengthEnd) {
        
        // 获取地球表面朝向矩阵
        const eastNorthUpTransform = Cesium.Transforms.eastNorthUpToFixedFrame(cesiumPosition);
        
        // 限制孔径范围
        rayAzimuthAparture = Math.max(0, Math.min(180, Math.abs(rayAzimuthAparture)));
        rayElevationAparture = Math.max(0, Math.min(180, Math.abs(rayElevationAparture)));
        
        // 计算半孔径
        const semiAzimuth = rayAzimuthAparture / 2.0;
        const semiElevation = rayElevationAparture / 2.0;
        
        // 标准化方位角中心
        while (rayAzimuthCenter < 0) rayAzimuthCenter += 360;
        while (rayAzimuthCenter > 360) rayAzimuthCenter -= 360;
        
        // 计算仰角范围
        const rayElevationStart = rayElevationCenter - semiElevation;
        const rayElevationEnd = rayElevationCenter + semiElevation;
        
        // 计算四个角落的方位角和仰角
        const corners = [
            { azimuth: rayAzimuthCenter - semiAzimuth, elevation: rayElevationStart },
            { azimuth: rayAzimuthCenter + semiAzimuth, elevation: rayElevationStart },
            { azimuth: rayAzimuthCenter + semiAzimuth, elevation: rayElevationEnd },
            { azimuth: rayAzimuthCenter - semiAzimuth, elevation: rayElevationEnd }
        ];
        
        // 计算8个体积顶点 (4个角 × 2个距离)
        this.spaceRayVolumeCartCoords = new Array(8);
        
        corners.forEach((corner, index) => {
            // 将角度转换为弧度
            const azimuthRad = Cesium.Math.toRadians(corner.azimuth);
            const elevationRad = Cesium.Math.toRadians(corner.elevation);
            
            // 计算本地方向向量 (ENU坐标系，修正方位角定义)
            // 方位角从正北开始顺时针计算，转换为标准数学角度（从正东开始逆时针）
            const mathAngleRad = Cesium.Math.toRadians(90 - corner.azimuth);
            const localDirection = new Cesium.Cartesian3(
                Math.cos(elevationRad) * Math.cos(mathAngleRad),  // East (X轴)
                Math.cos(elevationRad) * Math.sin(mathAngleRad),  // North (Y轴)
                Math.sin(elevationRad)                            // Up (Z轴)
            );
            
            // 转换到世界坐标系
            const worldDirection = Cesium.Matrix4.multiplyByPointAsVector(
                eastNorthUpTransform, 
                localDirection, 
                new Cesium.Cartesian3()
            );
            
            // 归一化方向向量
            Cesium.Cartesian3.normalize(worldDirection, worldDirection);
            
            // 计算近端点
            const nearPoint = new Cesium.Cartesian3();
            Cesium.Cartesian3.multiplyByScalar(worldDirection, rayLengthStart, nearPoint);
            Cesium.Cartesian3.add(cesiumPosition, nearPoint, nearPoint);
            
            // 计算远端点
            const farPoint = new Cesium.Cartesian3();
            Cesium.Cartesian3.multiplyByScalar(worldDirection, rayLengthEnd, farPoint);
            Cesium.Cartesian3.add(cesiumPosition, farPoint, farPoint);
            
            // 存储为数组格式以兼容现有代码
                         this.spaceRayVolumeCartCoords[index * 2] = [nearPoint.x, nearPoint.y, nearPoint.z];
             this.spaceRayVolumeCartCoords[index * 2 + 1] = [farPoint.x, farPoint.y, farPoint.z];
         });
     }

     // 生成中心射线（修复朝向）
     generateCenterRayFixed(cesiumPosition, rayAzimuthCenter, rayElevationCenter, 
                           rayLengthStart, rayLengthEnd, nSegments) {
        
        // 获取地球表面朝向矩阵
        const eastNorthUpTransform = Cesium.Transforms.eastNorthUpToFixedFrame(cesiumPosition);
        
        // 将角度转换为弧度
        const azimuthRad = Cesium.Math.toRadians(rayAzimuthCenter);
        const elevationRad = Cesium.Math.toRadians(rayElevationCenter);
        
        // 计算本地方向向量 (ENU坐标系，修正方位角定义)
        // 方位角从正北开始顺时针计算，转换为标准数学角度（从正东开始逆时针）
        const mathAngleRad = Cesium.Math.toRadians(90 - rayAzimuthCenter);
        const localDirection = new Cesium.Cartesian3(
            Math.cos(elevationRad) * Math.cos(mathAngleRad),  // East (X轴)
            Math.cos(elevationRad) * Math.sin(mathAngleRad),  // North (Y轴)
            Math.sin(elevationRad)                            // Up (Z轴)
        );
        
        // 转换到世界坐标系
        const worldDirection = Cesium.Matrix4.multiplyByPointAsVector(
            eastNorthUpTransform, 
            localDirection, 
            new Cesium.Cartesian3()
        );
        
        // 归一化方向向量
        Cesium.Cartesian3.normalize(worldDirection, worldDirection);
        
        // 生成射线上的点
        const positions = [];
        const distances = MathUtils.linspace(rayLengthStart, rayLengthEnd, nSegments);
        
        distances.forEach(distance => {
            const point = new Cesium.Cartesian3();
            Cesium.Cartesian3.multiplyByScalar(worldDirection, distance, point);
            Cesium.Cartesian3.add(cesiumPosition, point, point);
            positions.push(point);
        });
        
        return positions;
     }
}

// 感知域绘制函数
const createSenseRange = (sensorData, position, sensorId, isShow = true) => {
    try {
        if (!sensorData || !position) {
            console.warn('传感器数据或位置无效');
            return null;
        }

        // 从传感器数据中提取参数
        const {
            PARAM_wave_direction_azimuth = 0,      // 方位角
            PARAM_wave_direction_elevation = 0,    // 仰角
            PARAM_min_range = 100,                 // 最小探测距离(m)
            PARAM_max_range = 10000,               // 最大探测距离(m)
            PARAM_azimuth_aperture = 60,           // 方位角孔径(度)
            PARAM_elevation_aperture = 30,         // 仰角孔径(度)
            PARAM_wave_usage = 8                   // 感知类型
        } = sensorData;

        // 获取位置的经纬高
        const cartographic = Cesium.Cartographic.fromCartesian(position);
        const longitude = Cesium.Math.toDegrees(cartographic.longitude);
        const latitude = Cesium.Math.toDegrees(cartographic.latitude);
        const height = cartographic.height;

        // 构建本地坐标系原点位置 (使用笛卡尔坐标)
        const localOrigin = [position.x, position.y, position.z];

        // 调试朝向计算
        debugSenseRangeDirection(sensorData, position);
        
        // 创建感知射线对象
        const senseRay = new SenseRay();

        // 计算感知域立体（使用修复的坐标系）
        senseRay.senseDynamicRayVolumeFixed(
            localOrigin,
            position,
            PARAM_wave_direction_azimuth,
            PARAM_azimuth_aperture,
            PARAM_wave_direction_elevation,
            PARAM_elevation_aperture,
            PARAM_min_range,
            PARAM_max_range
        );

        // 获取感知域体积顶点
        const volumeCartCoords = senseRay.getSpaceRayVolumeCartCoords();
        
        if (!volumeCartCoords || volumeCartCoords.length === 0) {
            console.warn('感知域体积计算失败');
            return null;
        }

        // 转换为Cesium坐标
        const cesiumPositions = volumeCartCoords.map(coord => {
            if (coord && coord.length >= 3) {
                return new Cesium.Cartesian3(coord[0], coord[1], coord[2]);
            }
            return null;
        }).filter(pos => pos !== null);

        if (cesiumPositions.length === 0) {
            console.warn('没有有效的感知域顶点');
            return null;
        }

        // 根据感知类型设置颜色
        const colorMap = {
            1: '#00695C',   // 回波 - 深绿色
            3: '#F57F17',   // 压制 - 深黄色
            7: '#5D4037',   // 激波 - 深棕色
            8: '#E65100',   // 感知 - 橙色
            9: '#AD1457',   // 爆炸 - 深粉色
            254: '#00838F', // 通信 - 青色
            255: '#B71C1C'  // 红外 - 砖红色
        };

        const color = Cesium.Color.fromCssColorString(colorMap[PARAM_wave_usage] || '#E65100');

        // 创建感知域的边框线
        const senseRangeId = `${sensorId}_senseRange_${PARAM_wave_usage}`;
        
        // 定义感知域的边界连接顺序 (形成立体框架)
        const edgeIndices = [
            // 近端面 (0,2,4,6)
            [0, 2], [2, 4], [4, 6], [6, 0],
            // 远端面 (1,3,5,7)
            [1, 3], [3, 5], [5, 7], [7, 1],
            // 连接近端和远端
            [0, 1], [2, 3], [4, 5], [6, 7]
        ];

        const linePrimitive = store.getters.getLinePrimitiveColl;

        // 绘制感知域边界
        edgeIndices.forEach((edge, index) => {
            const [startIdx, endIdx] = edge;
            if (cesiumPositions[startIdx] && cesiumPositions[endIdx]) {
                const lineId = `${senseRangeId}_edge_${index}`;
                const edgePositions = [cesiumPositions[startIdx], cesiumPositions[endIdx]];
                
                const polyline = linePrimitive.add({
                    positions: edgePositions,
                    width: 2.0,
                    material: Cesium.Material.fromType('Color', {
                        color: color.withAlpha(0.8)
                    }),
                    id: lineId,
                    show: isShow
                });
                
                store.commit('SET_PrimitiveModel', { key: lineId, value: polyline });
            }
        });

        // 绘制感知域中心射线（使用修复的朝向）
        const centerRayPositions = senseRay.generateCenterRayFixed(
            position,
            PARAM_wave_direction_azimuth,
            PARAM_wave_direction_elevation,
            PARAM_min_range,
            PARAM_max_range,
            20 // 20个段
        );

        if (centerRayPositions && centerRayPositions.length > 1) {
            const rayLineId = `${senseRangeId}_centerRay`;
            const centerRayLine = linePrimitive.add({
                positions: centerRayPositions,
                width: 3.0,
                material: Cesium.Material.fromType('Color', {
                    color: color.withAlpha(1.0)
                }),
                id: rayLineId,
                show: isShow
            });
            
            store.commit('SET_PrimitiveModel', { key: rayLineId, value: centerRayLine });
        }

        console.log(`感知域创建成功: ${senseRangeId}`);
        return senseRangeId;

    } catch (error) {
        console.error(`创建感知域失败 (${sensorId}):`, error);
        return null;
    }
};

// 更新感知域位置（高效版本，避免重建）
const updateSenseRangePosition = (sensorData, newPosition, sensorId) => {
    try {
        const senseRangeId = `${sensorId}_senseRange_${sensorData.PARAM_wave_usage}`;
        const primitiveModel = store.getters.getPrimitiveModel;
        const linePrimitive = store.getters.getLinePrimitiveColl;
        
        // 构建本地坐标系原点位置
        const localOrigin = [newPosition.x, newPosition.y, newPosition.z];

        // 创建感知射线对象
        const senseRay = new SenseRay();

        // 重新计算感知域立体（使用修复的坐标系）
        senseRay.senseDynamicRayVolumeFixed(
            localOrigin,
            newPosition,
            sensorData.PARAM_wave_direction_azimuth || 0,
            sensorData.PARAM_azimuth_aperture || 60,
            sensorData.PARAM_wave_direction_elevation || 0,
            sensorData.PARAM_elevation_aperture || 30,
            sensorData.PARAM_min_range || 100,
            sensorData.PARAM_max_range || 10000
        );

        // 获取新的感知域体积顶点
        const volumeCartCoords = senseRay.getSpaceRayVolumeCartCoords();
        
        if (!volumeCartCoords || volumeCartCoords.length === 0) {
            console.warn('感知域体积计算失败');
            return false;
        }

        // 转换为Cesium坐标
        const cesiumPositions = volumeCartCoords.map(coord => {
            if (coord && coord.length >= 3) {
                return new Cesium.Cartesian3(coord[0], coord[1], coord[2]);
            }
            return null;
        }).filter(pos => pos !== null);

        if (cesiumPositions.length === 0) {
            console.warn('没有有效的感知域顶点');
            return false;
        }

        // 定义感知域的边界连接顺序
        const edgeIndices = [
            [0, 2], [2, 4], [4, 6], [6, 0],
            [1, 3], [3, 5], [5, 7], [7, 1],
            [0, 1], [2, 3], [4, 5], [6, 7]
        ];

        // 更新现有的边界线段位置
        let updatedCount = 0;
        edgeIndices.forEach((edge, index) => {
            const [startIdx, endIdx] = edge;
            const lineId = `${senseRangeId}_edge_${index}`;
            const existingLine = primitiveModel.get(lineId);
            
            if (existingLine && cesiumPositions[startIdx] && cesiumPositions[endIdx]) {
                existingLine.positions = [cesiumPositions[startIdx], cesiumPositions[endIdx]];
                updatedCount++;
            }
        });

        // 更新中心射线（使用修复的朝向）
        const centerRayPositions = senseRay.generateCenterRayFixed(
            newPosition,
            sensorData.PARAM_wave_direction_azimuth || 0,
            sensorData.PARAM_wave_direction_elevation || 0,
            sensorData.PARAM_min_range || 100,
            sensorData.PARAM_max_range || 10000,
            20
        );

        if (centerRayPositions && centerRayPositions.length > 1) {
            const rayLineId = `${senseRangeId}_centerRay`;
            const existingRayLine = primitiveModel.get(rayLineId);
            if (existingRayLine) {
                existingRayLine.positions = centerRayPositions;
                updatedCount++;
            }
        }

        console.log(`感知域位置更新成功: ${senseRangeId}, 更新了 ${updatedCount} 个组件`);
        return true;

    } catch (error) {
        console.error(`更新感知域位置失败 (${sensorId}):`, error);
        return false;
    }
};

// 更新感知域（完整重建版本）
const updateSenseRange = (sensorData, position, sensorId) => {
    try {
        // 先移除旧的感知域
        removeSenseRange(sensorId, sensorData.PARAM_wave_usage);
        
        // 创建新的感知域
        return createSenseRange(sensorData, position, sensorId);
    } catch (error) {
        console.error(`更新感知域失败 (${sensorId}):`, error);
        return null;
    }
};

// 移除感知域
const removeSenseRange = (sensorId, waveUsage) => {
    try {
        const senseRangeId = `${sensorId}_senseRange_${waveUsage}`;
        const linePrimitive = store.getters.getLinePrimitiveColl;
        const primitiveModel = store.getters.getPrimitiveModel;

        // 移除所有相关的线段
        primitiveModel.forEach((primitive, key) => {
            if (key.includes(senseRangeId)) {
                try {
                    linePrimitive.remove(primitive);
                    store.commit('REMOVE_PrimitiveModel', key);
                } catch (removeError) {
                    console.warn(`移除感知域组件失败 (${key}):`, removeError);
                }
            }
        });

        console.log(`感知域已移除: ${senseRangeId}`);
        return true;
    } catch (error) {
        console.error(`移除感知域失败 (${sensorId}):`, error);
        return false;
    }
};

// 批量创建感知域
const batchCreateSenseRanges = (sensorDataList) => {
    const results = [];
    sensorDataList.forEach(sensorInfo => {
        try {
            const result = createSenseRange(
                sensorInfo.data,
                sensorInfo.position,
                sensorInfo.id,
                sensorInfo.isShow
            );
            results.push(result);
        } catch (error) {
            console.error(`批量创建感知域失败 (${sensorInfo.id}):`, error);
            results.push(null);
        }
    });
    return results;
};

// 调试感知域朝向的函数
const debugSenseRangeDirection = (sensorData, position) => {
    try {
        console.log('=== 感知域朝向调试信息 ===');
        console.log('传感器数据:', sensorData);
        
        const azimuth = sensorData.PARAM_wave_direction_azimuth;
        const elevation = sensorData.PARAM_wave_direction_elevation;
        
        console.log(`原始参数: 方位角=${azimuth}°, 仰角=${elevation}°`);
        
        // 转换为标准数学角度
        const mathAngle = 90 - azimuth;
        console.log(`转换后的数学角度: ${mathAngle}° (从东向开始逆时针)`);
        
        // 计算理论方向
        const azimuthRad = Cesium.Math.toRadians(azimuth);
        const elevationRad = Cesium.Math.toRadians(elevation);
        const mathAngleRad = Cesium.Math.toRadians(mathAngle);
        
        // ENU坐标系方向向量
        const enuDirection = {
            x: Math.cos(elevationRad) * Math.cos(mathAngleRad),  // East
            y: Math.cos(elevationRad) * Math.sin(mathAngleRad),  // North  
            z: Math.sin(elevationRad)                            // Up
        };
        
        console.log('ENU方向向量:', enuDirection);
        
        // 方位角含义解释
        if (azimuth >= 0 && azimuth < 90) {
            console.log(`方位角${azimuth}°指向: 东北方向`);
        } else if (azimuth >= 90 && azimuth < 180) {
            console.log(`方位角${azimuth}°指向: 东南方向`);
        } else if (azimuth >= 180 && azimuth < 270) {
            console.log(`方位角${azimuth}°指向: 西南方向`);
        } else {
            console.log(`方位角${azimuth}°指向: 西北方向`);
        }
        
        console.log('========================');
        
        return enuDirection;
    } catch (error) {
        console.error('调试感知域朝向时出错:', error);
        return null;
    }
};

// 清理所有感知域
const clearAllSenseRanges = () => {
    try {
        const linePrimitive = store.getters.getLinePrimitiveColl;
        const primitiveModel = store.getters.getPrimitiveModel;

        // 查找所有感知域相关的实体
        const senseRangeKeys = [];
        primitiveModel.forEach((primitive, key) => {
            if (key.includes('_senseRange_')) {
                senseRangeKeys.push(key);
            }
        });

        // 移除所有感知域
        senseRangeKeys.forEach(key => {
            try {
                const primitive = primitiveModel.get(key);
                if (primitive) {
                    linePrimitive.remove(primitive);
                    store.commit('REMOVE_PrimitiveModel', key);
                }
            } catch (error) {
                console.warn(`清理感知域失败 (${key}):`, error);
            }
        });

        console.log(`已清理 ${senseRangeKeys.length} 个感知域`);
        return true;
    } catch (error) {
        console.error('清理所有感知域失败:', error);
        return false;
    }
};

export {
    createAgent,
    createPoint,
    createLabel,
    createPrimitiveLine,
    createFllowDialog,
    updateFllowDialog,
    batchCreateFllowDialog,
    clearAllFllowDialogs,
    startLabelMonitoring,
    stopLabelMonitoring,
    getLabelStats,
    testLabelGenerator,
    createSimpleInstanceLabel,
    updateSimpleInstanceLabel,
    removeSimpleInstanceLabel,
    createSenseRange,
    updateSenseRange,
    updateSenseRangePosition,
    removeSenseRange,
    batchCreateSenseRanges,
    clearAllSenseRanges,
    debugSenseRangeDirection
}
