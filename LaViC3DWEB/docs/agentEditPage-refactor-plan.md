# agentEditPage.vue 重构方案

## 📋 项目概述

**文件**: `src/components/simModelLib/agentManage/agentEditPage.vue`
**当前状态**: 8222 行，253 个变量，177 个函数
**目标**: 拆分为多个模块，主文件控制在 1500 行以内

---

## 🎯 重构目标

### 主要问题
- ❌ 文件过大（8222 行），难以维护
- ❌ 职责混乱（3D 渲染 + 数据管理 + UI 控制）
- ❌ 全局变量过多（253 个）
- ❌ 函数数量过多（177 个）
- ❌ 3D 逻辑耦合（Three.js 和 Cesium 混在一起）

### 预期收益
- ✅ 主文件减少到 ~1500 行（减少 82%）
- ✅ 单文件最大行数 ~1000 行（减少 88%）
- ✅ 提高代码复用性和可测试性
- ✅ 职责清晰，易于维护

---

## 📁 目标架构

```
agentManage/
├── agentEditPage.vue                    (~1500 行) - 主容器
├── composables/                         - Composition API 逻辑
│   ├── useCanvasManager.js             (~800 行) - 3D 模型管理
│   ├── useMapManager.js                (~600 行) - 地图路径管理
│   └── useTreeManager.js               (~400 行) - 树形结构管理
├── utils/                               - 工具函数
│   ├── agentEditValidators.js          (~200 行) - 数据验证
│   ├── agentEditTransformers.js        (~300 行) - 数据转换
│   └── agentEdit3DUtils.js             (~200 行) - 3D 几何计算
└── [现有子组件]                         - 已拆分的 15 个表单组件
    ├── AgentEditAgentForm.vue
    ├── AgentEditDomainForm.vue
    └── ...
```

---

## 🔧 详细拆分方案

### 第一优先级：核心业务逻辑

#### 1. 3D 模型管理模块 → `composables/useCanvasManager.js`

**职责**: Three.js 场景初始化、模型加载、变换控制

**包含函数** (预计 800-1000 行):
- `initCanvasModal()` - 初始化 Canvas 模态框 (line 6791)
- `loadModel()` - 加载模型 (line 7051)
- `loadExternalModel()` - 加载外部模型
- `loadModelViaFetch()` - 通过 Fetch 加载模型 (line 7164)
- `processLoadedModel()` - 处理加载的模型 (line 6914)
- `canvasAddModel()` - 添加模型到 Canvas (line 5810)
- `initControls()` - 初始化 3D 控制器 (line 6281)
- `checkControlType()` - 检查控制类型（平移/旋转）(line 1758)
- `onTransformChange()` - 变换改变回调
- `createCircleCombination()` - 创建圆形组合
- `toggleModelAxis()` - 切换模型坐标轴
- `alignEntity()` - 对齐实体
- `removeMultiple()` - 移除多选

**导出接口**:
```javascript
export function useCanvasManager(options) {
  return {
    // 状态
    scene,
    camera,
    renderer,
    controls,
    selectSubAgentModel,
    hasMultipleSelection,

    // 方法
    initCanvasModal,
    loadModel,
    canvasAddModel,
    checkControlType,
    alignEntity,
    removeMultiple
  }
}
```

---

#### 2. 地图和路径管理模块 → `composables/useMapManager.js`

**职责**: Cesium 地图初始化、路径绘制、POI 管理

**包含函数** (预计 600-800 行):
- `initMapViewer()` - 初始化地图查看器
- `drawLine()` - 绘制线
- `drawPoint()` - 绘制点
- `drawPoiArrow()` - 绘制 POI 箭头
- `drawGeoJson()` - 绘制 GeoJSON
- `changeWayPointLine()` - 改变路径点线
- `wayPointsLineData()` - 路径点线数据
- `linePointData()` - 线点数据处理
- `wayPointReload()` - 路径点重新加载
- `savePOIs()` - 保存 POI
- `reloadPoiPoint()` - 重新加载 POI 点
- `poiPointDrawEdit()` - POI 点绘制编辑
- `deletePOIs()` - 删除 POI
- `cliReomoveGeoJsonData()` - 清除 GeoJSON 数据 (line 2039)
- `uploadgeoJsonBefore()` - 上传 GeoJSON 前处理
- `forLoopAgenWayPointChangeColor()` - 循环改变路径点颜色
- `forLoopAgenPoiChangeColor()` - 循环改变 POI 颜色

**导出接口**:
```javascript
export function useMapManager(options) {
  return {
    // 状态
    viewers,
    initPosition,
    isShowLabels,
    geoJsonList,

    // 方法
    initMapViewer,
    drawLine,
    drawPoint,
    drawPoiArrow,
    savePOIs,
    wayPointsLineData
  }
}
```

---

#### 3. 树形结构管理模块 → `composables/useTreeManager.js`

**职责**: Agent 树形结构操作、节点管理、上下文菜单

**包含函数** (预计 400-600 行):
- `changeAgentTree()` - 切换 Agent 树节点
- `onContextMenuClick()` - 上下文菜单点击
- `clickRemove()` - 点击移除
- `deleteTree()` - 删除树节点
- `findTreeName()` - 查找树节点名称 (line 2048)
- `findTreePOis()` - 查找树 POI
- `findTreeCopyData()` - 查找树复制数据
- `changTreeNodeName()` - 改变树节点名称
- `formNameChangeTreeName()` - 表单名称改变树名称 (line 2154)
- `findItem()` - 查找项目
- `buildItemMap()` - 构建项目映射
- `getTreeContextMenuItems()` - 获取树上下文菜单项
- `canShowContextMenu()` - 是否显示上下文菜单
- `canShowDeleteMenu()` - 是否显示删除菜单
- `isSubAgentTreeNode()` - 是否是子实体树节点
- `onDrop()` - 拖放事件

**导出接口**:
```javascript
export function useTreeManager(options) {
  return {
    // 状态
    agentConfigArray,
    selectedKeys,
    expandedKeys,
    itemMap,

    // 方法
    changeAgentTree,
    onContextMenuClick,
    clickRemove,
    deleteTree,
    findTreeName,
    findItem
  }
}
```

---

### 第二优先级：数据处理

#### 4. 数据验证模块 → `utils/agentEditValidators.js`

**职责**: 表单验证、数据检查

**包含函数** (预计 200-300 行):
- `validateInput3()` - 验证输入 3
- `validatewpsKeyword()` - 验证路径点关键字
- `validatefldmdkwd()` - 验证 FLDMD 关键字
- `validatePOIKeyWord()` - 验证 POI 关键字
- `isNameExist()` - 名称是否存在检查

**导出接口**:
```javascript
// 纯函数工具模块
export const validateInput3 = (rule, value) => { ... }
export const validatewpsKeyword = (rule, value) => { ... }
export const validatefldmdkwd = (rule, value) => { ... }
export const validatePOIKeyWord = (rule, value) => { ... }
```

---

#### 5. 数据转换模块 → `utils/agentEditTransformers.js`

**职责**: 数据格式转换、坐标变换

**包含函数** (预计 300-400 行):
- `linePointData()` - 线点数据处理
- `forLoopAgenWayPointChangeColor()` - 循环改变路径点颜色
- `forLoopAgenPoiChangeColor()` - 循环改变 POI 颜色
- `buildItemMap()` - 构建项目映射
- `buildAgent()` - 构建 Agent
- `transformCoordinates()` - 坐标转换
- `formatAgentData()` - 格式化 Agent 数据
- `parseConfigData()` - 解析配置数据

**导出接口**:
```javascript
// 纯函数工具模块
export const linePointData = (data) => { ... }
export const buildItemMap = (array) => { ... }
export const buildAgent = (config) => { ... }
export const transformCoordinates = (coords) => { ... }
```

---

#### 6. 3D 几何计算工具 → `utils/agentEdit3DUtils.js`

**职责**: 几何计算、坐标转换

**包含函数** (预计 200-300 行):
- `calculateCameraDistance()` - 计算相机距离
- `calculateCameraFOV()` - 计算相机视野
- `createRay()` - 创建射线
- `getVerticalCircleEdgePoints()` - 获取垂直圆边缘点
- `positionXYToAngleRad()` - 位置 XY 转角度弧度
- `createCircleGeometry()` - 创建圆形几何体
- `calculateBoundingBox()` - 计算包围盒

**导出接口**:
```javascript
// 纯函数工具模块
export const calculateCameraDistance = (model) => { ... }
export const calculateCameraFOV = (distance, size) => { ... }
export const createRay = (origin, direction) => { ... }
```

---

## 📝 重构步骤

### 阶段一：准备工作（1-2 小时）
1. ✅ 创建目录结构
   ```bash
   mkdir -p src/components/simModelLib/agentManage/composables
   mkdir -p src/components/simModelLib/agentManage/utils
   ```

2. ✅ 备份原文件
   ```bash
   cp agentEditPage.vue agentEditPage.vue.backup
   ```

### 阶段二：提取工具函数（2-3 小时）
1. 创建 `utils/agentEditValidators.js`
2. 创建 `utils/agentEditTransformers.js`
3. 创建 `utils/agentEdit3DUtils.js`
4. 测试工具函数独立性

### 阶段三：提取 Composables（4-6 小时）
1. 创建 `composables/useCanvasManager.js`
   - 提取 3D 相关状态和方法
   - 处理依赖关系
   - 测试 3D 功能

2. 创建 `composables/useMapManager.js`
   - 提取地图相关状态和方法
   - 处理 Cesium 依赖
   - 测试地图功能

3. 创建 `composables/useTreeManager.js`
   - 提取树形结构相关逻辑
   - 处理数据流
   - 测试树操作

### 阶段四：重构主文件（2-3 小时）
1. 在 `agentEditPage.vue` 中引入 composables
2. 替换原有逻辑为 composable 调用
3. 清理冗余代码
4. 调整数据流和事件传递

### 阶段五：测试和优化（2-4 小时）
1. 功能测试
   - 3D 模型加载和操作
   - 地图路径绘制
   - 树形结构操作
   - 表单验证和保存

2. 性能测试
   - 加载时间
   - 内存占用
   - 操作响应速度

3. 代码审查
   - 检查依赖关系
   - 优化导入导出
   - 添加注释文档

---

## ⚠️ 风险和注意事项

### 高风险点
1. **状态共享**: 多个 composable 之间可能需要共享状态
   - 解决方案: 使用 provide/inject 或 Vuex

2. **循环依赖**: composable 之间可能存在循环依赖
   - 解决方案: 重新设计接口，提取公共依赖

3. **Three.js 和 Cesium 冲突**: 两个 3D 库可能有命名冲突
   - 解决方案: 使用命名空间隔离

### 中风险点
1. **事件监听器清理**: 确保 onUnmounted 正确清理
2. **响应式数据**: 注意 ref/reactive 的正确使用
3. **异步操作**: 处理好 Promise 和 async/await

### 低风险点
1. **样式隔离**: CSS 可能需要调整
2. **类型定义**: 如果使用 TypeScript，需要添加类型

---

## 📊 预期效果对比

| 指标 | 重构前 | 重构后 | 改进 |
|------|--------|--------|------|
| 主文件行数 | 8222 | ~1500 | ↓ 82% |
| 单文件最大行数 | 8222 | ~1000 | ↓ 88% |
| 变量声明数 | 253 | ~50 | ↓ 80% |
| 函数数量 | 177 | ~30 | ↓ 83% |
| 模块数量 | 1 | 7+ | ↑ 600% |
| 代码复用性 | 低 | 高 | ✅ |
| 可测试性 | 低 | 高 | ✅ |
| 维护难度 | 高 | 低 | ✅ |

---

## 🚀 快速开始

### 选项 1: 完整重构（推荐）
执行所有阶段，预计需要 10-15 小时

### 选项 2: 渐进式重构（保守）
1. 先提取工具函数（阶段二）
2. 逐个提取 composable（阶段三）
3. 每次提取后充分测试

### 选项 3: 最小化重构（快速）
只提取最关键的 3D 模型管理模块，减少主文件 30-40%

---

## 📞 后续支持

重构完成后，建议：
1. 编写单元测试覆盖核心逻辑
2. 添加 JSDoc 注释
3. 更新团队文档
4. 进行代码审查

---

**创建时间**: 2026-01-29
**文档版本**: 1.0
**作者**: Claude Sonnet 4.5
