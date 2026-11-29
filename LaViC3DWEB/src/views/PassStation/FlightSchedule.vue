<template>
    <div v-if="FlightVisual == 0" class="schedult-container" >
        <div style="display: flex;justify-content: right;">
            <a-upload
                v-model:file-list="file"
                name="file"
                :beforeUpload="uploadFlight"
            >
                <a-button :loading="uploadLoading"><upload-outlined></upload-outlined>导入</a-button>
            </a-upload>
        </div>
        <a-table :columns="columns" :data-source="tableData" :loading="loading" :pagination="false" style="margin-top: 10px;">
            <template v-slot:bodyCell="{ column, record,index }">
                <template v-if="column.key === 'operation'">
                    <a-button type="link" @click="detailHandle(record)">详情</a-button>
                    <!-- <a-button type="link" @click="delHandle(record)">删除</a-button> -->
                    <a-popconfirm
                        title="你确定要删除这条数据?"
                        ok-text="确定"
                        cancel-text="取消"
                        @confirm="delHandle(record)"
                        @cancel="cancel"
                    >
                        <a-button type="link" danger>删除</a-button>
                    </a-popconfirm>
                </template>
            </template>
        </a-table>
        <a-pagination style="margin-top: 20px;padding: 10px 0;border-radius: 8px;color: #fff;" v-model:current="pageNum" :show-size-changer="false" @change="changeTable" show-less-items :total="total" />
    </div>
    <div v-if="FlightVisual == 1" style="padding: 10px">
        <a-button type="text" @click="handleBack" style="margin-bottom: 5px;"><LeftOutlined /></a-button>
        <div>
            <a-select ref="select" v-model:value="GanttValue" style="width: 200px">
                <a-select-option value="flight" >航班时刻表</a-select-option>
                <a-select-option value="dhtml">甘特图</a-select-option>
            </a-select>
            <flightList v-if="GanttValue == 'flight'" :flights="flights"></flightList>
            <DhtGantt v-if="GanttValue == 'dhtml'" :flights="flights"></DhtGantt>
        </div>
    </div>
</template>

<script setup>
import { ref,onMounted } from "vue" ;
import { message } from 'ant-design-vue';
import {UploadOutlined,LeftOutlined} from '@ant-design/icons-vue';
import flightList from './flightList.vue'
import DhtGantt from './dhtGantt.vue'
import {getFlightScheduleList,saveFlightSchedule,deleteFlightScheduleById,uploadObject} from '../../utils/cesium.js'
import * as XLSX  from 'xlsx';

const flights = ref(null)
const FlightVisual = ref(0)
const loading = ref(false)
const uploadLoading = ref(false)
const file = ref([])
const fileList = ref({
    flights: []
})
let pageNum = ref(1)
let pageSize = ref(10)
let total = ref(0)
const GanttValue = ref('dhtml')

const columns = [
    {
        title: '计划编号',
        dataIndex: "flightScheduleId",
        key: "flightScheduleId",
        align: "center"
    },
    {
        title: '航班计划名',
        dataIndex: "flightScheduleName",
        key: "flightScheduleName",
        align: "center"
    },
    {
        title: '机场',
        dataIndex: "airportName",
        key: "airportName",
        align: "center"
    },
    {
        title: '操作',
        width: '30%',
        key: "operation",
        fixed: "right",
        align: "center"
    }
]
const tableData = ref([])

onMounted(()=>{
    load()
})

const load = async () =>{
    loading.value = true
    let res = await getFlightScheduleList({
        // flightScheduleName:'',
        pageNum: pageNum.value,
        pageSize: pageSize.value
    })
    if(res.code == 200) {
        tableData.value = res.data.content
        total.value = res.data.totalElements
        loading.value = false
    }
}

const uploadFlight = (files) =>{
    uploadLoading.value = true

    let params = new FormData();
    params.append("file", files);

    uploadObject(params)
    .then(res => {
        if(res.code == 200) {
            // 将上传地址存储到 filghtObject 中的 fileUri 数组中
            fileList.value.urlExcel = res.data;
            // 获取上传文件的文件名
            fileList.value.flightScheduleName = files.name.replace('.xlsx', '');
            const reader = new FileReader();
            reader.onload = async (e) => {
                try {
                const data = new Uint8Array(e.target.result);
                const workbook = XLSX.read(data, {type: 'array'});
                const worksheet = workbook.Sheets[workbook.SheetNames[0]]; // 获取第一个工作表
                const jsonData = XLSX.utils.sheet_to_json(worksheet, { header: 2 }); // 将工作表转换为 JSON 对象
                // let n = 1
                jsonData.map((item) => {
                    fileList.value.flights.push ({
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
                            runway: item['跑道'],
                            flightId: item['编号'],
                            // flightId: n++,
                            depArrFlag: item['起降标识']
                        });
                    });

                    const firstTenFlights = fileList.value.flights.slice(0, 2); // 取前2个对象，注释应更正为“取前2个对象”
                    const firstArr = ref([]);

                    // 使用flatMap简化数组构建
                    firstArr.value = firstTenFlights.flatMap(item => [item.flightEndPlace, item.flightStartPlace]);

                    fileList.value.airportName = findMostFrequent(firstArr.value);

                    await saveFlightSch(fileList.value)

                    uploadLoading.value = false
                } catch (error) {
                console.error("Error parsing Excel file:", error);
                }
            };
            reader.readAsArrayBuffer(files);
        }
    });

    // 取消默认上传行为
    return false;
}

//查询航站
function findMostFrequent (arr) {
    let maxCount = 0;
    let mostFrequentItem = null;

    // 使用reduce构建频率映射，并找出最频繁的元素
    const frequencyMap = arr.reduce((acc, item) => {
        acc[item] = (acc[item] || 0) + 1;
        // 在同一个遍历中更新最频繁的元素
        if (acc[item] > maxCount) {
            maxCount = acc[item];
            mostFrequentItem = item;
        }
        return acc;
    }, {});

    return mostFrequentItem;
}

const saveFlightSch = async (data) =>{
    let res = await saveFlightSchedule(data)
    if(res.code == 200) {
        message.success('上传成功')
        file.value = []
        load()
    }else{
        message.success('请检查数据！')
    }
}

const detailHandle = async (data) =>{
    FlightVisual.value = 1
    //更新数据
    flights.value = data.flightScheduleId
    // let res = await getFlightByParentId({parentId:data.flightScheduleId})
    // if(res.code == 200){
    //     flights.value = res.data
    // }
}

// 分页切换
const changeTable = ((page,size) => {
  pageNum.value = page
  pageSize.value = size
  load()
})

const handleBack = () =>{
    FlightVisual.value = 0
    //加载列表
    load()
}

const delHandle = async (data) =>{
    let res = await deleteFlightScheduleById({flightScheduleId: data.flightScheduleId})
    if(res.code == 200) {
        message.success('删除成功')
        load()
    }
}

</script>

<style>
.schedult-container{
    padding: 10px;
    position: relative
}

</style>