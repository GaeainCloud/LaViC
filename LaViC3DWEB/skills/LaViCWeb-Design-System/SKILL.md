---
name: LaViCWeb 前端样式与设计系统约束
description: 统一页面视觉层级、组件风格与交互细节，确保 DaisyUI + Tailwind + Antd 在同一设计语言下输出稳定一致的界面。融合了 UI/UX Pro Max 的高级设计原则。
---

# 项目样式规范与 UI/UX 核心原则

## 1. UI/UX 核心原则 (UI/UX Pro Max)

本章节定义了设计系统背后的高阶原则，适用于所有界面设计与开发决策。

### 1.1 视觉设计与层级
- **布局平衡**：分析布局的平衡性、对齐和间距。确保内容有呼吸感。
- **视觉层级**：通过排版层级（Typography scale）和颜色权重（Color weight）建立清晰的信息结构。重要的内容（如标题、主操作）必须在视觉上更突出。
- **留白（Whitespace）**：优化留白使用以提升可读性和聚焦度。使用一致的间距单位（见 Design Tokens）。

### 1.2 交互设计
- **组件状态**：定义清晰的组件状态：默认（Default）、悬停（Hover）、激活（Active）、聚焦（Focused）、禁用（Disabled）、加载中（Loading）、错误（Error）。
- **反馈循环**：确保每个用户操作都有即时的可见反馈（例如成功 Toasts、错误消息、加载骨架屏）。
- **过渡动画**：优化过渡时间（UI 交互建议 200ms-300ms），避免生硬的突变。

### 1.3 无障碍性 (A11y)
- **标准**：强制执行 WCAG 2.1 AA 标准。
- **对比度**：检查文本颜色对比度（至少 4.5:1）。
- **键盘导航**：验证键盘导航（Focus rings、Tab 顺序）。所有可交互元素必须能通过键盘访问。
- **屏幕阅读器**：确保兼容屏幕阅读器（正确使用 ARIA 标签、语义化 HTML）。

### 1.4 现代前端模式
- **响应式设计**：采用移动优先（Mobile-first）策略，适配断点。
- **组件组合**：推荐组件组合模式，避免巨型组件。
- **实用工具类**：优先使用现代 CSS/Tailwind 工具类。

---

## 2. 项目落地规范 (LaViCWeb Design System)

本章节是将上述原则落地到具体的 DaisyUI + Tailwind + Antd 技术栈的详细规定。

### 2.1 目标
- 统一页面视觉与交互：同类页面“操作栏 / 卡片 / 空状态 / 弹窗”的结构一致
- 优先复用 DaisyUI + Tailwind 的既有组件体系，减少自定义样式碎片
- 图标与弹层用法稳定：避免 DOM 被第三方脚本接管导致渲染/更新异常

### 2.2 全局约定
- **DaisyUI 前缀**：项目内启用 `prefix: daisy-`，因此在“项目系统内页面”中组件类名必须使用 `daisy-btn / daisy-card / daisy-badge / daisy-tabs ...`；若是不在项目内运行的独立页面（未启用该前缀），则按 DaisyUI 默认类名使用 `btn / card / badge / tabs ...`
- **主题与暗色**：
  - DaisyUI theme：`gaea`（默认）与 `gaea_dark`（暗色）
  - Tailwind 暗色：`darkMode: 'class'`，暗色通常同时依赖 `data-theme` 与 `html.dark`
  - **命名统一**：统一使用 `gaea_dark`（下划线）。避免 `gaea-dark`（连字符）与 `gaea_dark` 混用导致 theme 未命中
- **适用范围**：本规范既适用于“项目系统内页面”，也适用于“独立生成页面”。当不在项目内运行时，不能依赖项目私有组件与路径。
- **语言与文案**：默认简体中文；空态/提示/按钮文案要明确动作与结果，不要含糊

### 2.3 重要：样式引用
当生成独立于项目之外的页面时，必须确保包含 `styles.css` 中定义的核心样式，特别是 DaisyUI 的 `gaea` 和 `gaea_dark` 主题配置以及基础的 body 样式。这保证了独立页面与系统内页面视觉风格的一致性。

### 2.4 使用模式（必须先判断）
#### A. 项目系统内页面（推荐）
- 可以使用项目内组件与资源路径（例如 `src/components/Common/*`、`/public/*`）
- 允许复用项目既有主题（DaisyUI `gaea/gaea_dark`）与全局样式约定

#### B. 独立生成页面（不在项目内运行）
- 禁止依赖项目私有组件（例如 `DataPagination.vue`）与项目专属路径（例如 `/public/...`）
- 若需要分页/空态/弹窗：
  - 优先使用通用组件库（Ant Design Vue / Element Plus）或自绘最小可用组件
  - Font Awesome 需通过 CDN 或打包方式引入（不能假设项目入口已全局引入）
- **必须内联或引用 `styles.css` 中的关键样式**，以确保 DaisyUI 主题生效。

### 2.5 页面结构模板
#### 顶部操作栏（筛选 + 操作按钮）
- 外层容器推荐：
  - `bg-white gaea-dark:bg-gray-800 rounded-lg shadow-sm mb-6`
- 内层布局推荐：
  - `flex flex-wrap gap-4 items-end justify-between p-6`
- 左侧：筛选/搜索（允许换行）
  - label：`block font-medium text-xs text-base-content/60 mb-1`
  - select：`daisy-select daisy-select-bordered daisy-select-sm w-full`
  - input：`daisy-input daisy-input-bordered daisy-input-sm w-full`
- 右侧：操作按钮组（尽量同一行）
  - 主动作（新增/新建/保存）：`daisy-btn daisy-btn-sm daisy-btn-primary`
  - 次动作（导出/上传/批量）：`daisy-btn daisy-btn-sm daisy-btn-outline border-base-300 font-normal`
- 交互建议：
  - 筛选控件变更（select/change）即时触发刷新；搜索输入建议 300ms 防抖
  - 重要按钮（保存/新增）靠右显示，避免放在右下角等易忽略位置

#### 列表卡片（Cards）
- 卡片容器：
  - `daisy-card daisy-card-compact daisy-bg-base-100 shadow-md hover:shadow-xl transition-shadow duration-300 w-full max-w-sm daisy-border`
- 图片区域：
  - 高度优先 `h-48`；无图时显示占位图标（低对比色）而不是空白
- 标题与信息区：
  - 标题建议 `text-lg font-medium truncate`
  - 信息项统一 `text-sm text-gray-500 gaea-dark:text-gray-400`，图标使用 `mr-2`
- 底部操作区：
  - 使用 `daisy-card-actions` + `flex flex-wrap gap-2`
  - 图标按钮使用 `daisy-btn daisy-btn-sm daisy-btn-outline`
  - 删除按钮用 `daisy-btn-error daisy-btn-outline`，并可用 `ml-auto` 靠右
  - 可用 `daisy-tooltip` 提示（预览/配置/下载/删除等）
- 删除/危险操作：
  - 必须二次确认（`Modal.confirm` 或 `<dialog>`）
  - 成功后立即刷新列表，并提示“删除成功/失败原因”

#### 空状态（Empty）
- 页面级空状态建议统一为：
  - 容器：`flex flex-col items-center justify-center py-12 text-center`
  - 若使用 Ant Design：`<a-empty />` + 1 行引导文案（`text-xs text-base-content/50`）
  - 若自绘：图标 + 标题 + 引导文案，颜色保持低对比（`text-base-content/50`）
- 空状态不要“撑满假数据”，优先真实数据 + 空态引导
- 同一页面不要混用两套空态风格（要么统一 `<a-empty />`，要么统一自绘）

#### 弹窗/抽屉（Modal/Drawer）
- 全屏/半屏弹窗：内容区可滚动 `overflow-y-auto`，底部按钮固定 `border-t` + `flex justify-end gap-3`
- 删除确认必须二次确认（如 `Modal.confirm` 或 `<dialog>`），避免误操作
- 弹窗内表单：
  - 必填项用 `*` 明确标识
  - 错误提示贴近字段展示（`daisy-input-error` / `daisy-textarea-error`）

### 2.6 表单规范（避免交互混乱）
- 表单布局：
  - label 统一在上方，且用弱化色（`text-base-content/60`）+ 必填 `*`
  - 分组用 `grid grid-cols-1 md:grid-cols-2 gap-4/6`，不要在同一行塞 3 个以上输入
- 校验与提示：
  - 校验错误贴近字段，不在页面顶部堆一串错误
  - 校验时机：默认 submit 校验；必要时 blur 校验（例如必填名称）
  - 禁止“静默失败”：保存失败必须给原因或提示下一步
- 禁用态：
  - 禁用输入要有视觉差异（例如 `bg-base-200/30`）并说明原因（tooltip/提示条）
  - 运行/只读模式下隐藏或禁用“保存/新增”等主操作，避免误触
- 提交流程：
  - 保存/提交按钮点击后进入 loading 并禁用，防止重复提交
  - 成功提示统一为“操作对象 + 成功”（例如“删除成功/保存成功”）

### 2.7 图标规范（Font Awesome 优先）
#### 允许的两种用法
- **普通静态图标**：使用 `<i class="fas fa-xxx">`（项目已全局引入 Font Awesome）
- **需要动态切换/高频更新的图标**：优先使用 `@fortawesome/vue-fontawesome` 的 `<font-awesome-icon>` 组件，避免 `fontawesome-free/js/all.js` 运行时替换 DOM 引发更新异常

#### 统一前缀
- 统一使用 `fas/fa-xxx`（或 `fa-solid fa-xxx` 任选其一，但项目内要一致），避免两套写法混用
- 禁止在组件内通过 CDN 再引入 Font Awesome（项目入口已全局引入）
- 禁止使用 emoji 作为主要图标

### 2.8 交互与可用性
- 重要按钮不要放在易忽略区域：表单保存/主操作尽量放在标题栏或操作栏右侧
- 筛选默认值要贴合用户常用路径（例如默认选中“我自己/当前用户”）
- 列表操作（删除/修改）要有权限/状态禁用逻辑，并给出明确提示文案
- Hover/动效（在不影响性能的前提下）：
  - 按钮 hover：颜色变化
  - 卡片 hover：阴影增强（`hover:shadow-xl`）
  - 内容切换/加载：淡入动画（项目中已用 `fade-in` / `animate-fade-in-up`）

### 2.9 可访问性（A11y）
- 所有可点击元素必须满足：可见状态 + 可聚焦 + 可理解
- 图标按钮必须提供可读替代：
  - 优先 `title` + `daisy-tooltip`
  - 若是纯图标按钮且无文案，必须补 `aria-label`（独立页面尤其重要）
- 仅靠颜色表达状态不够：成功/失败/警告必须有图标或文字辅助（例如 `保存失败：权限不足`）
- 表单错误必须“靠近字段”展示，且错误态样式清晰（边框/提示文本）
- 键盘可用性（必须可操作）：
  - Modal/Drawer 打开后焦点应停留在弹层内，背景不可继续 tab 操作
  - Esc 关闭/取消要明确（若禁用 Esc，需解释原因）
  - 重要按钮/输入框在键盘聚焦时必须有清晰焦点样式（避免 focus 被隐藏）
- 对比度与可读性：
  - 弱化文本用 `text-base-content/60` 或 `text-gray-500 gaea-dark:text-gray-400`，不要灰到不可读
  - 禁用态不要只降透明度；同时保持文案可读并补 tooltip 说明原因

### 2.10 近期页面改动对齐点（落地清单）
- 操作栏：左筛选右按钮，按钮尺寸 `daisy-btn-sm`，主动作 `daisy-btn-primary`
- 卡片：`shadow-md` + `hover:shadow-xl`，底部操作用 `daisy-card-actions` + `daisy-btn-outline`
- 空态：统一使用 `<a-empty />` 或统一自绘模板（两者不要同页面混用）
- 主题切换图标：动态场景优先 `<font-awesome-icon>`（太阳/月亮）而不是 `<i>`

### 2.11 响应式与兼容性
- 响应式必须覆盖：手机 / 平板 / 桌面
  - 工具栏允许换行（`flex-wrap`），卡片列表用响应式列数（`grid-cols-*`）
  - 移动端保证点击热区与间距（优先 `daisy-btn-sm` 以上，避免过密图标堆叠）
- 浏览器兼容：Chrome / Safari / Firefox；避免实验性 CSS 特性

#### 适配原则（避免页面混乱）
- **先布局后细节**：先保证信息结构在小屏/大屏都成立，再做间距与字号微调
- **避免横向溢出**：
  - 容器优先 `min-w-0`、文本优先 `truncate/line-clamp-*`
  - 表格/代码/长 JSON 必须放在可滚动容器中（`overflow-auto`），不要让页面整体出现横向滚动条
- **断点策略（建议）**：
  - `sm`：单列（表单/卡片 1 列）
  - `md`：2 列
  - `lg`：3–4 列（根据卡片宽度与信息密度）
  - `xl/2xl`：最多 5 列（卡片页常用），避免过密导致可读性下降
- **操作栏适配**：
  - 小屏：右侧按钮组允许换行或折叠为“更多操作”，但主按钮必须可见
  - 大屏：维持“左筛选右按钮”的单行布局；按钮组不要被挤到第二行造成视觉跳动
- **弹层与下拉适配**：
  - 下拉/弹层在小屏容易遮挡，优先设置合理的 `maxHeight` 并允许内部滚动
  - 地图/全屏页面必须明确 `getPopupContainer` 与 z-index 策略，避免弹层被遮挡或盖住主操作
- **图标按钮适配**：
  - 图标按钮必须带 tooltip 或可访问性 title
  - 小屏避免纯图标堆叠过密；必要时改成“图标 + 文案”或折叠

### 2.12 性能与资源
- 避免不必要的大型依赖；能用现有组件就不要新引库
- 长列表/长内容优先分页与懒加载（图片 `loading="lazy"` 优先）

### 2.13 状态规范（Loading / Empty / Error）
- Loading：
  - 列表/卡片页：优先使用居中 Spinner 或骨架屏，并避免高度跳动（保持容器占位）
  - 表单/弹窗：保存按钮内 loading + 禁用，避免重复提交；重要区域可加 `daisy-loading`
  - 不要“全页乱跳”：加载前后布局必须稳定（同一容器高度/结构尽量不变）
- Empty：
  - 不要用 mock 数据“填充空列表”
  - 空态必须给“下一步引导”（例如“调整筛选/上传/新增”），且按钮/链接可达
  - 同一页面不要混用两套空态风格（要么统一 `<a-empty />`，要么统一自绘）
- Error：
  - API 错误优先展示后端 `message/msg`；否则使用统一兜底文案
  - 错误提示要能定位对象与动作：`动词 + 对象 + 失败原因`（例如“删除 POI 失败：权限不足”）
  - 禁止静默失败：任何保存/删除/启动等主动作失败必须提示且可追踪（至少提示后端 message）

### 2.14 权限与状态禁用（必须可解释）
- UI 层必须体现“不可操作”：
  - 用 `disabled` 禁用按钮/输入（而不是仅隐藏），并用 tooltip 说明原因
  - 运行中/只读模式：主操作（保存/新增/删除/启动）必须禁用或隐藏，并在页面显著位置提示当前状态
- 接口层仍要二次校验：
  - 即使前端禁用了按钮，也必须假设用户可能绕过 UI 触发请求，失败提示需清晰
- 禁用态视觉统一：
  - 输入禁用：保持可读性（例如 `bg-base-200/30`），不要变成“看不清”
  - 图标按钮禁用：仍需 `title/tooltip`，避免用户不知道为什么点不了

### 2.15 分页（DataPagination 组件）
- **项目内模式（A）**：优先使用封装组件 [DataPagination.vue](file:///d:/gaea/LaViCWebGitHub/src/components/Common/DataPagination.vue)，避免重复造分页 UI
  - 典型用法：`v-model:current` / `v-model:pageSize` / `:total` / `:pageSizeOptions` / `@change`
  - `change` 回调参数为 `{ page, pageSize }`，页面侧统一在 `changePage` 中更新状态并触发拉取数据
  - 切换 `pageSize` 时组件会自动重置到第 1 页并触发 `change`，页面侧不要再额外手动重置避免重复请求
- **独立模式（B）**：不要引用项目组件
  - 优先用 UI 库自带分页（如 Ant Design Vue Pagination）或自绘分页
  - 事件参数统一对齐为 `{ page, pageSize }` 的内部接口，保证页面逻辑一致

### 2.16 设计 Token（非常重要）
- **颜色与背景**：优先使用 DaisyUI/Tailwind token，而不是自造颜色
  - 背景：`bg-base-100 / bg-base-200/50`
  - 边框：`border-base-200 / border-base-300`
  - 文本：`text-base-content`，弱化信息用 `text-base-content/60` 或 `text-gray-500 gaea-dark:text-gray-400`
  - 语义色：`daisy-btn-primary / daisy-btn-error / daisy-badge-primary`
- **圆角与阴影**：统一 `rounded-lg/rounded-xl` 与 `shadow-sm/shadow-md`，hover 强化为 `hover:shadow-xl`
- **避免内联样式**：除非是必须的定位/尺寸（例如 dropdown zIndex、sticky 位置补偿），否则不要写 `style="color: ..."` 或自定义 RGB

### 2.17 格式化规范（时间 / 数字 / 单位）
- 时间展示必须统一格式，避免同页多种写法：
  - 日期：`YYYY-MM-DD`
  - 日期时间：`YYYY-MM-DD HH:mm:ss`
  - 持续时间：优先 `HH时mm分ss秒` 或 `mm:ss`（按场景二选一，但同页一致）
- 数字展示必须明确精度：
  - 百分比：统一 `0–100%` 或 `0–1`，不要混用；UI 展示建议 `xx%`
  - 小数位：默认保留 2 位（例如高度/距离），必要时在字段名标注单位与精度
  - 空值：统一显示 `-` 或 `未知`（按模块统一），不要 `null/undefined/NaN`
- 单位展示：
  - 单位写在数值后：`13.32m`、`2.8 GB`（注意空格规则按页面统一）
  - 文件/存储：统一使用 `KB/MB/GB`，且大小写一致

### 2.18 Ant Design Vue 混用规则
- Antd 适合：`message`、`Modal.confirm`、`a-empty`、`a-select`、`a-upload`、`a-drawer`、`a-collapse`
- DaisyUI 适合：页面结构与基础组件（按钮/卡片/输入/标签/弹窗外壳）
- 弹层组件（Select/Dropdown/Modal）：
  - 尽量指定 `getPopupContainer` 指向当前面板容器，避免被地图/全屏层遮挡
  - 必要时通过 `dropdownStyle` 提升 z-index，但要有统一上限策略，避免全项目到处写魔法数

### 2.19 弹层容器与层级（z-index）策略
- 目标：解决“下拉被遮挡 / 弹窗盖不住 / 地图层压住 UI / 适配时弹层乱飞”等常见问题
- **容器策略**：
  - 默认：弹层挂在当前面板容器（`getPopupContainer`），避免被路由/布局裁剪
  - 地图/全屏：弹层必须挂在更高层容器（例如面板根节点），并确保该容器不被 `overflow: hidden` 裁剪
- **z-index 分层建议（优先用体系，不要随手写魔法数）**：
  - 基础内容：0–10
  - 头部/固定工具条：20–50
  - 下拉/Popover：100–200
  - Modal/Drawer：300–400
  - 全局消息（message/toast）：500+
- **Do/Don’t**：
  - Do：只在少数入口封装处统一设置 z-index；页面内尽量不写固定大数
  - Don’t：同一页面多处写 999999999；会造成遮挡不可控与后续维护困难

### 2.20 图标使用进一步细化（避免 Vue 更新异常）
- 静态/低频变更图标：可以使用 `<i class="fas fa-xxx">`
- 高频动态切换/依赖条件渲染的图标：优先使用 `<font-awesome-icon>`（例如主题切换、训练状态 spinner/完成态等）
- 禁止在组件内再次引入 Font Awesome CDN/JS：
  - 项目入口已全局引入；重复引入容易引发 DOM 替换，从而导致 Vue patch 异常或闪烁
- 图标按钮必须具备可理解文案：
  - 有文字：图标可省 aria-label
  - 纯图标：必须 `title` / tooltip + `aria-label`

### 2.21 表格/列表信息密度（避免适配时堆叠）
- 表格页（信息密）：字段要有优先级，移动端优先“关键字段 + 更多详情”
- 卡片页（信息疏）：卡片内信息项建议不超过 6 行，更多信息放详情页/折叠
- 同页不要混用“高密表格 + 高密卡片”两套信息形态（避免视觉噪音与适配崩溃）

### 2.22 工程与质量（建议硬约束）
- 代码风格：
  - 命名、状态前缀、事件函数命名按本文约束执行（`handleXxx`、`isXxx/hasXxx/shouldXxx`）
  - import 组织按“第三方 -> 项目工具 -> 组件”顺序，避免乱序导致 diff 噪音
- 交互质量：
  - 所有主动作必须有 loading 与明确成功/失败反馈
  - 列表/配置类页面必须具备 Loading/Empty/Error 三态
- 回归边界：
  - 地图/全屏页面：必须重点检查弹层遮挡（getPopupContainer + z-index 分层）
  - 高度动态区域：必须检查布局跳动与滚动条抖动

### 2.23 内容与信息架构
- 先明确页面形态：列表页 / 详情页 / 配置页 / 仪表盘，再决定信息密度与布局
- 重要信息“先结论后细节”：标题、状态、主操作优先；次要信息折叠或弱化显示
- 说明性文字尽量短，必要时用 tooltip/secondary text，避免大段堆叠影响可读性

### 2.24 编码规范（Vue3 / TS/JS）
#### 组件结构
- 单文件组件建议顺序：`<template>` → `<script setup>` → `<style scoped>`
- 逻辑分区：状态（ref/reactive）→ computed → watch → methods/handlers → lifecycle
- 组件命名：文件名 PascalCase；组件名语义化（例如 `EnvironmentAssets`、`DataPagination`）

#### 命名与状态
- 事件处理函数使用动词开头：`handleXxx` / `onXxx` / `toggleXxx` / `fetchXxx`
- 布尔值使用 `is/has/can/should` 前缀：`isLoading`、`hasError`
- 列表页分页状态统一：`currentPage`、`itemsPerPage`、`totalItems`

#### 数据与接口
- API 调用必须有错误处理：`try/catch` + 明确的 `message.error`
- 不要在列表为空时用“模拟数据”填充；用空态引导
- 更新/删除后统一刷新列表，并给出成功提示
- 提交 payload 只传必要字段；显示字段（如 audit）不要用于新增接口

#### 注释约定
- 非显而易见的业务规则/边界条件（例如新增不传 id、保存时参数回退策略）
- 与第三方库/浏览器兼容相关的 workaround
- 性能或安全相关的理由说明
- 注释要短、可执行、描述“为什么”，避免描述“代码做了什么”

#### 样式与类名
- 优先使用 Tailwind/DaisyUI 类，不要手写大量 scoped CSS
- 禁止在组件内引入外部 CSS/CDN（Font Awesome 已全局引入），避免重复与冲突
- 动态 class 优先用对象/三元表达式，避免拼接过长字符串导致可读性下降

### 2.25 发布前自检清单 (Checklist)
在代码提交或 UI 审查时，请务必检查以下项目：

#### 基础
- [ ] 控制台无报错/无未处理 Promise 报错
- [ ] 无全局横向滚动条（除非某个明确容器需要横向滚动）

#### 状态
- [ ] Loading/Empty/Error 三态齐全且不跳布局
- [ ] 保存/删除等危险操作有二次确认与明确结果提示

#### 适配
- [ ] 手机/平板/桌面断点下布局稳定（操作栏不乱跳、卡片不挤压溢出）
- [ ] 长文本/长 JSON/代码块在容器内滚动，不顶开页面
- [ ] 触摸目标（Touch targets）在移动端至少 44x44px

#### 交互与 A11y
- [ ] 纯图标按钮有 tooltip/title/aria-label
- [ ] Modal 打开后焦点可控，Esc/取消行为符合预期
- [ ] 焦点环（Focus rings）在键盘操作时可见

#### 弹层
- [ ] 下拉/弹层不被遮挡（getPopupContainer/z-index 策略生效）

#### 数据
- [ ] 提交 payload 不包含仅用于展示的字段（如 audit），新增/修改字段规则符合后端约定
- [ ] 时间/单位/空值展示口径一致（不出现 null/undefined/NaN）
