# LaViCWeb 设计系统 Skill

## 概述
本 Skill 封装了 LaViCWeb 项目的设计系统、编码规范和视觉样式。旨在确保所有页面（包括独立于主项目结构生成的页面）的一致性。

## 内容
- **`SKILL.md`**: 核心指南，包含 UI/UX、组件使用、命名约定和最佳实践。
- **`styles.css`**: 视觉样式的单一事实来源（Source of Truth），包含 DaisyUI 主题配置（`gaea`, `gaea_dark`）、自定义动画和工具类。

## 使用说明

### 通用开发
在 LaViCWeb 项目内开发时：
1.  **严格遵循 `SKILL.md`。**
2.  按照项目配置，使用 `daisy-` 前缀调用 DaisyUI 组件。
3.  利用现有的 `src/style.css`（其内容与此处的 `styles.css` 镜像一致）作为全局样式。

### 生成独立页面
当生成运行在主项目环境之外的独立 HTML 页面或组件时：
1.  **阅读并应用 `SKILL.md`** 中的结构和交互模式。
2.  **阅读 `styles.css`** 并将相关的 CSS 定义（特别是 `@plugin "daisyui/theme"` 块和基础 `body` 样式）直接包含在生成页面的 `<style>` 块中。
    - 这确保了自定义的 `gaea` 主题即使在没有项目构建流程的情况下也能生效。
3.  不要依赖项目特定的路径（例如 `/src/...`）或组件，除非它们被自包含在生成内容中。

## 参考
- **设计系统规则**: [SKILL.md](./SKILL.md)
- **视觉样式**: [styles.css](./styles.css)
