/**
 * 检查浏览器是否支持WebGL
 * @returns {Object} 包含支持状态和详细信息的对象
 */
export function checkWebGLSupport() {
    try {
        const canvas = document.createElement('canvas');
        let gl = canvas.getContext('webgl') || canvas.getContext('experimental-webgl');

        if (!gl) {
            return {
                isSupported: false,
                message: '您的浏览器不支持WebGL,无法加载3D地图。请使用Chrome、Firefox、Edge等现代浏览器。'
            };
        }

        // 检查WebGL版本和性能
        const debugInfo = gl.getExtension('WEBGL_debug_renderer_info');
        const performance = {
            renderer: debugInfo ? gl.getParameter(debugInfo.UNMASKED_RENDERER_WEBGL) : '未知',
            vendor: debugInfo ? gl.getParameter(debugInfo.UNMASKED_VENDOR_WEBGL) : '未知',
            maxTextureSize: gl.getParameter(gl.MAX_TEXTURE_SIZE),
            maxViewportDims: gl.getParameter(gl.MAX_VIEWPORT_DIMS),
            version: gl.getParameter(gl.VERSION),
            shadingLanguageVersion: gl.getParameter(gl.SHADING_LANGUAGE_VERSION)
        };

        // 检查关键扩展支持
        const requiredExtensions = [
            'OES_texture_float',
            'OES_standard_derivatives',
            'WEBGL_depth_texture'
        ];

        const missingExtensions = requiredExtensions.filter(ext => !gl.getExtension(ext));

        // 性能检查
        if (performance.maxTextureSize < 4096) {
            return {
                isSupported: false,
                message: '您的显卡性能可能不足以流畅运行3D地图，建议更新显卡驱动或使用更高性能的设备。',
                performance
            };
        }

        // 如果缺少关键扩展
        if (missingExtensions.length > 0) {
            return {
                isSupported: false,
                message: `缺少必要的WebGL扩展: ${missingExtensions.join(', ')}，请更新浏览器或显卡驱动。`,
                performance
            };
        }

        return {
            isSupported: true,
            performance,
            message: 'WebGL支持正常。'
        };
    } catch (e) {
        return {
            isSupported: false,
            message: '检测WebGL支持时发生错误: ' + e.message
        };
    }
}

/**
 * 获取推荐的浏览器信息
 * @returns {string} 推荐浏览器提示信息
 */
export function getRecommendedBrowsers() {
    return `为了确保您获得最佳体验，请使用最新版本的浏览器访问我们的网站。推荐使用以下浏览器：
        Chrome 90 及以上版本
        Firefox 88 及以上版本
        Edge 90 及以上版本
        Safari 14 及以上版本
        如果您当前使用的浏览器版本较低，建议您重启浏览器并更新至最新版本。`;
}
