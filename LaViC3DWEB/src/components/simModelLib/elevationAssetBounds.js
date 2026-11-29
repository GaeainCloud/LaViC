const getFiniteNumber = value => {
  const number = Number(value);
  return Number.isFinite(number) ? number : null;
};

export const parseHgtBoundsFromFileName = (fileName) => {
  const match = String(fileName || '').toUpperCase().match(/([NS])(\d{2})([EW])(\d{3})/);
  if (!match) return null;
  const latitude = Number(match[2]) * (match[1] === 'S' ? -1 : 1);
  const longitude = Number(match[4]) * (match[3] === 'W' ? -1 : 1);
  if (!Number.isFinite(latitude) || !Number.isFinite(longitude)) return null;
  return {
    minLongitude: longitude,
    minLatitude: latitude,
    maxLongitude: longitude + 1,
    maxLatitude: latitude + 1
  };
};

export const unwrapElevationAsset = (record) => {
  if (!record || typeof record !== 'object') return {};
  const nested = record.elevationAsset || record.asset || record.elevationData;
  return nested && typeof nested === 'object' ? { ...record, ...nested } : record;
};

export const getElevationAssetSig = (record) => {
  const asset = unwrapElevationAsset(record);
  return asset.elevationSig || asset.elevationAssetSig || asset.assetSig || asset.id || '';
};

export const getElevationAssetBounds = (record) => {
  const asset = unwrapElevationAsset(record);
  const bounds = asset.bounds || asset.elevationBounds || asset.geoBounds;
  if (bounds) {
    const minLongitude = getFiniteNumber(bounds.minLongitude ?? bounds.west);
    const minLatitude = getFiniteNumber(bounds.minLatitude ?? bounds.south);
    const maxLongitude = getFiniteNumber(bounds.maxLongitude ?? bounds.east);
    const maxLatitude = getFiniteNumber(bounds.maxLatitude ?? bounds.north);
    if ([minLongitude, minLatitude, maxLongitude, maxLatitude].every(value => value !== null) &&
        minLongitude < maxLongitude && minLatitude < maxLatitude) {
      return { minLongitude, minLatitude, maxLongitude, maxLatitude };
    }
  }

  const latitude = getFiniteNumber(asset.latitude);
  const longitude = getFiniteNumber(asset.longitude);
  if (latitude !== null && longitude !== null) {
    return {
      minLongitude: longitude,
      minLatitude: latitude,
      maxLongitude: longitude + 1,
      maxLatitude: latitude + 1
    };
  }
  return parseHgtBoundsFromFileName(asset.fileName || asset.assetName);
};
