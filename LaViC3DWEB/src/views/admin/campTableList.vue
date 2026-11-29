<template>
  <div class="w-full min-h-screen p-8 bg-white gaea-dark:bg-gray-900" style="overflow-y: auto;height: 100vh;">
    <div class="container mx-auto">
      <h2 class="text-2xl font-bold mb-6">参与方管理</h2>

      <div class="rounded-lg shadow-md p-6 mb-6 bg-white gaea-dark:bg-gray-800">
        <div class="flex items-center gap-4">
          <div class="ml-auto">
            <button class="daisy-btn daisy-btn-primary" @click="openAddCampModal">
              <i class="fas fa-plus"></i>新增参与方
            </button>
          </div>
        </div>
      </div>

      <div class="daisy-card daisy-card-base shadow daisy-card-xl mb-4">
        <div class="overflow-x-auto bg-white gaea-dark:bg-gray-800 rounded-lg">
          <table class="daisy-table">
            <thead class="bg-gray-50 gaea-dark:bg-gray-700 text-center">
              <tr>
                <th v-for="col in columns" :key="col.key" class="px-6 py-3 gaea-dark:text-gray-300 uppercase tracking-wider">
                  {{ col.title }}
                </th>
              </tr>
            </thead>
            <tbody class="bg-white divide-y divide-gray-200 gaea-dark:bg-gray-800 gaea-dark:divide-gray-700 text-center">
              <tr v-for="(record, index) in pagedData" :key="index" class="hover:bg-gray-50 gaea-dark:hover:bg-gray-700">
                <td class="px-6 py-4 whitespace-nowrap gaea-dark:text-gray-400">{{ record.campName }}</td>
                <td class="px-6 py-4 whitespace-nowrap gaea-dark:text-gray-400">
                  <img :src="record.campIcon" alt="徽章" style="width: 36px;height: 36px;object-fit: contain;" />
                </td>
                <td class="px-6 py-4 whitespace-nowrap gaea-dark:text-gray-400">
                  <div class="flex justify-center gap-2">
                    <button class="daisy-btn daisy-btn-outline daisy-btn-sm" :disabled="record.builtIn" @click="openEditCampModal(record)">编辑</button>
                    <button class="daisy-btn daisy-btn-outline daisy-btn-sm daisy-btn-error" :disabled="record.builtIn" @click="openDeleteConfirm(record)">删除</button>
                  </div>
                </td>
              </tr>
              <tr v-if="dataSource.length === 0">
                <td :colspan="columns.length" class="text-center py-8">
                  <div class="flex flex-col items-center justify-center">
                    <p class="gaea-dark:text-gray-300">暂无参与方数据</p>
                  </div>
                </td>
              </tr>
            </tbody>
          </table>
        </div>
      </div>

      <DataPagination 
        v-model:current="current" 
        v-model:pageSize="pageSize" 
        :total="total" 
        :pageSizeOptions="[10, 20, 50]" 
        @change="handlePageChange"
      />
    </div>
  </div>

  <dialog id="camp_add_modal" class="daisy-modal">
    <div class="daisy-modal-box">
      <h3 class="text-lg font-bold">{{ campTitle }}</h3>
      <div class="mt-4">
        <form @submit.prevent="handleSubmitCamp">
          <div class="daisy-form-control mb-4">
            <label class="daisy-label">
              <span class="daisy-label-text daisy-text-base-content">参与方名称 <span class="text-red-500">*</span></span>
            </label>
            <input v-model="campForm.campName" :class="['daisy-input daisy-input-bordered w-full', campErrors.campName ? 'border-red-500 focus:border-red-600' : '']" @blur="validateField('campName')" placeholder="请输入参与方名称" />
            <p v-if="campErrors.campName" class="mt-1 text-red-600 text-sm">{{ campErrors.campName }}</p>
          </div>

          <div class="daisy-form-control mb-4">
            <label class="daisy-label cursor-pointer flex items-center gap-2">
              <span class="daisy-label-text daisy-text-base-content">是否指挥方</span>
              <input type="checkbox" class="daisy-toggle" v-model="campForm.isLeader" />
            </label>
          </div>

          <div class="daisy-form-control mb-4">
            <label class="daisy-label">
              <span class="daisy-label-text daisy-text-base-content">阵营颜色</span>
            </label>
            <div style="margin-bottom: 12px;display:flex;align-items:center;gap:12px;">
              <span>{{ campForm.campColor }}</span>
              <div class="show-color" :style="{ background: campForm.campColor }"></div>
            </div>
            <input type="color" v-model="campForm.campColor" @input="onColorInput" />
          </div>

          <div class="daisy-form-control mb-4">
            <label class="daisy-label">
              <span class="daisy-label-text daisy-text-base-content">徽章</span>
            </label>
            <a-upload 
              v-model:file-list="fileList" 
              list-type="picture-card" 
              :before-upload="beforeUpload"
              :max-count="1"
              accept="image/*"
            >
              <div v-if="fileList.length < 1">
                <PlusOutlined />
                <div style="margin-top: 8px">上传</div>
              </div>
            </a-upload>
          </div>

          <div class="daisy-modal-action">
            <button type="submit" class="daisy-btn daisy-btn-primary" :class="{'daisy-loading': loading}">提交</button>
            <button type="button" class="daisy-btn" @click="closeCampModal">取消</button>
          </div>
        </form>
      </div>
    </div>
  </dialog>

  <dialog id="camp_delete_confirm" class="daisy-modal">
    <div class="daisy-modal-box">
      <h3 class="text-lg font-bold">确认删除参与方</h3>
      <div class="mt-3 gaea-dark:text-gray-300">
        <p>此操作将删除该参与方，并可能不可恢复。</p>
        <p class="mt-2">参与方：{{ pendingDeleteRecord?.campName || pendingDeleteRecord?.campSig || '未知' }}</p>
      </div>
      <div class="daisy-modal-action mt-6">
        <button type="button" class="daisy-btn daisy-btn-error" @click="confirmDeleteCamp">确认删除</button>
        <button type="button" class="daisy-btn" @click="closeDeleteConfirm">取消</button>
      </div>
    </div>
  </dialog>
</template>

<script setup>
import { ref, computed, onMounted } from 'vue'
import { PlusOutlined } from '@ant-design/icons-vue'
import { message } from 'ant-design-vue'
import DataPagination from '../../components/Common/DataPagination.vue'
import { getAllCamp ,uploadFile,saveCampAgent,updateCampAgent,deleteCampByCampId } from '../../utils/api.js'
import deepCopy from '/public/js/deepCopy.js'

const loading = ref(false)
const dataSource = ref([])
const columns = ref([
  { title: '参与方名称', dataIndex: 'campName', key: 'campName' },
  { title: '徽章', dataIndex: 'campIcon', key: 'campIcon' },
  { title: '操作', key: 'actions' }
])

const current = ref(1)
const pageSize = ref(10)
const total = ref(0)
const pagedData = computed(() => {
  const start = (current.value - 1) * pageSize.value
  return dataSource.value.slice(start, start + pageSize.value)
})

const campTitle = ref('新增参与方')
const isEditMode = ref(false)
const campForm = ref({ isLeader: false, campName: '', campColor: '#ff0000', color: { color: '#ff0000', colorX: 0, colorY: 0 }, campIcon: '', campSig: '' })
const campErrors = ref({ campName: '' })
const clearErrors = () => { campErrors.value = { campName: '' } }
const validateField = (field) => {
  const v = campForm.value[field]
  if (field === 'campName') { campErrors.value.campName = v ? '' : '请输入参与方名称'; return !!v }
  return true
}
const validateAll = () => { return validateField('campName') }

const uploadingIcon = ref(false)
const fileList = ref([])
const beforeUpload = (file) => {
  const formData = new FormData()
  formData.append('file', file)
  uploadingIcon.value = true
  uploadFile(formData).then(res => {
    if (res?.code === 200 && res?.data) {
      campForm.value.campIcon = res.data
      fileList.value = [{ uid: String(Date.now()), name: file.name, url: res.data }]
      message.success('徽章上传成功')
    } else {
      message.error(res?.message || '徽章上传失败')
    }
  }).catch(() => {
    message.error('徽章上传异常')
  }).finally(() => {
    uploadingIcon.value = false
  })
  return false
}

const onColorInput = () => {
  if (!campForm.value.color) { campForm.value.color = {} }
  campForm.value.color.color = campForm.value.campColor
}

const openAddCampModal = () => {
  isEditMode.value = false
  campTitle.value = '新增参与方'
  campForm.value = { isLeader: false, campName: '', campColor: '#ff0000', color: { color: '#ff0000', colorX: 0, colorY: 0 }, campIcon: '', campSig: '' }
  fileList.value = []; clearErrors()
  document.getElementById('camp_add_modal').showModal()
}
const openEditCampModal = (record) => {
  isEditMode.value = true
  campTitle.value = '编辑参与方'
  campForm.value = { isLeader: !!record.isLeader, campName: record.campName || '', campColor: record.campColor || '#ff0000', color: record.color || { color: '#ff0000', colorX: 0, colorY: 0 }, campIcon: record.campIcon || '', campSig: record.campSig || '' }
  fileList.value = campForm.value.campIcon ? [{ uid: campForm.value.campIcon, name: campForm.value.campIcon, url: campForm.value.campIcon }] : []
  clearErrors()
  document.getElementById('camp_add_modal').showModal()
}
const closeCampModal = () => { document.getElementById('camp_add_modal').close() }

const handleSubmitCamp = async () => {
  if (!validateAll()) { message.error('请完善必填项'); return }
  loading.value = true
  try {
    const payload = deepCopy(campForm.value)
    if (isEditMode.value) {
      const res = await updateCampAgent(payload)
      if (res?.code === 200) { message.success(res?.message || '修改成功'); closeCampModal(); getCampsList() } else { message.error(res?.message || '修改失败') }
    } else {
      delete payload.campSig
      const res = await saveCampAgent(payload)
      if (res?.code === 200) { message.success(res?.message || '新增成功'); closeCampModal(); getCampsList() } else { message.error(res?.message || '新增失败') }
    }
  } catch {
    message.error('提交异常')
  } finally {
    loading.value = false
  }
}

const pendingDeleteRecord = ref(null)
const openDeleteConfirm = (record) => { pendingDeleteRecord.value = record; document.getElementById('camp_delete_confirm').showModal() }
const closeDeleteConfirm = () => { document.getElementById('camp_delete_confirm').close(); pendingDeleteRecord.value = null }
const confirmDeleteCamp = async () => {
  if (!pendingDeleteRecord.value) return
  try {
    const res = await deleteCampByCampId({ campSig: pendingDeleteRecord.value.campSig })
    if (res?.code === 200) { message.success(res?.message || '删除成功'); getCampsList() } else { message.error(res?.message || '删除失败') }
  } catch {
    message.error('删除异常')
  } finally {
    closeDeleteConfirm()
  }
}

const getCampsList = async () => {
  try {
    const res = await getAllCamp()
    if (res?.code === 200) {
      const list = Array.isArray(res.data) ? res.data : (Array.isArray(res.data?.content) ? res.data.content : [])
      dataSource.value = list
      total.value = list.length
    } else {
      message.error(res?.message || '获取参与方失败')
    }
  } catch {
    message.error('加载参与方异常')
  }
}

const handlePageChange = ({ page, pageSize: size }) => { current.value = page; pageSize.value = size }

onMounted(getCampsList)
</script>

<style lang="scss" scoped>
.show-color { display: inline-block; width: 50px; height: 25px; margin-left: 12px; vertical-align: middle; box-shadow: 0 0 8px #b8b7b7; border-radius: 4px; }
</style>
