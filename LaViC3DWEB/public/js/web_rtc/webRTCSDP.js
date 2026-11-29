// webRTCSDP.js
export async function handleSDPExchange(peerConnection, remoteSDP) {
    await peerConnection.setRemoteDescription(new RTCSessionDescription(remoteSDP));
    const localSDP = await peerConnection.createAnswer();
    await peerConnection.setLocalDescription(localSDP);
    // 通过信令服务器将自己的本地SDP发送给对端，这里只是示意，实际要实现具体的发送逻辑
    sendToRemotePeer(peerConnection.localDescription);
}