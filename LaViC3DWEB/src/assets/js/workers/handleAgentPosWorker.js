import _ from 'lodash';
import { parseBinaryData, parseAgentPosition, parsePolyonPosition, parseAgentCommon, parseAgentCommonFER, parseStepSizeData, parsePolyonInfo, parseCustomInfo, parsePredictTrajectory,parseEventTriggerData } from '/public/js/analyProto'; // 导入proto解析模块

// 共享缓冲区相关常量
const HEADER_SIZE = 12; // 4字节datatype + 4字节datalen + 4字节保留
let sharedBuffer = null;
let dataTypeView = null;
let dataLengthView = null;

// 心跳间隔（毫秒）
const HEARTBEAT_INTERVAL = 30;

// 捕获所有未捕获的错误
self.addEventListener('error', (event) => {
  console.error('Uncaught error in worker:', event.message);
});

self.addEventListener('unhandledrejection', (event) => {
  console.error('Unhandled promise rejection in worker:', event.reason);
});

// 设置共享缓冲区引用
function setupSharedBuffer (buffer) {
  if (buffer instanceof SharedArrayBuffer) {
    sharedBuffer = buffer;
    dataTypeView = new Int32Array(sharedBuffer, 0, 1);
    dataLengthView = new Int32Array(sharedBuffer, 4, 1);
    return true;
  }
  return false;
}

// 从共享缓冲区读取数据
function readFromSharedBuffer () {
  if (!sharedBuffer) return null;
  
  const datatype = dataTypeView[0];
  const dataLength = dataLengthView[0];
  
  if (dataLength <= 0 || dataLength > sharedBuffer.byteLength - HEADER_SIZE) {
    console.error('Invalid data length in shared buffer:', dataLength);
    return null;
  }
  
  // 创建数据视图
  const dataView = new Uint8Array(sharedBuffer, HEADER_SIZE, dataLength);
  
  // 复制数据以避免在处理过程中被修改
  const dataCopy = new Uint8Array(dataLength);
  dataCopy.set(dataView);
  
  return {
    datatype: datatype,
    dataBytesP: dataCopy
  };
}

// 处理来自主线程的消息
function parseSensorPropertyValue (value) {
  if (value === null || value === undefined) return 0;
  if (typeof value === 'number') return Number.isFinite(value) ? value : 0;
  if (typeof value === 'bigint') return Number(value & BigInt(0xffffffff));
  if (typeof value === 'string') {
    const trimmed = value.trim();
    if (!trimmed) return 0;
    try {
      if (/^0x/i.test(trimmed)) {
        return Number(BigInt(trimmed) & BigInt(0xffffffff));
      }
    } catch {
      // Fallback to Number below.
    }
    const parsed = Number(trimmed);
    return Number.isFinite(parsed) ? parsed : 0;
  }
  if (typeof value === 'object') {
    if (typeof value.toNumber === 'function') {
      try {
        const parsed = value.toNumber();
        if (Number.isFinite(parsed)) return parsed;
      } catch {
        // Fallback to low below.
      }
    }
    if (value.low !== undefined) {
      return parseSensorPropertyValue(value.low) >>> 0;
    }
  }
  const parsed = Number(value);
  return Number.isFinite(parsed) ? parsed : 0;
}

function deriveRuntimeStatusFromSensorProperty (sensorProperty) {
  const sensorPropertyValue = parseSensorPropertyValue(sensorProperty);
  const reservedStatus = (Math.trunc(sensorPropertyValue) >>> 12) & 0x07;
  const isCrashed = reservedStatus === 5;
  return {
    sensorPropertyValue,
    PARAM_reserved_status: reservedStatus,
    sensorPropertyBits: reservedStatus,
    isCrashed,
    runtimeStatus: isCrashed ? '坠毁' : '正常'
  };
}

self.onmessage = function (event) {
  try {
    const { type, data } = event.data;
    if (type === 'processData') {
      try {
        // 检查是否使用共享缓冲区
        if (data.useSharedBuffer && sharedBuffer) {
          const bufferData = readFromSharedBuffer();
          if (bufferData) {
            handleWebSocketError({ ...bufferData, sequence: data.sequence });
          } else {
            console.error('Failed to read data from shared buffer');
          }
        } else {
          // 处理常规传递的数据
          handleWebSocketError(data);
        }
      } finally {
        self.postMessage({
          type: 'processingComplete',
          data: { sequence: data.sequence }
        });
      }
    } else if (type === 'setupSharedBuffer') {
      // 设置共享缓冲区
      const success = setupSharedBuffer(data.buffer);
      self.postMessage({ 
        type: 'sharedBufferSetup', 
        data: { success }
      });
    }
  } catch (error) {
    console.error('Error in onmessage handler:', error);
  }
};

// 处理 WebSocket返回数据
function handleWebSocketError (data) {
  try {
    switch (data.datatype) {
      case 0x10:
        // 处理事件输出数据
        handleEventTriggerData(data.dataBytesP);
        break;
      case 0x23:
        // 处理预测轨迹数据
        handlePredictTrajectory(data.dataBytesP);
        break;
      case 0x22:
        // 处理自定义信息数据
        handleCustomInfo(data.dataBytesP);
        break;
      case 0x21:
        // 处理感知域信息数据
        handleDomainInfo(data.dataBytesP);
        break;
      case 0x20:
        // 处理仿真步长数据
        handleStepSizeData(data.dataBytesP);
        break;
      case 0x19:
        // 处理误码率和误帧率数据
        handleCommonFER(data.dataBytesP);
        break;
      case 0x18:
        // 处理通信版数据
        handleCommonData(data.dataBytesP);
        break;
      case 0x17:
        // 处理关系连接线数据
        handleRelationshipData(data.dataBytesP);
        break;
      case 0x07:
        // 处理感知域位置信息数据
        handlePolygonPosition(data.dataBytesP, data.sequence);
        break;
      case 0x0d:
        // 处理代理位置数据
        handleAgentPosition(data.dataBytesP, data.sequence);
        break;
      
      default:
        break;
    }
  } catch (error) {
    console.error('Error in handleWebSocketError:', error);
  }
}

// 处理代理位置数据
function handleAgentPosition (dataBytesP, sequence) {
  try {
    if (!dataBytesP) {
      return;
    }
    const agentPos = parseAgentPosition(dataBytesP);
    // 检查 agentPos 是否为空或无效，防止崩溃
    if (!agentPos || agentPos.length === 0) {
      return;
    }
    const updatedPositions = agentPos.map(message => {
      const sensorStatus = deriveRuntimeStatusFromSensorProperty(message.entityinfo.PARAMSensorProperty);
      return {
        PARAM_pos_pack_index: message.entityinfo.PARAMPosPackIndex,
        PARAM_timestamp: message.entityinfo.PARAMTimestamp,
        PARAM_sim_timestamp: message.entityinfo.PARAMSimTimestamp,
        PARAM_sensor_property: sensorStatus.sensorPropertyValue,
        PARAMSensorProperty: sensorStatus.sensorPropertyValue,
        sensorProperty: sensorStatus.sensorPropertyValue,
        PARAM_reserved_status: sensorStatus.PARAM_reserved_status,
        sensorPropertyBits: sensorStatus.sensorPropertyBits,
        isCrashed: sensorStatus.isCrashed,
        runtimeStatus: sensorStatus.runtimeStatus,
        PARAM_pos_hexidx: message.entityinfo.PARAMPosHexidx,
        uilddst: message.uilddst,
        uildsrc: message.uildsrc,
        PARAM_longitude: message.entityinfo.PARAMLongitude / 10000000,
        PARAM_latitude: message.entityinfo.PARAMLatitude / 10000000,
        PARAM_amsl: message.entityinfo.PARAMAmsl / 1000,
        PARAM_ref: message.entityinfo.PARAMRef,
        PARAM_terrain_elevation: message.entityinfo.PARAMTerrainElevation,
        PARAM_roll: message.entityinfo.PARAMRoll,
        PARAM_pitch: message.entityinfo.PARAMPitch,
        PARAM_yaw: message.entityinfo.PARAMYaw,
        PARAM_speed: message.entityinfo.PARAMSpeed / 1000,
        PARAM_reserved1: message.entityinfo.paramReserved1,
        PARAM_reserved2: message.entityinfo.paramReserved2,
        PARAM_reserved3: message.entityinfo.paramReserved3,
        PARAM_reserved4: message.entityinfo.paramReserved4,
        PARAM_reserved5: message.entityinfo.paramReserved5,
        PARAM_reserved6: message.entityinfo.paramReserved6,
        PARAM_attached: message.entityinfo.PARAMAttached,
        PARAM_attached_agentid: message.entityinfo.PARAMAttachedAgentid,
        needsUpdate: true, // 添加标识，表示需要更新
      };
    });
    // 存储数据
    // await storeDataInIndexedDB('agentPositions', updatedPositions);
    self.postMessage({ type: 'agentPosition', data: { updatedPositions, sequence } }); // 将处理后的数据发送回主线程
  } catch (error) {
    console.error('Error in handleAgentPosition:', error);
  }
}

// 心跳机制
function sendHeartbeat () {
  try {
    self.postMessage({ type: 'heartbeat' });
  } catch (error) {
    console.error('Error sending heartbeat:', error);
  }
}

// 启动心跳定时器，主线程未处理，但是不调用心跳后，主线程中则不会触发位置更新（不知道原因）
setInterval(sendHeartbeat, HEARTBEAT_INTERVAL);

//预测轨迹数据
const handlePredictTrajectory = (dataBytesP) => {
  try {
    let predictTrajectory = parsePredictTrajectory(dataBytesP);
    self.postMessage({ type: 'predictTrajectory', data: { predictTrajectory } }); // 将处理后的数据发送回主线程
  } catch (error) {
    console.error('Error in handlePredictTrajectory:', error);
  }
}

// 自定义信息数据
const handleCustomInfo = (dataBytesP) => {
  try {
    let customInfos = parseCustomInfo(dataBytesP);
    self.postMessage({ type: 'customInfo', data: { customInfos } }); // 将处理后的数据发送回主线程
  } catch (error) {
    console.error('Error in handleCustomInfo:', error);
  }
};

// 感知域信息数据
const handleDomainInfo = (dataBytesP) => {
  try {
    let domainInfos = parsePolyonInfo(dataBytesP);
    self.postMessage({ type: 'domainInfo', data: { domainInfos } }); // 将处理后的数据发送回主线程
  } catch (error) {
    console.error('Error in handleDomainInfo:', error);
  }
};

// 仿真步长
const handleStepSizeData = (dataBytesP) => {
  try {
    let stepSizeData = parseStepSizeData(dataBytesP);
  // agentinstanceNum: 3
  // oneSecondSimStepSecond: 19(倍速)
  // simtimestamp: 
  // msg_SimTimestampInfo
  // physicsTimestamp: 42051
  // simTimestamp: 109.01056701030956
  // stepCallFreqAvg: 1256.0575000000001
  // stepCallFreqDt: 50.841
  // stepCompleteUpdateAvg: 0.93482421875
  // stepCompleteUpdateCost: 0.83
  // stepPosUpdateCostAvg: 0.0111875
  // utcTimestampBegin: "1732257321550"
  // utcTimestampCur: "1732257716998"
  // stepDt: 1.0206185567010309  s（秒）
  // ·: 19.595959595959595 频率(20hz)
  // stepInterval: 51 ms
    self.postMessage({ type: 'stepSizeData', data: { stepSizeData } }); // 将处理后的数据发送回主线程
  } catch (error) {
    console.error('Error in handleStepSizeData:', error);
  }
};

// 事件触发数据
const handleEventTriggerData = (dataBytesP) => {
  try {
    let eventTriggerData = parseEventTriggerData(dataBytesP);
    self.postMessage({ type: 'eventTriggerData', data: { eventTriggerData } }); // 将处理后的数据发送回主线程
  } catch (error) {
    console.error('Error in handleEventTriggerData:', error);
  }
};

// 误码率和误帧率
const handleCommonFER = (dataBytesP) => {
  try {
    let commonDataFER = parseAgentCommonFER(dataBytesP);
    self.postMessage({ type: 'commonFER', data: { commonDataFER } }); // 将处理后的数据发送回主线程
  } catch (error) {
    console.error('Error in handleCommonFER:', error);
  }
};

// 通信版数据
const handleCommonData = (dataBytesP) => {
  try {
    let commonData = parseAgentCommon(dataBytesP);
    self.postMessage({ type: 'commonData', data: { commonData } }); // 将处理后的数据发送回主线程
  } catch (error) {
    console.error('Error in handleCommonData:', error);
  }
};

// 关系连接线
const handleRelationshipData = (arrayBuffer) => {
  try {
    let relationshipData = parseBinaryData(arrayBuffer);
    if (!relationshipData) return;
    relationshipData.relationID = relationshipData.src_agent.agentid + relationshipData.dst_agent.agentid;;
    self.postMessage({ type: 'relationshipData', data: { relationshipData } }); // 将处理后的数据发送回主线程
  } catch (error) {
    console.error('Error in handleRelationshipData:', error);
  }
};

// 感知域位置信息数据
const handlePolygonPosition = (dataBytesP, sequence) => {
  try {
    let polygonPosition = parsePolyonPosition(dataBytesP);
    self.postMessage({ type: 'polygonPosition', data: { polygonPosition, sequence } }); // 将处理后的数据发送回主线程
  } catch (error) {
    console.error('Error in handlePolygonPosition:', error);
  }
};
