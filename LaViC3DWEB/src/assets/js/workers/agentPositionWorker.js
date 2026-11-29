// agentPositionWorker.js
// import vueWorker from 'simple-web-worker'
import { connectWebsocket } from '../../js/socket';

let socketMessageSequence = 0;

// import { parseBinaryData, parseAgentPosition, parsePolyonPosition, parseAgentCommon, parseAgentCommonFER, parseStepSizeData, parsePolyonInfo, parseCustomInfo } from '/public/js/analyProto'; // 导入proto解析模块

// 处理来自主线程的消息
self.onmessage = function (event) {
  const { type, data } = event.data;
  if (type === 'init') {
      initWebSocket(data); // 初始化 WebSocket 连接
  } else if (type === 'healthCheck') {
      self.postMessage({ type: 'healthCheck' }); // 响应健康检查消息
  }
};

// 初始化 WebSocket 连接
function initWebSocket (socketUrl) {
  const token = socketUrl?.token;
  const agentData = token ? { Authorization: `admin-Token=${token}` } : {};
  connectWebsocket(socketUrl.socketUrl, agentData, (data) => {
    socketMessageSequence += 1;
    if (data instanceof ArrayBuffer) {
      self.postMessage({
        type: 'socketSuccess',
        data: { arrayBuffer: data, sequence: socketMessageSequence }
      }, [data]);
      return;
    }
    const blob = data instanceof Blob ? data : new Blob([data]);
    self.postMessage({ type: 'socketSuccess', data: { blob, sequence: socketMessageSequence } });
  }, (error) => {
    self.postMessage({
      type: 'socketError',
      data: {
        message: error?.message ?? String(error ?? ''),
        code: error?.code
      }
    });
      // const read = new FileReader();
      // read.onload = (e) => {
      //     const arrayBuffer = e.target.result;
      //     const data = new DataView(arrayBuffer);
      //     const datatype = data.getInt32(8, true);
      //     const datalen = data.getUint32(8 + 4, true);
      //     const Pdata = new Uint8Array(arrayBuffer.slice(16));
      //     const dataBytesP = Pdata.subarray(0, datalen);
      //     self.$worker.run(handleWebSocketError, { datatype, dataBytesP })
      //       .then((processedData) => {
      //           if (processedData) {
      //               self.postMessage({ type: 'agentPosition', data: processedData }); // 将处理后的数据发送回主线程
      //           }
      //       })
      // };
      // read.readAsArrayBuffer(blob);
  });
}
