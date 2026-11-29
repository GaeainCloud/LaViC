<template>
    <div>
        <a-drawer width="40%" :mask="false" title="时空标注配置" :visible="isOODAofAxns == 17" @close="closeDrawer">
            <template #extra>
                <a-button style="margin-right: 8px" @click="closeDrawer">取消</a-button>
                <a-button v-if="statusType != 'detail'" type="primary" @click="onSubmit">保存</a-button>
            </template>
            <a-tabs v-model:activeKey="activeKey">
                <a-tab-pane key="1" tab="时空标注列表">
                    <a-form ref="formRef" :rules="tsmarksConfigRules" :model="tsmarksConfig" style="margin-top: 20px;" :label-col="{style: {width: '180px',}}"  name="basic" autocomplete="off">
                        <a-form-item label="时空标注指纹key" name="tsmarkKey">
                            <a-input v-model:value="tsmarksConfig.tsmarkKey" :disabled="true" placeholder='请输入时空标注指纹key'></a-input>
                        </a-form-item>
                        <a-form-item label="时空标注关键字" name="tsmarkKeyword">
                            <a-input v-model:value="tsmarksConfig.tsmarkKeyword" placeholder='请输入时空标注Keyword' ></a-input>
                        </a-form-item>
                        <a-form-item label="时空标注名称">
                            <a-input v-model:value="tsmarksConfig.tsmarkName" placeholder='请输入时空标注名称' ></a-input>
                        </a-form-item>
                        <a-form-item label="时空标注名称(中文)">
                            <a-input v-model:value="tsmarksConfig.tsmarkNameI18n" placeholder='请输入时空标注名称(中文)' ></a-input>
                        </a-form-item>
                        <!-- <a-form-item label="GeoJSON">
                            <a-input v-model:value="tsmarksConfig.tsmarkGeojson" placeholder='插件名称' ></a-input>
                        </a-form-item> -->
                    </a-form>
                </a-tab-pane>
                <a-tab-pane key="2" tab="自然语言描述">
                    <a-form :model="tsmarksConfig" style="margin-top: 20px;" :label-col="{style: {width: '160px',}}"  name="basic" autocomplete="off">
                        <a-form-item label="自然语言描述">
                            <a-input v-model:value="tsmarksConfig.tsmarkTalk" placeholder='自然语言描述'></a-input>
                        </a-form-item>
                    </a-form>
                </a-tab-pane>
            </a-tabs>
        </a-drawer>
    </div>
</template>

<script setup>
import { ref,onMounted,defineProps,toRefs,watch,defineEmits} from "vue" 
import { useRouter, useRoute } from 'vue-router';
import { useI18n } from "vue-i18n";
import deepCopy from '/public/js/deepCopy.js';//深拷贝
import {CloseCircleOutlined} from '@ant-design/icons-vue'
import {saveTimeSpaceMark,updateTimeSpaceMark,getTimeSpaceMarkById} from '../../../utils/api'
import {message} from 'ant-design-vue'
const { t } = useI18n();
const route = useRoute()
const router = useRouter()
let statusType = route.query.status
const activeKey = ref('1');

const emit = defineEmits(['closeDrawerForm','saveMenu'])
const props = defineProps({
    tsmarksConfig: {
        type: Object,
        default: () => {}
    },
    isOODAofAxns: {type: Number}
});
let tsmarksConfig = toRefs(props).tsmarksConfig
const isOODAofAxns = toRefs(props).isOODAofAxns
let tsmarksConfigRules = {
    // tsmarkKey:[
    // {
    //   required: true,
    //   message: t('message.pleaseEnter') + '时空标注指纹key',
    //   trigger: 'blur',
    // },
    // ],
    tsmarkKeyword: [
    {
      required: true,
      message: t('message.pleaseEnter') + '时空标注关键字',
      trigger: 'blur',
    },
  ],
}

onMounted(()=>{

})

//关闭抽屉
const closeDrawer = () =>{
    isOODAofAxns.value = 0
    emit('closeDrawerForm')
}

// 定义验证规则
const validateKeyword = (keyword) => {
    // 正则表达式：以 "tsmark_" 开头，后面跟最多 20 位数字，总长度不超过 64 位
    const regex = /^tsmark_\d{20}$/;
    return regex.test(keyword) && keyword.length <= 64;
};
const formRef = ref(null)
const onSubmit = async () =>{
    let varData = deepCopy(tsmarksConfig.value)
    varData.agentKey = route.query.agentKey
    formRef.value.validate().then(async () => {
        if(varData.tsmarkKey) {
            let res = await updateTimeSpaceMark(varData)
            if(res.code == 200) {
                message.success('保存成功')
                // TimeSpaceMarkById()
                emit('saveMenu','15')
            }
        }else{
            let res = await saveTimeSpaceMark(varData)
            if(res.code == 200) {
                message.success('保存成功')
                // TimeSpaceMarkById()
                emit('saveMenu','15',res.data.tsmarkKey)
                
            }
        }
    }).catch(error => {
      console.log('error', error);
    });
}

//更新数据
const TimeSpaceMarkById = () =>{
    getTimeSpaceMarkById({agentKey: route.query.agentKey,tsmarkKey: id}).then(res=>{
        if(res.code == 200) {
            tsmarksConfig.value = res.data
        }
    })
}


</script>

<style scoped>

</style>