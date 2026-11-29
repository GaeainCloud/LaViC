//0x07感知域
export function dealSensorPosData(data) {
    return new Promise((resolve, reject) => {
        let hexListArray = []
        let polygonArray = []
        let startoffset = 8 + 4 + 4
            // data.getUint64
        let uildsrc = data.getBigUint64(startoffset, true)
        startoffset += 8
        let uilddst = data.getBigUint64(startoffset, true)
        startoffset += 8
        let eDdisplayMode = data.getUint32(startoffset, true)
        startoffset += 4
        let PARAM_sensor_pack_index = data.getBigUint64(startoffset, true)
        startoffset += 8
        let PARAM_timestamp = data.getBigUint64(startoffset, true)
        startoffset += 8
        let PARAM_sim_timestamp = data.getBigUint64(startoffset, true)
        startoffset += 8
        let PARAM_source_sensingmediaid = data.getBigUint64(startoffset, true)
        startoffset += 8
        let PARAM_elecmag_wave_properties = data.getUint8(startoffset, true)
        startoffset += 1
        let PARAM_sound_wave_properties = data.getUint8(startoffset, true)
        startoffset += 1
        let PARAM_wave_freq_mean_sgnfcnt = data.getUint32(startoffset, true)
        startoffset += 4
        let PARAM_wave_freq_std_dvtn_sgnfcnt = data.getUint32(startoffset, true)
        startoffset += 4
        let PARAM_wave_freq_distbtn = data.getUint8(startoffset, true)
        startoffset += 1
        let PARAM_wave_frequency_scale = data.getUint8(startoffset, true)
        startoffset += 1
        let PARAM_wave_usage = data.getUint8(startoffset, true)
        startoffset += 1
        let PARAM_wave_snd_rcv = data.getUint8(startoffset, true)
        startoffset += 1
        let PARAM_wave_silent_time_gap = data.getUint32(startoffset, true)
        startoffset += 4
        let PARAM_wave_field_media_id = data.getUint16(startoffset, true)
        startoffset += 2
        let PARAM_wave_modsig_id = data.getBigUint64(startoffset, true)
        startoffset += 8
        let PARAM_wave_power_in_watts = data.getBigUint64(startoffset, true)
        startoffset += 8
        let PARAM_wave_propagation_model = data.getUint16(startoffset, true)
        startoffset += 2
        let PARAM_wave_direction_pitch = data.getBigUint64(startoffset, true)
        startoffset += 8
        let PARAM_wave_direction_azimuth = data.getBigUint64(startoffset, true)
        startoffset += 8
        let PARAM_wave_gaingraph = data.getUint8(startoffset, true)
        startoffset += 1
        let buffersize = data.getUint32(startoffset, true)
        startoffset += 4
        if (buffersize == 0) {
            return
        } else {
            let hexlistflexarrycount = data.getUint16(startoffset, true)
            startoffset += 2
            if (hexlistflexarrycount != 0) {
                for (let index = 0; index < hexlistflexarrycount; index++) {
                    let hexlistflexarryele = data.getBigUint64(startoffset, true)
                    startoffset += 8
                    hexListArray.push(hexlistflexarryele)
                }
            }
            let polygonflexarrycount = data.getUint16(startoffset, true)
            startoffset += 2
            if (polygonflexarrycount != 0) {
                for (let index = 0; index < polygonflexarrycount; index++) {
                    //经度
                    let polygon_PARAM_longitude = data.getUint32(startoffset, true)
                    startoffset += 4
                        //纬度
                    let polygon_PARAM_latitude = data.getUint32(startoffset, true)
                    startoffset += 4
                        //高度
                    let polygon_PARAM_amsl = data.getUint32(startoffset, true)
                    startoffset += 4
                    let PARAM_ref = data.getUint32(startoffset, true)
                    startoffset += 4
                    polygonArray.push({
                        polygon_PARAM_longitude: polygon_PARAM_longitude / 10000000,
                        polygon_PARAM_latitude: polygon_PARAM_latitude / 10000000,
                        polygon_PARAM_amsl: polygon_PARAM_amsl / 1000,
                        PARAM_ref
                    })
                }
            }
        }
        let domainData = {
            uildsrc,
            uilddst,
            eDdisplayMode,
            PARAM_sensor_pack_index,
            PARAM_timestamp,
            PARAM_sim_timestamp,
            PARAM_source_sensingmediaid,
            PARAM_elecmag_wave_properties,
            PARAM_sound_wave_properties,
            PARAM_wave_freq_mean_sgnfcnt,
            PARAM_wave_freq_std_dvtn_sgnfcnt,
            PARAM_wave_freq_distbtn,
            PARAM_wave_frequency_scale,
            PARAM_wave_usage,
            PARAM_wave_snd_rcv,
            PARAM_wave_silent_time_gap,
            PARAM_wave_field_media_id,
            PARAM_wave_modsig_id,
            PARAM_wave_power_in_watts,
            PARAM_wave_propagation_model,
            PARAM_wave_direction_pitch,
            PARAM_wave_direction_azimuth,
            PARAM_wave_gaingraph,
            hexListArray,
            polygonArray
        }
        resolve(domainData); // 将处理后的数据传递给 resolve
    });
}

// 感知域类型判断
// enum WAVE_PTY_USAGE_TYPE :uint8_t {
// 	WAVE_PTY_USAGE_UNDEFINED = 0x00,0
// 	WAVE_PTY_USAGE_ECHOSENSE = 0x01,1
// 	WAVE_PTY_USAGE_INFERENCE = 0x02,2
// 	WAVE_PTY_USAGE_SUPRESSOR = 0x03,3
// 	WAVE_PTY_USAGE_LASERBURN = 0x04,4
// 	WAVE_PTY_USAGE_VIBRATION = 0x05,5
// 	WAVE_PTY_USAGE_MCRWVBURN = 0x06,6
// 	WAVE_PTY_USAGE_SHOCKWAVE = 0x07,7
// 	WAVE_PTY_USAGE_DETECTION = 0x08,8sm3探测到df15
// 	WAVE_PTY_USAGE_EXPLOSION = 0x09,9爆炸
// 	WAVE_PTY_USAGE_SPACEOVLP = 0xFD,253
// 	WAVE_PTY_USAGE___COMM___ = 0xFE,254
// 	WAVE_PTY_USAGE__INFRARED = 0xFF255

// };

//0x08
export function dealsinglePosData(data) {
    let startoffset = 8 + 4 + 4 + 8 + 8 + 4;
    // data.getUint64
    let uildsrc = data.getBigUint64(startoffset, true)
    startoffset += 8
    let uilddst = data.getBigUint64(startoffset, true)
    startoffset += 8
    let eDdisplayMode = data.getUint32(startoffset, true)
    startoffset += 4
    let PARAM_pos_pack_index = data.getBigUint64(startoffset, true)
    startoffset += 8
    let PARAM_timestamp = data.getBigUint64(startoffset, true)
    startoffset += 8
    let PARAM_sim_timestamp = data.getBigUint64(startoffset, true)
    startoffset += 8
    let PARAM_sensor_property = data.getUint16(startoffset, true)
    startoffset += 2
    let PARAM_pos_hexidx = data.getBigUint64(startoffset, true)
    startoffset += 8
    let PARAM_longitude = data.getUint32(startoffset, true)
    startoffset += 4
    let PARAM_latitude = data.getUint32(startoffset, true)
    startoffset += 4
    let PARAM_amsl = data.getUint32(startoffset, true)
    startoffset += 4
    let PARAM_ref = data.getUint32(startoffset, true)
    startoffset += 4
    let PARAM_roll = data.getFloat32(startoffset, true)
    startoffset += 4
    let PARAM_pitch = data.getFloat32(startoffset, true)
    startoffset += 4
    let PARAM_yaw = data.getFloat32(startoffset, true)
    startoffset += 4
    let PARAM_speed = data.getFloat32(startoffset, true)
    startoffset += 4
    let PARAM_reserved1 = data.getUint32(startoffset, true)
    startoffset += 4
    let PARAM_reserved2 = data.getUint32(startoffset, true)
    startoffset += 4
    let PARAM_flight = data.getBigUint64(startoffset, true)
    let PARAM_reserved3 = data.getUint32(startoffset, true)
    startoffset += 4
    let PARAM_reserved4 = data.getUint32(startoffset, true)
    startoffset += 4
    let PARAM_reserved5 = data.getInt32(startoffset, true)
    startoffset += 4
    let PARAM_reserved6 = data.getInt32(startoffset, true)
    startoffset += 4
    return {
        uildsrc,
        uilddst,
        eDdisplayMode,
        PARAM_pos_pack_index,
        PARAM_timestamp,
        PARAM_sim_timestamp,
        PARAM_sensor_property,
        PARAM_pos_hexidx,
        PARAM_longitude,
        PARAM_latitude,
        PARAM_amsl,
        PARAM_ref,
        PARAM_roll,
        PARAM_pitch,
        PARAM_yaw,
        PARAM_speed,
        PARAM_reserved1,
        PARAM_reserved2,
        PARAM_flight,
        PARAM_reserved3,
        PARAM_reserved4,
        PARAM_reserved5,
        PARAM_reserved6
    }
}

//0x0d
export function dealArrayPosData(data) {
    var datelen = data.getUint32(8 + 4, true)
    let startoffset = 8 + 4 + 4
    let num = datelen / (110)
    let posdataArray = []
    if (num == 0) {
        return;
    } else {
        for (let index = 0; index < num; index++) {
            let uildsrc = data.getBigUint64(startoffset, true)
            startoffset += 8
            let uilddst = data.getBigUint64(startoffset, true)
            startoffset += 8
            let eDdisplayMode = data.getUint32(startoffset, true)
            startoffset += 4
            let PARAM_pos_pack_index = data.getBigUint64(startoffset, true)
            startoffset += 8
            let PARAM_timestamp = data.getBigUint64(startoffset, true)
            startoffset += 8
            let PARAM_sim_timestamp = data.getBigUint64(startoffset, true)
            startoffset += 8
            let PARAM_sensor_property = data.getUint16(startoffset, true)
            startoffset += 2
            let PARAM_pos_hexidx = data.getBigUint64(startoffset, true)
            startoffset += 8
            let PARAM_longitude = data.getInt32(startoffset, true)
            startoffset += 4
            let PARAM_latitude = data.getInt32(startoffset, true)
            startoffset += 4
            let PARAM_amsl = data.getInt32(startoffset, true)
            startoffset += 4
            let PARAM_ref = data.getInt32(startoffset, true)
            startoffset += 4
            let PARAM_roll = data.getFloat32(startoffset, true)
            startoffset += 4
            let PARAM_pitch = data.getFloat32(startoffset, true)
            startoffset += 4
            let PARAM_yaw = data.getFloat32(startoffset, true)
            startoffset += 4
            let PARAM_speed = data.getInt32(startoffset, true)
            startoffset += 4
            let PARAM_reserved1 = data.getInt32(startoffset, true)
            startoffset += 4
            let PARAM_reserved2 = data.getInt32(startoffset, true)
            startoffset += 4
            let PARAM_flight = data.getBigUint64(startoffset, true)
            let PARAM_reserved3 = data.getInt32(startoffset, true)
            startoffset += 4
            let PARAM_reserved4 = data.getInt32(startoffset, true)
            startoffset += 4
            let PARAM_reserved5 = data.getInt32(startoffset, true)
            startoffset += 4
            let PARAM_reserved6 = data.getInt32(startoffset, true)
            startoffset += 4
            posdataArray.push({
                    uildsrc,
                    uilddst,
                    eDdisplayMode,
                    PARAM_pos_pack_index,
                    PARAM_timestamp,
                    PARAM_sim_timestamp,
                    PARAM_sensor_property,
                    PARAM_pos_hexidx,
                    PARAM_longitude: PARAM_longitude / 10000000,
                    PARAM_latitude: PARAM_latitude / 10000000,
                    PARAM_amsl: PARAM_amsl / 1000,
                    PARAM_ref,
                    PARAM_roll,
                    PARAM_pitch,
                    PARAM_yaw,
                    PARAM_speed,
                    PARAM_reserved1,
                    PARAM_reserved2,
                    PARAM_flight,
                    PARAM_reserved3,
                    PARAM_reserved4,
                    PARAM_reserved5,
                    PARAM_reserved6
                })
                // console.log(PARAM_longitude/ 10000000,PARAM_latitude/ 10000000)
                // console.log(PARAM_yaw,uildsrc,"socketRequest朝向")
                //   emits('yaw', PARAM_yaw)
        }
    }
    return posdataArray
}

//0x0b
export function dealsingleEventData(data) {
    let eventlistarray = []
    let startoffset = 8 + 4 + 4
        // data.getUint64
    let eventType = data.getInt32(startoffset, true)
    startoffset += 4
    let eventCount = data.getUInt32(startoffset, true)
    startoffset += 4
    if (eventCount != 0) {
        for (let index = 0; index < eventCount; index++) {
            //经度
            let eventType = data.getUint32(startoffset, true)
            startoffset += 4
            let m_sensorid = data.getBigUint64(startoffset, true)
            startoffset += 8
            let m_entityid = data.getBigUint64(startoffset, true)
            startoffset += 8
            let m_sensingmediaid = data.getBigUint64(startoffset, true)
            startoffset += 8
            let m_sensortype = data.getInt32(startoffset, true)
            startoffset += 4
                ///////////////
            let m_sensorposinfo_PARAM_pos_pack_index = data.getBigUint64(startoffset, true)
            startoffset += 8
            let m_sensorposinfo_PARAM_timestamp = data.getBigUint64(startoffset, true)
            startoffset += 8
            let m_sensorposinfo_PARAM_sim_timestamp = data.getBigUint64(startoffset, true)
            startoffset += 8
            let m_sensorposinfo_PARAM_sensor_property = data.getUint16(startoffset, true)
            startoffset += 2
            let m_sensorposinfo_PARAM_pos_hexidx = data.getBigUint64(startoffset, true)
            startoffset += 8
            let m_sensorposinfo_PARAM_longitude = data.getUint32(startoffset, true)
            startoffset += 4
            let m_sensorposinfo_PARAM_latitude = data.getUint32(startoffset, true)
            startoffset += 4
            let m_sensorposinfo_PARAM_amsl = data.getUint32(startoffset, true)
            startoffset += 4
            let m_sensorposinfo_PARAM_ref = data.getUint32(startoffset, true)
            startoffset += 4
            let m_sensorposinfo_PARAM_roll = data.getFloat32(startoffset, true)
            startoffset += 4
            let m_sensorposinfo_PARAM_pitch = data.getFloat32(startoffset, true)
            startoffset += 4
            let m_sensorposinfo_PARAM_yaw = data.getFloat32(startoffset, true)
            startoffset += 4
            let m_sensorposinfo_PARAM_speed = data.getFloat32(startoffset, true)
            startoffset += 4
            let m_sensorposinfo_PARAM_reserved1 = data.getInt32(startoffset, true)
            startoffset += 4
            let m_sensorposinfo_PARAM_reserved2 = data.getInt32(startoffset, true)
            startoffset += 4
            let m_sensorposinfo_PARAM_reserved3 = data.getInt32(startoffset, true)
            startoffset += 4
            let m_sensorposinfo_PARAM_reserved4 = data.getInt32(startoffset, true)
            startoffset += 4
            let m_sensorposinfo_PARAM_reserved5 = data.getInt32(startoffset, true)
            startoffset += 4
            let m_sensorposinfo_PARAM_reserved6 = data.getInt32(startoffset, true)
            startoffset += 4
                ///////////////
            let m_entityposinfo_PARAM_pos_pack_index = data.getBigUint64(startoffset, true)
            startoffset += 8
            let m_entityposinfo_PARAM_timestamp = data.getBigUint64(startoffset, true)
            startoffset += 8
            let m_entityposinfo_PARAM_sim_timestamp = data.getBigUint64(startoffset, true)
            startoffset += 8
            let m_entityposinfo_PARAM_sensor_property = data.getUint16(startoffset, true)
            startoffset += 2
            let m_entityposinfo_PARAM_pos_hexidx = data.getBigUint64(startoffset, true)
            startoffset += 8
            let m_entityposinfo_PARAM_longitude = data.getUint32(startoffset, true)
            startoffset += 4
            let m_entityposinfo_PARAM_latitude = data.getUint32(startoffset, true)
            startoffset += 4
            let m_entityposinfo_PARAM_amsl = data.getUint32(startoffset, true)
            startoffset += 4
            let m_entityposinfo_PARAM_ref = data.getUint32(startoffset, true)
            startoffset += 4
            let m_entityposinfo_PARAM_roll = data.getFloat32(startoffset, true)
            startoffset += 4
            let m_entityposinfo_PARAM_pitch = data.getFloat32(startoffset, true)
            startoffset += 4
            let m_entityposinfo_PARAM_yaw = data.getFloat32(startoffset, true)
            startoffset += 4
            let m_entityposinfo_PARAM_speed = data.getFloat32(startoffset, true)
            startoffset += 4
            let m_entityposinfo_PARAM_reserved1 = data.getInt32(startoffset, true)
            startoffset += 4
            let m_entityposinfo_PARAM_reserved2 = data.getInt32(startoffset, true)
            startoffset += 4
            let m_entityposinfo_PARAM_reserved3 = data.getInt32(startoffset, true)
            startoffset += 4
            let m_entityposinfo_PARAM_reserved4 = data.getInt32(startoffset, true)
            startoffset += 4
            let m_entityposinfo_PARAM_reserved5 = data.getInt32(startoffset, true)
            startoffset += 4
            let m_entityposinfo_PARAM_reserved6 = data.getInt32(startoffset, true)
            startoffset += 4
                ////////////////////////////
            let m_sensorproprety_PARAM_sensor_pack_index = data.getBigUint64(startoffset, true)
            startoffset += 8
            let m_sensorproprety_PARAM_timestamp = data.getBigUint64(startoffset, true)
            startoffset += 8
            let m_sensorproprety_PARAM_sim_timestamp = data.getBigUint64(startoffset, true)
            startoffset += 8
            let m_sensorproprety_PARAM_source_sensingmediaid = data.getBigUint64(startoffset, true)
            startoffset += 8
            let m_sensorproprety_PARAM_elecmag_wave_properties = data.getUint8(startoffset, true)
            startoffset += 1
            let m_sensorproprety_PARAM_sound_wave_properties = data.getUint8(startoffset, true)
            startoffset += 1
            let m_sensorproprety_PARAM_wave_freq_mean_sgnfcnt = data.getUint32(startoffset, true)
            startoffset += 4
            let m_sensorproprety_PARAM_wave_freq_std_dvtn_sgnfcnt = data.getUint32(startoffset, true)
            startoffset += 4
            let m_sensorproprety_PARAM_wave_freq_distbtn = data.getUint8(startoffset, true)
            startoffset += 1
            let m_sensorproprety_PARAM_wave_frequency_scale = data.getUint8(startoffset, true)
            startoffset += 1
            let m_sensorproprety_PARAM_wave_usage = data.getUint8(startoffset, true)
            startoffset += 1
            let m_sensorproprety_PARAM_wave_snd_rcv = data.getUint8(startoffset, true)
            startoffset += 1
            let m_sensorproprety_PARAM_wave_silent_time_gap = data.getUint32(startoffset, true)
            startoffset += 4
            let m_sensorproprety_PARAM_wave_field_media_id = data.getUint16(startoffset, true)
            startoffset += 2
            let m_sensorproprety_PARAM_wave_modsig_id = data.getBigUint64(startoffset, true)
            startoffset += 8
            let m_sensorproprety_PARAM_wave_power_in_watts = data.getBigUint64(startoffset, true)
            startoffset += 8
            let m_sensorproprety_ARAM_wave_propagation_model = data.getUint16(startoffset, true)
            startoffset += 2
                //////////
            let m_entityisSensorProprety = data.getUint8(startoffset, true)
            startoffset += 1
                ////////////
            let m_entityproprety_PARAM_sensor_pack_index = data.getBigUint64(startoffset, true)
            startoffset += 8
            let m_entityproprety_PARAM_timestamp = data.getBigUint64(startoffset, true)
            startoffset += 8
            let m_entityproprety_PARAM_sim_timestamp = data.getBigUint64(startoffset, true)
            startoffset += 8
            let m_entityproprety_PARAM_source_sensingmediaid = data.getBigUint64(startoffset, true)
            startoffset += 8
            let m_entityproprety_PARAM_elecmag_wave_properties = data.getUint8(startoffset, true)
            startoffset += 1
            let m_entityproprety_PARAM_sound_wave_properties = data.getUint8(startoffset, true)
            startoffset += 1
            let m_entityproprety_PARAM_wave_freq_mean_sgnfcnt = data.getUint32(startoffset, true)
            startoffset += 4
            let m_entityproprety_PARAM_wave_freq_std_dvtn_sgnfcnt = data.getUint32(startoffset, true)
            startoffset += 4
            let m_entityproprety_PARAM_wave_freq_distbtn = data.getUint8(startoffset, true)
            startoffset += 1
            let m_entityproprety_PARAM_wave_frequency_scale = data.getUint8(startoffset, true)
            startoffset += 1
            let m_entityproprety_PARAM_wave_usage = data.getUint8(startoffset, true)
            startoffset += 1
            let m_entityproprety_PARAM_wave_snd_rcv = data.getUint8(startoffset, true)
            startoffset += 1
            let m_entityproprety_PARAM_wave_silent_time_gap = data.getUint32(startoffset, true)
            startoffset += 4
            let m_entityproprety_PARAM_wave_field_media_id = data.getUint16(startoffset, true)
            startoffset += 2
            let m_entityproprety_PARAM_wave_modsig_id = data.getBigUint64(startoffset, true)
            startoffset += 8
            let m_entityproprety_PARAM_wave_power_in_watts = data.getBigUint64(startoffset, true)
            startoffset += 8
            let m_entityproprety_ARAM_wave_propagation_model = data.getUint16(startoffset, true)
            startoffset += 2
                ////////////////

            eventlistarray.push({
                eventType: eventType,
                m_sensorid: m_sensorid,
                m_entityid: m_entityid,
                m_sensortype: m_sensortype,
                m_sensorposinfo: {
                    m_sensorposinfo_PARAM_pos_pack_index,
                    m_sensorposinfo_PARAM_timestamp,
                    m_sensorposinfo_PARAM_sim_timestamp,
                    m_sensorposinfo_PARAM_sensor_property,
                    m_sensorposinfo_PARAM_pos_hexidx,
                    m_sensorposinfo_PARAM_longitude: m_sensorposinfo_PARAM_longitude / 10000000,
                    m_sensorposinfo_PARAM_latitude: m_sensorposinfo_PARAM_latitude / 10000000,
                    m_sensorposinfo_PARAM_amsl: m_sensorposinfo_PARAM_amsl / 1000,
                    m_sensorposinfo_PARAM_ref,
                    m_sensorposinfo_PARAM_roll,
                    m_sensorposinfo_PARAM_pitch,
                    m_sensorposinfo_PARAM_yaw,
                    m_sensorposinfo_PARAM_speed: m_sensorposinfo_PARAM_speed / 1000,
                    m_sensorposinfo_PARAM_reserved1,
                    m_sensorposinfo_PARAM_reserved2,
                    m_sensorposinfo_PARAM_reserved3,
                    m_sensorposinfo_PARAM_reserved4,
                    m_sensorposinfo_PARAM_reserved5,
                    m_sensorposinfo_PARAM_reserved6
                },
                m_entityposinfo: {
                    m_entityposinfo_PARAM_pos_pack_index,
                    m_entityposinfo_PARAM_timestamp,
                    m_entityposinfo_PARAM_sim_timestamp,
                    m_entityposinfo_PARAM_sensor_property,
                    m_entityposinfo_PARAM_pos_hexidx,
                    m_entityposinfo_PARAM_longitude: m_entityposinfo_PARAM_longitude / 10000000,
                    m_entityposinfo_PARAM_latitude: m_entityposinfo_PARAM_latitude / 10000000,
                    m_entityposinfo_PARAM_amsl: m_entityposinfo_PARAM_amsl / 1000,
                    m_entityposinfo_PARAM_ref,
                    m_entityposinfo_PARAM_roll,
                    m_entityposinfo_PARAM_pitch,
                    m_entityposinfo_PARAM_yaw,
                    m_entityposinfo_PARAM_speed: m_entityposinfo_PARAM_speed / 1000,
                    m_entityposinfo_PARAM_reserved1,
                    m_entityposinfo_PARAM_reserved2,
                    m_entityposinfo_PARAM_reserved3,
                    m_entityposinfo_PARAM_reserved4,
                    m_entityposinfo_PARAM_reserved5,
                    m_entityposinfo_PARAM_reserved6
                },
                m_sensorproprety: {
                    m_sensorproprety_PARAM_sensor_pack_index,
                    m_sensorproprety_PARAM_timestamp,
                    m_sensorproprety_PARAM_sim_timestamp,
                    m_sensorproprety_PARAM_source_sensingmediaid,
                    m_sensorproprety_PARAM_elecmag_wave_properties,
                    m_sensorproprety_PARAM_sound_wave_properties,
                    m_sensorproprety_PARAM_wave_freq_mean_sgnfcnt,
                    m_sensorproprety_PARAM_wave_freq_std_dvtn_sgnfcnt,
                    m_sensorproprety_PARAM_wave_freq_distbtn,
                    m_sensorproprety_PARAM_wave_frequency_scale,
                    m_sensorproprety_PARAM_wave_usage,
                    m_sensorproprety_PARAM_wave_snd_rcv,
                    m_sensorproprety_PARAM_wave_silent_time_gap,
                    m_sensorproprety_PARAM_wave_field_media_id,
                    m_sensorproprety_PARAM_wave_modsig_id,
                    m_sensorproprety_PARAM_wave_power_in_watts,
                    m_sensorproprety_ARAM_wave_propagation_model
                },
                m_entityisSensorProprety: m_entityisSensorProprety,
                m_entityproprety: {
                    m_entityproprety_PARAM_sensor_pack_index,
                    m_entityproprety_PARAM_timestamp,
                    m_entityproprety_PARAM_sim_timestamp,
                    m_entityproprety_PARAM_source_sensingmediaid,
                    m_entityproprety_PARAM_elecmag_wave_properties,
                    m_entityproprety_PARAM_sound_wave_properties,
                    m_entityproprety_PARAM_wave_freq_mean_sgnfcnt,
                    m_entityproprety_PARAM_wave_freq_std_dvtn_sgnfcnt,
                    m_entityproprety_PARAM_wave_freq_distbtn,
                    m_entityproprety_PARAM_wave_frequency_scale,
                    m_entityproprety_PARAM_wave_usage,
                    m_entityproprety_PARAM_wave_snd_rcv,
                    m_entityproprety_PARAM_wave_silent_time_gap,
                    m_entityproprety_PARAM_wave_field_media_id,
                    m_entityproprety_PARAM_wave_modsig_id,
                    m_entityproprety_PARAM_wave_power_in_watts,
                    m_entityproprety_ARAM_wave_propagation_model
                }
            })
        }
    }
    return eventlistarray
}

//0x10
export function dealArrayEventData(data) {
    var datelen = data.getUint32(8 + 4, true)
    let startoffset = 8 + 4 + 4
    let num = datelen / 369
    let eventdataArray = []

    if (num == 0) {
        return;
    } else {
        for (let index = 0; index < num; index++) {
            let eventType0 = data.getUint32(startoffset, true)
            startoffset += 4

            //经度
            let eventType = data.getUint32(startoffset, true)
            startoffset += 4
            let m_sensorid = data.getBigUint64(startoffset, true)
            startoffset += 8
            let m_entityid = data.getBigUint64(startoffset, true)
            startoffset += 8
            let m_sensingmediaid = data.getBigUint64(startoffset, true)
            startoffset += 8
            let m_sensortype = data.getInt32(startoffset, true)
            startoffset += 4
                ///////////////
            let m_sensorposinfo_PARAM_pos_pack_index = data.getBigUint64(startoffset, true)
            startoffset += 8
            let m_sensorposinfo_PARAM_timestamp = data.getBigUint64(startoffset, true)
            startoffset += 8
            let m_sensorposinfo_PARAM_sim_timestamp = data.getBigUint64(startoffset, true)
            startoffset += 8
            let m_sensorposinfo_PARAM_sensor_property = data.getUint16(startoffset, true)
            startoffset += 2
            let m_sensorposinfo_PARAM_pos_hexidx = data.getBigUint64(startoffset, true)
            startoffset += 8
            let m_sensorposinfo_PARAM_longitude = data.getUint32(startoffset, true)
            startoffset += 4
            let m_sensorposinfo_PARAM_latitude = data.getUint32(startoffset, true)
            startoffset += 4
            let m_sensorposinfo_PARAM_amsl = data.getUint32(startoffset, true)
            startoffset += 4
            let m_sensorposinfo_PARAM_ref = data.getUint32(startoffset, true)
            startoffset += 4
            let m_sensorposinfo_PARAM_roll = data.getFloat32(startoffset, true)
            startoffset += 4
            let m_sensorposinfo_PARAM_pitch = data.getFloat32(startoffset, true)
            startoffset += 4
            let m_sensorposinfo_PARAM_yaw = data.getFloat32(startoffset, true)
            startoffset += 4
            let m_sensorposinfo_PARAM_speed = data.getFloat32(startoffset, true)
            startoffset += 4
            let m_sensorposinfo_PARAM_reserved1 = data.getInt32(startoffset, true)
            startoffset += 4
            let m_sensorposinfo_PARAM_reserved2 = data.getInt32(startoffset, true)
            startoffset += 4
            let m_sensorposinfo_PARAM_reserved3 = data.getInt32(startoffset, true)
            startoffset += 4
            let m_sensorposinfo_PARAM_reserved4 = data.getInt32(startoffset, true)
            startoffset += 4
            let m_sensorposinfo_PARAM_reserved5 = data.getInt32(startoffset, true)
            startoffset += 4
            let m_sensorposinfo_PARAM_reserved6 = data.getInt32(startoffset, true)
            startoffset += 4
                ///////////////
            let m_entityposinfo_PARAM_pos_pack_index = data.getBigUint64(startoffset, true)
            startoffset += 8
            let m_entityposinfo_PARAM_timestamp = data.getBigUint64(startoffset, true)
            startoffset += 8
            let m_entityposinfo_PARAM_sim_timestamp = data.getBigUint64(startoffset, true)
            startoffset += 8
            let m_entityposinfo_PARAM_sensor_property = data.getUint16(startoffset, true)
            startoffset += 2
            let m_entityposinfo_PARAM_pos_hexidx = data.getBigUint64(startoffset, true)
            startoffset += 8
            let m_entityposinfo_PARAM_longitude = data.getUint32(startoffset, true)
            startoffset += 4
            let m_entityposinfo_PARAM_latitude = data.getUint32(startoffset, true)
            startoffset += 4
            let m_entityposinfo_PARAM_amsl = data.getUint32(startoffset, true)
            startoffset += 4
            let m_entityposinfo_PARAM_ref = data.getUint32(startoffset, true)
            startoffset += 4
            let m_entityposinfo_PARAM_roll = data.getFloat32(startoffset, true)
            startoffset += 4
            let m_entityposinfo_PARAM_pitch = data.getFloat32(startoffset, true)
            startoffset += 4
            let m_entityposinfo_PARAM_yaw = data.getFloat32(startoffset, true)
            startoffset += 4
            let m_entityposinfo_PARAM_speed = data.getFloat32(startoffset, true)
            startoffset += 4
            let m_entityposinfo_PARAM_reserved1 = data.getInt32(startoffset, true)
            startoffset += 4
            let m_entityposinfo_PARAM_reserved2 = data.getInt32(startoffset, true)
            startoffset += 4
            let m_entityposinfo_PARAM_reserved3 = data.getInt32(startoffset, true)
            startoffset += 4
            let m_entityposinfo_PARAM_reserved4 = data.getInt32(startoffset, true)
            startoffset += 4
            let m_entityposinfo_PARAM_reserved5 = data.getInt32(startoffset, true)
            startoffset += 4
            let m_entityposinfo_PARAM_reserved6 = data.getInt32(startoffset, true)
            startoffset += 4
                ////////////////////////////
            let m_sensorproprety_PARAM_sensor_pack_index = data.getBigUint64(startoffset, true)
            startoffset += 8
            let m_sensorproprety_PARAM_timestamp = data.getBigUint64(startoffset, true)
            startoffset += 8
            let m_sensorproprety_PARAM_sim_timestamp = data.getBigUint64(startoffset, true)
            startoffset += 8
            let m_sensorproprety_PARAM_source_sensingmediaid = data.getBigUint64(startoffset, true)
            startoffset += 8
            let m_sensorproprety_PARAM_elecmag_wave_properties = data.getUint8(startoffset, true)
            startoffset += 1
            let m_sensorproprety_PARAM_sound_wave_properties = data.getUint8(startoffset, true)
            startoffset += 1
            let m_sensorproprety_PARAM_wave_freq_mean_sgnfcnt = data.getUint32(startoffset, true)
            startoffset += 4
            let m_sensorproprety_PARAM_wave_freq_std_dvtn_sgnfcnt = data.getUint32(startoffset, true)
            startoffset += 4
            let m_sensorproprety_PARAM_wave_freq_distbtn = data.getUint8(startoffset, true)
            startoffset += 1
            let m_sensorproprety_PARAM_wave_frequency_scale = data.getUint8(startoffset, true)
            startoffset += 1
            let m_sensorproprety_PARAM_wave_usage = data.getUint8(startoffset, true)
            startoffset += 1
            let m_sensorproprety_PARAM_wave_snd_rcv = data.getUint8(startoffset, true)
            startoffset += 1
            let m_sensorproprety_PARAM_wave_silent_time_gap = data.getUint32(startoffset, true)
            startoffset += 4
            let m_sensorproprety_PARAM_wave_field_media_id = data.getUint16(startoffset, true)
            startoffset += 2
            let m_sensorproprety_PARAM_wave_modsig_id = data.getBigUint64(startoffset, true)
            startoffset += 8
            let m_sensorproprety_PARAM_wave_power_in_watts = data.getBigUint64(startoffset, true)
            startoffset += 8
            let m_sensorproprety_ARAM_wave_propagation_model = data.getUint16(startoffset, true)
            startoffset += 2
                //////////
            let m_entityisSensorProprety = data.getUint8(startoffset, true)
            startoffset += 1
                ////////////
            let m_entityproprety_PARAM_sensor_pack_index = data.getBigUint64(startoffset, true)
            startoffset += 8
            let m_entityproprety_PARAM_timestamp = data.getBigUint64(startoffset, true)
            startoffset += 8
            let m_entityproprety_PARAM_sim_timestamp = data.getBigUint64(startoffset, true)
            startoffset += 8
            let m_entityproprety_PARAM_source_sensingmediaid = data.getBigUint64(startoffset, true)
            startoffset += 8
            let m_entityproprety_PARAM_elecmag_wave_properties = data.getUint8(startoffset, true)
            startoffset += 1
            let m_entityproprety_PARAM_sound_wave_properties = data.getUint8(startoffset, true)
            startoffset += 1
            let m_entityproprety_PARAM_wave_freq_mean_sgnfcnt = data.getUint32(startoffset, true)
            startoffset += 4
            let m_entityproprety_PARAM_wave_freq_std_dvtn_sgnfcnt = data.getUint32(startoffset, true)
            startoffset += 4
            let m_entityproprety_PARAM_wave_freq_distbtn = data.getUint8(startoffset, true)
            startoffset += 1
            let m_entityproprety_PARAM_wave_frequency_scale = data.getUint8(startoffset, true)
            startoffset += 1
            let m_entityproprety_PARAM_wave_usage = data.getUint8(startoffset, true)
            startoffset += 1
            let m_entityproprety_PARAM_wave_snd_rcv = data.getUint8(startoffset, true)
            startoffset += 1
            let m_entityproprety_PARAM_wave_silent_time_gap = data.getUint32(startoffset, true)
            startoffset += 4
            let m_entityproprety_PARAM_wave_field_media_id = data.getUint16(startoffset, true)
            startoffset += 2
            let m_entityproprety_PARAM_wave_modsig_id = data.getBigUint64(startoffset, true)
            startoffset += 8
            let m_entityproprety_PARAM_wave_power_in_watts = data.getBigUint64(startoffset, true)
            startoffset += 8
            let m_entityproprety_ARAM_wave_propagation_model = data.getUint16(startoffset, true)
            startoffset += 2
                // let m_distance = data.getBigUint64(startoffset,true)
                // startoffset+=8
                // let m_timestamp = data.getBigUint64(startoffset,true)
                // startoffset+=8

            eventdataArray.push({
                eventType0: eventType0,
                eventType: eventType,
                m_sensorid: m_sensorid,
                m_entityid: m_entityid,
                m_sensingmediaid: m_sensingmediaid,
                m_sensortype: m_sensortype,
                m_sensorposinfo: {
                    m_sensorposinfo_PARAM_pos_pack_index,
                    m_sensorposinfo_PARAM_timestamp,
                    m_sensorposinfo_PARAM_sim_timestamp,
                    m_sensorposinfo_PARAM_sensor_property,
                    m_sensorposinfo_PARAM_pos_hexidx,
                    m_sensorposinfo_PARAM_longitude: m_sensorposinfo_PARAM_longitude / 10000000,
                    m_sensorposinfo_PARAM_latitude: m_sensorposinfo_PARAM_latitude / 10000000,
                    m_sensorposinfo_PARAM_amsl: m_sensorposinfo_PARAM_amsl / 1000,
                    m_sensorposinfo_PARAM_ref,
                    m_sensorposinfo_PARAM_roll,
                    m_sensorposinfo_PARAM_pitch,
                    m_sensorposinfo_PARAM_yaw,
                    m_sensorposinfo_PARAM_speed: m_sensorposinfo_PARAM_speed / 1000,
                    m_sensorposinfo_PARAM_reserved1,
                    m_sensorposinfo_PARAM_reserved2,
                    m_sensorposinfo_PARAM_reserved3,
                    m_sensorposinfo_PARAM_reserved4,
                    m_sensorposinfo_PARAM_reserved5,
                    m_sensorposinfo_PARAM_reserved6
                },
                m_entityposinfo: {
                    m_entityposinfo_PARAM_pos_pack_index,
                    m_entityposinfo_PARAM_timestamp,
                    m_entityposinfo_PARAM_sim_timestamp,
                    m_entityposinfo_PARAM_sensor_property,
                    m_entityposinfo_PARAM_pos_hexidx,
                    m_entityposinfo_PARAM_longitude: m_entityposinfo_PARAM_longitude / 10000000,
                    m_entityposinfo_PARAM_latitude: m_entityposinfo_PARAM_latitude / 10000000,
                    m_entityposinfo_PARAM_amsl: m_entityposinfo_PARAM_amsl / 1000,
                    m_entityposinfo_PARAM_ref,
                    m_entityposinfo_PARAM_roll,
                    m_entityposinfo_PARAM_pitch,
                    m_entityposinfo_PARAM_yaw,
                    m_entityposinfo_PARAM_speed: m_entityposinfo_PARAM_speed / 1000,
                    m_entityposinfo_PARAM_reserved1,
                    m_entityposinfo_PARAM_reserved2,
                    m_entityposinfo_PARAM_reserved3,
                    m_entityposinfo_PARAM_reserved4,
                    m_entityposinfo_PARAM_reserved5,
                    m_entityposinfo_PARAM_reserved6,
                },
                m_sensorproprety: {
                    m_sensorproprety_PARAM_sensor_pack_index,
                    m_sensorproprety_PARAM_timestamp,
                    m_sensorproprety_PARAM_sim_timestamp,
                    m_sensorproprety_PARAM_source_sensingmediaid,
                    m_sensorproprety_PARAM_elecmag_wave_properties,
                    m_sensorproprety_PARAM_sound_wave_properties,
                    m_sensorproprety_PARAM_wave_freq_mean_sgnfcnt,
                    m_sensorproprety_PARAM_wave_freq_std_dvtn_sgnfcnt,
                    m_sensorproprety_PARAM_wave_freq_distbtn,
                    m_sensorproprety_PARAM_wave_frequency_scale,
                    m_sensorproprety_PARAM_wave_usage,
                    m_sensorproprety_PARAM_wave_snd_rcv,
                    m_sensorproprety_PARAM_wave_silent_time_gap,
                    m_sensorproprety_PARAM_wave_field_media_id,
                    m_sensorproprety_PARAM_wave_modsig_id,
                    m_sensorproprety_PARAM_wave_power_in_watts,
                    m_sensorproprety_ARAM_wave_propagation_model
                },
                m_entityisSensorProprety: m_entityisSensorProprety,
                m_entityproprety: {
                    m_entityproprety_PARAM_sensor_pack_index,
                    m_entityproprety_PARAM_timestamp,
                    m_entityproprety_PARAM_sim_timestamp,
                    m_entityproprety_PARAM_source_sensingmediaid,
                    m_entityproprety_PARAM_elecmag_wave_properties,
                    m_entityproprety_PARAM_sound_wave_properties,
                    m_entityproprety_PARAM_wave_freq_mean_sgnfcnt,
                    m_entityproprety_PARAM_wave_freq_std_dvtn_sgnfcnt,
                    m_entityproprety_PARAM_wave_freq_distbtn,
                    m_entityproprety_PARAM_wave_frequency_scale,
                    m_entityproprety_PARAM_wave_usage,
                    m_entityproprety_PARAM_wave_snd_rcv,
                    m_entityproprety_PARAM_wave_silent_time_gap,
                    m_entityproprety_PARAM_wave_field_media_id,
                    m_entityproprety_PARAM_wave_modsig_id,
                    m_entityproprety_PARAM_wave_power_in_watts,
                    m_entityproprety_ARAM_wave_propagation_model
                }
            })
        }
    }
    return eventdataArray
}




// // 获取到报文使用proto解析出Agent关系，在后续绘制出连接线
// export function getDataToProtoDrawLine(data) {
//     var datelen = data.getUint32(8 + 4, true)
//     let startoffset = 8 + 4 + 4
//     let num = datelen / (110)
//     let posdataArray = []
//     if (num == 0) {
//         return [];
//     } else {
//         for (let index = 0; index < num; index++) {
//             let uildsrc = data.getBigUint64(startoffset, true)
//             let binaryData = new DataView(data.buffer, startoffset, 110);
//             posdataArray.push({
//                 uildsrc,
//                 binaryData
//             })
//             startoffset += 110; // 增加偏移量到下一个数据块的起始位置
//         }
//     }
//     return posdataArray
// }


// 获取id及报文数据,解析感知域的信息
export function dealSensorData(data) {
    let polygonArray = {
        uildsrc: '',
        binaryData: null,
    }
    let startoffset = 8 + 4 + 4 + 8 + 8 + 4 + 8 + 8 + 8
        // data.getUint64
    let PARAM_source_sensingmediaid = data.getBigUint64(startoffset, true)
        // let binaryData = new DataView(data.buffer, startoffset, 110);
    polygonArray.PARAM_source_sensingmediaid = PARAM_source_sensingmediaid
    polygonArray.binaryData = data

    return polygonArray
}

// 获取id及报文数据,解析Agent的位置信息
export function dealIdMapData(data) {
    var datelen = data.getUint32(8 + 4, true)
    let startoffset = 8 + 4 + 4
    let num = datelen / (110)
    let posdataArray = []
    if (num == 0) {
        return [];
    } else {
        for (let index = 0; index < num; index++) {
            let uildsrc = data.getBigUint64(startoffset, true)
            let binaryData = new DataView(data.buffer, startoffset, 110);
            posdataArray.push({
                uildsrc,
                binaryData
            })
            startoffset += 110; // 增加偏移量到下一个数据块的起始位置
        }
    }
    return posdataArray
}

export function dealPosData(data) {
    return new Promise((resolve, reject) => {
        let startoffset = 0
        let uildsrc = data.getBigUint64(startoffset, true)
        startoffset += 8
        let uilddst = data.getBigUint64(startoffset, true)
        startoffset += 8
        let eDdisplayMode = data.getUint32(startoffset, true)
        startoffset += 4
        let PARAM_pos_pack_index = data.getBigUint64(startoffset, true)
        startoffset += 8
        let PARAM_timestamp = data.getBigUint64(startoffset, true)
        startoffset += 8
        let PARAM_sim_timestamp = data.getBigUint64(startoffset, true)
        startoffset += 8
        let PARAM_sensor_property = data.getUint16(startoffset, true)
        startoffset += 2
            // 提取 PARAM_sensor_property 中的特定位
        let sensorPropertyBits = (PARAM_sensor_property >> 12) & 7;
        let PARAM_pos_hexidx = data.getBigUint64(startoffset, true)
        startoffset += 8
        let PARAM_longitude = data.getInt32(startoffset, true)
        startoffset += 4
        let PARAM_latitude = data.getInt32(startoffset, true)
        startoffset += 4
        let PARAM_amsl = data.getInt32(startoffset, true)
        startoffset += 4
        let PARAM_ref = data.getInt32(startoffset, true)
        startoffset += 4
        let PARAM_roll = data.getFloat32(startoffset, true)
        startoffset += 4
        let PARAM_pitch = data.getFloat32(startoffset, true)
        startoffset += 4
        let PARAM_yaw = data.getFloat32(startoffset, true)
        startoffset += 4
        let PARAM_speed = data.getInt32(startoffset, true)
        startoffset += 4
        let PARAM_reserved1 = data.getInt32(startoffset, true)
        startoffset += 4
        let PARAM_reserved2 = data.getInt32(startoffset, true)
        startoffset += 4
        let PARAM_flight = data.getBigUint64(startoffset, true)
        let PARAM_reserved3 = data.getInt32(startoffset, true)
        startoffset += 4
        let PARAM_reserved4 = data.getInt32(startoffset, true)
        startoffset += 4
        let PARAM_reserved5 = data.getInt32(startoffset, true)
        startoffset += 4
        let PARAM_reserved6 = data.getInt32(startoffset, true)
        startoffset += 4

        let processedData = {
            uildsrc,
            uilddst,
            eDdisplayMode,
            PARAM_pos_pack_index,
            PARAM_timestamp,
            PARAM_sim_timestamp,
            PARAM_sensor_property,
            sensorPropertyBits,
            PARAM_pos_hexidx,
            PARAM_longitude: PARAM_longitude / 10000000,
            PARAM_latitude: PARAM_latitude / 10000000,
            PARAM_amsl: PARAM_amsl / 1000,
            PARAM_ref,
            PARAM_roll,
            PARAM_pitch,
            PARAM_yaw,
            PARAM_speed,
            PARAM_reserved1,
            PARAM_reserved2,
            PARAM_flight,
            PARAM_reserved3,
            PARAM_reserved4,
            PARAM_reserved5,
            PARAM_reserved6
        };

        resolve(processedData); // 将处理后的数据传递给 resolve
    });
}