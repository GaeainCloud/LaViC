import { describe, expect, it } from 'vitest';
import {
  getElevationAssetBounds,
  getElevationAssetSig,
  parseHgtBoundsFromFileName,
  unwrapElevationAsset
} from '../elevationAssetBounds.js';

describe('elevation asset bounds helpers', () => {
  it('reads bounds from standard metadata', () => {
    expect(getElevationAssetBounds({
      bounds: { minLongitude: 118, minLatitude: 31, maxLongitude: 119, maxLatitude: 32 }
    })).toEqual({ minLongitude: 118, minLatitude: 31, maxLongitude: 119, maxLatitude: 32 });
  });

  it('derives the one-degree tile from an HGT file name', () => {
    expect(parseHgtBoundsFromFileName('N31E118.hgt'))
      .toEqual({ minLongitude: 118, minLatitude: 31, maxLongitude: 119, maxLatitude: 32 });
    expect(parseHgtBoundsFromFileName('S05W072.HGT'))
      .toEqual({ minLongitude: -72, minLatitude: -5, maxLongitude: -71, maxLatitude: -4 });
  });

  it('unwraps scenario association records while retaining their id', () => {
    const asset = unwrapElevationAsset({
      elevationSig: 'e-1',
      elevationAsset: { assetName: '南京高程', fileName: 'N31E118.hgt' }
    });
    expect(getElevationAssetSig(asset)).toBe('e-1');
    expect(getElevationAssetBounds(asset)).toEqual({ minLongitude: 118, minLatitude: 31, maxLongitude: 119, maxLatitude: 32 });
  });
});
