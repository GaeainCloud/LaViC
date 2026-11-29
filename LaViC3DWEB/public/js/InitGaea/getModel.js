import { getFlightByParentIdAndFlightId } from '../../../src/utils/cesium.js'
async function getModelHandle(flightId,parentId) {
    let data
    try {
        let res = await getFlightByParentIdAndFlightId({
            flightId: flightId,
            parentId: parentId
        })
    
        if (res.code == 200) {
            const value = res.data.planeType
            switch(value){
                case '388':
                case '748':
                    // 假设这里 '388' 和 '748' 都对应相同的处理逻辑
                    data = 80
                    break;
                case '332':
                case '333':
                case '346':
                case '359':
                case '74Y':
                case '75F':
                case '763':
                case '76W':
                case '772':
                case '773':
                case '77F':
                case '77W':
                case '788':
                case '789':
                    data = 70
                    break;
                default:
                    // 未匹配任何 case 时的处理逻辑
                    data = 60
                    break;
            }
        
            return data
        }
    } catch (error) {
        return []; // 返回空数组表示获取数据失败
    }

   
}

export {getModelHandle};