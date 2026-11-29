<template>
  <div class="w-full min-h-screen p-8 bg-white gaea-dark:bg-gray-900" style="overflow-y: auto;height: 100vh;">
    <div class="container mx-auto">
      <h2 class="text-2xl font-bold mb-6">租户管理</h2>

      <!-- 筛选与操作区域 -->
      <div class="rounded-lg shadow-md p-6 mb-6 bg-white gaea-dark:bg-gray-800">
        <div class="flex flex-wrap items-end gap-4">
          <!-- 搜索：租户名称 -->
          <div>
            <label class="block text-gray-700 font-medium mb-2">租户名称</label>
            <input 
              v-model="searchTenantName" 
              type="text" 
              class="daisy-input" 
              placeholder="请输入租户名称"
              style="outline: none;"
            />
          </div>


          <!-- 查询按钮 -->
          <div>
            <button @click="handleSearch" class="daisy-btn daisy-btn-primary">
              <i class="fas fa-search"></i>查询
            </button>
          </div>

          <!-- 新增按钮 -->
          <div class="ml-auto">
            <button 
              class="daisy-btn daisy-btn-primary" 
              @click="openAddTenantModal"
            >
              <i class="fas fa-plus"></i>新增租户
            </button>
          </div>
        </div>
      </div>

      <!-- 表格区域（daisyUI） -->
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
              <tr v-for="(record, index) in tenants" :key="index" class="hover:bg-gray-50 gaea-dark:hover:bg-gray-700">
                <td v-for="col in columns" :key="col.key" class="px-6 py-4 whitespace-nowrap gaea-dark:text-gray-400">
                  <!-- 操作列 -->
                  <template v-if="col.key === 'actions'">
                    <div class="flex justify-center flex-wrap gap-2">
                      <!-- 同步 gitLab（当未同步时显示） -->
                      <button v-if="!getTenantGitlabSync(record)" class="daisy-btn daisy-btn-outline daisy-btn-sm" @click="handleCreateGitGroup(record)">
                        同步gitLab
                      </button>

                      <!-- 编辑（enable 或 builtIn 时禁用） -->
                      <button class="daisy-btn daisy-btn-outline daisy-btn-sm" :disabled="isEnabled(record) || record.builtIn" @click="editorDia(record)">
                        编辑
                      </button>

                      <!-- 注销 / 激活（根据删除状态切换显示，builtIn 时禁用） -->
                      <template v-if="!isDeleted(record)">
                        <button class="daisy-btn daisy-btn-outline daisy-btn-sm daisy-btn-error" :disabled="record.builtIn" @click="deleteUser(record)">
                          注销
                        </button>
                      </template>
                      <template v-else>
                        <button class="daisy-btn daisy-btn-outline daisy-btn-sm" :disabled="record.builtIn" @click="actTenant(record)">
                          激活
                        </button>
                      </template>

                      <!-- 启用 / 禁用（根据启用状态切换显示） -->
                      <button v-if="!isEnabled(record)" class="daisy-btn daisy-btn-outline daisy-btn-sm" @click="editorEnable(record,true)">
                        启用
                      </button>
                      <button v-else class="daisy-btn daisy-btn-outline daisy-btn-sm" @click="editorEnable(record,false)">
                        禁用
                      </button>
                    </div>
                  </template>
                  <!-- 是否启用列（标签显示） -->
                  <template v-else-if="col.key === 'isEnable'">
                    <span class="daisy-badge daisy-badge-soft"
                          :class="isEnabled(record) ? 'daisy-badge-success' : 'daisy-badge-error'">
                      {{ isEnabled(record) ? '启用' : '未启用' }}
                    </span>
                  </template>
                  <!-- 是否同步gitLab列（标签显示） -->
                  <template v-else-if="col.key === 'gitLabGroupId'">
                    <span class="daisy-badge daisy-badge-soft"
                          :class="getTenantGitlabSync(record) ? 'daisy-badge-success' : 'daisy-badge-error'">
                      {{ getTenantGitlabSync(record) ? '已同步' : '未同步' }}
                    </span>
                  </template>
                  <!-- 其他列 -->
                  <template v-else>
                    {{ record[col.dataIndex] }}
                  </template>
                </td>
              </tr>
              <tr v-if="tenants.length === 0">
                <td :colspan="columns.length" class="text-center py-8">
                  <div class="flex flex-col items-center justify-center">
                    <p class="gaea-dark:text-gray-300">暂无租户数据</p>
                  </div>
                </td>
              </tr>
            </tbody>
          </table>
        </div>
      </div>
      <!-- 分页组件 -->
      <DataPagination 
        v-model:current="current" 
        v-model:pageSize="pageSize" 
        :total="total" 
        :pageSizeOptions="[10, 20, 50]" 
        @change="handlePageChange"
      />
    </div>
  </div>

  <!-- 新增租户模态框（Daisy UI） -->
  <dialog id="tenant_add_modal" class="daisy-modal">
    <div class="daisy-modal-box">
      <h3 class="text-lg font-bold">{{ tenantTitle }}</h3>
      <div class="mt-4">
        <form @submit.prevent="handleSubmitTenant">
          <!-- 上传 GeoJson Zip -->
          <div class="daisy-form-control mb-4">
            <label class="daisy-label">
              <span class="daisy-label-text daisy-text-base-content">上传GeoJson文件（.zip）</span>
            </label>
            <input 
              type="file" 
              accept=".zip" 
              class="daisy-file-input daisy-file-input-bordered w-full"
              @change="onGeoJsonChange"
            />
            <div v-if="fileList.length" class="mt-2 flex items-center gap-2">
              <span class="text-sm gaea-dark:text-gray-300">{{ fileList[0]?.name }}</span>
              <button type="button" class="daisy-btn daisy-btn-outline daisy-btn-sm" @click="uploadRemove">移除</button>
              <button type="button" class="daisy-btn daisy-btn-primary daisy-btn-sm" :class="{'daisy-loading': geoUploading}" @click="uploadGeoJson">上传</button>
            </div>
            <p v-if="geoError" class="mt-1 text-red-600 text-sm">{{ geoError }}</p>
            <p v-if="geoUploadedUrl" class="mt-1 text-green-600 text-sm">上传成功：{{ geoUploadedUrl }}</p>
          </div>
          <!-- 租户名称 -->
          <div class="daisy-form-control mb-4">
            <label class="daisy-label">
              <span class="daisy-label-text daisy-text-base-content">租户名称 <span class="text-red-500">*</span></span>
            </label>
            <input 
              v-model="addTenantForm.tenantName" 
              :class="['daisy-input daisy-input-bordered w-full', tenantErrors.tenantName ? 'border-red-500 focus:border-red-600' : '']"
              @blur="validateField('tenantName')"
              placeholder="请输入租户名称"
            />
            <p v-if="tenantErrors.tenantName" class="mt-1 text-red-600 text-sm">{{ tenantErrors.tenantName }}</p>
          </div>
          <!-- 租户编号 -->
          <div class="daisy-form-control mb-4">
            <label class="daisy-label">
              <span class="daisy-label-text daisy-text-base-content">租户号 <span class="text-red-500">*</span></span>
            </label>
            <input 
              v-model="addTenantForm.tenantId" 
              :class="['daisy-input daisy-input-bordered w-full', tenantErrors.tenantId ? 'border-red-500 focus:border-red-600' : '']"
              @blur="validateField('tenantId')"
              placeholder="请输入租户编号"
            />
            <p v-if="tenantErrors.tenantId" class="mt-1 text-red-600 text-sm">{{ tenantErrors.tenantId }}</p>
          </div>
          <!-- 系统名称 -->
          <div class="daisy-form-control mb-4">
            <label class="daisy-label">
              <span class="daisy-label-text daisy-text-base-content">系统名称 <span class="text-red-500">*</span></span>
            </label>
            <input 
              v-model="addTenantForm.systemName" 
              :class="['daisy-input daisy-input-bordered w-full', tenantErrors.systemName ? 'border-red-500 focus:border-red-600' : '']"
              @blur="validateField('systemName')"
              placeholder="请输入系统名称"
            />
            <p v-if="tenantErrors.systemName" class="mt-1 text-red-600 text-sm">{{ tenantErrors.systemName }}</p>
          </div>

          <!-- 是否使用阵营模板 -->
          <div class="daisy-form-control mb-4">
            <label class="daisy-label cursor-pointer flex items-center gap-2">
              <span class="daisy-label-text daisy-text-base-content">是否使用参与方</span>
              <input type="checkbox" class="daisy-toggle" v-model="addTenantForm.campStatus" />
            </label>
          </div>
          <!-- DOE最大运行数量 -->
          <div class="daisy-form-control mb-4">
            <label class="daisy-label">
              <span class="daisy-label-text daisy-text-base-content">DOE最大运行数量 <span class="text-red-500">*</span></span>
            </label>
            <input 
              type="number"
              min="1"
              v-model.number="addTenantForm.doeMaxRunNum"
              :class="['daisy-input daisy-input-bordered w-full', tenantErrors.doeMaxRunNum ? 'border-red-500 focus:border-red-600' : '']"
              @blur="validateField('doeMaxRunNum')"
              placeholder="请输入DOE最大运行数量"
            />
            <p v-if="tenantErrors.doeMaxRunNum" class="mt-1 text-red-600 text-sm">{{ tenantErrors.doeMaxRunNum }}</p>
          </div>
          <!-- 首页图片上传 -->
          <div class="daisy-form-control mb-4">
            <label class="daisy-label">
              <span class="daisy-label-text daisy-text-base-content">首页图片</span>
            </label>
            <input 
              type="file" 
              accept="image/*" 
              class="daisy-file-input daisy-file-input-bordered w-full"
              @change="handleHomePageFileChange"
            />
            <div v-if="homePagePreviewUrl" class="mt-2">
              <img :src="homePagePreviewUrl" alt="预览" class="max-h-32 rounded" />
            </div>
          </div>

          <div class="daisy-modal-action">
            <button type="submit" 
              class="daisy-btn daisy-btn-primary"
              :class="{'daisy-loading': addLoading}"
            >
              提交
            </button>
            <button 
              type="button" 
              class="daisy-btn" 
              @click="closeAddTenantModal"
            >
              取消
            </button>
          </div>
        </form>
      </div>
    </div>
  </dialog>
  
  <!-- 注销确认模态框（Daisy UI） -->
  <dialog id="tenant_delete_confirm" class="daisy-modal">
    <div class="daisy-modal-box">
      <h3 class="text-lg font-bold">确认注销租户</h3>
      <div class="mt-3 gaea-dark:text-gray-300">
        <p>此操作将注销该租户，可能不可恢复。</p>
        <p class="mt-2">租户：{{ (pendingDeleteRecord && (pendingDeleteRecord.tenantName || pendingDeleteRecord.tenantId || pendingDeleteRecord.id)) || '未知' }}</p>
      </div>
      <div class="daisy-modal-action mt-6">
        <button type="button" class="daisy-btn daisy-btn-error" @click="confirmDeleteTenant">确认注销</button>
        <button type="button" class="daisy-btn" @click="closeDeleteConfirm">取消</button>
      </div>
    </div>
  </dialog>
</template>

<script setup>
import { ref, onMounted } from 'vue'
import { message } from 'ant-design-vue'
import DataPagination from '../../components/Common/DataPagination.vue'
import { findAllTenant, activateTenant, deleteTenant, updateTenant, createGitGroup, uploadFile } from '../../utils/api.js'

const loading = ref(false)
const tenants = ref([])
const columns = ref([
  { title: '租户号', dataIndex: 'tenantId', key: 'tenantId' },
  { title: '租户名称', dataIndex: 'tenantName', key: 'tenantName' },
  { title: '系统名称', dataIndex: 'systemName', key: 'systemName' },
  { title: '是否启用', dataIndex: 'isEnable', key: 'isEnable' },
  { title: '是否同步gitLab', dataIndex: 'gitLabGroupId', key: 'gitLabGroupId' },
  { title: '操作', key: 'actions' }
])

const rowKey = (row) => row.tenantId || row.id || row.key || JSON.stringify(row)

// 分页
const current = ref(1)
const pageSize = ref(10)
const total = ref(0)

// 适配分页结构：Array 或 {content,totalElements}
const normalizePaged = (resp) => {
  const d = resp?.data !== undefined ? resp.data : resp
  const content = Array.isArray(d?.content) ? d.content : (Array.isArray(d?.records) ? d.records : (Array.isArray(d?.list) ? d.list : (Array.isArray(d) ? d : [])))
  const totalElements = typeof d?.totalElements === 'number' ? d.totalElements : (typeof d?.total === 'number' ? d.total : (Array.isArray(content) ? content.length : 0))
  return { content, totalElements }
}

const searchTenantName = ref('')

const loadTenants = async () => {
  loading.value = true
  try {
    const params = { pageNum: current.value, pageSize: pageSize.value, tenantName: searchTenantName.value || '' }
    const res = await findAllTenant(params)
    if (res?.code === 200) {
      const { content, totalElements } = normalizePaged(res)
      tenants.value = content
      total.value = totalElements
    } else {
      message.error(res?.message || '获取租户列表失败')
    }
  } catch (e) {
    console.error(e)
    message.error('加载租户列表异常')
  } finally {
    loading.value = false
  }
}

const handleSearch = () => {
  current.value = 1
  loadTenants()
}

const handleActivate = async (record) => {
  const tenantId = record.tenantId || record.id
  if (!tenantId) return message.warning('未找到租户ID，无法激活')
  try {
    const res = await activateTenant({ tenantId })
    if (res?.code === 200) {
      message.success('租户激活成功')
      loadTenants()
    } else {
      message.error(res?.message || '租户激活失败')
    }
  } catch (e) {
    console.error(e)
    message.error('租户激活异常')
  }
}

const handleDelete = async (record) => {
  const tenantId = record.tenantId || record.id
  if (!tenantId) return message.warning('未找到租户ID，无法删除')
  try {
    const res = await deleteTenant({ id: tenantId })
    if (res?.code === 200) {
      message.success('租户删除成功')
      loadTenants()
    } else {
      message.error(res?.message || '租户删除失败')
    }
  } catch (e) {
    console.error(e)
    message.error('租户删除异常')
  }
}

onMounted(loadTenants)

// 分页变更
const handlePageChange = ({ page }) => {
  current.value = page
  loadTenants()
}

// 新增/编辑租户（Daisy 表单模型）
const addTenantForm = ref({ tenantName: '', tenantId: '', systemName: '', isEnable: false, campStatus: false, doeMaxRunNum: 1, homePagePic: '' })
const addLoading = ref(false)
const tenantTitle = ref('新增租户')
const isEditMode = ref(false)

// 必填校验错误消息
const tenantErrors = ref({ tenantName: '', tenantId: '', systemName: '', doeMaxRunNum: '' })
const clearErrors = () => {
  tenantErrors.value = { tenantName: '', tenantId: '', systemName: '', doeMaxRunNum: '' }
}
const validateField = (field) => {
  const value = addTenantForm.value[field]
  switch (field) {
    case 'tenantName':
      tenantErrors.value.tenantName = value ? '' : '请输入租户名称'
      return !tenantErrors.value.tenantName
    case 'tenantId':
      tenantErrors.value.tenantId = value ? '' : '请输入租户编号'
      return !tenantErrors.value.tenantId
    case 'systemName':
      tenantErrors.value.systemName = value ? '' : '请输入系统名称'
      return !tenantErrors.value.systemName
    case 'doeMaxRunNum': {
      const num = Number(value)
      const valid = Number.isFinite(num) && Number.isInteger(num) && num >= 1
      tenantErrors.value.doeMaxRunNum = valid ? '' : '请输入不小于 1 的整数'
      return valid
    }
    default:
      return true
  }
}
const validateAll = () => {
  const fields = ['tenantName', 'tenantId', 'systemName', 'doeMaxRunNum']
  let ok = true
  fields.forEach((f) => { if (!validateField(f)) ok = false })
  return ok
}

// GeoJson Zip 选择/上传（对齐 Admin：fileList、beforeUpload、uploadRemove 命名）
const fileList = ref([])
const geoError = ref('')
const geoUploading = ref(false)
const geoUploadedUrl = ref('')
const uploadRemove = () => {
  fileList.value = []
  geoError.value = ''
  geoUploadedUrl.value = ''
}
const beforeUpload = (file) => {
  const isZip = file?.name?.toLowerCase().endsWith('.zip')
  if (!isZip) {
    message.error('请上传 .zip 格式的GeoJson文件')
    geoError.value = '请上传 .zip 格式的GeoJson文件'
    return false
  }
  fileList.value = [{ uid: Date.now(), name: file.name, file }]
  geoError.value = ''
  return false
}
const onGeoJsonChange = (e) => {
  const file = e?.target?.files?.[0]
  if (!file) return
  beforeUpload(file)
}
const uploadGeoJson = async () => {
  if (!fileList.value.length) return message.warning('请先选择GeoJson Zip')
  geoUploading.value = true
  try {
    const formData = new FormData()
    formData.append('file', fileList.value[0].file)
    const res = await uploadFile(formData)
    if (res?.code === 200 && res?.data) {
      geoUploadedUrl.value = res.data
      message.success('GeoJson上传成功')
    } else {
      message.error(res?.message || 'GeoJson上传失败')
    }
  } catch (e) {
    console.error(e)
    message.error('GeoJson上传异常')
  } finally {
    geoUploading.value = false
  }
}

// 首页图片选择/预览
const homePagePicFile = ref(null)
const homePagePreviewUrl = ref('')
const handleHomePageFileChange = (e) => {
  const file = e?.target?.files?.[0]
  if (!file) return
  if (!file.type?.startsWith('image/')) {
    message.error('请上传图片文件')
    return
  }
  homePagePicFile.value = file
  homePagePreviewUrl.value = URL.createObjectURL(file)
}
const uploadHomePagePic = async () => {
  if (!homePagePicFile.value) return message.warning('请先选择图片文件')
  try {
    const formData = new FormData()
    formData.append('file', homePagePicFile.value)
    const res = await uploadFile(formData)
    if (res?.code === 200 && res?.data) {
      addTenantForm.value.homePagePic = res.data
      message.success('首页图片上传成功')
    } else {
      message.error(res?.message || '首页图片上传失败')
    }
  } catch (e) {
    console.error(e)
    message.error('首页图片上传异常')
  }
}

const openAddTenantModal = () => {
  isEditMode.value = false
  tenantTitle.value = '新增租户'
  addTenantForm.value = { tenantName: '', tenantId: '', systemName: '', isEnable: false, campStatus: false, doeMaxRunNum: 1, homePagePic: '' }
  homePagePicFile.value = null
  homePagePreviewUrl.value = ''
  clearErrors()
  uploadRemove()
  document.getElementById('tenant_add_modal').showModal()
}

const openEditTenantModal = (record) => {
  isEditMode.value = true
  tenantTitle.value = '编辑租户'
  addTenantForm.value = {
    tenantName: record.tenantName || '',
    tenantId: record.tenantId || record.id || '',
    systemName: record.systemName || '',
    isEnable: !!(record.isEnable !== undefined ? record.isEnable : record.enable),
    campStatus: !!record.campStatus,
    doeMaxRunNum: Number(record.doeMaxRunNum || 1),
    homePagePic: record.homePagePic || ''
  }
  homePagePicFile.value = null
  homePagePreviewUrl.value = addTenantForm.value.homePagePic || ''
  clearErrors()
  uploadRemove()
  document.getElementById('tenant_add_modal').showModal()
}

const closeAddTenantModal = () => {
  document.getElementById('tenant_add_modal').close()
}

const handleSubmitTenant = async () => {
  clearErrors()
  if (!validateAll()) {
    return message.error('请完善必填项')
  }
  addLoading.value = true
  try {
    const api = updateTenant
    const payload = {
      tenantId: addTenantForm.value.tenantId,
      tenantName: addTenantForm.value.tenantName,
      systemName: addTenantForm.value.systemName,
      isEnable: !!addTenantForm.value.isEnable,
      campStatus: !!addTenantForm.value.campStatus,
      doeMaxRunNum: Number(addTenantForm.value.doeMaxRunNum),
      homePagePic: addTenantForm.value.homePagePic || ''
    }
    const res = await api(payload)
    if (res?.code === 200) {
      message.success(isEditMode.value ? '编辑租户成功' : '新增租户成功')
      closeAddTenantModal()
      loadTenants()
    } else {
      message.error(res?.message || (isEditMode.value ? '编辑租户失败' : '新增租户失败'))
    }
  } catch (e) {
    console.error(e)
    message.error(isEditMode.value ? '编辑租户异常' : '新增租户异常')
  } finally {
    addLoading.value = false
  }
}

// 判断租户是否已同步 GitLab（兼容常见字段）
const getTenantGitlabSync = (record) => {
  return !!(record.gitLabGroupId || record.gitlabGroupId || record.gitGroupId)
}

// 适配启用字段：支持 isEnable 和 enable
const isEnabled = (record) => {
  if (record == null) return false
  return record.isEnable !== undefined ? !!record.isEnable : !!record.enable
}

// 适配删除状态字段：支持 delete / deleted / isDelete
const isDeleted = (record) => {
  if (record == null) return false
  return !!(record.delete || record.deleted || record.isDelete)
}

// 同步 GitLab 用户组
const handleCreateGitGroup = async (record) => {
  const tenantId = record.tenantId || record.id
  if (!tenantId) return message.warning('未找到租户ID，无法同步gitLab')
  try {
    const res = await createGitGroup({ tenantId, tenantName: record.tenantName, systemName: record.systemName })
    if (res?.code === 200) {
      message.success('同步gitLab成功')
      loadTenants()
    } else {
      message.error(res?.message || '同步gitLab失败')
    }
  } catch (e) {
    console.error(e)
    message.error('同步gitLab异常')
  }
}

// 编辑对话框（Daisy 弹窗）
const editorDia = (record) => {
  openEditTenantModal(record)
}

// 注销租户（对齐 Admin 的 deleteUser）
// 确认弹窗状态
const pendingDeleteRecord = ref(null)
const openDeleteConfirm = (record) => {
  pendingDeleteRecord.value = record
  const dlg = document.getElementById('tenant_delete_confirm')
  if (dlg && typeof dlg.showModal === 'function') dlg.showModal()
}
const closeDeleteConfirm = () => {
  const dlg = document.getElementById('tenant_delete_confirm')
  if (dlg && typeof dlg.close === 'function') dlg.close()
  pendingDeleteRecord.value = null
}
const confirmDeleteTenant = async () => {
  const record = pendingDeleteRecord.value
  const tenantId = record?.tenantId || record?.id
  if (!tenantId) {
    message.warning('未找到租户ID，无法注销')
    return closeDeleteConfirm()
  }
  try {
    const res = await deleteTenant({ id: tenantId })
    if (res?.code === 200) {
      message.success('租户已注销')
      closeDeleteConfirm()
      loadTenants()
    } else {
      message.error(res?.message || '租户注销失败')
    }
  } catch (e) {
    console.error(e)
    message.error('租户注销异常')
  }
}
// 点击“注销”时先弹出确认框
const deleteUser = (record) => {
  openDeleteConfirm(record)
}

// 激活租户（对齐 Admin 的 actTenant）
const actTenant = async (record) => {
  await handleActivate(record)
}

// 启用/禁用租户（对齐 Admin 的 editorEnable）
const editorEnable = async (record, flag) => {
  const tenantId = record.tenantId || record.id
  if (!tenantId) return message.warning('未找到租户ID，无法更新启用状态')
  try {
    const payload = {
      tenantId,
      tenantName: record.tenantName,
      systemName: record.systemName,
      isEnable: flag
    }
    const res = await updateTenant(payload)
    if (res?.code === 200) {
      message.success(flag ? '启用成功' : '禁用成功')
      loadTenants()
    } else {
      message.error(res?.message || (flag ? '启用失败' : '禁用失败'))
    }
  } catch (e) {
    console.error(e)
    message.error(flag ? '启用异常' : '禁用异常')
  }
}
</script>

<style scoped>
</style>