<template>
    <div class="evaluation-system">
        <a-row>
            <a-col :span="12">
                <a-input-search v-model:value="searchValue" style="width: 300px;"
                    placeholder="请输入共识参数名称"
                    enter-button
                    @search="initTableList" />
            </a-col>
            <a-col align="right" :span="12">
                <a-button type="primary" style="margin-bottom: 20px;" @click="handleAddConParam">{{ $t('message.add') }}</a-button>
            </a-col>
        </a-row>
        
        <a-table style="max-width: 100%;max-height: 100%;" :pagination="false" :dataSource="dataSource" :columns="columns" >
            <template v-slot:bodyCell="{ column, record }">
                <template  v-if="column.key === 'operation'">
                    <a-button type="link" @click="detals(record)">{{ $t('message.edit') }}</a-button>
                    <a-button danger type="link" @click="deleteParams(record)">{{ $t('message.delete') }}</a-button>
                </template>
            </template>
        </a-table>
        <!-- <a-pagination
        style="margin-top: 20px;text-align: right;"
            v-model:current="current1"
            v-model:pageSize="pageSize"
            show-size-changer
            :total="total"
            @showSizeChange="onShowSizeChange"
            /> -->
        <!-- 新增编辑弹窗 -->
        <a-modal v-model:visible="pullOpen" :maskClosable="false" :title="title">
            <a-form ref="formRef" :model="formState" :rules="rules" :label-col="labelCol" :wrapper-col="wrapperCol">
                <a-form-item :label="$t('message.conparam') + $t('message.enName')" name="consensusParamName">
                    <a-input v-model:value="formState.consensusParamName" />
                </a-form-item>
                <a-form-item :label="$t('message.conparam') + $t('message.zhName')" name="consensusParamI8n">
                    <a-input v-model:value="formState.consensusParamI8n" />
                </a-form-item>
                <a-form-item :label="$t('message.conparam') + $t('message.description')" name="consensusParamNote">
                    <a-textarea v-model:value="formState.consensusParamNote" />
                </a-form-item>
            </a-form>
            <template #footer>
                <a-button key="back" @click="handleCancel">{{ $t('message.close') }}</a-button>
                <a-button key="submit" type="primary" :loading="loading" @click="handleSubmit">{{ $t('message.submit') }}</a-button>
            </template>
        </a-modal>
    </div>
</template>

<script setup>
import { ref,onMounted } from 'vue';
import { getCsParam,saveCsParam,deleteCsParam,updateCsParam } from '../../utils/api.js';
import { PlusOutlined, DownOutlined, ExclamationCircleOutlined, MinusOutlined, CloseCircleOutlined, CloseOutlined, uploadOutlined, InfoCircleTwoTone } from '@ant-design/icons-vue';
import { message, Modal } from 'ant-design-vue';
import deepCopy from '/public/js/deepCopy.js';//深拷贝
import { useI18n } from "vue-i18n";
import { useRouter, useRoute } from 'vue-router';

const router = useRouter()
const route = useRoute()
const { t } = useI18n();
const dataSource = ref([]);
let page = ref(1);
let limit = ref(10);
let total = ref(0);
let searchValue = ref('');
const formRef = ref();
const pullOpen = ref(false);
let title = ref('');
const labelCol = {
  span: 7,
};
const wrapperCol = {
  span: 13,
};
let loading = ref(false);
let formState = ref({
    consensusParamI8n: '',
    consensusParamName: '',
    consensusParamNote: '',
});
const columns = ref([
    {
        title: t('message.conparam') + t('message.enName'),
        dataIndex: 'consensusParamName',
        key: 'consensusParamName',
    },
    {
        title: t('message.conparam') + t('message.zhName'),
        dataIndex: 'consensusParamI8n',
        key: 'consensusParamI8n',
    },
    {
        title: t('message.description'),
        dataIndex: 'consensusParamNote',
        key: 'consensusParamNote',
    },
    {
        title: '操作',
        key: 'operation',
    },
]);

const rules = {
    consensusParamI8n: [
        { required: true, message: t('message.conparam') + t('message.enName') + t('message.notEmpty'), trigger: 'blur' },
    ],
    consensusParamName: [
        { required: true, message: t('message.conparam') + t('message.zhName') + t('message.notEmpty'), trigger: 'blur' },
    ],
    consensusParamNote: [
        { required: true, message: t('message.conparam') + t('message.description') + t('message.notEmpty'), trigger: 'blur' },
    ],
};


onMounted(async () => {
    initTableList()
});

const deleteParams = (record) => {
    Modal.confirm({
        title: '删除',
        content: '确定删除该共识参数吗？',
        okText: '删除',
        cancelText: '取消',
        onOk () {
            deleteCsParam({csId: record.consensusParamKey}).then(res => {
                if (res.code === 200) {
                    message.success('删除成功');
                    initTableList();
                } else {
                    message.error(res.message);
                }
            });
        },
        onCancel () {},
    });
}

//点击添加共识参数
const handleAddConParam = () => {
    pullOpen.value = true;
    title.value = t('message.add') + t('message.conparam');
}

const detals = (record) => {
    pullOpen.value = true;
    title.value = t('message.edit') + t('message.conparam');
    formState.value = deepCopy(record);
}

//点击提交
const handleSubmit =() => {
    if(formState.value.consensusParamI8n === '' || formState.value.consensusParamName === '' || formState.value.consensusParamNote === '') {
        message.error('请填写完整信息');
        return;
    }
    if(title.value === t('message.add') + t('message.conparam')) {
        saveCsParam(formState.value).then(res => {
            if (res.code === 200) {
                message.success('新增成功');
                pullOpen.value = false;
                initTableList();
            } else {
                message.error(res.message);
            }
        });
    }else{
        updateCsParam(formState.value).then(res => {
            if(res.code === 200) {
                message.success('修改成功');
                pullOpen.value = false;
                initTableList();
            }else{
                message.error(res.message);
            }
        })
    }
}

//切换页码
const onShowSizeChange = (current, pageSize) => {
  console.log(current, pageSize);
    page.value = current;
    limit.value = pageSize;
    initTableList();
};

const handleCancel = () => {
    pullOpen.value = false;
    formState.value = {
        consensusParamI8n: '',
        consensusParamName: '',
        consensusParamNote: '',
    };
}

//加载列表数据
const initTableList = async () => {
    const res = await getCsParam({
        // page: page.value,
        // limit: limit.value,
        csName: searchValue.value
    });
    dataSource.value = res.data;
    total.value = res.total;
}

</script>

<style scoped>

</style> 