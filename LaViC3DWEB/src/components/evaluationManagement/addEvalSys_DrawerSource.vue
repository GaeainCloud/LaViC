<template>
  <div v-if="formState.childData">
    <div style="" v-if="!isSpecialComponent">
      <a-divider style="border-color: #fff;">参数配置</a-divider>
      <a-form :label-col="labelCol" style="color: #fff !important;height: 40%;" :model="formState">
        <a-form-item label="导出类型" v-if="formState.childData.componentName === '导出评估结果'" name="evalIdxSysKeyword">
          <a-radio-group @change="handleChangeExport" v-model:value="exportType">
            <a-radio :value="'ExportTxt'">TXT</a-radio>
            <a-radio :value="'ExportWord'">Word</a-radio>
            <a-radio :value="'ExportPdf'">PDF</a-radio>
          </a-radio-group>
        </a-form-item>
        <a-form-item label="绘制类型" v-else-if="formState.childData.componentName === '图形绘制'">
          <a-radio-group v-model:value="drawType" @change="handleChangedraw">
            <a-radio :value="1">柱形图</a-radio>
            <a-radio :value="2">折线图</a-radio>
            <a-radio :value="3">饼状图</a-radio>
            <a-radio :value="4">曲线图</a-radio>
            <a-radio :value="5">散点图</a-radio>
            <a-radio :value="6">面积图</a-radio>
          </a-radio-group>
        </a-form-item>
        <a-form-item label="正则表达式" v-else-if="formState.childData.componentName === '文本数据提取'">
          <a-input v-model:value="regex" @change="handleChangeTxtRegex" placeholder="请输入正则表达式" />
        </a-form-item>
        <div v-else>
          <div v-if="formState.childData.componentName === 'SQLITE'">
            <a-form-item :label-col="{ span: 3 }" label="表名" :wrapper-col="{ span: 20 }">
              <a-input v-model:value="dbName" @change="handleChangeSqlite(dbName)" placeholder="请输入表名" />
            </a-form-item>
          </div>
          <a-tabs v-if="formState.childData.componentName === '仿真运行结果'" @change="handleChangeComponent" v-model:activeKey="activeKey">
            <a-tab-pane key="1" tab="本地文件">
              <a-form-item :label-col="{ span: 3 }" label="文件" :wrapper-col="{ span: 20 }">
                <a-upload-dragger v-model:fileList="formState.sourceFileList" name="file" :multiple="true" :maxCount="1"
                  :accept="formState.selectAccept" :beforeUpload="beforeUpload" :customRequest="customRequest">
                  <p class="ant-upload-drag-icon">
                    <inbox-outlined></inbox-outlined>
                  </p>
                  <p class="ant-upload-text">{{ '单击或拖动文件到此区域进行上传' }}</p>
                </a-upload-dragger>
              </a-form-item>
            </a-tab-pane>
            <a-tab-pane key="2" tab="系统想定">
              <a-form-item :label-col="{ span: 4 }" label="系统想定" :wrapper-col="{ span: 19 }">
                <a-select v-model:value="simData" show-search
                  placeholder="请选择想定"
                  :default-active-first-option="false"
                  :show-arrow="false"
                  :filter-option="false"
                  :not-found-content="null"
                  @change="handleChangeSimData"
                  @focus="getEvalResult('')"
                  @search="handleSearch">
                    <a-select-option v-for="item in simDataList" :key="item.evalRsSig"> {{ item.scenarioName+ '('+item.doeInstanceNo+')' + '('+item.simStartTime+')' }} </a-select-option>
                </a-select>
              </a-form-item>
            </a-tab-pane>
          </a-tabs>
          <a-form-item :label-col="{ span: 3 }" v-else label="文件" :wrapper-col="{ span: 20 }">
            <a-upload-dragger v-model:fileList="formState.sourceFileList" name="file" :multiple="true" :maxCount="1"
              :accept="formState.selectAccept" :beforeUpload="beforeUpload" :customRequest="customRequest">
              <p class="ant-upload-drag-icon">
                <inbox-outlined></inbox-outlined>
              </p>
              <p class="ant-upload-text">{{ '单击或拖动文件到此区域进行上传' }}</p>
            </a-upload-dragger>
          </a-form-item>
          <a-button @click="handleAddTableData" v-if="formState.childData.componentName == 'Excel'">新增数据</a-button>
          <a-table :columns="columns" :pagination="pagination" @change="handleTableChange" size="small" v-if="(formState.childData.componentName == 'Excel' || formState.childData.componentName == 'SQLITE') && sourceXlsData && columns"
            :data-source="sourceXlsData">
            <template #bodyCell="{ column, record,index }">
              <template v-if="column.dataIndex.includes('input')">
                <a-input v-model:value="record[column.dataIndex]" v-if="formState.childData.componentName != 'SQLITE' && formState.childData.componentName != 'XML'" @change="handleChangeExcel(column.key,record,getRecordIndex(index))" />
                <span v-else>{{ record[column.dataIndex] }}</span>
              </template>
              <template v-if="column.dataIndex == 'action'">
                <a-button type="link" @click="handleDelete(record,getRecordIndex(index))" danger>删除</a-button>
              </template>
            </template>
          </a-table>
          <a-textarea v-model:value="sourceFileData" @change="handleChangeSouceFileData" style="width: 96%;" :disabled="formState.childData.componentName == '仿真运行结果'" v-else-if="formState.childData.componentName != 'Excel' && formState.childData.componentName != 'SQLITE' && sourceFileData" :rows="4" />
        </div>
      </a-form>
    </div>
    <a-divider style="border-color: #fff;">运行结果</a-divider>
    <div >
      <div v-if="formState.childData.componentName === '导出评估结果'">
        <a-button @click="handleDownResult">下载运行结果</a-button>
        <a-form style="margin-top: 20px;" v-if="esdsnkOutputData">
          <a-form-item label="文件地址">
            <a-input v-model:value="esdsnkOutputData" disabled />
          </a-form-item>
        </a-form>
      </div>
      <!-- 绘图 -->
      <div v-else-if="formState.childData.componentName === '图形绘制'">
        <div id="resultDraw" style="width: 100%;height: 100%;margin-top: 20px;"></div>
      </div>
      <div v-else-if="formState.childData.outputPortType.includes('String') && runResult">
        <a-textarea v-model:value="runResult" style="width: 96%;" disabled :rows="6" />
      </div>
      <a-table :columns="runColums" size="small" v-else-if="formState.childData.outputPortType.includes('nx2Matrix') && runResultTableData" :data-source="runResultTableData">
        <template #bodyCell="{ column, record }">
          <template v-if="column.dataIndex">
            <span>{{ record[column.dataIndex] }}</span>
          </template>
        </template>
      </a-table>
      <div v-else-if="runResult">
        <a-textarea v-model:value="runResult" style="width: 96%;" disabled :rows="10" />
      </div>
    </div>
  </div>
</template>

<script setup>
import { nextTick, onMounted, ref, defineProps, toRefs, defineEmits, watch, computed } from 'vue';
import { message } from 'ant-design-vue';
import { updateEvalSourceFile, loadFile, deleteRowXls,modifyXlsxCell,getAllEvalResult,updateJsonData } from '../../utils/cesium.js';
import { InboxOutlined } from '@ant-design/icons-vue';
import * as echarts from 'echarts'; 
import * as XLSX from 'xlsx';
import initSqlJs from 'sql.js';
import sqlWasm from 'sql.js/dist/sql-wasm.wasm?url';

const emit = defineEmits(['sourceReturn']);

const labelCol = {
  style: {
    width: '100px',
  },
};

const props = defineProps({
  evalDetailsInfo: {
    type: Object,
    default: () => ({}),
  },
  formState: {
    type: Object,
    default: () => ({}),
  },
});

let columns = ref([]);
let sourceXlsData = ref(null)
let runResultTableData = ref(null)
let runColums = ref([])
let runResult = ref('');
let sourceFileData = ref('')
const { evalDetailsInfo, formState } = toRefs(props);
const exportType = ref('');
const esdsnkOutputData = ref('');
const drawType = ref(1);
const regex = ref('');
const dbName = ref('');
const pagination = ref({
  current: 1,
  pageSize: 10,
  total: 0,
});
//选择系统想定数据
let simDataList = ref([]);
let simData = ref(null);

const activeKey = ref('1');
const open = ref(false);
const loading = ref(false);

// 计算属性，判断是否为特殊组件
const isSpecialComponent = computed(() => {
  const specialComponents = ['去重', '因子分析', '主成分分析', '去噪', '曲线拟合', '数据合理性校验', '仿真结果处理','门限过滤'];
  return specialComponents.includes(formState.value.childData?.componentName);
});

watch(() => props.formState, (newValue) => {
  formState.value = newValue;
  updateExportData();
  if (formState.value.childData) {
    getExcelData();
  }
}, { deep: true });

watch(() => props.evalDetailsInfo, () => {
  updateExportData();
}, { deep: true });

onMounted(() => {
  updateExportData();
  if (formState.value.childData) {
    getExcelData();
  }
});

// 组件改变
const handleChangeComponent = () => {
  simData.value = null
  // formState.value.sourceFileList = []
  sourceFileData.value = ''
}

// 系统想定改变
const handleChangeSimData = (value) => {
  //循环simDataList.value，获取到全部数据，转换为格式化可在input显示的json字符串
  simDataList.value.forEach(item => {
    if(item.evalRsSig === value) {
      sourceFileData.value = JSON.stringify(item,null,2);
    }
  })
  if(activeKey.value === '2') {
    let data = JSON.parse(sourceFileData.value)
    formState.value
    data.evalComponentSig = formState.value.id
    data.evalProposalSig = evalDetailsInfo.value.evalSchemaSig
    updateJsonData(data).then(res => {
      if(res.code === 200) {
        // message.success('修改成功');
      }else{
        message.error(res.message)
      }
    })
  }
}

// 搜索系统想定
const handleSearch = (value) => {
  getEvalResult(value)
}

//获取到系统想定
const getEvalResult = (searchVal = '') => {
  simDataList.value = []
  getAllEvalResult().then(res => {
    if(res.code === 200) {
      simDataList.value = res.data
    }else{
      message.error(res.message)
    }
  })
}

const handleTableChange = (paginationInfo) => {
  pagination.value.current = paginationInfo.current;
  pagination.value.pageSize = paginationInfo.pageSize;
};

const getRecordIndex = (index) => {
  return index + (pagination.value.current - 1) * pagination.value.pageSize;
};

// 删除表格行
const handleDelete = (record,index) => {
  // evalDetailsInfo.value.evalSchemaDataSources.find(item => item.esdsrcSig === formState.value.id).esdsrcLocalDir
  deleteRowXls({
    filePath: evalDetailsInfo.value.evalSchemaDataSources.find(item => item.esdsrcSig === formState.value.id).esdsrcLocalDir,
    rowNum: index + 2
  }).then(res => {
    if(res.code === 200) {
      message.success('删除成功');
      sourceXlsData.value.splice(index, 1);
      // 更新分页总数
      pagination.value.total = sourceXlsData.value.length;
    }else{
      message.error(res.message)
    }
  })
}

// 上传文件前的校验
const beforeUpload = () => {
  //如果节点是SQLITE，并且上传db文件时没有dbName，则提示用户输入dbName
  if (formState.value.childData.componentName === 'SQLITE' && !dbName.value) {
    message.error('请先输入SQLITE表名！');
    formState.value.sourceFileList = [];
    return false;
  }
};

//如果为SQLITE，则修改其对应的名称和路径
const handleChangeSqlite = (value) => {
  emit('sourceReturn', value, 4);
};

//如果为完整性校验，则修改其对应的正则表达式
const handleChangeTxtRegex = () => {
  emit('sourceReturn', regex.value, 3);
};

//判断formState.childData.componentName是否为Excel，如果是则去evalDetailsInfo中获取到对应dirUrl再调用loadLoadFile方法获取到文件
const getExcelData = () => {
  const item = props.evalDetailsInfo.evalSchemaDataSources.find(item => item.esdsrcSig === formState.value.id);
  if (item) {
    if(!item.esdsrcLocalDir) {
      sourceXlsData.value = []
      sourceFileData.value = ''
      columns.value = []
      return
    }
    loadFile({
      filePath: item.esdsrcLocalDir,
      type: formState.value.childData.componentName
    }).then(res => {
      // 根据 item.esdsrcLocalDir 截取出文件名和文件类型
      fileName = item.esdsrcLocalDir.split('\\').pop();
      // fileType = fileName.split('.').pop();
      if (formState.value.childData.componentName === 'Excel') {
        //返回的数据流下载文件
        // const blob = new Blob([res], { type: 'application/vnd.openxmlformats-officedocument.spreadsheetml.sheet' });
        // readFile(blob);
        const data = new Uint8Array(res);
        const workbook = XLSX.read(data, { type: 'array' });
        const sheetName = workbook.SheetNames[0];
        const worksheet = workbook.Sheets[sheetName];
        const jsonData = XLSX.utils.sheet_to_json(worksheet, { header: 1 });
        excelData(jsonData);
        pagination.value.total =sourceXlsData.value.length
      }else if(formState.value.childData.componentName === 'TXT') {
        //把res转换为readAsText可读的
        readFile(new Blob([res]),'txt');
      }else if(formState.value.childData.componentName === 'XML') {
        //把res转换为readAsText可读的
        readFile(new Blob([res]),'xml');
      }else if(formState.value.childData.componentName === 'SQLITE') {
        //把res转换为readAsArrayBuffer可读的
        readFile(new Blob([res]),'sqlite');
      }else if(formState.value.childData.componentName === '仿真运行结果') {
        //把res转换为readAsText可读的
        let data = new Blob([JSON.stringify(res, null, 2)], { type: 'application/json' });
        readFile(data,'json');
      }
    })
  }
};

// 更新 exportType 和 esdsnkOutputData 的函数
const updateExportData = () => {
  if (!formState.value.id) return;
  // 清空表格列和数据
  runColums.value = [];
  runResultTableData.value = [];
  if(!props.evalDetailsInfo) {
    return;
  }
  const { evalSchemaDataSinks, evalSchemaNodes, evalSchemaDataSources } = props.evalDetailsInfo;
  // 根据 id 查找对应的数据项
  const findItemById = (items, id) => items.find(item => item.esdsnkSig === id || item.esNodeSig === id || item.esdsrcSig === id);
  // 设置表格的列和数据
  const setTableData = (outputData) => {
    // 检查 outputData 是否包含 x 和 y 属性
    if (!outputData || !outputData.x || !outputData.y) {
      return;
    }
    runColums.value = [
      { title: 'x', dataIndex: 'x', key: 'x' },
      { title: 'y', dataIndex: 'y', key: 'y' }
    ];
    runResultTableData.value = outputData.x.map((xValue, index) => ({
      x: xValue,
      y: outputData.y[index]
    }));
  };
  // 处理输出数据
  const handleOutputData = (item) => {
    if (formState.value.childData.outputPortType.includes('nx2Matrix')) {
      setTableData(item.esdsnkOutputData || item.esNodeOutput || item.esdsrcOutputData);
    } else if(formState.value.childData.componentName === '仿真运行结果') {
      runResult.value = JSON.stringify(item.esdsnkOutputData || item.esNodeOutput || item.esdsrcOutputData,null,2);
    } else if (formState.value.childData.outputPortType.includes('String')) {
      runResult.value = item.esdsnkOutputData || item.esNodeOutput || item.esdsrcOutputData;
    } else {
      runResult.value = JSON.stringify(item.esdsnkOutputData || item.esNodeOutput || item.esdsrcOutputData,null,2);
    }
  };
  // 处理结果展示节点
  const dataSinkItem = findItemById(evalSchemaDataSinks, formState.value.id);
  if (dataSinkItem) {
    if(formState.value.childData.componentName === '图形绘制' && formState.value.id === dataSinkItem.esdsnkSig) {
      //初始加载修改数据并渲染
      optionOutputData.value = dataSinkItem.esdsnkOutputData
      nextTick(()=>{
        handleChangedraw()
      })
    }else{
      exportType.value = dataSinkItem.esdsnkNameI18n;
      esdsnkOutputData.value = dataSinkItem.esdsnkOutputData;
      handleOutputData(dataSinkItem);
    }
  }

  // 处理节点
  const nodeItem = findItemById(evalSchemaNodes, formState.value.id);
  if (nodeItem) {
    if (nodeItem.esNodePluginName === '文本数据提取') {
      regex.value = nodeItem.esNodePluginParams;
    }
    handleOutputData(nodeItem);
  }

  // 处理数据源
  const dataSourceItem = findItemById(evalSchemaDataSources, formState.value.id);
  if (dataSourceItem) {
    if (dataSourceItem.esdsrcNodeName === 'SQLITE') {
      dbName.value = dataSourceItem.esdsrcNodeParams;
    }else if(dataSourceItem.esdsrcNodeName === '仿真运行结果') {
      if(dataSourceItem.esdsrcNodeParams) {
        simData.value = dataSourceItem.esdsrcNodeParams
        activeKey.value = '2'
        getEvalResult()
      }
    }
    handleOutputData(dataSourceItem);
  }
};

// 导出类型改变
const handleChangeExport = () => {
  emit('sourceReturn', exportType.value, 2);
  esdsnkOutputData.value = '';
  message.success('导出类型改变！重新运行后生效！');
};

// 下载运行结果
const handleDownResult = () => {
  if (!exportType.value) {
    message.error('请先选择导出类型！');
    return;
  }
  // 找到对应的 esdsnkOutputData
  const item = evalDetailsInfo.value.evalSchemaDataSinks.find(item => item.esdsnkSig === formState.value.id);
  if (item?.esdsnkOutputData) {
    esdsnkOutputData.value = item.esdsnkOutputData;
    window.open(item.esdsnkOutputData);
  } else {
    message.error('暂无运行结果！');
  }
};
let fileName = ''
// let fileType = ''
// 上传文件
const customRequest = async (e) => {
  const file = e.file;
  
  // 对于仿真运行结果类型，先验证JSON格式
  if (formState.value.childData.componentName === '仿真运行结果') {
    try {
      // 使用Promise包装文件读取，等待其完成
      const jsonData = await new Promise((resolve, reject) => {
        const reader = new FileReader();
        reader.onload = (event) => {
          try {
            // 尝试解析JSON数据
            const data = JSON.parse(event.target.result);
            resolve(data);
          } catch (error) {
            reject(error);
          }
        };
        reader.onerror = (error) => reject(error);
        reader.readAsText(file);
      });
      
      // 验证JSON格式是否符合预期
      if (!validateJsonFormat(jsonData)) {
        message.error('文件数据格式不匹配！请检查JSON结构');
        sourceFileData.value = '';
        formState.value.sourceFileList = [];
        return; // 格式不匹配，直接返回，不继续执行
      }
    } catch (error) {
      message.error('JSON解析错误：' + error.message);
      sourceFileData.value = '';
      return; // 解析出错，直接返回，不继续执行
    }
  }
  
  // JSON验证通过或非JSON文件，继续上传流程
  const params = new FormData();
  params.append('file', file);
  
  try {
    const res = await updateEvalSourceFile(params);
    if (res.code !== 200) {
      message.error(res.message);
      return;
    }
    
    const dirUrl = res.data;
    message.success('上传成功！', 1);
    emit('sourceReturn', dirUrl, 1);
    if (formState.value.childData.componentName === 'Excel') {
      readFile(file);
    } else if (formState.value.childData.componentName === 'SQLITE') {
      readFile(file, 'sqlite');
    } else if (formState.value.childData.componentName === 'TXT') {
      readFile(file, 'txt');
    } else if (formState.value.childData.componentName === 'XML') {
      readFile(file, 'xml');
    } else if (formState.value.childData.componentName === '仿真运行结果') {
      readFile(file, 'json');
    }
  } catch (err) {
    message.error(err);
  }
};

//组装表格数据
const generateTableData = (columnsData, rowsData) => {
  columns.value = columnsData.map((item, index) => ({
    title: item,
    dataIndex: `input${index}`,
    key: `input${index}`,
  }));
  sourceXlsData.value = rowsData.map(row => {
    const obj = {};
    row.forEach((item, index) => {
      obj[`input${index}`] = item;
    });
    return obj;
  });
};

// 读取文件
const readFile = async (file, type) => {
  if(type === 'txt' || type === 'xml') {
    //传入的是txt文件数据流
    const reader = new FileReader();
    reader.onload = (event) => {
      sourceFileData.value = event.target.result;
    };
    reader.readAsText(file);
    return;
  }
  if (type === 'json') {
    const reader = new FileReader();
    reader.onload = (event) => {
      try {
        // 尝试解析JSON数据
        const jsonData = JSON.parse(event.target.result);
        // JSON已经在customRequest中验证过，这里直接格式化显示
        sourceFileData.value = JSON.stringify(jsonData, null, 2);
      } catch (error) {
        // 这个错误处理实际上不太可能发生，因为已经在customRequest中验证过
        message.error('JSON解析错误：' + error.message);
        sourceFileData.value = '';
      }
    };
    reader.readAsText(file);
    return;
  }
  const reader = new FileReader();
  reader.onload = async (event) => {
    const data = new Uint8Array(event.target.result);
    if (type === 'sqlite') {
      const SQL = await initSqlJs({ locateFile: () => sqlWasm });
      const db = new SQL.Database(data);
      const stmt = db.prepare('SELECT * FROM sqlite_master WHERE type="table"');
      stmt.step();
      const tableInfo = stmt.get();
      const tableName = dbName.value || tableInfo[0];
      const tableData = db.exec(`SELECT * FROM ${tableName}`);
      // 组装表格数据
      generateTableData(tableData[0].columns, tableData[0].values);
      pagination.value.total = sourceXlsData.value.length
    } else {
      const workbook = XLSX.read(data, { type: 'array' });
      // 假设我们只读取第一个工作表
      const worksheet = workbook.Sheets[workbook.SheetNames[0]];
      // 将工作表转换为 JSON 数据
      const jsonData = XLSX.utils.sheet_to_json(worksheet, { header: 1 });
      fileName = file.name
      // fileType = file.type
      excelData(jsonData);
      pagination.value.total =sourceXlsData.value.length
    }
  };
  reader.readAsArrayBuffer(file);
};

//处理excel数据
const excelData = (jsonData) => {
  // 获取前两列的数据
  const tableData = jsonData.map(row => row.slice(0, 2));
      //tableData中的第一行为表头则获取第一行数据后向columns中添加头数据
      if (tableData[0].length > 0) {
        columns.value = tableData[0].map((item, index) => {
          return {
            title: item,
            dataIndex: `input${index}`,
            key: `input${index}`,
          };
        });
        columns.value.push({
          title: '操作',
          dataIndex: 'action'
        });
        tableData.shift();
      }
      // 组成表格数据
      sourceXlsData.value = tableData.map(row => {
        const obj = {};
        row.forEach((item, index) => {
          obj[`input${index}`] = item;
        });
        return obj;
      });
}

// 改变预览文件域中的数据时触发
const handleChangeSouceFileData = () => {
  const componentName = formState.value.childData.componentName;
  let mimeType;
  if (componentName === 'TXT') {
    mimeType = 'text/plain';
  } else if (componentName === 'XML') {
    mimeType = 'text/xml';
  } else {
    // 不支持的组件类型，直接返回
    return;
  }
  // 将 sourceFileData 数据转换为对应类型的文件，并调用 updateEvalSourceFile
  const newFile = new Blob([sourceFileData.value], { type: mimeType });
  const modifiedFile = new File([newFile], fileName, { type: mimeType });
  const params = new FormData();
  params.append('file', modifiedFile);
  //上传文件的接口
  updateEvalSourceFile(params)
    .then(res => {
      if (res.code !== 200) {
        message.error(res.message);
        return;
      }
      const dirUrl = res.data;
      emit('sourceReturn', dirUrl, 1);
      message.success('修改成功！', 1);
    })
    .catch(err => {
      message.error(err);
    });
};

//改变表格中的数据时触发
const handleChangeExcel = (key,record,index) => {
  let colIndex = key.replace('input','');
  colIndex = Number(colIndex);
  modifyXlsxCell({
    filePath: evalDetailsInfo.value.evalSchemaDataSources.find(item => item.esdsrcSig === formState.value.id).esdsrcLocalDir,
    rowIndex: index + 1,
    columnIndex: colIndex,
    newValue: record[key] + ''
  }).then(res => {
    if(res.code === 200) {
      message.success('修改成功');
    }else{
      message.error(res.message)
    }
  })
}

//点击添加数据按钮时触发
const handleAddTableData = () => {
  sourceXlsData.value.push({
    input0: '',
    input1: ''
  });
  pagination.value.current = Math.ceil(sourceXlsData.value.length / pagination.value.pageSize);
}

// 打开选择数据来源模态框
const showModal = () => {
  open.value = true;
};

// 处理模态框确认
const handleOk = () => {
  loading.value = true;
  setTimeout(() => {
    loading.value = false;
    open.value = false;
  }, 1000);
};

// 处理模态框取消
const handleCancel = () => {
  open.value = false;
};

// 图表数据
let optionOutputData = ref();

const handleChangedraw = () => {
  // 清空容器中的所有内容（避免旧的图表残留）
  const chartContainer = document.getElementById('resultDraw');
  chartContainer.innerHTML = '';

  if(!optionOutputData.value) {
    message.error('数据为空！')
    return
  }

  // 判断数据是单一还是多个数据集
  const datasets = Array.isArray(optionOutputData.value) ? optionOutputData.value : [optionOutputData.value];

  // 获取当前选择的绘制类型
  const chartType = drawType.value;

  // 函数：根据绘制类型生成图表的配置
  const getChartOption = (dataset) => {
    const { x, y } = dataset;

    // 公共配置部分
    const baseOption = {
      xAxis: {
        type: 'category',
        data: x,
        axisTick: {
          alignWithLabel: true
        }
      },
      yAxis: {
        type: 'value'
      },
      tooltip: {
        trigger: 'axis',
        axisPointer: { type: 'shadow' }
      },
      series: []
    };

    // 根据图表类型设置 series
    let seriesItem = {
      data: y
    };

    // 提前声明变量，避免在 case 块中使用词法声明
    let pieData = [];
    let scatterData = [];

    switch (chartType) {
      case 1: // 柱状图
        seriesItem = {
          ...seriesItem,
          type: 'bar',
          barWidth: '60%'
        };
        break;

      case 2: // 折线图
        seriesItem = {
          ...seriesItem,
          type: 'line'
        };
        break;

      case 3: // 饼图
        pieData = x.map((name, index) => ({
          name,
          value: y[index]
        }));
        return {
          tooltip: {
            trigger: 'item'
          },
          series: [{
            name: '数据',
            type: 'pie',
            radius: '50%',
            data: pieData
          }]
        };

      case 4: // 平滑折线图
        seriesItem = {
          ...seriesItem,
          type: 'line',
          smooth: true
        };
        break;

      case 5: // 散点图
        scatterData = x.map((value, index) => [value, y[index]]);
        return {
          xAxis: {},
          yAxis: {},
          series: [{
            symbolSize: 20,
            data: scatterData,
            type: 'scatter'
          }]
        };

      case 6: // 面积图
        seriesItem = {
          ...seriesItem,
          type: 'line',
          areaStyle: {}
        };
        break;

      default:
        break;
    }

    // 设置 series
    baseOption.series.push(seriesItem);
    return baseOption;
  };

  // 渲染每个数据集的图表
  datasets.forEach(dataset => {
    // 创建图表容器
    const chartDiv = document.createElement('div');
    chartDiv.style.width = '100%';
    chartDiv.style.height = '500px';
    chartDiv.style.marginTop = '20px';
    chartContainer.appendChild(chartDiv);
    // 获取图表配置并渲染
    const option = getChartOption(dataset);
    const myChart = echarts.init(chartDiv);
    myChart.setOption(option);
  });
};

// 验证JSON格式是否符合预期
const validateJsonFormat = (jsonData) => {
  // 验证基本结构
  if (!jsonData || typeof jsonData !== 'object' || Array.isArray(jsonData)) {
    return false;
  }
  
  // 验证必要字段
  const requiredFields = [
    'evalRsSig', 
    'doeInstance', 
    'scenarioSig', 
    'scenarioName', 
    'doeInstanceNo', 
    'doeConfigSig', 
    'simStartTime',
    'consensusParams',
    'timestamp'
  ];
  
  for (const field of requiredFields) {
    if (!Object.prototype.hasOwnProperty.call(jsonData, field)) {
      return false;
    }
  }
  
  // 验证字段类型
  if (typeof jsonData.evalRsSig !== 'string' ||
      typeof jsonData.doeInstance !== 'string' ||
      typeof jsonData.scenarioSig !== 'string' ||
      typeof jsonData.scenarioName !== 'string' ||
      typeof jsonData.doeInstanceNo !== 'string' ||
      typeof jsonData.doeConfigSig !== 'string' ||
      typeof jsonData.simStartTime !== 'string' ||
      typeof jsonData.timestamp !== 'string' ||
      !Array.isArray(jsonData.consensusParams)) {
    return false;
  }
  
  // 验证consensusParams数组中的每个元素
  for (const param of jsonData.consensusParams) {
    const paramRequiredFields = [
      'consensusParamSig',
      'consensusParamKeyword',
      'consensusParamName',
      'consensusParamNameI18n',
      'explanation',
      'consensusParamResultContent',
      'consensusParamType',
      'consensusParamUnit',
      'resultTimestamp'
    ];
    
    for (const field of paramRequiredFields) {
      if (!Object.prototype.hasOwnProperty.call(param, field)) {
        return false;
      }
    }
    
    // 验证consensusParamResultContent是否为数组
    if (!Array.isArray(param.consensusParamResultContent)) {
      return false;
    }
  }
  
  // 通过所有验证
  return true;
};

</script>

<style>
.ant-upload-list .ant-upload-list-item {
  color: #fff;
}
.ant-input[disabled]{
  color: #999;
}
.ant-divider-inner-text {
  color: #fff;
}
</style>