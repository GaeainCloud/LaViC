<template>
  <div class="h-full p-6 overflow-y-auto">
    <div class="grid grid-cols-1 md:grid-cols-2 lg:grid-cols-4 gap-4 max-w-7xl">
      
      <!-- 风模型 -->
      <div class="daisy-card daisy-card-side bg-base-100 shadow-md border border-base-200 hover:shadow-xl transition-all h-32">
        <figure class="w-20 bg-base-200/50 flex items-center justify-center flex-shrink-0 group">
           <i class="fa-solid fa-wind text-primary text-3xl group-hover:scale-110 transition-transform"></i>
        </figure>
        <div class="daisy-card-body p-3 gap-1 overflow-hidden">
          <h2 class="daisy-card-title text-sm truncate">风模型</h2>
          <p class="text-xs text-base-content/60 line-clamp-2">模拟风场环境，影响飞行器姿态与能耗。</p>
          <div class="daisy-card-actions justify-end mt-auto">
            <button class="daisy-btn daisy-btn-xs daisy-btn-primary px-4" @click="startAdd('wind')">加入</button>
          </div>
        </div>
      </div>

      <!-- 雨模型 -->
      <div class="daisy-card daisy-card-side bg-base-100 shadow-md border border-base-200 hover:shadow-xl transition-all h-32">
        <figure class="w-20 bg-base-200/50 flex items-center justify-center flex-shrink-0 group">
           <i class="fa-solid fa-cloud-showers-heavy text-primary text-3xl group-hover:scale-110 transition-transform"></i>
        </figure>
        <div class="daisy-card-body p-3 gap-1 overflow-hidden">
          <h2 class="daisy-card-title text-sm truncate">雨模型</h2>
          <p class="text-xs text-base-content/60 line-clamp-2">模拟降雨环境，影响传感器效能与地面机动。</p>
          <div class="daisy-card-actions justify-end mt-auto">
            <button class="daisy-btn daisy-btn-xs daisy-btn-primary px-4" @click="startAdd('rain')">加入</button>
          </div>
        </div>
      </div>

      <!-- 雾模型 -->
      <div class="daisy-card daisy-card-side bg-base-100 shadow-md border border-base-200 hover:shadow-xl transition-all h-32">
        <figure class="w-20 bg-base-200/50 flex items-center justify-center flex-shrink-0 group">
           <i class="fa-solid fa-smog text-primary text-3xl group-hover:scale-110 transition-transform"></i>
        </figure>
        <div class="daisy-card-body p-3 gap-1 overflow-hidden">
          <h2 class="daisy-card-title text-sm truncate">雾模型</h2>
          <p class="text-xs text-base-content/60 line-clamp-2">模拟低能见度，影响光学设备探测距离。</p>
          <div class="daisy-card-actions justify-end mt-auto">
            <button class="daisy-btn daisy-btn-xs daisy-btn-primary px-4" @click="startAdd('fog')">加入</button>
          </div>
        </div>
      </div>

    </div>

    <!-- 配置弹窗 -->
    <Teleport to="body">
      <dialog id="weather_config_modal" class="daisy-modal" :class="{ 'daisy-modal-open': showModal }">
        <div class="daisy-modal-box">
          <h3 class="font-bold text-lg mb-4">{{ getModelName(currentType) }}配置</h3>
          
          <!-- 风配置 -->
          <div v-if="currentType === 'wind'" class="space-y-4">
              <div class="daisy-form-control">
                  <label class="daisy-label"><span class="daisy-label-text">风速 (m/s)</span></label>
                  <div class="flex items-center gap-4">
                    <input type="range" min="0" max="20" v-model.number="config.windSpeed" class="daisy-range daisy-range-primary daisy-range-xs flex-1" />
                    <span class="daisy-badge daisy-badge-primary">{{config.windSpeed}} m/s</span>
                  </div>
              </div>
              <div class="daisy-form-control">
                  <label class="daisy-label"><span class="daisy-label-text">风向 (0-360°)</span></label>
                  <div class="flex items-center gap-2">
                    <input type="number" min="0" max="360" v-model.number="config.windDirection" class="daisy-input daisy-input-bordered daisy-input-sm w-full" />
                    <span class="text-xs whitespace-nowrap">以北为0，顺时针</span>
                  </div>
              </div>
          </div>

          <!-- 雨配置 -->
          <div v-if="currentType === 'rain'" class="space-y-4">
               <div class="daisy-form-control">
                  <label class="daisy-label"><span class="daisy-label-text">降雨强度 (mm/h)</span></label>
                  <div class="flex items-center gap-4">
                    <input type="range" min="0" max="50" v-model.number="config.rainIntensity" class="daisy-range daisy-range-info daisy-range-xs flex-1" />
                    <span class="daisy-badge daisy-badge-info">{{config.rainIntensity}} mm/h</span>
                  </div>
              </div>
               <div class="daisy-form-control">
                  <label class="daisy-label"><span class="daisy-label-text">降雨类型</span></label>
                  <select v-model="config.rainType" class="daisy-select daisy-select-bordered daisy-select-sm w-full">
                      <option value="小雨">小雨</option>
                      <option value="中雨">中雨</option>
                      <option value="大雨">大雨</option>
                      <option value="暴雨">暴雨</option>
                  </select>
              </div>
          </div>

          <!-- 雾配置 -->
          <div v-if="currentType === 'fog'" class="space-y-4">
               <div class="daisy-form-control">
                  <label class="daisy-label"><span class="daisy-label-text">能见度 (m)</span></label>
                  <div class="flex items-center gap-4">
                    <input type="range" min="50" max="10000" step="50" v-model.number="config.fogVisibility" class="daisy-range daisy-range-neutral daisy-range-xs flex-1" />
                    <span class="daisy-badge daisy-badge-neutral">{{config.fogVisibility}} m</span>
                  </div>
              </div>
               <div class="daisy-form-control">
                  <label class="daisy-label"><span class="daisy-label-text">雾密度</span></label>
                  <select v-model="config.fogDensity" class="daisy-select daisy-select-bordered daisy-select-sm w-full">
                      <option value="无雾">无雾</option>
                      <option value="普通">普通</option>
                      <option value="浓雾">浓雾</option>
                  </select>
              </div>
          </div>

          <div class="daisy-modal-action">
            <button class="daisy-btn" @click="cancelConfig">取消</button>
            <button class="daisy-btn daisy-btn-primary" @click="confirmConfig">确定</button>
          </div>
        </div>
      </dialog>
    </Teleport>
  </div>
</template>

<script setup>
import { ref, reactive, defineEmits, shallowRef, markRaw, nextTick } from 'vue';
import { useRoute } from 'vue-router';
import Draw from '/public/js/drawMap.js';
import { message } from 'ant-design-vue';
import '@/assets/js/weatherMaterialProperty.js';
import { saveWeatherModel } from '@/utils/cesium.js';

// 事件定义
const emit = defineEmits(['weather-model-added']);

// 状态管理
const route = useRoute();
const addedModels = ref([]); // 已添加的气象模型列表
const showModal = ref(false); // 配置弹窗显示状态
const currentType = ref(''); // 当前正在配置的模型类型 (wind, rain, fog)
const currentEntity = shallowRef(null); // 当前绘制的Cesium实体
const currentDrawInstance = shallowRef(null); // 绘制工具实例
const currentDrawPoints = shallowRef([]); // 绘制过程中的点实体
const currentDrawPolygon = ref([]); // 绘制区域的多边形顶点坐标

// 气象模型配置参数默认值
const config = reactive({
    // 风模型配置
    windSpeed: 5,
    windDirection: 90,
    // 雨模型配置
    rainIntensity: 25, 
    rainType: '中雨',
    // 雾模型配置
    fogVisibility: 1000,
    fogDensity: '普通'
});

// 获取模型中文名称
const getModelName = (type) => {
    if(type === 'wind') return '风模型';
    if(type === 'rain') return '雨模型';
    if(type === 'fog') return '雾模型';
    return '';
};

// 格式化模型参数用于展示
const getModelParams = (item) => {
    if(item.type === 'wind') return `风速: ${item.config.windSpeed}m/s, 风向: ${item.config.windDirection}°`;
    if(item.type === 'rain') return `强度: ${item.config.rainIntensity}mm/h, 类型: ${item.config.rainType}`;
    if(item.type === 'fog') return `能见度: ${item.config.fogVisibility}m, 密度: ${item.config.fogDensity}`;
    return '';
};

// 线性插值函数
const lerp = (a, b, t) => a + (b - a) * t;

// 根据风速计算风场颜色 (蓝->绿->黄->红)
const windSpeedToColor = (speed) => {
    if (typeof Cesium === 'undefined') return null;
    const s = Math.max(0, Math.min(20, Number(speed) || 0));
    // 定义颜色断点
    const stops = [
        { v: 0, c: [59, 130, 246] },  // 蓝色 (0m/s)
        { v: 8, c: [34, 197, 94] },   // 绿色 (8m/s)
        { v: 16, c: [234, 179, 8] },  // 黄色 (16m/s)
        { v: 20, c: [239, 68, 68] }   // 红色 (20m/s)
    ];
    let a = stops[0];
    let b = stops[stops.length - 1];
    // 寻找当前风速所在的区间
    for (let i = 0; i < stops.length - 1; i++) {
        if (s >= stops[i].v && s <= stops[i + 1].v) {
            a = stops[i];
            b = stops[i + 1];
            break;
        }
    }
    const t = a.v === b.v ? 0 : (s - a.v) / (b.v - a.v);
    // 插值计算RGB
    const r = lerp(a.c[0], b.c[0], t) / 255;
    const g = lerp(a.c[1], b.c[1], t) / 255;
    const bl = lerp(a.c[2], b.c[2], t) / 255;
    return new Cesium.Color(r, g, bl, 0.95);
};

// 计算多边形的经纬度包围盒 (Bounding Box)
const getPolygonBbox = (positions) => {
    let minLon = Infinity, maxLon = -Infinity, minLat = Infinity, maxLat = -Infinity;
    for (const p of positions) {
        const lon = Number(p[0]);
        const lat = Number(p[1]);
        if (!Number.isFinite(lon) || !Number.isFinite(lat)) continue;
        minLon = Math.min(minLon, lon);
        maxLon = Math.max(maxLon, lon);
        minLat = Math.min(minLat, lat);
        maxLat = Math.max(maxLat, lat);
    }
    return { minLon, maxLon, minLat, maxLat };
};

// 判断点是否在多边形内部 (射线法)
const pointInPolygon = (lon, lat, polygon) => {
    let inside = false;
    for (let i = 0, j = polygon.length - 1; i < polygon.length; j = i++) {
        const xi = polygon[i][0], yi = polygon[i][1];
        const xj = polygon[j][0], yj = polygon[j][1];
        const intersect = yi > lat !== yj > lat && lon < ((xj - xi) * (lat - yi)) / (yj - yi + 0.0) + xi;
        if (intersect) inside = !inside;
    }
    return inside;
};

// 创建风场流线实体
const createWindField = (viewer, polygonPositions, directionDeg, speed) => {
    if (!viewer || typeof Cesium === 'undefined' || !Array.isArray(polygonPositions) || polygonPositions.length < 3) return [];
    
    // 1. 计算覆盖区域的网格
    const bbox = getPolygonBbox(polygonPositions);
    if (!Number.isFinite(bbox.minLon) || !Number.isFinite(bbox.minLat)) return [];
    const lonSpan = bbox.maxLon - bbox.minLon;
    const latSpan = bbox.maxLat - bbox.minLat;
    
    // 动态计算网格密度 (稀疏分布以显示长箭头)
    // 根据风速调整密度：风速越大，密度越大（行距越小）；风速越小，密度越小（行距越大）
    // 基础行数 rowsBase 为 3，随风速 (speed/20) * 8 增加
    const s = Math.max(0, Math.min(20, Number(speed) || 0));
    const densityFactor = 3 + (s / 20) * 8; // 范围 3 (低风速) 到 11 (高风速)
    
    const rows = Math.max(3, Math.min(12, Math.round(densityFactor + Math.sqrt(Math.max(lonSpan * latSpan, 0)) * 5)));
    const cols = Math.max(4, Math.min(15, Math.round((lonSpan / Math.max(latSpan, 1e-6)) * rows)));
    const height = 300; // 风场离地高度
    
    // 2. 计算风向向量
    const rad = Cesium.Math.toRadians(Number(directionDeg) || 0);
    const dirLat = Math.cos(rad);
    const dirLon = Math.sin(rad);
    
    // 3. 计算箭头基准长度 (物理距离)
    const baseLen = Math.max(lonSpan / cols, latSpan / rows) * 0.7;
    const approximateMeters = baseLen * 111000; // 估算对应的地理米数
    
    const color = windSpeedToColor(speed) || Cesium.Color.WHITE.withAlpha(0.95);
    // 调整流动速度：根据物理长度归一化，避免频闪
    const flowSpeed = (Number(speed) || 0) / 4;
    const repeat = 1.0;
    
    const created = [];
    const segCount = 9; // 每一条流线的段数
    
    // 4. 生成网格点并绘制流线
    for (let r = 0; r < rows; r++) {
        for (let c = 0; c < cols; c++) {
            const lon = bbox.minLon + (c + 0.5) * (lonSpan / cols);
            const lat = bbox.minLat + (r + 0.5) * (latSpan / rows);
            
            // 过滤不在多边形内的起始点
            if (!pointInPolygon(lon, lat, polygonPositions)) continue;
            
            const latRad = Cesium.Math.toRadians(lat);
            const lonScale = 1 / Math.max(0.25, Math.cos(latRad)); // 经度校正
            
            const degreesHeights = [];
            let ok = true;
            
            // 生成直线段坐标点
            for (let i = 0; i < segCount; i++) {
                const t = i / (segCount - 1);
                const s = (t - 0.5) * 1.6; // 长度缩放系数
                const lonP = lon + (dirLon * baseLen * s) * lonScale;
                const latP = lat + (dirLat * baseLen * s);
                
                // 确保整条线段都在多边形内
                if (!pointInPolygon(lonP, latP, polygonPositions)) {
                    ok = false;
                    break;
                }
                degreesHeights.push(lonP, latP, height);
            }
            if (!ok) continue;
            
            // 创建Cesium实体
            const entity = viewer.entities.add({
                polyline: {
                    positions: Cesium.Cartesian3.fromDegreesArrayHeights(degreesHeights),
                    width: 12, // 线宽
                    material: new Cesium.WindArrowTrailMaterialProperty({
                        color,
                        speed: flowSpeed,
                        repeat
                    }),
                    clampToGround: false
                }
            });
            created.push(entity);
        }
    }
    return created;
};

// 开始添加模型 (进入绘制模式)
const startAdd = (type) => {
    if (showModal.value || currentEntity.value) {
        message.warning('请先完成或取消当前的配置');
        return;
    }

    currentType.value = type;
    // 初始化默认配置
    if(type === 'wind') { config.windSpeed = 5; config.windDirection = 90; }
    if(type === 'rain') { config.rainIntensity = 25; config.rainType = '中雨'; }
    if(type === 'fog') { config.fogVisibility = 2000; config.fogDensity = '普通'; }
    
    const viewer = window.$viewer || window.viewer;
    if(viewer) {
        // 调用绘制工具
        const draw = new Draw(viewer, (info, pointEntities, entity) => {
             currentEntity.value = entity;
             if (Array.isArray(pointEntities)) {
                 currentDrawPoints.value = pointEntities;
             }
             // 获取绘制的多边形坐标
             const last = info?.planeSelf?.[info.planeSelf.length - 1];
             currentDrawPolygon.value = Array.isArray(last?.positions) ? last.positions : [];
             showModal.value = true; // 绘制完成后显示配置弹窗
        });
        currentDrawInstance.value = draw;
        draw.drawPlane(); 
        message.info('请在地图上绘制区域，左键添加点，右键结束绘制');
    } else {
        message.error('地图未初始化');
    }
};

// 取消配置并清除绘制
const cancelConfig = () => {
    showModal.value = false;
    const viewer = window.$viewer || window.viewer;
    if(currentEntity.value && viewer) {
        // 移除绘制的面
        viewer.entities.remove(currentEntity.value);
        
        // 移除绘制的辅助点
        if (currentDrawPoints.value && currentDrawPoints.value.length > 0) {
            currentDrawPoints.value.forEach(point => {
                viewer.entities.remove(point);
            });
        }
    }
    // 重置状态
    currentEntity.value = null;
    currentDrawPoints.value = [];
    currentDrawInstance.value = null;
    currentDrawPolygon.value = [];
};

// 确认配置并生成特效
const confirmConfig = async () => {
    const viewer = window.$viewer || window.viewer;
    
    // 构建API参数
    const type = currentType.value;
    let weatherModelVars = [];
    
    if (type === 'wind') {
        weatherModelVars.push({
            name: '风速',
            value: config.windSpeed,
            unit: 'm/s',
            range: config.windDirection // 风向
        });
    } else if (type === 'rain') {
        weatherModelVars.push({
            name: '降雨强度',
            value: config.rainIntensity,
            unit: 'mm/h',
            range: config.rainType // 降雨类型
        });
    } else if (type === 'fog') {
        weatherModelVars.push({
            name: '能见度',
            value: config.fogVisibility,
            unit: 'm',
            range: config.fogDensity // 雾密度
        });
    }

    const payload = {
        waypoint: currentDrawPolygon.value,
        simulationSig: route.query.simulationSig,
        weatherModelType: type,
        weatherModelVars: weatherModelVars
    };

    // 调用保存接口
    let weatherModelSig = '';
    try {
        const res = await saveWeatherModel(payload);
        if (!res || res.code !== 200) {
            message.error(res?.message || '保存气象模型失败');
            return;
        }

        weatherModelSig = res?.data?.weatherModelSig || res?.data;
        if (!weatherModelSig) {
            message.error('保存气象模型失败，未获取到模型标识');
            return;
        }
    } catch (error) {
        console.error('保存气象模型失败', error);
        message.error(error?.message || '保存气象模型失败');
        return;
    }

    // 保存模型数据
    const model = {
        type: currentType.value,
        weatherModelSig: weatherModelSig, // 存储从后端获取的 weatherModelSig
        config: JSON.parse(JSON.stringify(config)), 
        entityId: currentEntity.value?.id,
        drawPoints: markRaw([...currentDrawPoints.value]), // 使用 markRaw 避免 Vue 尝试代理 Cesium 实体
        polygon: [...currentDrawPolygon.value],
        effects: []
    };
    
    if(currentEntity.value && typeof Cesium !== 'undefined') {
        const type = currentType.value;
        // 根据类型应用不同的材质效果
        if (type === 'wind') {
            // 风场：半透明绿色底色 + 动态箭头流线
            currentEntity.value.polygon.material = Cesium.Color.fromCssColorString('#10b981').withAlpha(0.2);
            currentEntity.value.polygon.outline = false; // 显式隐藏边框
            if (viewer) {
                const windEffects = createWindField(viewer, currentDrawPolygon.value, config.windDirection, config.windSpeed);
                model.effects = markRaw(windEffects); // 使用 markRaw
            }
        } else if (type === 'rain') {
            // 雨场：雷达热力图材质 (静态)
            currentEntity.value.polygon.material = new Cesium.WeatherRainMaterialProperty({
                intensity: (Number(config.rainIntensity) || 0) / 50,
                speed: 0.0
            });
            currentEntity.value.polygon.outline = false; // 显式隐藏边框
        } else if (type === 'fog') {
            // 雾场：动态雾气材质，根据能见度计算密度
            const vis = Math.max(50, Math.min(10000, Number(config.fogVisibility) || 1000));
            let density = (10000 - vis) / 9950;
            density = Math.max(0, Math.min(1, density));
            if (config.fogDensity === '浓雾') density = Math.min(1, density + 0.25);
            if (config.fogDensity === '无雾') density = Math.min(density, 0.25);
            
            const alpha = 0.15 + 0.65 * density;
            currentEntity.value.polygon.material = new Cesium.WeatherFogMaterialProperty({
                color: Cesium.Color.fromCssColorString('#9ca3af').withAlpha(alpha),
                speed: 0.6,
                density
            });
            currentEntity.value.polygon.outline = false; // 显式隐藏边框
        }

        // 隐藏辅助绘制点
        if (currentDrawPoints.value && currentDrawPoints.value.length > 0) {
            currentDrawPoints.value.forEach(point => {
                point.show = false;
            });
        }
        
        // Draw.drawPlane 会在同一个 entity 上挂一条 polyline 作为边线，这里也隐藏掉
        if (currentEntity.value.polyline) {
            currentEntity.value.polyline.show = false;
        }
    }

    addedModels.value.push(model);
    showModal.value = false;

    // 清理当前绘制产生的临时实体和效果
    // 因为 emit('weather-model-added') 会触发父组件刷新数据并重新加载受管理的实体
    if (viewer) {
        if (currentEntity.value) {
            viewer.entities.remove(currentEntity.value);
        }
        if (model.effects && model.effects.length > 0) {
            model.effects.forEach(e => viewer.entities.remove(e));
        }
        // 清理辅助绘制点实体
        if (currentDrawPoints.value && currentDrawPoints.value.length > 0) {
            currentDrawPoints.value.forEach(point => {
                viewer.entities.remove(point);
            });
        }
    }

    currentEntity.value = null;
    currentDrawPoints.value = [];
    currentDrawInstance.value = null;
    currentDrawPolygon.value = [];
    
    // 使用 nextTick 确保在触发刷新前，当前组件的状态更新已经完成
    // 这可以避免 Vue 在补丁过程中遇到组件实例为 null 的情况（emitsOptions 报错）
    nextTick(() => {
        message.success('添加成功');
        // 通知外部气象模型已添加，触发数据刷新
        emit('weather-model-added');
    });
};

</script>

<style scoped>
.daisy-card-side figure {
  border-top-left-radius: inherit;
  border-bottom-left-radius: inherit;
}
</style>
