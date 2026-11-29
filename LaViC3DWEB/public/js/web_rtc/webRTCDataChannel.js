// webRTCDataChannel.js
export function setupDataChannel(peerConnection) {
    const dataChannel = peerConnection.createDataChannel('myDataChannel', {
        reliable: true
    });

    dataChannel.onopen = function () {
        console.log('Data channel opened');
    };

    dataChannel.onmessage = function (event) {
        console.log('Received message:', event.data);
    };

    dataChannel.onclose = function () {
        console.log('Data channel closed');
    };

    return dataChannel;
}