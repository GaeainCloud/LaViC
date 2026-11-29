let resolutionList = [
    {
      name: '0级分辨率',
      value: 4357449416078.392,
      sqrtValue: Math.sqrt(4357449416078.392  / Math.PI)
    },{
      name: '1级分辨率',
      value: 609788441794.134,
      sqrtValue: Math.sqrt(609788441794.134  / Math.PI)
    },{
      name: '2级分辨率',
      value: 86801780398.997,
      sqrtValue: Math.sqrt(86801780398.997  / Math.PI)
    },{
      name: '3级分辨率',
      value: 12393434655.088,
      id:3,
      sqrtValue: Math.sqrt(12393434655.088  / Math.PI)
    },{
      name: '4级分辨率',
      value: 1770347654.491,
      id:4,
      sqrtValue: Math.sqrt(1770347654.491 / Math.PI)
    },{
      name: '5级分辨率',
      value: 252903858.182,
      id:5,
      sqrtValue: Math.sqrt(252903858.182 / Math.PI)
    },{
      name: '6级分辨率',
      value: 36129062.164,
      id:6,
      sqrtValue: Math.sqrt(36129062.164 / Math.PI)
    },
    {
      name: '7级分辨率',
      value: 5161293.360,
      id:7,
      sqrtValue: Math.sqrt(5161293.360 / Math.PI)
    },{
      name: '8级分辨率',
      value: 737327.598,
      id:8,
      sqrtValue: Math.sqrt(737327.598 / Math.PI)
    },{
      name: '9级分辨率',
      value: 105332.513,
      id:9,
      sqrtValue: Math.sqrt(105332.513 / Math.PI)
    },{
      name: '10级分辨率',
      value: 15047.502,
      id:10,
      sqrtValue: Math.sqrt(15047.502 / Math.PI)
    },{
      name: '11级分辨率',
      value: 2149.643,
      id:11,
      sqrtValue: Math.sqrt(2149.643 / Math.PI)
    },{
      name: '12级分辨率',
      value: 307.092,
      id:12,
      sqrtValue: Math.sqrt(307.092 / Math.PI)
    },{
      name: '13级分辨率',
      value: 43.870,
      id:13,
      sqrtValue: Math.sqrt(43.870 / Math.PI)
    },{
      name: '14级分辨率',
      value: 6.267,
      id:14,
      sqrtValue: Math.sqrt(6.267 / Math.PI)
    },{
      name: '15级分辨率',
      value: 0.895,
      id:15,
      sqrtValue: Math.sqrt(0.895 / Math.PI)
    }
  ]

async function getResolutionHandle(value) {
    let data 
    try {
      const resolutionItem = resolutionList[value]
      if (resolutionItem) {
          // 如果找到对应的项，使用其sqrtValue
          data = resolutionItem.sqrtValue.toFixed(0);
      }
      return data
    } catch (error) {
        return 69.20815449764835; // 返回空数组表示获取数据失败
    }
}

export {getResolutionHandle};