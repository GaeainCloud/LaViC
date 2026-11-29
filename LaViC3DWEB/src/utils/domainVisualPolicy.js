const USAGE_COLORS = Object.freeze({
  1: '#00695C',
  3: '#F57F17',
  7: '#5D4037',
  8: '#E65100',
  9: '#AD1457',
  254: '#00838F',
  255: '#B71C1C',
});

export function resolveDomainVisualStyle(waveUsage) {
  const usage = Number(waveUsage);
  const color = USAGE_COLORS[usage] ?? '#E65100';

  if (usage === 1) {
    return {
      color,
      fillAlpha: 0.08,
      lineWidth: 2.5,
      materialType: 'Color',
      styleKey: `${color}:echo`,
    };
  }
  if (usage === 3) {
    return {
      color,
      fillAlpha: 0.12,
      lineWidth: 2.5,
      materialType: 'PolylineDash',
      dashLength: 20,
      dashPattern: 0xf0f0,
      styleKey: `${color}:suppressor`,
    };
  }
  if (usage === 9) {
    return {
      color,
      fillAlpha: 0.18,
      lineWidth: 3,
      materialType: 'Color',
      styleKey: `${color}:explosion`,
    };
  }
  return {
    color,
    fillAlpha: 0.1,
    lineWidth: 2,
    materialType: 'Color',
    styleKey: `${color}:usage-${Number.isFinite(usage) ? usage : 'unknown'}`,
  };
}
