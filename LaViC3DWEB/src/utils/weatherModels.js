export const lerp = (a, b, t) => a + (b - a) * t;

export const windSpeedToColor = (speed) => {
  if (typeof Cesium === 'undefined') return null;
  const s = Math.max(0, Math.min(20, Number(speed) || 0));
  const stops = [
    { v: 0, c: [59, 130, 246] },
    { v: 8, c: [34, 197, 94] },
    { v: 16, c: [234, 179, 8] },
    { v: 20, c: [239, 68, 68] }
  ];
  let a = stops[0];
  let b = stops[stops.length - 1];
  for (let i = 0; i < stops.length - 1; i++) {
    if (s >= stops[i].v && s <= stops[i + 1].v) {
      a = stops[i];
      b = stops[i + 1];
      break;
    }
  }
  const t = a.v === b.v ? 0 : (s - a.v) / (b.v - a.v);
  const r = lerp(a.c[0], b.c[0], t) / 255;
  const g = lerp(a.c[1], b.c[1], t) / 255;
  const bl = lerp(a.c[2], b.c[2], t) / 255;
  return new Cesium.Color(r, g, bl, 0.95);
};

export const getPolygonBbox = (positions) => {
  let minLon = Infinity;
  let maxLon = -Infinity;
  let minLat = Infinity;
  let maxLat = -Infinity;
  for (const p of positions) {
    const lon = Number(p?.[0]);
    const lat = Number(p?.[1]);
    if (!Number.isFinite(lon) || !Number.isFinite(lat)) continue;
    minLon = Math.min(minLon, lon);
    maxLon = Math.max(maxLon, lon);
    minLat = Math.min(minLat, lat);
    maxLat = Math.max(maxLat, lat);
  }
  return { minLon, maxLon, minLat, maxLat };
};

export const pointInPolygon = (lon, lat, polygon) => {
  let inside = false;
  for (let i = 0, j = polygon.length - 1; i < polygon.length; j = i++) {
    const xi = polygon[i][0];
    const yi = polygon[i][1];
    const xj = polygon[j][0];
    const yj = polygon[j][1];
    const intersect = yi > lat !== yj > lat && lon < ((xj - xi) * (lat - yi)) / (yj - yi + 0.0) + xi;
    if (intersect) inside = !inside;
  }
  return inside;
};

export const normalizeWaypoint = (waypoint) => {
  if (!Array.isArray(waypoint)) return [];
  return waypoint
    .map((p) => {
      if (!Array.isArray(p) || p.length < 2) return null;
      const lon = Number(p[0]);
      const lat = Number(p[1]);
      const alt = p.length >= 3 ? Number(p[2]) : undefined;
      if (!Number.isFinite(lon) || !Number.isFinite(lat)) return null;
      if (alt !== undefined && Number.isFinite(alt)) return [lon, lat, alt];
      return [lon, lat];
    })
    .filter(Boolean);
};

export const parseWeatherModelVars = (weatherModelType, weatherModelVars) => {
  const vars = Array.isArray(weatherModelVars) ? weatherModelVars : [];
  const first = vars[0] || {};
  const valueNum = Number(first.value);
  const rangeNum = Number(first.range);
  if (weatherModelType === 'wind') {
    return {
      windSpeed: Number.isFinite(valueNum) ? valueNum : 0,
      windDirection: Number.isFinite(rangeNum) ? rangeNum : 0
    };
  }
  if (weatherModelType === 'rain') {
    return {
      rainIntensity: Number.isFinite(valueNum) ? valueNum : 0,
      rainType: typeof first.range === 'string' ? first.range : ''
    };
  }
  if (weatherModelType === 'fog') {
    return {
      fogVisibility: Number.isFinite(valueNum) ? valueNum : 1000,
      fogDensity: typeof first.range === 'string' ? first.range : ''
    };
  }
  return {};
};

export const createWindField = (viewer, polygonPositions, directionDeg, speed) => {
  if (!viewer || typeof Cesium === 'undefined' || !Array.isArray(polygonPositions) || polygonPositions.length < 3) return [];

  const polygon = normalizeWaypoint(polygonPositions);
  if (polygon.length < 3) return [];

  const bbox = getPolygonBbox(polygon);
  if (!Number.isFinite(bbox.minLon) || !Number.isFinite(bbox.minLat)) return [];
  const lonSpan = bbox.maxLon - bbox.minLon;
  const latSpan = bbox.maxLat - bbox.minLat;

  const s = Math.max(0, Math.min(20, Number(speed) || 0));
  const densityFactor = 3 + (s / 20) * 8;
  const rows = Math.max(3, Math.min(12, Math.round(densityFactor + Math.sqrt(Math.max(lonSpan * latSpan, 0)) * 5)));
  const cols = Math.max(4, Math.min(15, Math.round((lonSpan / Math.max(latSpan, 1e-6)) * rows)));
  const height = 300;

  const rad = Cesium.Math.toRadians(Number(directionDeg) || 0);
  const dirLat = Math.cos(rad);
  const dirLon = Math.sin(rad);

  const baseLen = Math.max(lonSpan / cols, latSpan / rows) * 0.7;
  const color = windSpeedToColor(speed) || Cesium.Color.WHITE.withAlpha(0.95);
  const flowSpeed = (Number(speed) || 0) / 4;
  const repeat = 1.0;

  const created = [];
  const segCount = 9;

  for (let r = 0; r < rows; r++) {
    for (let c = 0; c < cols; c++) {
      const lon = bbox.minLon + (c + 0.5) * (lonSpan / cols);
      const lat = bbox.minLat + (r + 0.5) * (latSpan / rows);
      if (!pointInPolygon(lon, lat, polygon)) continue;

      const latRad = Cesium.Math.toRadians(lat);
      const lonScale = 1 / Math.max(0.25, Math.cos(latRad));

      const degreesHeights = [];
      let ok = true;
      for (let i = 0; i < segCount; i++) {
        const t = i / (segCount - 1);
        const s2 = (t - 0.5) * 1.6;
        const lonP = lon + (dirLon * baseLen * s2) * lonScale;
        const latP = lat + (dirLat * baseLen * s2);
        if (!pointInPolygon(lonP, latP, polygon)) {
          ok = false;
          break;
        }
        degreesHeights.push(lonP, latP, height);
      }
      if (!ok) continue;

      const entity = viewer.entities.add({
        polyline: {
          positions: Cesium.Cartesian3.fromDegreesArrayHeights(degreesHeights),
          width: 12,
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

export const addWeatherModelToViewer = (viewer, weatherModel, options = {}) => {
  if (!viewer || typeof Cesium === 'undefined') return null;
  if (!weatherModel || typeof weatherModel !== 'object') return null;
  const type = weatherModel.weatherModelType || weatherModel.type || '';
  const polygon = normalizeWaypoint(weatherModel.waypoint || weatherModel.polygon);
  if (polygon.length < 3) return null;

  const id = options.id || `weather-model-${type}-${options.index ?? 0}`;
  const degrees = polygon.flatMap((p) => [p[0], p[1]]);

  const polygonEntity = viewer.entities.add({
    id,
    polygon: {
      hierarchy: Cesium.Cartesian3.fromDegreesArray(degrees),
      outline: false // 统一不显示边框
    }
  });

  const parsed = parseWeatherModelVars(type, weatherModel.weatherModelVars);
  const effects = [];

  if (type === 'wind') {
    polygonEntity.polygon.material = Cesium.Color.fromCssColorString('#10b981').withAlpha(0.2);
    // polygonEntity.polygon.outlineColor = Cesium.Color.fromCssColorString('#10b981').withAlpha(0.9);
    effects.push(...createWindField(viewer, polygon, parsed.windDirection, parsed.windSpeed));
  } else if (type === 'rain') {
    polygonEntity.polygon.material = new Cesium.WeatherRainMaterialProperty({
      intensity: (Number(parsed.rainIntensity) || 0) / 50,
      speed: 0.0
    });
    // polygonEntity.polygon.outlineColor = Cesium.Color.fromCssColorString('#3b82f6').withAlpha(0.9);
  } else if (type === 'fog') {
    const vis = Math.max(50, Math.min(10000, Number(parsed.fogVisibility) || 1000));
    let density = (10000 - vis) / 9950;
    density = Math.max(0, Math.min(1, density));
    if (parsed.fogDensity === '浓雾') density = Math.min(1, density + 0.25);
    if (parsed.fogDensity === '无雾') density = Math.min(density, 0.25);
    const alpha = 0.15 + 0.65 * density;
    polygonEntity.polygon.material = new Cesium.WeatherFogMaterialProperty({
      color: Cesium.Color.fromCssColorString('#9ca3af').withAlpha(alpha),
      speed: 0.6,
      density
    });
    // polygonEntity.polygon.outlineColor = Cesium.Color.fromCssColorString('#9ca3af').withAlpha(0.9);
  } else {
    polygonEntity.polygon.material = Cesium.Color.WHITE.withAlpha(0.2);
    // polygonEntity.polygon.outlineColor = Cesium.Color.WHITE.withAlpha(0.5);
  }

  return { polygonEntity, effects, parsed };
};

