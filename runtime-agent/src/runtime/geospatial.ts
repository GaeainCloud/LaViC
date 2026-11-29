export const NULL_ISLAND_EPSILON_DEGREES = 0.001;

export type GeographicPoint = {
  lon: number;
  lat: number;
};

/**
 * Reject coordinates that cannot represent a geographic point or are the
 * common sensor sentinel around Null Island. A zero longitude or latitude is
 * valid on its own; only the pair being close to (0, 0) is rejected.
 */
export function isUsableGeographicCoordinate(
  lon: number,
  lat: number,
  nullIslandEpsilonDegrees = NULL_ISLAND_EPSILON_DEGREES,
): boolean {
  return Number.isFinite(lon) &&
    Number.isFinite(lat) &&
    lon >= -180 && lon <= 180 &&
    lat >= -90 && lat <= 90 &&
    !(Math.abs(lon) <= nullIslandEpsilonDegrees && Math.abs(lat) <= nullIslandEpsilonDegrees);
}

export function geographicDistanceMeters(left: GeographicPoint, right: GeographicPoint): number {
  const earthRadius = 6_371_000;
  const lat1 = left.lat * Math.PI / 180;
  const lat2 = right.lat * Math.PI / 180;
  const deltaLat = (right.lat - left.lat) * Math.PI / 180;
  const deltaLon = (right.lon - left.lon) * Math.PI / 180;
  const a = Math.sin(deltaLat / 2) ** 2 +
    Math.cos(lat1) * Math.cos(lat2) * Math.sin(deltaLon / 2) ** 2;
  return earthRadius * 2 * Math.atan2(Math.sqrt(a), Math.sqrt(1 - a));
}

export function geographicBearingDegrees(from: GeographicPoint, to: GeographicPoint): number {
  const lat1 = from.lat * Math.PI / 180;
  const lat2 = to.lat * Math.PI / 180;
  const deltaLon = (to.lon - from.lon) * Math.PI / 180;
  const y = Math.sin(deltaLon) * Math.cos(lat2);
  const x = Math.cos(lat1) * Math.sin(lat2) -
    Math.sin(lat1) * Math.cos(lat2) * Math.cos(deltaLon);
  return (Math.atan2(y, x) * 180 / Math.PI + 360) % 360;
}

export function geographicDestination(
  origin: GeographicPoint,
  bearingDegrees: number,
  distanceMeters: number,
): GeographicPoint {
  const earthRadius = 6_371_000;
  const angularDistance = distanceMeters / earthRadius;
  const bearing = bearingDegrees * Math.PI / 180;
  const lat1 = origin.lat * Math.PI / 180;
  const lon1 = origin.lon * Math.PI / 180;
  const lat2 = Math.asin(
    Math.sin(lat1) * Math.cos(angularDistance) +
    Math.cos(lat1) * Math.sin(angularDistance) * Math.cos(bearing),
  );
  const lon2 = lon1 + Math.atan2(
    Math.sin(bearing) * Math.sin(angularDistance) * Math.cos(lat1),
    Math.cos(angularDistance) - Math.sin(lat1) * Math.sin(lat2),
  );
  return {
    lon: ((lon2 * 180 / Math.PI + 540) % 360) - 180,
    lat: lat2 * 180 / Math.PI,
  };
}
