// RDP抽稀算法
export function rdp(points, epsilon) {
    if (points.length < 3) return points;
  
    const dmax = (points, start, end) => {
      let maxDist = 0;
      let index = 0;
      for (let i = start + 1; i < end; i++) {
        const dist = perpendicularDistance(points[i], points[start], points[end]);
        if (dist > maxDist) {
          index = i;
          maxDist = dist;
        }
      }
      return { maxDist, index };
    };
  
    const perpendicularDistance = (point, lineStart, lineEnd) => {
      const x0 = point.x, y0 = point.y, z0 = point.z;
      const x1 = lineStart.x, y1 = lineStart.y, z1 = lineStart.z;
      const x2 = lineEnd.x, y2 = lineEnd.y, z2 = lineEnd.z;
      const num = Math.abs((z2 - z1) * y0 - (y2 - y1) * z0 + y2 * z1 - y1 * z2);
      const den = Math.sqrt((z2 - z1) ** 2 + (y2 - y1) ** 2);
      return num / den;
    };
  
    const rdpRecursive = (points, start, end, epsilon) => {
      const { maxDist, index } = dmax(points, start, end);
      if (maxDist > epsilon) {
        const left = rdpRecursive(points, start, index, epsilon);
        const right = rdpRecursive(points, index, end, epsilon);
        return left.slice(0, -1).concat(right);
      } else {
        return [points[start], points[end]];
      }
    };
  
    return rdpRecursive(points, 0, points.length - 1, epsilon);
  }