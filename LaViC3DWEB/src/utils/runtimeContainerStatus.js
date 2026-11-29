const getContainerIdentity = (item) => {
  if (!item || typeof item !== 'object') return '';
  return String(
    item.recordSig ??
    item.doeConfigSig ??
    item.Id ??
    item.id ??
    item.recordName ??
    item.Name ??
    item.containerName ??
    item.name ??
    '',
  ).trim();
};

// Container status is a discovery snapshot, not a lifecycle event. An empty
// snapshot can occur while the service refreshes its registry and therefore
// must never authorize closing a record socket or clearing rendered OODA data.
export function hasUsableRuntimeContainerStatus(value) {
  if (!Array.isArray(value) || value.length === 0) return false;
  return value.some((item) => {
    if (getContainerIdentity(item)) return true;
    return Array.isArray(item?.ports) && item.ports.length > 0;
  });
}
