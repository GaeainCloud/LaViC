// protobuf.js
import protobuf from 'protobufjs';

const roots = {};
const EVENT_PROTO_ROOT_NAME = 'AgentPositionEventInfo';
const LON_LAT_ACCURACY = 10000000;
const RAW_ENTITY_POS_INFO_SIZE = 103;
const RAW_SENSOR_POS_INFO_SIZE = 95;
// Native gaeactor event frames are packed structs:
//   wrapper event type (4) + event type (4) + event info (473) = 481 bytes.
// Keep these sizes aligned with the runtime wire layout. A four-byte drift here
// corrupts sensor/entity IDs and wave usage, causing lifecycle events to vanish.
const RAW_EVENT_INFO_SIZE = 473;
const RAW_TRANS_EVENT_DATA_SIZE = 477;
const RAW_TRANS_EVENT_SIMPLE_SIZE = 481;

const readUint64String = (view, offset) => {
    if (typeof view.getBigUint64 === 'function') {
        return view.getBigUint64(offset, true).toString();
    }
    const low = view.getUint32(offset, true);
    const high = view.getUint32(offset + 4, true);
    return String(high * 4294967296 + low);
};

const parseRawEntityPosInfo = (view, offset) => ({
    PARAMPosPackIndex: readUint64String(view, offset),
    PARAMTimestamp: readUint64String(view, offset + 8),
    PARAMSimTimestamp: readUint64String(view, offset + 16),
    PARAMSensorProperty: view.getUint16(offset + 24, true),
    PARAMPosHexidx: readUint64String(view, offset + 26),
    PARAMLongitude: view.getInt32(offset + 34, true) / LON_LAT_ACCURACY,
    PARAMLatitude: view.getInt32(offset + 38, true) / LON_LAT_ACCURACY,
    PARAMAmsl: view.getFloat64(offset + 42, true) / 1000,
    PARAMRef: view.getInt32(offset + 50, true),
    PARAMRoll: view.getFloat32(offset + 54, true),
    PARAMPitch: view.getFloat32(offset + 58, true),
    PARAMYaw: view.getFloat32(offset + 62, true),
    PARAMSpeed: view.getInt32(offset + 66, true) / 1000,
    PARAMAttached: Boolean(view.getUint8(offset + 70)),
    PARAMAttachedAgentid: readUint64String(view, offset + 71)
});

const parseRawSensorPosInfo = (view, offset) => ({
    PARAMSensorPackIndex: readUint64String(view, offset),
    PARAMTimestamp: readUint64String(view, offset + 8),
    PARAMSimTimestamp: readUint64String(view, offset + 16),
    PARAMSourceSensingmediaid: readUint64String(view, offset + 24),
    PARAMElecmagWaveProperties: view.getUint8(offset + 32),
    PARAMSoundWaveProperties: view.getUint8(offset + 33),
    PARAMWaveFreqMeanSgnfcnt: view.getInt32(offset + 34, true),
    PARAMWaveFreqStdDvtnSgnfcnt: view.getInt32(offset + 38, true),
    PARAMWaveFreqDistbtn: view.getUint8(offset + 42),
    PARAMWaveFrequencyScale: view.getUint8(offset + 43),
    PARAMWaveUsage: view.getUint8(offset + 44),
    PARAMWaveSndRcv: view.getUint8(offset + 45),
    PARAMWaveSilentTimeGap: view.getUint32(offset + 46, true),
    PARAMWaveFieldMediaId: view.getUint16(offset + 50, true),
    PARAMWaveModsigId: readUint64String(view, offset + 52),
    PARAMWavePowerInWatts: view.getFloat64(offset + 60, true),
    PARAMWavePropagationModel: view.getUint16(offset + 68, true),
    PARAMWaveDirectionPitch: view.getFloat64(offset + 70, true),
    PARAMWaveDirectionAzimuth: view.getFloat64(offset + 78, true),
    PARAMWaveGaingraph: view.getUint8(offset + 86),
    PARAMWaveDirectionRadius: view.getFloat64(offset + 87, true)
});

const parseRawEventInfo = (view, offset) => {
    const sensorInfoOffset = offset + 24;
    const entityInfoOffset = sensorInfoOffset + RAW_ENTITY_POS_INFO_SIZE;
    const sensorPropertyOffset = entityInfoOffset + RAW_ENTITY_POS_INFO_SIZE;
    const entityPropertyFlagOffset = sensorPropertyOffset + RAW_SENSOR_POS_INFO_SIZE;
    const entityPropertyOffset = entityPropertyFlagOffset + 1;
    const distanceOffset = entityPropertyOffset + RAW_SENSOR_POS_INFO_SIZE;
    const timestampOffset = distanceOffset + 8;
    const hgtRangeOffset = timestampOffset + 8;
    return {
        mSensorid: readUint64String(view, offset),
        mEntityid: readUint64String(view, offset + 8),
        mSensingmediaid: readUint64String(view, offset + 16),
        mSensorposinfo: parseRawEntityPosInfo(view, sensorInfoOffset),
        mEntityposinfo: parseRawEntityPosInfo(view, entityInfoOffset),
        mSensorproprety: parseRawSensorPosInfo(view, sensorPropertyOffset),
        mEntityisSensorProprety: Boolean(view.getUint8(entityPropertyFlagOffset)),
        mEntityproprety: parseRawSensorPosInfo(view, entityPropertyOffset),
        mDistance: view.getFloat64(distanceOffset, true),
        mTimestamp: readUint64String(view, timestampOffset),
        mSensorHgtRange: {
            PARAMSeqHexidxHgt: view.getFloat64(hgtRangeOffset, true),
            PARAMSeqHexidxHgt0: view.getFloat64(hgtRangeOffset + 8, true),
            PARAMSeqHexidxHgtn: view.getFloat64(hgtRangeOffset + 16, true),
            PARAMWaveInfoEntropy: view.getInt32(hgtRangeOffset + 24, true)
        },
        mEntityHgt: view.getFloat64(hgtRangeOffset + 28, true)
    };
};

const parseRawTransEventData = (view, offset) => ({
    eventType: view.getInt32(offset, true),
    eventifo: parseRawEventInfo(view, offset + 4)
});

const parseRawEventTriggerData = (data) => {
    const bytes = data instanceof Uint8Array ? data : new Uint8Array(data);
    const view = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
    const list = [];

    if (bytes.byteLength >= 8 && (bytes.byteLength - 8) % RAW_TRANS_EVENT_DATA_SIZE === 0) {
        const eventType = view.getInt32(0, true);
        const eventCount = view.getUint32(4, true);
        const expectedLength = 8 + eventCount * RAW_TRANS_EVENT_DATA_SIZE;
        if (eventCount > 0 && expectedLength === bytes.byteLength) {
            for (let offset = 8; offset < bytes.byteLength; offset += RAW_TRANS_EVENT_DATA_SIZE) {
                list.push({ eventType, event: parseRawTransEventData(view, offset) });
            }
            return { transeventlistdatasimple: list };
        }
    }

    if (bytes.byteLength % RAW_TRANS_EVENT_SIMPLE_SIZE === 0) {
        for (let offset = 0; offset < bytes.byteLength; offset += RAW_TRANS_EVENT_SIMPLE_SIZE) {
            list.push({
                eventType: view.getInt32(offset, true),
                event: parseRawTransEventData(view, offset + 4)
            });
        }
        return { transeventlistdatasimple: list };
    }

    if (bytes.byteLength % RAW_TRANS_EVENT_DATA_SIZE === 0) {
        for (let offset = 0; offset < bytes.byteLength; offset += RAW_TRANS_EVENT_DATA_SIZE) {
            const event = parseRawTransEventData(view, offset);
            list.push({ eventType: event.eventType, event });
        }
        return { transeventlistdatasimple: list };
    }

    return null;
};

//读取单独的protobuf文件
const loadProtoFile = async(filePath, fileName) => {
    try {
        const response = await fetch(filePath);
        const protoFile = await response.text();
        const root = protobuf.parse(protoFile).root;
        roots[fileName] = root;
    } catch (error) {
        console.error(`Error loading proto file ${filePath}:`, error);
    }
};

//读取所有的protobuf文件
const loadProtoFiles = async() => {
    // 在这里添加你要加载的 proto 文件路径和名称
    const protoFiles = [
        { path: '/proto/AgentPositionInfo.proto', name: 'AgentPositionInfo' },//感知域信息和Agent位置信息
        { path: '/proto/AgentRelationInfo.proto', name: 'AgentRelationInfo' },//感知域绘制数据
        { path: '/proto/AgentCommSnrInfo.proto', name: 'AgentCommSnrInfo' },//通信版SNRSINR
        { path: '/proto/SimParamsInfo.proto', name: 'SimParamsInfo' },//仿真步长
        { path: '/proto/CustomTransInfo.proto', name: 'CustomTransInfo' },//自定义参数信息数据
        { path: '/proto/CommStackFrameResultElement.proto', name: 'CommStackFrameResultElement' },//通信版中的FER、FTR等数据
        { path: '/proto/DebugInfo.proto', name: 'DebugInfo' },//调试工具Debug数据
        // 添加更多 proto 文件路径和名称
        { path: '/proto/proto/uint64/AgentPositionInfo.proto', name: EVENT_PROTO_ROOT_NAME },
    ];
    await Promise.all(protoFiles.map(file => loadProtoFile(file.path, file.name)));
};

// 解析预测轨迹数据
const parsePredictTrajectory = (data) => {
    const root = roots['AgentPositionInfo'];
    if (!root) {
        console.error('Proto file AgentPositionInfo not loaded');
        return;
    }
    // 根据你的 proto 文件结构定义消息类型
    const MessageType = root.lookupType('msg_transprejusdgmentline');
    // 解析二进制数据
    const message = MessageType.decode(data);
    // 转换为 JSON 对象
    return message
};

// 解析自定义参数信息数据
const parseCustomInfo = (data) => {
    const root = roots['CustomTransInfo'];
    if (!root) {
        console.error('Proto file CustomTransInfo not loaded');
        return;
    }
    // 根据你的 proto 文件结构定义消息类型
    const MessageType = root.lookupType('msg_Agent_Trans_Array');
    // 解析二进制数据
    const message = MessageType.decode(data);
    return message
};

// 解析Agent中的感知域其他信息
const parsePolyonInfo = (data) => {
    const root = roots['AgentPositionInfo'];
    if (!root) {
        console.error('Proto file AgentPositionInfo not loaded');
        return;
    }
    // 根据你的 proto 文件结构定义消息类型
    const MessageType = root.lookupType('msg_transdata_smd');
    // 解析二进制数据
    const message = MessageType.decode(data);
    return message
};

// 解析Agent中的感知域位置信息
const parsePolyonPosition = (data) => {
    const root = roots['AgentPositionInfo'];
    if (!root) {
        console.error('Proto file AgentPositionInfo not loaded');
        return;
    }
    // 根据你的 proto 文件结构定义消息类型
    const MessageType = root.lookupType('msg_transentityhexidxdata');
    // 解析二进制数据
    const message = MessageType.decode(data);
    // 转换为 JSON 对象
    const domainData = {
        // AgentId
        uildsrc: message.uildsrc,
        // 感知域的唯一标识ID，对应sensingMediaId
        uilddst: message.uilddst,
        eDdisplayMode: message.eDdisplayMode,
        //传感器包index
        PARAM_sensor_pack_index: message.sensorinfo.PARAMSensorPackIndex,
        //时间戳
        PARAM_timestamp: message.sensorinfo.PARAMTimestamp,
        PARAM_sim_timestamp: message.sensorinfo.PARAMSimTimestamp,
        //对应sensingmediaid，与uilddst一致，但用处不同
        PARAM_source_sensingmediaid: message.sensorinfo.PARAMSourceSensingmediaid,
        //电磁波属性
        PARAM_elecmag_wave_properties: message.sensorinfo.PARAMElecmagWaveProperties,
        //电磁波频率
        PARAM_sound_wave_properties: message.sensorinfo.PARAMSoundWaveProperties,
        //波动频率
        PARAM_wave_freq_mean_sgnfcnt: message.sensorinfo.PARAMWaveFreqMeanSgnfcnt,
        //波动频率标准差
        PARAM_wave_freq_std_dvtn_sgnfcnt: message.sensorinfo.PARAMWaveFreqStdDvtnSgnfcnt,
        //波动频率分布类型
        PARAM_wave_freq_distbtn: message.sensorinfo.PARAMWaveFreqDistbtn,
        //波动量级
        PARAM_wave_frequency_scale: message.sensorinfo.PARAMWaveFrequencyScale,
        //波动用途
        PARAM_wave_usage: message.sensorinfo.PARAMWaveUsage,
        //波动收发特性
        PARAM_wave_snd_rcv: message.sensorinfo.PARAMWaveSndRcv,
        //波动间隙时间
        PARAM_wave_silent_time_gap: message.sensorinfo.PARAMWaveSilentTimeGap,
        //场域id
        PARAM_wave_field_media_id: message.sensorinfo.PARAMWaveFieldMediaId,
        // 对应sensingMediaModsig，代表感知域承载的唯一标识
        PARAM_wave_modsig_id: message.sensorinfo.PARAMWaveModsigId,
        // 功率
        PARAM_wave_power_in_watts: message.sensorinfo.PARAMWavePowerInWatts,
        //传播模型
        PARAM_wave_propagation_model: message.sensorinfo.PARAMWavePropagationModel,
        //波动方位俯仰角
        PARAM_wave_direction_pitch: message.sensorinfo.PARAMWaveDirectionPitch,
        //波动方位角
        PARAM_wave_direction_azimuth: message.sensorinfo.PARAMWaveDirectionAzimuth,
        // 波动增益图
        PARAM_wave_gaingraph: message.sensorinfo.PARAMWaveGaingraph,
        //波动半径
        PARAM_wave_direction_radius: message.sensorinfo.PARAMWaveDirectionRadius,
        hexListArray: message.hexidxslist,
        polygonArray: message.polygonlist.map(polygon => ({
            polygon_PARAM_latitude: polygon.PARAMLatitude / 10000000,
            polygon_PARAM_longitude: polygon.PARAMLongitude / 10000000
        }))
    }

    return domainData
};

//通信版中的FER、FTR等数据
const parseAgentCommonFER = (data) => {
    const root = roots['CommStackFrameResultElement'];
    if (!root) {
        console.error('Proto file CommStackFrameResultElement not loaded');
        return;
    }
    // 根据你的 proto 文件结构定义消息类型
    const MessageType = root.lookupType('msg_CommStackFrameResultElement');
    // 解析二进制数据
    const message = MessageType.decode(data);
    // 转换为 JSON 对象
    return message
}

// 解析通信版中的信噪比、信干比数据
const parseAgentCommon = (data) => {
    const root = roots['AgentCommSnrInfo'];
    if (!root) {
        console.error('Proto file AgentCommSnrInfo not loaded');
        return;
    }
    // 根据你的 proto 文件结构定义消息类型
    const MessageType = root.lookupType('msg_AgentCommSnrInfo');
    // 解析二进制数据
    const message = MessageType.decode(data);
    // 转换为 JSON 对象
    return message
};


// 解析Agent中的位置信息
const parseAgentPosition = (data) => {
    const root = roots['AgentPositionInfo'];
    if (!root) {
        console.error('Proto file AgentPositionInfo not loaded');
        return;
    }
    // 根据你的 proto 文件结构定义消息类型
    const MessageType = root.lookupType('msg_transentityhexidxpostdata_array');
    // 解析二进制数据
    const message = MessageType.decode(data);
    // 转换为 JSON 对象
    return message.transentityhexidxpostdata
};

const toAgentRelationInfoObject = (agentInfo) => {
    if (!agentInfo) {
        return null;
    }
    return {
        agentid: agentInfo.agentid ?? agentInfo.agentId ?? '',
        sensingmediaid: agentInfo.sensingmediaid ?? agentInfo.sensingMediaid ?? agentInfo.sensingMediaId ?? '',
        timestamp: agentInfo.timestamp ?? '',
        sim_timestamp: agentInfo.simTimestamp ?? agentInfo.sim_timestamp ?? '',
        lon: agentInfo.lon,
        lat: agentInfo.lat,
        amsl: agentInfo.amsl,
        ref: agentInfo.ref,
        roll: agentInfo.roll,
        pitch: agentInfo.pitch,
        yaw: agentInfo.yaw,
        speed: agentInfo.speed,
        iffcode: agentInfo.iffcode ?? ''
    };
};

// 解析Agent中的关系连接线数据
const parseBinaryData = (data) => {
    const root = roots['AgentRelationInfo'];
    if (!root) {
        console.error('Proto file AgentRelationInfo not loaded');
        return;
    }
    // 创建Uint8Array来处理截取后的二进制数据
    // const Udata = new Uint8Array(data.slice(16));
    // 根据你的 proto 文件结构定义消息类型
    const MessageType = root.lookupType('msg.AgentRelationInfo.msg_AgentRelationInfo');
    
    // 解析二进制数据
    const message = MessageType.decode(data);

    // 提取src_agent和dst_agent字段
    // const srcAgent = message.src_agent ? message.src_agent.toObject() : null;
    // const dstAgent = message.dst_agent ? message.dst_agent.toObject() : null;
    // 转换为 JSON 对象
    const jsonMessage = {
        src_agent: toAgentRelationInfoObject(message.srcAgent),
        dst_agent: toAgentRelationInfoObject(message.dstAgent),
        relationtype: message.relationtype,
        refershtype: message.refershtype,
        updatetimestamp: message.updatetimestamp,
        distance: message.distance,
        usage: message.usage
    };
    return jsonMessage
};

// 解析仿真步长
const parseStepSizeData = (data) => {
    const root = roots['SimParamsInfo'];
    if (!root) {
        console.error('Proto file SimParamsInfo not loaded');
        return;
    }
    // 根据你的 proto 文件结构定义消息类型
    const MessageType = root.lookupType('msg.SimParamsInfo.msg_SimParamsInfo');
    // 解析二进制数据
    const message = MessageType.decode(data);
    return message
};

// 解析事件触发数据
const parseEventTriggerData = (data) => {
    const root = roots[EVENT_PROTO_ROOT_NAME] || roots['AgentPositionInfo'];
    if (!root) {
        console.error('Proto file AgentPositionInfo not loaded');
        return;
    }
    // 根据你的 proto 文件结构定义消息类型
    const MessageType = root.lookupType('msg_transeventlistdatasimple_array');
    // 解析二进制数据
    try {
        return MessageType.decode(data);
    } catch (error) {
        const rawMessage = parseRawEventTriggerData(data);
        if (rawMessage) {
            return rawMessage;
        }

        const legacyRoot = roots['AgentPositionInfo'];
        if (root !== legacyRoot && legacyRoot) {
            const LegacyMessageType = legacyRoot.lookupType('msg_transeventlistdatasimple_array');
            return LegacyMessageType.decode(data);
        }
        throw error;
    }
};

loadProtoFiles();

export { parseBinaryData, parseAgentPosition, parsePolyonPosition, parseAgentCommon,parseAgentCommonFER,parseStepSizeData,parsePolyonInfo,parseCustomInfo,parsePredictTrajectory,parseEventTriggerData,parseRawEventTriggerData };
