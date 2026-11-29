async function airportCodeHandle(value) {
    let data = {
        longitude: 0,
        latitude: 0,
        height: 10000
    }
    switch(value){
        case 'ZGGG':  //广州白云国际机场
            data = {
                longitude: 113.29894876994047,
                latitude: 23.394683003822777,
                height: 10000
            }
            break;
        case 'KLAX': //洛杉矶国际机场
        data = {
            longitude: 113.29894876994047,
            latitude: 23.394683003822777,
            height: 10000
        }
            break;
        case 18089:
            data = {
                longitude: 113.29894876994047,
                latitude: 23.394683003822777,
                height: 10000
            }
            break;
        case 18090:
            data = {
                longitude: 113.29894876994047,
                latitude: 23.394683003822777,
                height: 10000
            }
            break;
        default:
            // 未匹配任何 case 时的处理逻辑
            break;
    }

    return data
}

export {airportCodeHandle};