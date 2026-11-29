// Set window.webRtcIceServers in the Web runtime config when STUN or TURN is needed.
export function createPeerConnection() {
    return new RTCPeerConnection({ iceServers: globalThis.webRtcIceServers ?? [] });
}
