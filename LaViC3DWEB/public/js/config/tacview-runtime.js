window.tacviewRuntimeConfig = Object.assign(
  {
    bridgeControlUrl: '/tacview-bridge',
    listenAddress: '0.0.0.0:42674',
    autoConnectEnabled: true
  },
  window.tacviewRuntimeConfig || {}
);
