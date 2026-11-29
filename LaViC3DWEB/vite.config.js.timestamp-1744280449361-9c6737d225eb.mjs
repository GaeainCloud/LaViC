// vite.config.js
import { defineConfig } from "file:///D:/VSCode/VSCode_project/lavic3dweb/lavic3dweb/node_modules/vite/dist/node/index.js";
import vue from "file:///D:/VSCode/VSCode_project/lavic3dweb/lavic3dweb/node_modules/@vitejs/plugin-vue/dist/index.mjs";
import commonjs from "file:///D:/VSCode/VSCode_project/lavic3dweb/lavic3dweb/node_modules/vite-plugin-commonjs/dist/index.mjs";
import wasm from "file:///D:/VSCode/VSCode_project/lavic3dweb/lavic3dweb/node_modules/vite-plugin-wasm/exports/import.mjs";
var vite_config_default = defineConfig({
  plugins: [vue(), commonjs()],
  worker: {
    format: "es",
    // 默认是 'es'，确保 Worker 是 ESM
    plugins: []
    // 如果有需要，可以配置 Worker 专用的插件
  },
  esbuild: {
    // 启用对 CommonJS 模块的支持
    target: "node20"
    // 根据你的Node.js版本调整
  },
  server: {
    headers: {
      "Cross-Origin-Opener-Policy": "same-origin",
      "Cross-Origin-Embedder-Policy": "require-corp"
    }
  },
  build: {
    rollupOptions: {
      output: {
        format: "es"
      },
      plugins: [
        wasm({
          include: /\.wasm$/i
        })
      ]
    }
  }
});
export {
  vite_config_default as default
};
//# sourceMappingURL=data:application/json;base64,ewogICJ2ZXJzaW9uIjogMywKICAic291cmNlcyI6IFsidml0ZS5jb25maWcuanMiXSwKICAic291cmNlc0NvbnRlbnQiOiBbImNvbnN0IF9fdml0ZV9pbmplY3RlZF9vcmlnaW5hbF9kaXJuYW1lID0gXCJEOlxcXFxWU0NvZGVcXFxcVlNDb2RlX3Byb2plY3RcXFxcbGF2aWMzZHdlYlxcXFxsYXZpYzNkd2ViXCI7Y29uc3QgX192aXRlX2luamVjdGVkX29yaWdpbmFsX2ZpbGVuYW1lID0gXCJEOlxcXFxWU0NvZGVcXFxcVlNDb2RlX3Byb2plY3RcXFxcbGF2aWMzZHdlYlxcXFxsYXZpYzNkd2ViXFxcXHZpdGUuY29uZmlnLmpzXCI7Y29uc3QgX192aXRlX2luamVjdGVkX29yaWdpbmFsX2ltcG9ydF9tZXRhX3VybCA9IFwiZmlsZTovLy9EOi9WU0NvZGUvVlNDb2RlX3Byb2plY3QvbGF2aWMzZHdlYi9sYXZpYzNkd2ViL3ZpdGUuY29uZmlnLmpzXCI7aW1wb3J0IHsgZGVmaW5lQ29uZmlnIH0gZnJvbSAndml0ZSc7XHJcbmltcG9ydCB2dWUgZnJvbSAnQHZpdGVqcy9wbHVnaW4tdnVlJztcclxuaW1wb3J0IGNvbW1vbmpzIGZyb20gJ3ZpdGUtcGx1Z2luLWNvbW1vbmpzJztcclxuaW1wb3J0IHdhc20gZnJvbSAndml0ZS1wbHVnaW4td2FzbSc7XHJcbi8vIGh0dHBzOi8vdml0ZWpzLmRldi9jb25maWcvXHJcbmV4cG9ydCBkZWZhdWx0IGRlZmluZUNvbmZpZyh7XHJcbiAgICBwbHVnaW5zOiBbdnVlKCksIGNvbW1vbmpzKCldLFxyXG4gICAgd29ya2VyOiB7XHJcbiAgICAgICAgZm9ybWF0OiAnZXMnLCAgLy8gXHU5RUQ4XHU4QkE0XHU2NjJGICdlcydcdUZGMENcdTc4NkVcdTRGREQgV29ya2VyIFx1NjYyRiBFU01cclxuICAgICAgICBwbHVnaW5zOiBbXSAgICAvLyBcdTU5ODJcdTY3OUNcdTY3MDlcdTk3MDBcdTg5ODFcdUZGMENcdTUzRUZcdTRFRTVcdTkxNERcdTdGNkUgV29ya2VyIFx1NEUxM1x1NzUyOFx1NzY4NFx1NjNEMlx1NEVGNlxyXG4gICAgfSxcclxuICAgIGVzYnVpbGQ6IHtcclxuICAgICAgICAvLyBcdTU0MkZcdTc1MjhcdTVCRjkgQ29tbW9uSlMgXHU2QTIxXHU1NzU3XHU3Njg0XHU2NTJGXHU2MzAxXHJcbiAgICAgICAgdGFyZ2V0OiAnbm9kZTIwJywgLy8gXHU2ODM5XHU2MzZFXHU0RjYwXHU3Njg0Tm9kZS5qc1x1NzI0OFx1NjcyQ1x1OEMwM1x1NjU3NFxyXG4gICAgfSxcclxuICAgIHNlcnZlcjp7XHJcbiAgICAgICAgaGVhZGVyczp7XHJcbiAgICAgICAgICAgICdDcm9zcy1PcmlnaW4tT3BlbmVyLVBvbGljeSc6ICdzYW1lLW9yaWdpbicsXHJcbiAgICAgICAgICAgICdDcm9zcy1PcmlnaW4tRW1iZWRkZXItUG9saWN5JzogJ3JlcXVpcmUtY29ycCdcclxuICAgICAgICB9XHJcbiAgICB9LFxyXG4gICAgYnVpbGQ6IHtcclxuICAgICAgICByb2xsdXBPcHRpb25zOiB7XHJcbiAgICAgICAgICAgIG91dHB1dDoge1xyXG4gICAgICAgICAgICAgICAgZm9ybWF0OiAnZXMnXHJcbiAgICAgICAgICAgIH0sXHJcbiAgICAgICAgICAgIHBsdWdpbnM6W1xyXG4gICAgICAgICAgICAgICAgd2FzbSh7XHJcbiAgICAgICAgICAgICAgICAgICAgaW5jbHVkZTogL1xcLndhc20kL2ksXHJcbiAgICAgICAgICAgICAgICB9KVxyXG4gICAgICAgICAgICBdXHJcbiAgICAgICAgfVxyXG4gICAgfVxyXG59KTsiXSwKICAibWFwcGluZ3MiOiAiO0FBQXNVLFNBQVMsb0JBQW9CO0FBQ25XLE9BQU8sU0FBUztBQUNoQixPQUFPLGNBQWM7QUFDckIsT0FBTyxVQUFVO0FBRWpCLElBQU8sc0JBQVEsYUFBYTtBQUFBLEVBQ3hCLFNBQVMsQ0FBQyxJQUFJLEdBQUcsU0FBUyxDQUFDO0FBQUEsRUFDM0IsUUFBUTtBQUFBLElBQ0osUUFBUTtBQUFBO0FBQUEsSUFDUixTQUFTLENBQUM7QUFBQTtBQUFBLEVBQ2Q7QUFBQSxFQUNBLFNBQVM7QUFBQTtBQUFBLElBRUwsUUFBUTtBQUFBO0FBQUEsRUFDWjtBQUFBLEVBQ0EsUUFBTztBQUFBLElBQ0gsU0FBUTtBQUFBLE1BQ0osOEJBQThCO0FBQUEsTUFDOUIsZ0NBQWdDO0FBQUEsSUFDcEM7QUFBQSxFQUNKO0FBQUEsRUFDQSxPQUFPO0FBQUEsSUFDSCxlQUFlO0FBQUEsTUFDWCxRQUFRO0FBQUEsUUFDSixRQUFRO0FBQUEsTUFDWjtBQUFBLE1BQ0EsU0FBUTtBQUFBLFFBQ0osS0FBSztBQUFBLFVBQ0QsU0FBUztBQUFBLFFBQ2IsQ0FBQztBQUFBLE1BQ0w7QUFBQSxJQUNKO0FBQUEsRUFDSjtBQUNKLENBQUM7IiwKICAibmFtZXMiOiBbXQp9Cg==
