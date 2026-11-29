<template>
    <div class="flight-container">
        <div style="height: calc(100vh - 200px); width:100%">
            <!-- <div class="upload-container" style="text-align: right;">
                <a-button @click="open = true"><plus-outlined />上传</a-button>
            </div> -->
            <!-- style="max-width: 100%;max-height: 100%;"  -->
            <a-table :loading="loading" :dataSource="flights" :columns="columns" :scroll="{ x: 2000}" :pagination="false"/>
        </div>
        
        <!-- <a-pagination
            v-model:current="current"
            v-model:page-size="pageSizeRef"
            :page-size-options="pageSizeOptions"
            :total="total"
            show-size-changer
            @change="onShowSizeChange"
            style="margin-top:20px;text-align: right;"
        > -->
            <!-- <template #buildOptionText="props">
            <span v-if="props.value !== '50'">{{ props.value }}条/页</span>
            <span v-else>全部</span>
            </template>
        </a-pagination> -->

        <!-- <a-modal v-model:open="open"  @ok="handleUpload">
            <template #title>
                <p>导入数据</p>
            </template>
            <template #footer>
                <a-button key="back" @click="open = false">取消</a-button>
                <a-button key="submit" type="primary" :loading="submitLoading" @click="handleUpload">确定</a-button>
            </template>
            <a-upload-dragger
                :multiple="false"
                :beforeUpload="beforeUpload"
            >
                <p class="ant-upload-drag-icon">
                <InboxOutlined/>
                </p>
                <p class="ant-upload-text">单击或拖动EXCEL文件到此区域进行上传</p>
                <a style="font-size: 14px;text-align: right;" @click="downloadTemplate">下载模板</a>
            </a-upload-dragger>
        </a-modal> -->

    </div>
</template>

<script setup>
import { ref,onMounted,defineProps ,watch} from "vue" 
import { message } from 'ant-design-vue';
import {PlusOutlined,InboxOutlined} from '@ant-design/icons-vue'
import axiosInstance from '../../utils/http'; 
import * as XLSX  from 'xlsx';
import {getFlightList,saveFlight,getAllFlight} from '../../utils/flight'
import {getSelectedSysOfSys,getFlightByParentId,FlightQuery } from '../../utils/cesium.js'

import axios from 'axios'
const emit = defineEmits(['flightsData']);
const submitLoading = ref(false)
const baseURL = axiosInstance.defaults.baseURL;
const loading = ref(true)
const open = ref(false)
const fileList = ref([]);
const flights = ref([])
const props = defineProps({
    flightArray: {
        type: Array
    },
    flights: {
        type: String
    }

})

watch(()=>props.flights,(newValue)=>{
    if(newValue.length > 0) {
        loadFlights(newValue)
    }
})
// const flightId = ref(props.flightArray)

// watch( ()=> props.flightArray,(newValue) =>{
//     console.log(newValue,'flightLIstflightId')
    
//     if(newValue){
//         // axios.post('/proxy_StartGaeactor/FlightQuery'
//         FlightQuery({
//             "flightsId": newValue
//         }).then(res=>{
//             updateList(res.data.flightInfos)
//         })
//     }
// })

// const updateList = (data) =>{
//     data.map(item =>{
//         selectFilght(item)
//     })
// }
// const selectFilght = (data) =>{
//     if(flights.value.length > 0){
//         flights.value.forEach(item =>{
//             if(item.flightId == data.flightid){
//                 // item.depArrFlag = data.depArrFlag
//                 item.runway = data.target_runway
//                 item.seat = data.target_parkingpoint
//             }
//         })
//     }

const columns=[
    {
        title: '计划日期',
        dataIndex: 'date',
        key: 'date',
        align: "center",

    },
    {
        title: '航班号',
        dataIndex: 'flightNumber',
        key: 'flightNumber',
        align: "center",
    },
    {
        title: '起降标识',
        dataIndex: 'depArrFlag',
        key: 'depArrFlag',
        align: "center",
    },
    // {
    //     title: '航点出发类型',
    //     dataIndex: 'flight_dep_arr_type',
    //     key: 'flight_dep_arr_type',
    //     align: "center"
    // },
    {
        title: '机号',
        dataIndex: 'planeNum',
        key: 'planeNum',
        align: "center"
    },
    {
        title: '机型',
        dataIndex: 'planeType',
        key: 'planeType',
        align: "center"
    },
    {
        title: '航班分类',
        dataIndex: 'flightClass',
        key: 'flightClass',
        align: "center"
    },
    {
        title: '航段',
        dataIndex: 'flightLeg',
        key: 'flightLeg',
        align: "center"
    },
    {
        title: '始发地',
        dataIndex: 'flightStartPlace',
        key: 'flightStartPlace',
        align: "center"
    },
    {
        title: '到达地',
        dataIndex: 'flightEndPlace',
        key: 'flightEndPlace',
        align: "center"
    },
    // {
    //     title: '提前时间',
    //     dataIndex: 'aheadtimelen',
    //     key: 'aheadtimelen',
    //     align: "center"
    // },
    {
        title: '计划起飞时间',
        dataIndex: 'planDateTimeTakeOff',
        key: 'planDateTimeTakeOff',
        align: "center"
    },
    // {
    //     title: '预计起飞时间',
    //     dataIndex: 'expectedDateTimeTakeOff',
    //     key: 'expectedDateTimeTakeOff',
    //     align: "center"
    // },
    {
        title: '实际起飞时间',
        dataIndex: 'realityDateTimeTakeOff',
        key: 'realityDateTimeTakeOff',
        align: "center"
    },
    {
        title: '计划落地时间',
        dataIndex: 'planDateTimeLanding',
        key: 'planDateTimeLanding',
        align: "center"
    },
    {
        title: '预计落地时间',
        dataIndex: 'expectedDateTimeLanding',
        key: 'expectedDateTimeLanding',
        align: "center"
    },
    {
        title: '实际落地时间',
        dataIndex: 'realityDateTimeLanding',
        key: 'realityDateTimeLanding',
        align: "center"
    },
    // {
    //     title: '落后时间',
    //     dataIndex: 'behindtimelen',
    //     key: 'behindtimelen',
    //     align: "center"
    // },
    // {
    //     title: '航班延迟标识',
    //     dataIndex: 'delay',
    //     key: 'delay',
    //     align: "center"
    // },
    {
        title: '机位',
        dataIndex: 'seat',
        key: 'seat',
        align: "center"
    },
    {
        title: '航站楼',
        dataIndex: 'terminal',
        key: 'terminal',
        align: "center"
    },
    {
        title: '跑道',
        dataIndex: 'runway',
        key: 'runway',
        align: "center"
    },
]

const pageSizeOptions = ref(['100', '200', '300', '400', '500']);
const current = ref(1); //当前页
const pageSizeRef = ref(100); // 显示条数
const total = ref();  //加载数据获取 总条数
const onShowSizeChange = (current, pageSize) => {
  pageSizeRef.value = pageSize;
  load(current,pageSize)
};

onMounted(()=>{
    // loadSysOfSysStep()
    // load()
    // load(current.value,pageSizeRef.value)
    if(props.flights >0) {
        loadFlights(props.flights)
    }
})
const loadSysOfSysStep = () =>{
    getSelectedSysOfSys().then(res => {
        if(res.code == 200) {
            if(res.data.content.length > 0) {
                // load(current.value,pageSizeRef.value,res.data.simulationSig)
                load(res.data.simulationSig)
            }else{
                loading.value = false
                flights.value = []
            }
        }
    })
}
const load = async (simulationSig) =>{
    
    // let data = {
    //     flightsId:''
    // }
    // axios.post('/proxy_StartGaeactor/FlightQuery',data).then(res=>{
    //     flights.value = res.data.data
    // })
    // let res = await getFlightList(current,pageSizeRef,simulationSig)
    let res = await getAllFlight(simulationSig)
    if(res.code == 200) {
        loading.value = false
        flights.value = res.data
        // total.value = res.data.totalElements
    }
    

}

//上传
let filghtObject = ref({
    flights: []
})
const beforeUpload = (file) => {

    let params = new FormData();
    params.append("file", file);
    axios.post((baseURL+'/lavic-upload/uploadObject'), params).then(res => {
        if(res.data.code == 200) {
            filghtObject.value.fileUri = res.data.data

            const reader = new FileReader();
            reader.onload = (e) => {
                try {
                const data = new Uint8Array(e.target.result);
                const workbook = XLSX.read(data, {type: 'array'});
                const worksheet = workbook.Sheets[workbook.SheetNames[0]]; // 获取第一个工作表
                const jsonData = XLSX.utils.sheet_to_json(worksheet, { header: 2 }); // 将工作表转换为 JSON 对象
                filghtObject.value.flights = jsonData.map((item) => {
                        return{
                            date: item['计划日期'],
                            flightNumber: item['航班号'],
                            flightDepArrType: item['起降标识'],
                            planeNum: item['机号'],
                            planeType: item['机型'],
                            flightClass: item['航班分类'],
                            flightLeg: item['航段'],
                            flightStartPlace: item['始发地'],
                            flightEndPlace: item['到达地'],
                            planDateTimeTakeOff: item['计划起飞'],
                            expectedDateTimeTakeOff: item['预计起飞'],
                            realityDateTimeTakeOff: item['实际起飞'],
                            planDateTimeLanding: item['计划落地'],
                            expectedDateTimeLanding: item['预计落地'],
                            realityDateTimeLanding: item['实际落地'],
                            delay: item['航班延误标识'],
                            seat: item['机位'],
                            terminal: item['航站楼'],
                            runway: item['跑道']
                        };
                    });

                    
                } catch (error) {
                console.error("Error parsing Excel file:", error);
                }
            };
            reader.readAsArrayBuffer(file);
            //   取消默认上传行为
            return false;
        }
    })

  
};

//下载模板
const downloadTemplate = () =>{

}
const handleUpload = async ()=>{
    submitLoading.value = true
    // 接口请求
    // transformedData.value.map(item=>{
    //     item.PlanDateTimeTakeOff_timestamp = new Date(item.PlanDateTimeTakeOff).getTime()
    //     item.PlanDateTimeLanding_timestamp = new Date(item.PlanDateTimeLanding).getTime ();
    // })
    let res = await saveFlight(filghtObject.value)
    if(res.code == 200) {
        submitLoading.value = false
        load()
        message.success('操作成功')
        open.value = false
    }

}

const loadFlights = async (data) =>{
    
    loading.value = true
    // flights.value = data
    let res = await getFlightByParentId({parentId: data})
    if(res.code == 200) {
        flights.value = res.data
        loading.value = false
    }
}
</script>

<style>
.flight-container{
    width: calc(100vw - 150px);
    height: calc(100vh - 200px);
    overflow-y: auto;
    overflow-x: auto;
}

</style>