# LaViCWeb

<div align="center">

**基于 Vue 3 的智能仿真与可视化平台**

[![Vue 3](https://img.shields.io/badge/Vue-3.3.4-brightgreen.svg)](https://vuejs.org/)
[![Vite](https://img.shields.io/badge/Vite-6.2.5-646CFF.svg)](https://vitejs.dev/)
[![Cesium](https://img.shields.io/badge/Cesium-1.109.0-blue.svg)](https://cesium.com/)
[![License](https://img.shields.io/badge/license-Private-red.svg)]()

</div>

---

## 📖 项目简介

LaViCWeb 是一个功能强大的智能仿真与可视化平台，集成了 3D 地球可视化、强化学习、实验设计、态势感知等多个核心功能模块。项目采用现代化的前端技术栈，提供丰富的交互体验和数据可视化能力。

### ✨ 核心特性

- 🌍 **3D 地球可视化** - 基于 Cesium 的高性能三维地球渲染
- 🤖 **强化学习系统** - 支持强化学习模型的训练、配置和可视化
- 🧪 **实验设计 (DoE)** - 完整的实验设计与批量执行管理
- 📊 **数据可视化** - 集成 ECharts、G2、Deck.gl 等多种可视化库
- 🗺️ **地图功能** - 支持 Mapbox GL、GeoJSON 等多种地图数据格式
- 🎯 **态势感知** - 实时态势展示与分析
- 📈 **甘特图管理** - 多种甘特图库支持项目进度管理
- 🔍 **调试系统** - 完善的调试工具与参数监控
- 🚀 **航天模块** - 航天任务规划与可视化
- 🧠 **OODA 网络** - 决策循环可视化与分析
- 💻 **代码编辑器** - 集成 CodeMirror 支持在线代码编辑
- 🎨 **统一设计系统** - 基于 DaisyUI + Tailwind CSS 的一致性 UI 设计

---

## 🛠️ 技术栈

### 核心框架
- **Vue 3.3.4** - 渐进式 JavaScript 框架
- **Vite 6.2.5** - 下一代前端构建工具
- **Vue Router 4.2.4** - 官方路由管理器
- **Vuex 4.0.2** - 状态管理

### UI 框架
- **Ant Design Vue 4.2.6** - 企业级 UI 组件库
- **Element Plus 2.5.3** - 基于 Vue 3 的组件库
- **DaisyUI 5.0.17** - Tailwind CSS 组件库
- **Tailwind CSS 4.1.11** - 实用优先的 CSS 框架

### 可视化与地图
- **Cesium 1.109.0** - 3D 地球和地图引擎
- **ECharts 5.5.0** - 数据可视化图表库
- **@antv/g2 5.2.7** - 可视化图形语法
- **Three.js 0.176.0** - 3D 图形库
- **Deck.gl 9.0.21** - 大规模数据可视化
- **Mapbox GL 1.13.0** - 交互式地图库
- **D3.js 7.9.0** - 数据驱动的文档

### 专业工具
- **Rete 2.0.5** - 可视化节点编辑器
- **CodeMirror 6.0.1** - 代码编辑器
- **Neo4j Driver 5.22.0** - 图数据库驱动
- **dhtmlx-gantt 8.0.6** - 甘特图组件
- **Protobuf.js 7.3.0** - Protocol Buffers 支持

### 开发工具
- **Vitest 4.0.18** - 单元测试框架
- **ESLint 9.20.1** - 代码质量检查
- **Prettier 3.5.0** - 代码格式化

---

## 📦 快速开始

### 环境要求

- Node.js >= 18.0.0（推荐 20，与 Docker 构建环境一致）
- npm >= 8.0.0 或 yarn >= 1.22.0

### 安装依赖

```bash
# 使用 npm
npm install

# 或使用 yarn
yarn install
```

### 开发模式

```bash
npm run dev
```

项目将在 `http://0.0.0.0:5173` 启动（可通过局域网访问）

### 生产构建

```bash
npm run build
```

构建产物将输出到 `dist` 目录

### 预览构建

```bash
npm run preview
```

### 代码检查

```bash
npm run lint:eslint
```

### 运行测试

```bash
npm run test
```

---

## 📁 项目结构

```
LaViCWebGitHub/
├── public/                 # 静态资源目录
│   ├── js/                # JavaScript 配置文件
│   │   └── config/        # 环境配置（API 地址、系统参数等）
│   ├── proto/             # Protocol Buffers 定义文件
│   ├── cesium/            # Cesium 静态资源（地形、影像等）
│   └── assets/            # 其他静态资源（图片、字体等）
├── src/                   # 源代码目录
│   ├── assets/            # 项目资源文件
│   │   ├── images/        # 图片资源
│   │   ├── icons/         # 图标资源
│   │   └── styles/        # 全局样式文件
│   ├── components/        # 公共组件目录
│   │   ├── Common/        # 通用基础组件（按钮、表单、弹窗等）
│   │   ├── cesiumVue/     # Cesium 3D 地球相关组件
│   │   ├── ReinforcementLearning/  # 强化学习功能组件
│   │   ├── simModelLib/   # 仿真模型库组件
│   │   │   ├── agentModelList.vue      # 智能体模型列表
│   │   │   ├── EnvironmentAssets.vue   # 环境资产管理
│   │   │   └── mineModelList.vue       # 建筑模型列表
│   │   ├── scenarioConfig/# 场景配置组件
│   │   ├── scenarioManager/# 场景管理组件
│   │   ├── OODANet/       # OODA 决策循环网络组件
│   │   ├── evaluationManagement/  # 评估管理组件
│   │   ├── intelligenceGannt/     # 情报甘特图组件
│   │   ├── formationVue/  # 编队管理组件
│   │   ├── extend/        # 扩展功能组件
│   │   ├── dynamic/       # 动态组件
│   │   ├── situation/     # 态势感知组件
│   │   ├── AIConversation/# AI 对话组件
│   │   └── ...            # 其他业务组件
│   ├── composables/       # Vue 3 组合式函数（Composition API）
│   │   └── useCesium.js   # Cesium 相关的可复用逻辑
│   ├── language/          # 国际化配置
│   │   ├── zh-CN.js       # 中文语言包
│   │   └── en-US.js       # 英文语言包
│   ├── layout/            # 布局组件
│   │   ├── MainLayout.vue # 主布局
│   │   └── SideBar.vue    # 侧边栏
│   ├── router/            # Vue Router 路由配置
│   │   └── index.js       # 路由定义与权限控制
│   ├── store/             # Vuex 状态管理
│   │   ├── modules/       # 模块化 store
│   │   │   ├── user.js    # 用户状态
│   │   │   ├── cesium.js  # Cesium 状态
│   │   │   └── ...        # 其他业务模块
│   │   └── index.js       # Store 入口
│   ├── utils/             # 工具函数库
│   │   ├── request.js     # HTTP 请求封装
│   │   ├── cesiumUtils.js # Cesium 工具函数
│   │   ├── dateUtils.js   # 日期处理工具
│   │   └── ...            # 其他工具函数
│   ├── views/             # 页面视图（路由页面）
│   │   ├── Assessment/    # 评估管理页面
│   │   │   └── AssessmentList.vue  # 评估列表
│   │   ├── DoEmana/       # 实验设计 (DoE) 页面
│   │   │   └── DoEList.vue         # DoE 列表
│   │   ├── debug/         # 调试工具页面
│   │   │   ├── DebugPanel.vue      # 调试面板
│   │   │   └── ParamMonitor.vue    # 参数监控
│   │   ├── intelligence/  # 情报系统页面
│   │   │   ├── IntelligenceList.vue # 情报列表
│   │   │   └── IntelligenceDetail.vue # 情报详情
│   │   ├── spaceFlight/   # 航天模块页面
│   │   │   ├── MissionPlanning.vue  # 任务规划
│   │   │   └── OrbitVisualization.vue # 轨道可视化
│   │   ├── PassStation/   # 过站管理页面
│   │   ├── situation/     # 态势感知页面
│   │   │   ├── SituationMap.vue     # 态势地图
│   │   │   └── SituationAnalysis.vue # 态势分析
│   │   ├── admin/         # 系统管理页面
│   │   │   ├── UserManagement.vue   # 用户管理
│   │   │   └── SystemSettings.vue   # 系统设置
│   │   └── Home.vue       # 首页
│   ├── App.vue            # 根组件（应用入口组件）
│   ├── main.js            # 应用入口文件（Vue 实例创建、插件注册）
│   └── style.css          # 全局样式文件
├── docs/                  # 项目文档目录
│   ├── api/               # API 接口文档
│   ├── components/        # 组件使用文档
│   └── deployment/        # 部署文档
├── dist/                  # 构建输出目录（生产环境打包文件）
├── node_modules/          # npm 依赖包目录
├── SKILL.md              # 项目样式与设计规范文档
├── README.md             # 项目说明文档
├── vite.config.js        # Vite 构建工具配置
├── tailwind.config.js    # Tailwind CSS 配置
├── vitest.config.js      # Vitest 测试框架配置
├── vitest.setup.js       # Vitest 测试环境设置
├── eslint.config.js      # ESLint 代码检查配置
├── Dockerfile            # Docker 容器化配置
├── docker-entrypoint.sh  # Docker 启动脚本
├── nginx.conf            # Nginx 服务器配置
├── package.json          # 项目依赖与脚本配置
├── package-lock.json     # 依赖版本锁定文件
└── yarn.lock             # Yarn 依赖版本锁定文件

```

### 📂 目录详细说明

#### 🔹 `/public` - 静态资源目录
存放不需要经过构建工具处理的静态文件，这些文件会被直接复制到构建输出目录。
- **js/config/** - 环境配置文件，包含 API 地址、WebSocket 地址等运行时配置
- **proto/** - Protocol Buffers 协议定义文件，用于数据序列化
- **cesium/** - Cesium 库所需的静态资源（Workers、Assets 等）

#### 🔹 `/src` - 源代码目录

##### **components/** - 组件库
存放可复用的 Vue 组件，按功能模块划分：
- **Common/** - 基础通用组件（按钮、输入框、对话框等）
- **cesiumVue/** - Cesium 3D 地球相关的所有组件
- **ReinforcementLearning/** - 强化学习模块的所有组件
- **simModelLib/** - 仿真模型库相关组件
- **scenarioConfig/** & **scenarioManager/** - 场景配置与管理
- **OODANet/** - OODA（观察-定向-决策-行动）循环可视化
- **evaluationManagement/** - 评估体系相关组件

##### **views/** - 页面视图
存放路由对应的页面组件，每个目录代表一个功能模块：
- **Assessment/** - 评估管理模块（评估指标、评估任务、结果分析）
- **DoEmana/** - 实验设计模块（DoE 配置、批量执行、结果可视化）
- **debug/** - 调试工具模块（参数监控、日志查看、性能分析）
- **intelligence/** - 情报系统模块（情报收集、分析、展示）
- **spaceFlight/** - 航天任务模块（轨道计算、任务规划、可视化）
- **PassStation/** - 过站管理模块（卫星过站预测与管理）
- **situation/** - 态势感知模块（实时态势、多源融合、预测分析）
- **admin/** - 系统管理模块（用户管理、权限配置、系统设置）

##### **store/** - 状态管理
使用 Vuex 进行全局状态管理，采用模块化设计：
- 用户信息、权限状态
- Cesium 实例、相机状态、实体管理
- 场景配置、仿真状态
- 各业务模块的状态数据

##### **router/** - 路由配置
定义应用的路由结构，包括：
- 路由路径与组件映射
- 路由守卫（权限验证、登录检查）
- 路由懒加载配置

##### **utils/** - 工具函数
封装常用的工具函数和业务逻辑：
- **request.js** - Axios 封装，统一处理 HTTP 请求
- **cesiumUtils.js** - Cesium 相关的工具函数
- **dateUtils.js** - 日期时间处理
- 其他业务工具函数

##### **composables/** - 组合式函数
Vue 3 Composition API 的可复用逻辑：
- 封装可复用的状态逻辑
- 生命周期钩子的复用
- 响应式数据的共享

##### **language/** - 国际化
多语言支持配置文件，支持中英文切换。

#### 🔹 配置文件说明

- **vite.config.js** - Vite 构建配置，包括插件、别名、代理等
- **tailwind.config.js** - Tailwind CSS 配置，自定义主题、颜色、间距等
- **vitest.config.js** - 单元测试配置
- **eslint.config.js** - 代码规范检查配置
- **package.json** - 项目元信息、依赖包、脚本命令

#### 🔹 部署相关

- **Dockerfile** - Docker 镜像构建配置
- **nginx.conf** - Nginx 服务器配置（反向代理、静态资源服务）
- **docker-entrypoint.sh** - Docker 容器启动脚本

---

## 🎯 主要功能模块

### 1. 强化学习系统
- 强化学习模型配置与管理
- 训练过程可视化
- 动作与参数编辑
- 训练数据实时展示

### 2. 实验设计 (DoE)
- 实验配置管理
- 批量实验执行
- 结果分析与可视化
- 参数优化

### 3. 3D 可视化
- Cesium 三维地球渲染
- 实体与轨迹展示
- 地形与影像加载
- 相机控制与交互

### 4. 态势感知
- 实时态势展示
- 多源数据融合
- 态势分析与预测

### 5. 评估管理
- 评估指标配置
- 评估任务执行
- 结果统计与报告

### 6. 调试工具
- 参数监控
- 日志查看
- 性能分析
- OODA 循环追踪

### 7. 场景管理
- 场景配置
- 案例库管理
- 场景编排

### 8. 仿真模型库
- 智能体模型
- 环境资产
- 建筑模型
- 气象模型

---

## 🎨 设计规范

项目遵循统一的设计系统规范，详见 [SKILL.md](./SKILL.md)

### 主题配置
- 默认主题: `gaea`
- 暗色主题: `gaea_dark`
- DaisyUI 前缀: `daisy-`（项目系统内页面启用；独立页面若未启用前缀则使用默认类名）

### 样式约定
- 优先使用 Tailwind CSS 工具类
- 组件样式遵循 DaisyUI 规范
- 响应式设计支持移动端、平板、桌面

---

## 🐳 Docker 部署

### 构建镜像

```bash
docker build -t lavicweb .
```

### 运行容器

```bash
docker run -d -p 80:80 \
  -e APP_ENV=prd \
  -e BASE_URL=http://your-api-host/api/v1 \
  lavicweb
```

### 运行时配置注入

容器启动时会根据环境变量切换 `public/js/config/` 下的配置文件并可覆盖后端 API 地址：

- `APP_ENV=uat|prd`：分别使用 `index.uat.js` / `index.prd.js` 覆盖到 `index.js`
- `BASE_URL=...`：将 `window.BaseUrl` 注入为指定值（用于统一服务 API 前缀）

---

## 🔧 配置说明

### Vite 配置
- 支持 Cesium 插件
- WASM 支持
- CommonJS 兼容
- 最大内存限制: 4096MB

### 环境变量
配置文件位于 `public/js/config/index.js`

常用字段（运行时从 `window` 读取）：

- `window.BaseUrl`：统一服务 API 前缀（HTTP）
- `window.wsUrl`：强化学习等模块 WebSocket 地址（注意该字段在代码中会拼接 `ws://`）
- `window.reviewUrl`：回放服务地址
- `window.chatUrl`：问答服务地址
- `window.requestType`：请求模式（`unified` / `micro`）
- `window.isHttps`：是否为 https 模式

多环境配置文件：

- `public/js/config/index.uat.js`
- `public/js/config/index.prd.js`

在 Docker 部署场景中，可通过 `APP_ENV` 自动切换配置文件；详见上方 Docker 部署说明。

---

## 🧬 Proto 生成

项目内置 proto 编译脚本，会将 `public/proto/*.proto` 编译为可在前端使用的 JS 模块：

```bash
npm run proto
```

输出文件：`public/proto/proto.js`

---

## 📝 开发规范

### 代码风格
- 使用 ESLint 进行代码检查
- 使用 Prettier 进行代码格式化
- 遵循 Vue 3 Composition API 最佳实践

### 组件开发
- 使用 `<script setup>` 语法
- 组件命名采用 PascalCase
- Props 和 Emits 需明确定义

### 提交规范
- 提交信息需清晰描述变更内容
- 遵循 Conventional Commits 规范

---

## 🧪 测试

项目使用 Vitest 进行单元测试

```bash
# 运行测试
npm run test

# 测试覆盖率
npm run test -- --coverage
```

---

## 📄 许可证

本项目为私有项目，未经授权不得使用或分发。

---

<div align="center">

**Built with ❤️ using Vue 3 & Cesium**

</div>
