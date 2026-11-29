// main.js
import { createPeerConnection } from './webRTCConnection.js';
import { setupDataChannel } from './webRTCDataChannel.js';
import { handleSDPExchange } from './webRTCSDP.js';

// 创建RTCPeerConnection实例
const peerConnection = createPeerConnection();

// 创建并设置数据通道
const dataChannel = setupDataChannel(peerConnection);

// 假设remoteSDP是从信令服务器获取到的对端SDP信息
// 处理SDP交换逻辑
handleSDPExchange(peerConnection, remoteSDP);

// 额外添加数据通道接收消息后的业务处理逻辑（这里只是简单示例打印收到的数据）
dataChannel.onmessage = function (event) {
    console.log('Received data:', event.data);
    // 这里可以根据具体业务需求对收到的数据进行后续处理，比如更新UI显示、存储数据等
};