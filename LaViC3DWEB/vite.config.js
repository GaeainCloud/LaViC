import { defineConfig } from 'vite';
import vue from '@vitejs/plugin-vue';
import commonjs from 'vite-plugin-commonjs';
import wasm from 'vite-plugin-wasm';
import tailwindcss from '@tailwindcss/vite'
import { dirname, resolve } from 'path';
import fs from 'node:fs';
import { fileURLToPath } from 'node:url';

const enableCrossOriginIsolation = process.env.LAVIC_WEB_CROSS_ORIGIN_ISOLATION === '1';
const supportedConfigProfiles = new Set(['local', 'uat', 'prd']);
const appEnv = (process.env.APP_ENV || 'local').toLowerCase();
const activeConfigProfile = supportedConfigProfiles.has(appEnv) ? appEnv : 'local';
const webPublicHost = (process.env.LAVIC_WEB_PUBLIC_HOST || '').trim();
const tacviewBridgeProxyTarget = (process.env.TACVIEW_BRIDGE_PROXY_TARGET || 'http://127.0.0.1:42673').trim();
const __dirname = dirname(fileURLToPath(import.meta.url));

function replaceWindowAssignment(source, key, value) {
    if (!value) {
        return source;
    }
    const assignmentPattern = new RegExp(`^([ \\t]*)window\\.${key}[ \\t]*=[^\\r\\n]*`, 'gm');
    return source.replace(assignmentPattern, (_, indent) =>
        `${indent}window.${key} = ${JSON.stringify(value)};`
    );
}

function applyBrowserReachabilityOverrides(source) {
    let output = source;

    if (activeConfigProfile === 'local' && webPublicHost) {
        output = output
            .replace(/\b127\.0\.0\.1\b/g, webPublicHost)
            .replace(/\blocalhost\b/g, webPublicHost);
    }

    const overrides = [
        ['BaseUrl', process.env.LAVIC_WEB_BASE_URL],
        ['wsUrl', process.env.LAVIC_WEB_WS_URL],
        ['reviewUrl', process.env.LAVIC_WEB_REVIEW_URL],
        ['Gaea88Url', process.env.LAVIC_WEB_REVIEW_URL],
        ['GaeaUrl', process.env.LAVIC_WEB_GAEA_HUB_URL],
        ['Gaea', process.env.LAVIC_WEB_GAEA_WS_URL],
        ['Gaea71', process.env.LAVIC_WEB_GAEA_REVIEW_WS_URL],
        ['GaeaFKFD', process.env.LAVIC_WEB_GAEA_MANAGER_WS_URL],
        ['toOutherUrl', process.env.LAVIC_WEB_TO_OUTHER_URL],
        ['neo4jUrl', process.env.LAVIC_WEB_NEO4J_URL],
        ['cesiumIonToken', process.env.LAVIC_WEB_CESIUM_ION_TOKEN],
        ['cesiumIonCommonMapToken', process.env.LAVIC_WEB_CESIUM_ION_COMMON_MAP_TOKEN],
        ['cesiumIonGeoRegionToken', process.env.LAVIC_WEB_CESIUM_ION_GEO_REGION_TOKEN],
        ['mapboxAccessToken', process.env.LAVIC_WEB_MAPBOX_ACCESS_TOKEN],
        ['mapboxOodaAccessToken', process.env.LAVIC_WEB_MAPBOX_OODA_ACCESS_TOKEN]
    ];

    for (const [key, value] of overrides) {
        output = replaceWindowAssignment(output, key, value);
    }

    return output;
}

function lavicConfigProfilePlugin() {
    const configFile = resolve(__dirname, `public/js/config/index.${activeConfigProfile}.js`);
    const fallbackConfigFile = resolve(__dirname, 'public/js/config/index.local.js');

    return {
        name: 'lavic-config-profile',
        configureServer(server) {
            server.middlewares.use((req, res, next) => {
                const pathOnly = (req.url || '').split('?')[0];
                if (pathOnly !== '/js/config/index.js') {
                    next();
                    return;
                }

                const sourceFile = fs.existsSync(configFile) ? configFile : fallbackConfigFile;
                if (!fs.existsSync(sourceFile)) {
                    res.statusCode = 500;
                    res.end(`Missing web config file for APP_ENV=${activeConfigProfile}`);
                    return;
                }

                res.setHeader('Content-Type', 'application/javascript; charset=utf-8');
                res.end(applyBrowserReachabilityOverrides(fs.readFileSync(sourceFile, 'utf8')));
            });
        }
    };
}

// https://vitejs.dev/config/
export default defineConfig({
    plugins: [
        lavicConfigProfilePlugin(),
        vue({
            template: {
                compilerOptions: {
                    // 将所有以 gaeascript2- 开头的标签视为自定义元素
                    isCustomElement: (tag) => {
                        return tag.startsWith('gaeascript2-') || tag.includes('gaeascript2')
                    }
                }
            }
        }), 
        commonjs(), 
        tailwindcss()
    ],
    resolve: {
        alias: {
            '@': resolve(__dirname, 'src')
        }
    },
    worker: {
        format: 'es',  // 默认是 'es'，确保 Worker 是 ESM
        plugins: () => []    // Vite v6 需要函数返回插件数组
    },
    esbuild: {
        // 启用对 CommonJS 模块的支持
        target: 'node20', // 根据你的Node.js版本调整
    },
    css: {
        // 强制使用 PostCSS，绕过 lightningcss 的原生模块依赖
        transformer: 'postcss'
    },
    server: {
        proxy: {
            '/tacview-bridge': {
                target: tacviewBridgeProxyTarget,
                changeOrigin: true,
                rewrite: (path) => path.replace(/^\/tacview-bridge/, '')
            }
        },
        ...(enableCrossOriginIsolation ? {
            headers: {
                'Cross-Origin-Opener-Policy': 'same-origin',
                'Cross-Origin-Embedder-Policy': 'require-corp'
            }
        } : {})
    },
    build: {
        rollupOptions: {
            output: {
                format: 'es'
            },
            plugins:[
                wasm({
                    include: /\.wasm$/i,
                })
            ]
        }
    }
});
