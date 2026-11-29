import globals from "globals";
import js from "@eslint/js";
import vue from "eslint-plugin-vue";

export default [
  {
    ignores: [
      'dist/**',
      'node_modules/**',
      'public/**',
      '*.config.js',
      '*.d.ts'
    ]
  },
  {
    files: ["**/*.{js,mjs,cjs,vue}"],
    languageOptions: {
      globals: {
        ...globals.browser,
        globalConfig: "readonly",
        $i18nConfig: "readonly",
        $extend: "readonly",
        moment: "readonly",
        AMap: "readonly",
        Cesium: "readonly"  // 添加 Cesium 作为全局变量
      },
      parserOptions: {
        ecmaVersion: "latest",
        sourceType: "module"
      }
    },
    rules: {
      // 保持一些必要的规则，移除已废弃的规则
      "key-spacing": ["error", { "beforeColon": false, "afterColon": true }],
      "space-before-function-paren": ["error", "always"],
      "space-before-blocks": ["warn", "always"],
      "eqeqeq": "error",
      "no-fallthrough": "error",
      "no-const-assign": "error",
      "no-duplicate-imports": "error",

      // 移除不必要的 0 配置，因为默认就是关闭的
      // "no-var": "off",
      // "strict": "off",
      // "prefer-const": "off" 等

      // 添加一些现代化的规则建议
      "no-unused-vars": ["warn", {
        "argsIgnorePattern": "^_",
        "varsIgnorePattern": "^_"
      }],
      "vue/multi-word-component-names": "warn",
      "vue/no-unused-components": "warn",
      "vue/require-v-for-key": "error"
    }
  },
  js.configs.recommended,
  ...vue.configs["flat/essential"]
];