import { describe, expect, it } from 'vitest';
import { resolveDomainVisualStyle } from '../domainVisualPolicy';

describe('domain visual policy', () => {
  it('uses the original color assigned to each situation-line usage', () => {
    const detection = resolveDomainVisualStyle(8);
    const echo = resolveDomainVisualStyle(1);

    expect(detection.color).toBe('#E65100');
    expect(detection.materialType).toBe('Color');
    expect(echo.color).toBe('#00695C');
    expect(echo.materialType).toBe('Color');
    expect(echo.styleKey).not.toBe(detection.styleKey);
  });

  it('restores the remaining usage colors', () => {
    expect(resolveDomainVisualStyle(8).color).toBe('#E65100');
    expect(resolveDomainVisualStyle(1).color).toBe('#00695C');
    expect(resolveDomainVisualStyle(3).color).toBe('#F57F17');
    expect(resolveDomainVisualStyle(7).color).toBe('#5D4037');
    expect(resolveDomainVisualStyle(9).color).toBe('#AD1457');
    expect(resolveDomainVisualStyle(254).color).toBe('#00838F');
    expect(resolveDomainVisualStyle(255).color).toBe('#B71C1C');
  });

  it('does not encode record, agent, or IFF identifiers in the style policy', () => {
    const style = resolveDomainVisualStyle(1);
    expect(Object.keys(style)).toEqual([
      'color',
      'fillAlpha',
      'lineWidth',
      'materialType',
      'styleKey',
    ]);
  });
});
