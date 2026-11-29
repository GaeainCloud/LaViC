/**
 * 风场箭头轨迹材质属性
 * 用于在Cesium中创建动态流动的箭头效果
 */
class WindArrowTrailMaterialProperty {
  constructor(options = {}) {
    this._definitionChanged = new Cesium.Event();
    this._color = undefined;
    this._speed = undefined;
    this._repeat = undefined;
    this._startTime = performance.now(); // 使用高精度时间戳以保证动画平滑
    this.color = options.color;
    this.speed = options.speed;
    this.repeat = options.repeat;
  }

  get isConstant() {
    return false; // 动态材质，随时间变化
  }

  get definitionChanged() {
    return this._definitionChanged;
  }

  getType() {
    return Cesium.Material.WindArrowTrailMaterialType;
  }

  getValue(time, result) {
    if (!Cesium.defined(result)) result = {};
    const elapsed = (performance.now() - this._startTime) / 1000;
    result.color = Cesium.Property.getValueOrDefault(this._color, time, Cesium.Color.WHITE, result.color);
    result.speed = Cesium.Property.getValueOrDefault(this._speed, time, 1.0, result.speed);
    result.repeat = Cesium.Property.getValueOrDefault(this._repeat, time, 10.0, result.repeat);
    result.time = elapsed * result.speed; // 计算当前动画时间
    return result;
  }

  equals(other) {
    return (
      this === other ||
      (other instanceof WindArrowTrailMaterialProperty &&
        Cesium.Property.equals(this._color, other._color) &&
        Cesium.Property.equals(this._speed, other._speed) &&
        Cesium.Property.equals(this._repeat, other._repeat))
    );
  }
}

Object.defineProperties(WindArrowTrailMaterialProperty.prototype, {
  color: Cesium.createPropertyDescriptor('color'),
  speed: Cesium.createPropertyDescriptor('speed'),
  repeat: Cesium.createPropertyDescriptor('repeat'),
});

Cesium.WindArrowTrailMaterialProperty = WindArrowTrailMaterialProperty;
Cesium.Material.WindArrowTrailMaterialProperty = 'WindArrowTrailMaterialProperty';
Cesium.Material.WindArrowTrailMaterialType = 'WindArrowTrailMaterialType';

// 风场箭头Shader源码
// 使用程序化生成的箭头图案，支持颜色、速度和重复度控制
Cesium.Material.WindArrowTrailMaterialSource = `
uniform vec4 color;
uniform float time;
uniform float repeat;

czm_material czm_getMaterial(czm_materialInput materialInput) {
  czm_material material = czm_getDefaultMaterial(materialInput);
  vec2 st = materialInput.st;
  // 计算流动的纹理坐标
  float s = fract(st.s * repeat - time);
  float t = st.t;
  
  // 箭头形状参数定义
  float arrowLength = 0.7; // 箭头总长度占比
  float headLength = 0.25; // 箭头头部长度占比
  float tailWidth = 0.06;  // 箭尾宽度
  float headWidth = 0.5;   // 箭头头部宽度
  float alpha = 0.0;

  // 绘制箭头逻辑
  if (s < arrowLength) {
    float local_s = s / arrowLength; // 归一化局部坐标
    float split = 1.0 - headLength;  // 箭尾与箭头的分割点
    
    if (local_s < split) {
      // 绘制箭尾
      if (abs(t - 0.5) < tailWidth) {
        alpha = 1.0;
      }
    } else {
      // 绘制箭头头部（三角形）
      float factor = (local_s - split) / (1.0 - split);
      float w = mix(headWidth, 0.0, factor); // 宽度线性递减
      if (abs(t - 0.5) < w) {
        alpha = 1.0;
      }
    }
  }
  
  material.diffuse = color.rgb;
  material.alpha = alpha * color.a;
  return material;
}
`;

Cesium.Material._materialCache.addMaterial(Cesium.Material.WindArrowTrailMaterialType, {
  fabric: {
    type: Cesium.Material.WindArrowTrailMaterialType,
    uniforms: {
      color: new Cesium.Color(1.0, 1.0, 1.0, 1.0),
      time: 0.0,
      repeat: 10.0,
    },
    source: Cesium.Material.WindArrowTrailMaterialSource,
  },
  translucent: function () {
    return true;
  },
});

/**
 * 雨水效果材质属性 (雷达热力图风格)
 * 模拟气象雷达图效果，中心为强降雨区
 */
class WeatherRainMaterialProperty {
  constructor(options = {}) {
    this._definitionChanged = new Cesium.Event();
    this._intensity = undefined;
    this._speed = undefined;
    this.intensity = options.intensity;
    this.speed = options.speed;
  }

  get isConstant() {
    return false;
  }

  get definitionChanged() {
    return this._definitionChanged;
  }

  getType() {
    return Cesium.Material.WeatherRainMaterialType;
  }

  getValue(time, result) {
    if (!Cesium.defined(result)) result = {};
    result.intensity = Cesium.Property.getValueOrDefault(this._intensity, time, 0.5, result.intensity);
    result.speed = Cesium.Property.getValueOrDefault(this._speed, time, 1.0, result.speed);
    return result;
  }

  equals(other) {
    return (
      this === other ||
      (other instanceof WeatherRainMaterialProperty &&
        Cesium.Property.equals(this._intensity, other._intensity) &&
        Cesium.Property.equals(this._speed, other._speed))
    );
  }
}

Object.defineProperties(WeatherRainMaterialProperty.prototype, {
  intensity: Cesium.createPropertyDescriptor('intensity'),
  speed: Cesium.createPropertyDescriptor('speed'),
});

Cesium.WeatherRainMaterialProperty = WeatherRainMaterialProperty;
Cesium.Material.WeatherRainMaterialProperty = 'WeatherRainMaterialProperty';
Cesium.Material.WeatherRainMaterialType = 'WeatherRainMaterialType';

// 雨水Shader源码 (雷达热力图)
Cesium.Material.WeatherRainMaterialSource = `
uniform float speed;
uniform float intensity;

// 伪随机
float hash(vec2 p) {
    return fract(sin(dot(p, vec2(12.9898, 78.233))) * 43758.5453);
}

// 噪声
float noise(vec2 p) {
    vec2 i = floor(p);
    vec2 f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    return mix(mix(hash(i + vec2(0.0, 0.0)), hash(i + vec2(1.0, 0.0)), f.x),
               mix(hash(i + vec2(0.0, 1.0)), hash(i + vec2(1.0, 1.0)), f.x), f.y);
}

// FBM (分形布朗运动)
float fbm(vec2 p) {
    float v = 0.0;
    float a = 0.5;
    for (int i = 0; i < 4; i++) {
        v += a * noise(p);
        p *= 2.0;
        a *= 0.5;
    }
    return v;
}

// 热力图颜色映射
vec4 getColor(float v) {
    // 颜色分级：透明 -> 蓝 -> 绿 -> 黄 -> 红
    vec4 c_trans = vec4(0.0, 0.0, 0.0, 0.0);
    vec4 c_blue = vec4(0.0, 0.5, 1.0, 0.4);
    vec4 c_green = vec4(0.0, 1.0, 0.0, 0.6);
    vec4 c_yellow = vec4(1.0, 1.0, 0.0, 0.8);
    vec4 c_red = vec4(1.0, 0.0, 0.0, 0.9);
    
    if (v < 0.2) return mix(c_trans, c_blue, v / 0.2);
    if (v < 0.4) return mix(c_blue, c_green, (v - 0.2) / 0.2);
    if (v < 0.7) return mix(c_green, c_yellow, (v - 0.4) / 0.3);
    return mix(c_yellow, c_red, (v - 0.7) / 0.3);
}

czm_material czm_getMaterial(czm_materialInput materialInput) {
    czm_material material = czm_getDefaultMaterial(materialInput);
    vec2 st = materialInput.st;
    
    // 动态时间
    float t = czm_frameNumber * 0.005 * speed;
    
    // 计算到中心的距离 (0.5, 0.5)
    float d = distance(st, vec2(0.5));
    // 径向衰减：中心强，边缘弱
    float centerShape = 1.0 - smoothstep(0.0, 0.5, d); 
    
    // 动态云图噪声
    float n = fbm(st * 5.0 + vec2(t * 0.5, t * 0.2));
    
    // 综合强度计算
    // intensity 影响整体覆盖范围和核心强度
    float val = centerShape * n * 1.5 * intensity; 
    
    val = clamp(val, 0.0, 1.0);
    
    vec4 c = getColor(val);
    
    material.diffuse = c.rgb;
    material.alpha = c.a;
    return material;
}
`;

Cesium.Material._materialCache.addMaterial(Cesium.Material.WeatherRainMaterialType, {
  fabric: {
    type: Cesium.Material.WeatherRainMaterialType,
    uniforms: {
      intensity: 0.5,
      speed: 1.0,
    },
    source: Cesium.Material.WeatherRainMaterialSource,
  },
  translucent: function () {
    return true;
  },
});

/**
 * 雾效材质属性
 * 模拟动态流动的雾气效果
 */
class WeatherFogMaterialProperty {
  constructor(options = {}) {
    this._definitionChanged = new Cesium.Event();
    this._color = undefined;
    this._speed = undefined;
    this._density = undefined;
    this.color = options.color;
    this.speed = options.speed;
    this.density = options.density;
  }

  get isConstant() {
    return false;
  }

  get definitionChanged() {
    return this._definitionChanged;
  }

  getType() {
    return Cesium.Material.WeatherFogMaterialType;
  }

  getValue(time, result) {
    if (!Cesium.defined(result)) result = {};
    result.color = Cesium.Property.getValueOrDefault(this._color, time, Cesium.Color.GRAY.withAlpha(0.5), result.color);
    result.speed = Cesium.Property.getValueOrDefault(this._speed, time, 0.5, result.speed);
    result.density = Cesium.Property.getValueOrDefault(this._density, time, 0.6, result.density);
    return result;
  }

  equals(other) {
    return (
      this === other ||
      (other instanceof WeatherFogMaterialProperty &&
        Cesium.Property.equals(this._color, other._color) &&
        Cesium.Property.equals(this._speed, other._speed))
    );
  }
}

Object.defineProperties(WeatherFogMaterialProperty.prototype, {
  color: Cesium.createPropertyDescriptor('color'),
  speed: Cesium.createPropertyDescriptor('speed'),
  density: Cesium.createPropertyDescriptor('density'),
});

Cesium.WeatherFogMaterialProperty = WeatherFogMaterialProperty;
Cesium.Material.WeatherFogMaterialProperty = 'WeatherFogMaterialProperty';
Cesium.Material.WeatherFogMaterialType = 'WeatherFogMaterialType';

// 雾效Shader源码
Cesium.Material.WeatherFogMaterialSource = `
uniform vec4 color;
uniform float speed;
uniform float density;

// 伪随机函数
float hash(vec2 p) {
    return fract(sin(dot(p, vec2(12.9898, 78.233))) * 43758.5453);
}

// 值噪声函数 (Value Noise) - 用于生成平滑的云雾纹理
float noise(vec2 p) {
    vec2 i = floor(p);
    vec2 f = fract(p);
    f = f * f * (3.0 - 2.0 * f); // Hermite插值
    return mix(mix(hash(i + vec2(0.0, 0.0)), hash(i + vec2(1.0, 0.0)), f.x),
               mix(hash(i + vec2(0.0, 1.0)), hash(i + vec2(1.0, 1.0)), f.x), f.y);
}

// 分形布朗运动 (FBM) - 叠加多层噪声以产生细节
float fbm(vec2 p) {
    float v = 0.0;
    float a = 0.5;
    mat2 rot = mat2(cos(0.5), sin(0.5), -sin(0.5), cos(0.5)); // 旋转矩阵减少伪影
    for (int i = 0; i < 5; i++) {
        v += a * noise(p);
        p = rot * p * 2.0 + vec2(100.0);
        a *= 0.5;
    }
    return v;
}

czm_material czm_getMaterial(czm_materialInput materialInput) {
    czm_material material = czm_getDefaultMaterial(materialInput);
    vec2 st = materialInput.st;
    
    // 动态时间控制流动
    float t = czm_frameNumber * 0.002 * speed;
    
    // 基础纹理坐标缩放
    vec2 p = st * 5.0;
    
    // 计算FBM噪声值
    // q和r用于产生类似于"域扭曲"(Domain Warping)的效果，使雾气形态更自然卷曲
    vec2 q = vec2(0.0);
    q.x = fbm(p + vec2(0.0, 0.0) + t);
    q.y = fbm(p + vec2(5.2, 1.3) + t);
    
    vec2 r = vec2(0.0);
    r.x = fbm(p + 4.0 * q + vec2(t, t * 0.5));
    r.y = fbm(p + 4.0 * q + vec2(t * 0.2, t));
    
    float f = fbm(p + 4.0 * r);
    
    // 根据浓度(density)调整透明度
    // density范围 0.0 - 1.0
    // 我们希望 density 越大，显示的雾越多，颜色越实
    
    // 调整噪声的对比度和亮度，使其更像云团
    float cover = density * 1.5; // 覆盖范围系数
    float alpha = smoothstep(1.0 - cover, 1.0 - cover + 0.4, f);
    
    // 边缘淡出，避免硬切边
    // float edgeFade = smoothstep(0.0, 0.1, st.s) * smoothstep(1.0, 0.9, st.s) * 
    //                  smoothstep(0.0, 0.1, st.t) * smoothstep(1.0, 0.9, st.t);
    // alpha *= edgeFade;
    
    // 最终混合颜色
    // 雾越浓，颜色越接近白色(或设定的雾色)，透明度越高
    vec3 fogColor = color.rgb;
    
    // 根据噪声值变化颜色深浅，增加体积感
    vec3 col = mix(fogColor * 0.8, fogColor, f);
    
    material.diffuse = col;
    material.alpha = alpha * color.a * 1.5; // 增强整体透明度
    material.alpha = clamp(material.alpha, 0.0, 1.0);
    
    return material;
}
`;

Cesium.Material._materialCache.addMaterial(Cesium.Material.WeatherFogMaterialType, {
  fabric: {
    type: Cesium.Material.WeatherFogMaterialType,
    uniforms: {
      color: new Cesium.Color(0.7, 0.7, 0.7, 0.5),
      speed: 0.5,
      density: 0.6,
    },
    source: Cesium.Material.WeatherFogMaterialSource,
  },
  translucent: function () {
    return true;
  },
});
