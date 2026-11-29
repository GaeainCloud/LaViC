<template>
  <div class="userClass">
    <a-row style="margin-bottom: 20px;">
        <!-- <a-col :span='12' align='left'>
            <a-input v-model:value="searchName" style="width: 200px;margin-right: 10px;" placeholder="请输入姓名" />
            <a-button>{{ $t('message.search') }}</a-button>
        </a-col> -->
        <a-col :span='24' align="right">
            <a-button @click="showDia" type="primary">{{ $t('message.add') }}</a-button>
        </a-col>
    </a-row>
    <a-table :columns="columns" @change="changePageSize" :loading="tableLoad" :data-source="dataSource" bordered :pagination="{ pageSize:size ,total:total }">
        <template v-slot:bodyCell="{ column, record }">
            <template v-if="column.key === 'campIcon'">
                <img :src="record.campIcon" style="width: 50px;" alt="" srcset="">
            </template>
            <template v-if="column.key === 'operation'">
                <a-button @click="editorDia(record)" :disabled="record.builtIn" type="link">
                    <template #icon><FormOutlined /></template>
                    {{ $t('message.edit') }}
                </a-button>
                <a-button @click="deleteUser(record)" :disabled="record.builtIn" danger type="link">
                    <template #icon><DeleteOutlined /></template>
                    {{ $t('message.delete') }}
                </a-button>
            </template>
        </template>
    </a-table>
    <a-modal v-model:visible="openUserDia" :title="userTitle">
        <template #footer>
            <a-button key="back" @click="handleCancel">{{ $t('message.cancel') }}</a-button>
            <a-button key="submit" type="primary" :loading="loading" @click="handleOk">{{ $t('message.ok') }}</a-button>
        </template>
        <a-form ref="formUser" :rules="rules" :model="userDialogFOrm" :label-col=" { style: { width: '150px',}}">
            <a-form-item name="campName" :label="$t('message.campInfo')">
                <a-input v-model:value="userDialogFOrm.campName" :placeholder="$t('message.pleaseEnter') + $t('message.campInfo')" />
            </a-form-item>
            <a-form-item name="campName" :label="$t('message.isGodCamp')">
                <a-switch v-model:checked="userDialogFOrm.isLeader" />
            </a-form-item>
            <a-form-item name="campName" :label="$t('message.campColor')">
                <div style="margin-bottom: 25px;">
                    <span>{{ userDialogFOrm.campColor }}</span>
                    <!-- <span>{{ rgbToHex(userDialogFOrm.campColor) }}</span> -->
                    <div class="show-color" :style="{ background: userDialogFOrm.campColor }"></div>
                </div>
                <CircleColor ref="circleColor" :color="userDialogFOrm.color" @change="changeColor" />
            </a-form-item>
            <a-form-item name="campIcon" :label="$t('message.emblem')">
                <a-upload v-model:file-list="fileList" list-type="picture-card" :before-upload="beforeUpload">
                    <div v-if="fileList.length < 1">
                        <plus-outlined />
                        <div style="margin-top: 8px">Upload</div>
                    </div>
                </a-upload>
            </a-form-item>
        </a-form>
    </a-modal>
  </div>
</template>

<script setup>
import {ref,reactive,onMounted,createVNode} from "vue"
import { FormOutlined, EyeOutlined, DeleteOutlined,ExclamationCircleOutlined,PlusOutlined } from '@ant-design/icons-vue';
import { useI18n } from "vue-i18n";
import { getAllCamp ,uploadFile,saveCampAgent,updateCampAgent,deleteCampByCampId } from "../../utils/api.js";
import { Modal, message, } from 'ant-design-vue';
import deepCopy from '/public/js/deepCopy.js';//深拷贝
import CircleColor from '@/components/color/circle.vue'
// import CircleColor from '../color/circle.vue'

const { t } = useI18n();

const searchName= ref('')
let dataSource = ref([])
const size = ref(10)
const total = ref(0)
let tableLoad = ref(false)
let loading = ref(false)
let openUserDia = ref(false)
let userDialogFOrm = ref({
    isLeader: false,
    color: {
        color: '',
        colorX: 0,
        colorY: 0
    }
    // campColor:'#ff0000'
})
let tenantList = ref([])
let defaultCampList = ref([])
let fileList = ref([])
let userTitle = ref('')
let formUser = ref('')
let campsList = ref([])
const rules = {
    account: [ {  required: true,  message: t('message.pleaseEnter') + t('message.userName') , trigger: 'blur'}],
    campName: [ {  required: true,  message: t('message.pleaseEnter') + t('message.campInfo') , trigger: 'blur'}]
};
const columns = reactive([
    {
        title: t('message.campsTemplate'),
        dataIndex: 'campName',
        key: 'campName',
        align: "center",
    },
    {
        title: t('message.emblem'),
        dataIndex: 'campIcon',
        key: 'campIcon',
        align: "center",
    },
    {
        title: t('message.operation'),
        key: "operation",
        align: "center",
    }
])

onMounted(() => {
    getCampsList()
})

const changeColor = (color) =>{
    if(color.rgb.b == Infinity || color.rgb.b == -Infinity) {
        return
    }else{
        userDialogFOrm.value.campColor = rgbToHex(color.rgb.r, color.rgb.g, color.rgb.b)
        if(!userDialogFOrm.value.color) {
            userDialogFOrm.value.color = {}
        }
        userDialogFOrm.value.color.color = `rgb(${color.rgb.r}, ${color.rgb.g}, ${color.rgb.b})`
        userDialogFOrm.value.color.colorX = color.x
        userDialogFOrm.value.color.colorY = color.y
    }

}

const showDia = () => {
    userTitle.value = t('message.add') + t('message.campsTemplate')
    openUserDia.value = true
    userDialogFOrm.value = {}
    fileList.value =[]
}

const handleCancel = () => {
    openUserDia.value = false
    formUser.value.resetFields(); // 重置表单
}

//点击编辑给弹窗中的字段赋值
const editorDia = (row) => {
    openUserDia.value = true
    userTitle.value = t('message.edit') + t('message.campsTemplate')
    userDialogFOrm.value.campIcon = row.campIcon
    userDialogFOrm.value.campName = row.campName
    userDialogFOrm.value.campSig = row.campSig
    userDialogFOrm.value.iffCode = row.iffCode
    userDialogFOrm.value.isLeader = row.isLeader
    userDialogFOrm.value.color = row.color
    userDialogFOrm.value.campColor = row.campColor
    fileList.value = [{
        uid: row.campIcon,
        name: row.campIcon,
        url: row.campIcon,
    }]
}

//上传图片
const beforeUpload = (file) => {
    uploadFile({file: file}).then(res => {
        if(res.code == 200) {
            userDialogFOrm.value.campIcon = res.data
            return
        }else{
            message.error(res.message)
            return
        }
    })

}

//获取到参与方列表
const getCampsList = () => {
    getAllCamp().then(res => {
        if(res.code == 200) {
            dataSource.value = res.data
        }else{
            message.error(res.message)
        }
    })
}

//点击删除参与方
const deleteUser =(row) => {
    Modal.confirm({
        title: () => t('message.isDelConfirm'),
        icon: () => createVNode(ExclamationCircleOutlined),
        okText: () => t('message.ok'),
        okType: 'danger',
        cancelText: () => t('message.cancel'),
        onOk () {
            deleteCampByCampId({
                campSig: row.campSig
            }).then(res => {
                if(res.code == 200) {
                    message.success(res.message)
                    getCampsList()
                }else{
                    message.error(res.message)
                }
            })
        }
      });
}

//弹窗确认添加用户
const handleOk =() => {
    formUser.value.validate().then(() => {
        let userData = deepCopy(userDialogFOrm.value)
        
        if(userTitle.value == t('message.edit') + t('message.campsTemplate')) {
            userData.id = userDialogFOrm.value.id
            updateCampAgent(userData).then(res => {
                if(res.code == 200) {
                    getCampsList()
                    message.success(res.message);
                    openUserDia.value = false
                    formUser.value.resetFields(); // 重置表单
                }else{
                    message.error(res.message);
                }
            })
        }else{
            saveCampAgent(userData).then(res => {
                if(res.code == 200) {
                    getCampsList()
                    message.success(res.message);
                    openUserDia.value = false
                    formUser.value.resetFields(); // 重置表单
                }else{
                    message.error(res.message);
                }
            })
        }
    }).catch(error => {
        message.error(t('message.mandatoryPrompt'))
    });
    
}

const changePageSize = (pagination, filters, sorter, { currentDataSource }) => {
    //切换分页的时候pagination.current为点击的页码
}

function rgbToHex (r, g, b) {
    // 确保 RGB 值在 0 到 255 范围内
    const clamp = (value) => Math.max(0, Math.min(255, value));
    r = clamp(r);
    g = clamp(g);
    b = clamp(b);

    // 转换为 16 进制并补 0
    const toHex = (value) => value.toString(16).padStart(2, '0').toUpperCase();

    return `#${toHex(r)}${toHex(g)}${toHex(b)}`;
}

</script>

<style lang="scss" scoped>
.show-color {
    display: inline-block;
    width: 50px;
    height: 25px;
    margin-left: 25px;
    vertical-align: middle;
    box-shadow: 0 0 8px #b8b7b7;
    border-radius: 4px;
}

</style>
