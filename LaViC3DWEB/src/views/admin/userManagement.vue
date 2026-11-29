<template>
  <div class="w-full min-h-screen p-8 bg-white gaea-dark:bg-gray-900" style="overflow-y: auto;height: 100vh;">
    <div class="container mx-auto">
      <h2 class="text-2xl font-bold mb-6">用户管理</h2>
      <!-- 筛选与操作区域 -->
      <div class="rounded-lg shadow-md p-6 mb-6 bg-white gaea-dark:bg-gray-800">
        <div class="flex flex-wrap items-end gap-4">
          <!-- 用户名查询 -->
          <div>
            <label class="block text-gray-700 font-medium mb-2">用户名</label>
            <input 
              v-model="searchName" 
              type="text" 
              class="daisy-input" 
              placeholder="请输入用户名"
              style="outline: none;"
              @input="handleSearch"
            />
          </div>
          <!-- 租户筛选 -->
          <div>
            <label class="block text-gray-700 font-medium mb-2">所属租户</label>
            <select v-model="selectedTenantId" class="daisy-select daisy-select-bordered w-64" @change="handleTenantChange">
              <option value="">全部租户</option>
              <option v-for="t in tenantOptions" :key="t.tenantId || t.id" :value="t.tenantId || t.id">
                {{ t.tenantName || t.name || (t.tenantId || t.id) }}
              </option>
            </select>
          </div>

          

          <div class="ml-auto">
            <button 
              class="daisy-btn daisy-btn-primary" 
              @click="openAddUserModal"
            >
              <i class="fas fa-plus"></i>新增用户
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
              <tr v-for="(record, index) in users" :key="index" class="hover:bg-gray-50 gaea-dark:hover:bg-gray-700">
                <td v-for="col in columns" :key="col.key" class="px-6 py-4 whitespace-nowrap gaea-dark:text-gray-400">
                  <!-- 操作列 -->
                  <template v-if="col.key === 'actions'">
                    <div class="flex justify-center gap-2">
                      <!-- 编辑：始终显示，进入编辑弹窗 -->
                      <button 
                        class="daisy-btn daisy-btn-outline daisy-btn-sm" 
                        @click="handleEdit(record)"
                      >编辑</button>
                      <!-- 同步GitLab：仅在未同步时显示 -->
                      <button 
                        v-if="!getGitlabSync(record)"
                        class="daisy-btn daisy-btn-outline daisy-btn-sm" 
                        @click="handleSyncGitLab(record)"
                      >同步GitLab</button>
                      <!-- 注销：仅在未注销时显示 -->
                      <button 
                        v-if="!record.isDel"
                        class="daisy-btn daisy-btn-outline daisy-btn-sm daisy-btn-error" 
                        @click="handleDeactivate(record)"
                      >注销</button>
                      <!-- 激活：仅在已注销时显示 -->
                      <button 
                        v-else
                        class="daisy-btn daisy-btn-outline daisy-btn-sm" 
                        @click="handleActivate(record)"
                      >激活</button>
                      <!-- 重置密码：始终可用 -->
                      <button class="daisy-btn daisy-btn-outline daisy-btn-sm" @click="handleResetPassword(record)">重置密码</button>
                    </div>
                  </template>
                  <!-- 是否同步gitLab列（标签显示） -->
                  <template v-else-if="col.key === 'gitLabUserId'">
                    <span class="daisy-badge daisy-badge-soft"
                          :class="getGitlabSync(record) ? 'daisy-badge-success' : 'daisy-badge-error'">
                      {{ getGitlabSync(record) ? '已同步' : '未同步' }}
                    </span>
                  </template>
                  <!-- 用户名列：显示名称 + 注销标签 -->
                  <template v-else-if="col.key === 'username'">
                    <span style="display: inline-block;padding-right: 5px;">{{ record.name }}</span>
                    <a-tag v-if="record.isDel" color="red">已注销</a-tag>
                  </template>
                  <!-- 其他列 -->
                  <template v-else>
                    {{ record[col.dataIndex] }}
                  </template>
                </td>
              </tr>
              <tr v-if="users.length === 0">
                <td :colspan="columns.length" class="text-center py-8">
                  <div class="flex flex-col items-center justify-center">
                    <p class="gaea-dark:text-gray-300">暂无用户数据</p>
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
      <!-- 新增用户模态框（DaisyUI） -->
      <dialog id="user_add_modal" class="daisy-modal">
        <div class="daisy-modal-box max-w-2xl">
          <h3 class="text-lg font-bold">{{ userTitle }}</h3>
          <div class="mt-4">
            <form @submit.prevent="handleOk">
              <!-- 选择租户（多选） 使用 Ant Design Select -->
              <div class="daisy-form-control mb-4">
                <label class="daisy-label">
                  <span class="daisy-label-text daisy-text-base-content">所属租户</span>
                  <span class="text-error">*</span>
                </label>
                <a-style-provider hash-priority="high">
                  <a-select 
                    v-model:value="userDialogForm.tenant" 
                    mode="multiple" 
                    style="width: 100%;"
                    placeholder="请选择租户"
                    :getPopupContainer="node => node.parentNode"
                    @change="onTenantSelectChange"
                  >
                    <a-select-option v-for="item in tenantList" :key="item.tenantId" :value="item.tenantId">{{ item.tenantName }}</a-select-option>
                  </a-select>
                </a-style-provider>
                <label v-if="formErrors.tenant" class="daisy-label">
                  <span class="daisy-label-text-alt text-error">请选择租户</span>
                </label>
              </div>

              <!-- 用户名（必填） -->
              <div class="daisy-form-control mb-4">
                <label class="daisy-label">
                  <span class="daisy-label-text daisy-text-base-content">用户名</span>
                  <span class="text-error">*</span>
                </label>
                <input v-model="userDialogForm.username" class="daisy-input daisy-input-bordered w-full" placeholder="请输入用户名" @input="formErrors.username = false" />
                <label v-if="formErrors.username" class="daisy-label">
                  <span class="daisy-label-text-alt text-error">请输入用户名</span>
                </label>
              </div>

              <!-- 密码（新增时显示，必填） -->
              <div class="daisy-form-control mb-4" v-if="userTitle !== '编辑用户'">
                <label class="daisy-label">
                  <span class="daisy-label-text daisy-text-base-content">密码</span>
                  <span class="text-error">*</span>
                </label>
                <input type="password" v-model="userDialogForm.password" class="daisy-input daisy-input-bordered w-full" placeholder="请输入初始密码" @input="formErrors.password = false" />
                <label v-if="formErrors.password" class="daisy-label">
                  <span class="daisy-label-text-alt text-error">请输入密码</span>
                </label>
              </div>

              <!-- 真实姓名 -->
              <div class="daisy-form-control mb-4">
                <label class="daisy-label">
                  <span class="daisy-label-text daisy-text-base-content">姓名</span>
                  <span class="text-error">*</span>
                </label>
                <input v-model="userDialogForm.realName" class="daisy-input daisy-input-bordered w-full" placeholder="请输入真实姓名" @input="formErrors.realName = false" />
                <label v-if="formErrors.realName" class="daisy-label">
                  <span class="daisy-label-text-alt text-error">请输入姓名</span>
                </label>
              </div>

              <!-- 邮箱 -->
              <div class="daisy-form-control mb-4">
                <label class="daisy-label">
                  <span class="daisy-label-text daisy-text-base-content">邮箱</span>
                  <span class="text-error">*</span>
                </label>
                <input v-model="userDialogForm.email" type="email" class="daisy-input daisy-input-bordered w-full" placeholder="请输入邮箱" @input="formErrors.email = false" />
                <label v-if="formErrors.email" class="daisy-label">
                  <span class="daisy-label-text-alt text-error">请输入有效邮箱</span>
                </label>
              </div>

              <!-- DOE最大并发数 -->
              <div class="daisy-form-control mb-4">
                <label class="daisy-label">
                  <span class="daisy-label-text daisy-text-base-content">DOE最大并发数</span>
                  <span class="text-error">*</span>
                </label>
                <input 
                  v-model.number="userDialogForm.doeMaxRunNum" 
                  type="number" min="1" :max="tenantMaxNum" 
                  class="daisy-input daisy-input-bordered w-full" 
                  @change="() => { handleInputCheck(); formErrors.doeMaxRunNum = false }" 
                  placeholder="请输入DOE最大并发数" />
                <label v-if="formErrors.doeMaxRunNum" class="daisy-label">
                  <span class="daisy-label-text-alt text-error">请输入有效的并发数</span>
                </label>
              </div>

              <!-- 用户角色（多选，必选） 使用 Ant Design Select -->
              <div class="daisy-form-control mb-4">
                <label class="daisy-label">
                  <span class="daisy-label-text daisy-text-base-content">用户角色</span>
                  <span class="text-error">*</span>
                </label>
                <a-style-provider hash-priority="high">
                  <a-select 
                    v-model:value="userDialogForm.userRoleId" 
                    mode="multiple" 
                    style="width: 100%;"
                    placeholder="请选择用户角色"
                    :getPopupContainer="node => node.parentNode"
                    @change="() => (formErrors.userRoleId = false)"
                  >
                    <a-select-option v-for="item in roleList" :key="item.id" :value="item.id">{{ item.name }}</a-select-option>
                  </a-select>
                </a-style-provider>
                <label v-if="formErrors.userRoleId" class="daisy-label">
                  <span class="daisy-label-text-alt text-error">请选择至少一个角色</span>
                </label>
              </div>

              <!-- 阵营模板（多选） 使用 Ant Design Select -->
              <div class="daisy-form-control mb-4">
                <label class="daisy-label">
                  <span class="daisy-label-text daisy-text-base-content">参与方</span>
                  <span class="text-error">*</span>
                </label>
                <a-style-provider hash-priority="high">
                  <a-select 
                    v-model:value="userDialogForm.campsdata" 
                    mode="multiple" 
                    allowClear
                    style="width: 100%;"
                    placeholder="请选择参与方"
                    :getPopupContainer="node => node.parentNode"
                    @change="formErrors.campsdata = false"
                  >
                    <a-select-option v-for="item in campsList" :key="item.campSig" :value="item.campSig">{{ item.campName }}</a-select-option>
                  </a-select>
                </a-style-provider>
                <label v-if="formErrors.campsdata" class="daisy-label">
                  <span class="daisy-label-text-alt text-error">请选择至少一个参与方</span>
                </label>
              </div>

              <div class="daisy-modal-action">
                <button type="button" class="daisy-btn daisy-btn-ghost" @click="handleCancel">取消</button>
                <button type="submit" class="daisy-btn daisy-btn-primary" :class="{'daisy-loading': modalLoading}">确定</button>
              </div>
            </form>
          </div>
        </div>
      </dialog>
    </div>
  </div>
</template>

<script setup>
import { ref, onMounted } from 'vue'
import { message, Modal } from 'ant-design-vue'
// 对齐 Admin 版本的接口模块（用户管理相关接口）
import { findAllTenant, getAllUser, addANewUser, deleteUserManage, activateUser, resetPassword, getAllRole, getAllCamp, createGitLabUser,editUserDetail } from '../../utils/api.js'
import DataPagination from '../../components/Common/DataPagination.vue'

const loading = ref(false)
const users = ref([])
const tenantOptions = ref([])
const selectedTenantId = ref('')
// 仅四列：用户名、用户角色、是否同步gitLab、操作
const columns = ref([
  { title: '用户名', dataIndex: 'username', key: 'username' },
  { title: '用户角色', dataIndex: 'roleName', key: 'roleName' },
  { title: '是否同步gitLab', dataIndex: 'gitLabUserId', key: 'gitLabUserId' },
  { title: '操作', key: 'actions' }
])

const rowKey = (row) => row.userId || row.id || row.key || JSON.stringify(row)

// 适配多种后端结构：Array 或 {content,totalElements}
const normalizePaged = (resp) => {
  const d = resp?.data !== undefined ? resp.data : resp
  const content = Array.isArray(d?.content) ? d.content : (Array.isArray(d?.records) ? d.records : (Array.isArray(d?.list) ? d.list : (Array.isArray(d) ? d : [])))
  const total = typeof d?.totalElements === 'number' ? d.totalElements : (typeof d?.total === 'number' ? d.total : (Array.isArray(content) ? content.length : 0))
  return { content, total }
}

const searchName = ref('')

// 分页
const current = ref(1)
const pageSize = ref(10)
const total = ref(0)

const loadUsers = async () => {
  loading.value = true
  try {
    const params = { 
      pageNum: current.value, 
      pageSize: pageSize.value, 
      tenantId: selectedTenantId.value || '', 
      userName: searchName.value || ''
    }
    const res = await getAllUser(params)
    if (res?.code === 200) {
      const { content, total: _total } = normalizePaged(res)
      users.value = content
      total.value = _total
    } else {
      message.error(res?.message || '获取用户列表失败')
    }
  } catch (e) {
    console.error(e)
    message.error('加载用户列表异常')
  } finally {
    loading.value = false
  }
}

const handleSearch = () => {
  current.value = 1
  loadUsers()
}

const handleTenantChange = () => {
  current.value = 1
  loadUsers()
}

const getUserId = (record) => record.userId || record.id
const getRoleName = (record) => record.roleName || record.role || record.userRoleName || '-'
const getGitlabSync = (record) => {
  // 对齐 Admin：优先 gitLabUserId；兼容大小写与旧字段
  return !!(record.gitLabUserId || record.gitlabUserId || record.isGitLab || record.gitLabStore)
}

const handleActivate = async (record) => {
  const userId = getUserId(record)
  if (!userId) return message.warning('未找到用户ID，无法激活')
  try {
    const res = await activateUser({ userId })
    if (res?.code === 200) {
      message.success('用户激活成功')
      loadUsers()
    } else {
      message.error(res?.message || '用户激活失败')
    }
  } catch (e) {
    console.error(e)
    message.error('用户激活异常')
  }
}

const handleResetPassword = async (record) => {
  const userId = getUserId(record)
  if (!userId) return message.warning('未找到用户ID，无法重置密码')
  try {
    const res = await resetPassword({ userId })
    if (res?.code === 200) {
      const newPassword = res.data?.newPassword
      if (newPassword) {
        Modal.success({ title: '密码已重置', content: newPassword })
      } else {
        message.success('密码已重置')
      }
    } else {
      message.error(res?.message || '重置密码失败')
    }
  } catch (e) {
    console.error(e)
    message.error('重置密码异常')
  }
}

// 同步GitLab账号（未同步时可执行）
const handleSyncGitLab = async (record) => {
  if (getGitlabSync(record)) {
    return message.info('已同步GitLab，无需重复操作')
  }
  const userId = getUserId(record)
  try {
    const res = await createGitLabUser({ userId, username: record.username })
    if (res?.code === 200) {
      message.success('GitLab账号同步成功')
      loadUsers()
    } else {
      message.error(res?.message || 'GitLab账号同步失败')
    }
  } catch (e) {
    console.error(e)
    message.error('GitLab账号同步异常')
  }
}

// 注销（参考 Admin，调用后端删除接口实现注销）
const handleDeactivate = async (record) => {
  const userId = getUserId(record)
  if (!userId) return message.warning('未找到用户ID，无法注销')
  try {
    const res = await deleteUserManage({ userId })
    if (res?.code === 200) {
      message.success('用户已注销')
      loadUsers()
    } else {
      message.error(res?.message || '用户注销失败')
    }
  } catch (e) {
    console.error(e)
    message.error('用户注销异常')
  }
}

const loadTenantOptions = async () => {
  try {
    const res = await findAllTenant({})
    if (res?.code === 200) {
      const d = res?.data !== undefined ? res.data : res
      tenantOptions.value = Array.isArray(d) ? d : (Array.isArray(d?.list) ? d.list : (Array.isArray(d?.records) ? d.records : (Array.isArray(d?.content) ? d.content : [])))
    }
  } catch (e) {
    console.error(e)
  }
}

onMounted(async () => {
  await loadTenantOptions()
  await loadUsers()
})

// 新增用户（DaisyUI 模态框数据）
const userTitle = ref('新增用户')
const userDialogForm = ref({
  tenant: [],
  username: '',
  password: '',
  realName: '',
  email: '',
  doeMaxRunNum: 1,
  userRoleId: [],
  campsdata: []
})
const tenantList = ref([])
const roleList = ref([])
const campsList = ref([])
const tenantMaxNum = ref(9999)
const modalLoading = ref(false)
const formErrors = ref({
  tenant: false,
  username: false,
  password: false,
  realName: false,
  email: false,
  doeMaxRunNum: false,
  userRoleId: false,
  campsdata: false,
})

const openAddUserModal = async () => {
  userTitle.value = '新增用户'
  userDialogForm.value = { tenant: [], username: '', password: '', realName: '', email: '', doeMaxRunNum: 1, userRoleId: [], campsdata: [] }
  // 加载下拉数据
  await Promise.all([loadTenantList(), loadRoleList(), loadCampsList()])
  document.getElementById('user_add_modal').showModal()
}

const handleCancel = () => {
  document.getElementById('user_add_modal').close()
}

// 编辑用户：打开弹窗并填充当前记录
const editingUserId = ref(null)
const handleEdit = async (record) => {
  userTitle.value = '编辑用户'
  editingUserId.value = getUserId(record)
  // 加载下拉数据以防首次进入
  await Promise.all([loadTenantList(), loadRoleList(), loadCampsList()])
  userDialogForm.value = {
    tenant: Array.isArray(record.tenantId) ? record.tenantId : (record.tenantId ? [record.tenantId] : []),
    username: record.username || record.userName || '',
    password: '', // 编辑不填写密码
    realName: record.name || record.realName || '',
    email: record.email || '',
    doeMaxRunNum: typeof record.doeMaxRunNum === 'number' ? record.doeMaxRunNum : 1,
    userRoleId: Array.isArray(record.userRoleId) ? record.userRoleId : (record.userRoleId ? [record.userRoleId] : []),
    campsdata: Array.isArray(record.camps) ? record.camps : (Array.isArray(record.campsdata) ? record.campsdata : [])
  }
  document.getElementById('user_add_modal').showModal()
}

const handleOk = async () => {
  // 基本校验：新增用户所有字段必填
  const isValidEmail = (v) => /.+@.+\..+/.test(String(v || '').trim())

  formErrors.value.tenant = userDialogForm.value.tenant.length === 0
  formErrors.value.username = !userDialogForm.value.username
  formErrors.value.password = (userTitle.value !== '编辑用户') && !userDialogForm.value.password
  formErrors.value.realName = !userDialogForm.value.realName
  formErrors.value.email = !isValidEmail(userDialogForm.value.email)
  formErrors.value.doeMaxRunNum = !(Number(userDialogForm.value.doeMaxRunNum) >= 1)
  formErrors.value.userRoleId = userDialogForm.value.userRoleId.length === 0
  formErrors.value.campsdata = userDialogForm.value.campsdata.length === 0

  if (
    formErrors.value.tenant ||
    formErrors.value.username ||
    formErrors.value.password ||
    formErrors.value.realName ||
    formErrors.value.email ||
    formErrors.value.doeMaxRunNum ||
    formErrors.value.userRoleId ||
    formErrors.value.campsdata
  ) {
    message.error('请完善必填项')
    return
  }
  modalLoading.value = true
  try {
    const _ud = userDialogForm.value
    // 统一组装 payload（与 Admin 对齐）
    const basePayload = {
      name: _ud.realName,
      username: _ud.username,
      camps: _ud.campsdata,
      tenantId: _ud.tenant,
      agentIds: [],
      agentInstIds: [],
      agentPatternIds: [],
      aiHistoryIds: [],
      avatar: "",
      avatarBase64: "",
      birthday: [],
      createDept: "",
      createTime: "",
      createUser: "",
      email: _ud.email,
      doeMaxRunNum: _ud.doeMaxRunNum,
      entityIds: [],
      isDel: false,
      knowledgeBases: [],
      phone: "",
      realName: "",
      sex: "",
      simulationIds: [],
      systemRoleId: [],
      token: "",
      updateTime: "",
      updateUser: "",
      userRoleId: _ud.userRoleId,
      showProtocolStack: true,
      simulationLine: ["0","1","2","3","4","5","6","7","8","9","253","254","255","10","11","13","14","15","17","19","20","21"],
    }

    let res
    if (userTitle.value === '编辑用户') {
      // 编辑不传密码；附带 id 便于后端识别
      const payloadEdit = { ...basePayload, id: editingUserId.value, userId: editingUserId.value }
      res = await editUserDetail(payloadEdit)
    } else {
      // 新增需要密码
      const payloadAdd = { ...basePayload, password: _ud.password }
      res = await addANewUser(payloadAdd)
    }
    if (res?.code === 200) {
      message.success('新增用户成功')
      handleCancel()
      loadUsers()
    } else {
      message.error(res?.message || '新增用户失败')
    }
  } catch (e) {
    console.error(e)
    message.error('新增用户异常')
  } finally {
    modalLoading.value = false
  }
}

const handleCheckTenant = () => {
  // 这里可根据租户限制设置 tenantMaxNum；暂用默认值
  tenantMaxNum.value = 9999
}

const handleInputCheck = () => {
  if (userDialogForm.value.doeMaxRunNum < 1) userDialogForm.value.doeMaxRunNum = 1
  if (userDialogForm.value.doeMaxRunNum > tenantMaxNum.value) userDialogForm.value.doeMaxRunNum = tenantMaxNum.value
}

// 选择租户时触发（修复原先未执行的表达式）
const onTenantSelectChange = () => {
  handleCheckTenant()
  formErrors.value.tenant = false
}

const loadTenantList = async () => {
  try {
    const res = await findAllTenant({})
    if (res?.code === 200) {
      const d = res?.data !== undefined ? res.data : res
      tenantList.value = Array.isArray(d) ? d : (Array.isArray(d?.list) ? d.list : (Array.isArray(d?.records) ? d.records : (Array.isArray(d?.content) ? d.content : [])))
    }
  } catch (e) {
    console.error(e)
  }
}

const loadRoleList = async () => {
  try {
    const res = await getAllRole({})
    if (res?.code === 200) {
      const d = res?.data !== undefined ? res.data : res
      roleList.value = Array.isArray(d) ? d : (Array.isArray(d?.list) ? d.list : (Array.isArray(d?.records) ? d.records : (Array.isArray(d?.content) ? d.content : [])))
    }
  } catch (e) {
    console.error(e)
  }
}

const loadCampsList = async () => {
  try {
    const res = await getAllCamp({})
    if (res?.code === 200) {
      const d = res?.data !== undefined ? res.data : res
      campsList.value = Array.isArray(d) ? d : (Array.isArray(d?.list) ? d.list : (Array.isArray(d?.records) ? d.records : (Array.isArray(d?.content) ? d.content : [])))
    }
  } catch (e) {
    console.error(e)
  }
}
// 分页变更
const handlePageChange = ({ page }) => {
  current.value = page
  loadUsers()
}

</script>

<style scoped>
</style>