<template>
  <div
    class="chat-container bg-white h-full shadow-lg z-50 Layout_scenarioCaseDetails border-l border-gray-200 chat-panel-entrance"
    :class="{
      'width-quarter': currentWidthState === 0,
      'width-half': currentWidthState === 1,
      'width-full': currentWidthState === 2,
    }"
    :style="{ width: chatAssistantWidth + '%' }"
  >
    <div class="flex h-full">
      <!-- 左侧历史记录导航 -->
      <!-- <div
        class="nav-sidebar border-r border-gray-200 flex-shrink-0 overflow-hidden"
        :class="{
          'nav-collapsed': !isNavExpanded,
          'nav-expanded': isNavExpanded,
        }"
      >
        <ChatHistoryNavigation
          :botId="botId"
          :conversName="'AI助手'"
          @selectConversation="handleSelectConversation"
          @collapseNavigation="toggleNavigation"
          @newChat="handleNewChat"
          ref="historyNavRef"
        />
      </div> -->

      <!-- 右侧聊天内容区域 -->
      <div
        :class="[
          showPreview ? 'w-1/2' : 'w-full',
          'flex flex-col container mx-auto',
          'content-transition',
        ]"
      >
        <!-- 标题区域 -->
        <div
          class="px-4 py-3 border-b border-gray-200 flex justify-between items-center"
        >
          <div class="flex items-center">
            <!-- <button
              @click="toggleNavigation"
              v-if="!isNavExpanded"
              class="daisy-btn daisy-btn-sm daisy-btn-ghost"
              title="展开历史会话记录列表"
            >
              <svg
                t="1753234400628"
                class="icon"
                viewBox="0 0 1024 1024"
                version="1.1"
                xmlns="http://www.w3.org/2000/svg"
                p-id="8337"
                width="14"
                height="14"
              >
                <path
                  d="M849.92 981.333333H175.658667A132.736 132.736 0 0 1 42.666667 848.597333V175.36A132.736 132.736 0 0 1 175.658667 42.666667H849.92C921.898667 42.666667 981.333333 102.016 981.333333 175.402667v673.152C981.333333 922.026667 921.898667 981.333333 849.92 981.333333zM175.658667 136.362667a38.698667 38.698667 0 0 0-39.125334 39.04v673.152c0 21.888 17.194667 39.082667 39.125334 39.082666H849.92a38.698667 38.698667 0 0 0 39.125333-39.04V175.36c-1.578667-21.845333-18.773333-39.04-39.125333-39.04H175.658667z"
                  fill="#2c2c2c"
                  p-id="8338"
                ></path>
                <path
                  d="M374.314667 957.866667a46.08 46.08 0 0 1-46.933334-46.805334V111.36a46.08 46.08 0 0 1 46.933334-46.890667c26.624 0 46.933333 20.309333 46.933333 46.890667v799.658667a46.08 46.08 0 0 1-46.933333 46.848z"
                  fill="#2c2c2c"
                  p-id="8339"
                ></path>
              </svg>
            </button> -->

            <div @click="startEditingTitle"
              class="text-xl font-bold clickable flex items-center"
            >
              <!-- {{ conversName || '想定规划助手' }} -->
            </div>
          </div>

          <!-- 控制栏 -->
          <div class="flex items-center space-x-2">
            <button
              @click="toggleFullscreen"
              class="daisy-btn daisy-btn-sm daisy-btn-ghost"
              title="全屏/退出全屏"
            >
              <i :class="['fas', getCurrentIcon()]"></i>
            </button>
            <button
              @click="handleCloseChatAssistant"
              class="daisy-btn daisy-btn-sm daisy-btn-ghost"
              title="关闭"
            >
              <i class="fas fa-times"></i>
            </button>
          </div>
        </div>
        <!-- 消息区域 -->
        <div class="flex-1 overflow-y-auto" ref="chatContainer">
          <div class="p-4 space-y-4 w-full max-w-none message-container">
            <!-- 空态占位：新对话时的欢迎与快捷提示 -->
            <div v-if="isEmptyChat" class="min-h-[50vh] flex items-center justify-center">
              <div class="daisy-card bg-base-100 border border-base-300 shadow-sm w-full max-w-2xl">
                <div class="daisy-card-body">
                  <div class="flex items-center space-x-3">
                    <div class="w-10 h-10 rounded-full bg-primary flex items-center justify-center text-primary-content">
                      <i class="fa-solid fa-robot"></i>
                    </div>
                    <div>
                      <div class="text-base font-semibold">开始新的对话</div>
                      <div class="text-sm text-base-content/70">可以直接输入问题，或点击下面的示例快速开始。</div>
                    </div>
                  </div>

                  <div class="mt-4 grid gap-2"
                       :class="{
                         'grid-cols-1': currentWidthState === 0,
                         'grid-cols-2': currentWidthState === 1,
                         'grid-cols-3': currentWidthState === 2
                       }">
                    <button class="daisy-btn daisy-btn-outline daisy-btn-sm" @click="quickAsk('请分析当前想定的态势，概述关键实体分布、友敌态势、资源状态，并给出主要结论与建议。')">
                      分析当前想定的态势
                    </button>
                    <button class="daisy-btn daisy-btn-outline daisy-btn-sm" @click="quickAsk('请分析下一步想定如何运行，给出关键步骤、触发条件、预期效果及风险控制建议。')">
                      分析下一步想定如何运行
                    </button>
                    <button class="daisy-btn daisy-btn-outline daisy-btn-sm" @click="quickAsk('分析当前场景的关键风险点，并提出管控建议')">
                      风险点分析
                    </button>
                  </div>

                  <div class="mt-3 text-xs text-base-content/60">
                    小提示：输入 '@' 可选择技能，按 Enter 或点击“发送”。
                  </div>

                  <div class="mt-2">
                    <button class="daisy-btn daisy-btn-ghost daisy-btn-xs" @click="startNewDialog">新建对话</button>
                  </div>
                </div>
              </div>
            </div>

            <!-- 统一消息列表 -->
            <div v-else
              v-for="(msg, index) in allMessages"
              :key="`msg-${index}`"
              class="mb-4"
            >
              <!-- 只有当msg存在时才渲染 -->
              <div v-if="msg">
                <!-- 用户消息 -->
                <div v-if="msg.isUser" class="flex justify-end mb-4">
                  <div
                    class="daisy-chat-bubble daisy-chat-bubble-primary break-words user-message-bubble"
                    :class="{
                      'max-w-xs': currentWidthState === 0,
                      'max-w-md': currentWidthState === 1,
                      'max-w-lg': currentWidthState === 2,
                    }"
                  >
                    <div 
                      class="whitespace-pre-wrap break-words text-white"
                      v-html="renderMentionsAsHtml(processMessageContent(msg.content).text)"
                    >
                    </div>
                    <!-- 显示上传的文件 -->
                    <div
                      v-if="msg.files && msg.files.length > 0"
                      class="mt-3 space-y-2"
                    >
                      <div class="text-xs opacity-75">附件：</div>
                      <div class="space-y-1">
                        <div
                          v-for="(file, fileIndex) in msg.files"
                          :key="fileIndex"
                          @click="_previewFile(file)"
                          class="flex items-center space-x-2 bg-white/20 rounded px-2 py-1 text-xs cursor-pointer hover:bg-white/30 break-words"
                        >
                          <i
                            :class="[getFileIcon(file.type)]"
                            class="flex-shrink-0"
                          ></i>
                          <span class="break-all flex-1 min-w-0">{{
                            file.name
                          }}</span>
                          <span class="opacity-75 flex-shrink-0"
                            >({{ formatFileSize(file.size) }})</span
                          >
                        </div>
                      </div>
                    </div>
                  </div>
                </div>

                <!-- AI消息 -->
                <div v-else class="flex justify-start mb-4">
                  <div class="flex items-start space-x-3 max-w-full">
                    <div class="w-8 h-8 rounded-full bg-primary flex items-center justify-center text-primary-content flex-shrink-0">
                      <i class="fa-solid fa-robot text-xs"></i>
                    </div>
                    <div
                      class="daisy-chat-bubble bg-gray-100 text-gray-800 break-words ai-message-bubble"
                      :class="{
                        'max-w-xs': currentWidthState === 0,
                        'max-w-md': currentWidthState === 1,
                        'max-w-lg': currentWidthState === 2,
                      }"
                    >
                    <!-- 显示任务标题（如果有title类型的步骤） -->
                    <div v-if="getMessageTitle(msg.steps)" class="mb-4">
                      <h3
                        class="text-lg font-semibold text-gray-900"
                        v-html="md.render(`**${getMessageTitle(msg.steps)}**`)"
                      ></h3>
                    </div>

                    <!-- 深度思考折叠面板 - 按步骤分组（只显示step_info和step_file） -->
                    <div v-if=" msg.steps && msg.steps.length > 0 && Object.keys(getGroupedSteps(msg.steps)).length > 0 " class="mb-4">
                      <!-- 深度思考加载状态 -->
                      <div
                        v-if="
                          (msg.isLoading || (isLoading && !msg.isHistorical)) &&
                          !msg.content
                        "
                        class="flex items-center space-x-2 mb-3"
                      >
                        <LoadingOutlined />
                        <span>AI 深度思考中...</span>
                      </div>

                      <!-- 按node分组的步骤面板 -->
                      <div class="space-y-2">
                        <div
                          v-for="(stepGroup, nodeName) in getGroupedSteps(
                            msg.steps
                          )"
                          :key="nodeName"
                          class="daisy-collapse daisy-collapse-arrow border border-base-300 bg-base-100"
                        >
                          <input type="checkbox" :checked="false" />
                          <div
                            class="daisy-collapse-title text-sm font-medium text-base-content"
                          >
                            <i
                              class="fa-solid fa-check-circle mr-2 text-green-600"
                            ></i>
                            <span class="text-green-600">{{
                              nodeName
                            }}</span>
                          </div>
                          <div class="daisy-collapse-content">
                            <div class="pt-2">
                              <!-- 渲染该步骤的思考内容 -->
                              <div
                                class="prose prose-sm max-w-none text-base-content bg-base-100 p-3 rounded"
                                v-html="renderStepGroupContent(stepGroup)"
                              ></div>
                            </div>
                          </div>
                        </div>
                      </div>
                    </div>

                    <!-- 错误消息显示 -->
                    <div v-if="msg.errors && msg.errors.length > 0" class="mb-4">
                      <div v-for="(error, errorIndex) in msg.errors" :key="errorIndex" 
                           class="bg-red-50 border border-red-200 rounded-lg p-3 mb-2">
                        <div class="flex items-start space-x-2">
                          <i class="fa-solid fa-exclamation-triangle text-red-500 mt-1"></i>
                          <div class="flex-1">
                            <div class="text-red-700 font-medium text-sm">错误</div>
                            <div class="text-red-600 text-sm mt-1">{{ error.content }}</div>
                          </div>
                        </div>
                      </div>
                    </div>

                    <!-- AI回复内容 -->
                    <div v-if="msg.content" class="prose prose-sm max-w-none">
                      <div
                        v-html="
                          msg.isHistorical
                            ? md.render(renderMentionsAsHtml(processMessageContent(msg.content).text))
                            : renderMarkdown(
                                processMessageContent(msg.content).text
                              )
                        "
                      ></div>
                    </div>

                    <!-- 加载状态 - 仅在没有步骤时显示 -->
                    <div
                      v-if="
                        (msg.isLoading || (isLoading && !msg.isHistorical)) &&
                        !msg.content &&
                        (!msg.steps || msg.steps.length === 0)
                      "
                      class="flex items-center space-x-2"
                    >
                      <LoadingOutlined />
                      <span>AI 深度思考中...</span>
                    </div>

                    <!-- 显示AI回复的文件 -->
                    <div
                      v-if="msg.files && msg.files.length > 0"
                      class="mt-3 space-y-2"
                    >
                      <div class="text-xs opacity-75">附件：</div>
                      <div class="space-y-1">
                        <div
                          v-for="(file, fileIndex) in msg.files"
                          :key="fileIndex"
                          @click="_previewFile(file)"
                          class="flex items-center space-x-2 bg-white/20 rounded px-2 py-1 text-xs cursor-pointer hover:bg-white/30 break-words"
                        >
                          <i
                            :class="[getFileIcon(file.type)]"
                            class="flex-shrink-0"
                          ></i>
                          <span class="break-all flex-1 min-w-0">{{
                            file.name
                          }}</span>
                          <span class="opacity-75 flex-shrink-0"
                            >({{ formatFileSize(file.size) }})</span
                          >
                        </div>
                      </div>
                    </div>
                    </div>
                  </div>
                </div>

                <!-- 卡片显示 - 移到消息气泡外面 -->
                <div
                  v-if="
                    !msg.isUser &&
                    msg.content &&
                    getMessageCards(msg.content).length > 0
                  "
                  class="mt-4 ml-11 mr-4"
                >
                  <div
                    v-for="card in getMessageCards(msg.content)"
                    :key="`${card.type}_${card.id}`"
                    class="scenario-card"
                  >
                    <!-- 模型卡片 -->
                    <div
                      v-if="card.type === 'model' || card.type === 'scenario'"
                      class="scenario-card-content"
                    >
                      <!-- 背景图片 -->
                      <div class="scenario-card-bg">
                        <img
                          :src="card.iconUrl"
                          :alt="card.title"
                          class="w-full h-32 object-cover"
                        />
                        <div class="scenario-card-overlay"></div>
                      </div>

                      <!-- 卡片内容 -->
                      <div class="scenario-card-body">
                        <div class="scenario-card-header">
                          <h3 class="scenario-card-title">{{ card.title }}</h3>
                        </div>

                        <p class="scenario-card-description">
                          {{ card.description }}
                        </p>

                        <div class="scenario-card-footer">
                          <div class="scenario-card-actions">
                            <span
                              v-if="card.createTime"
                              class="scenario-card-time"
                            >
                              {{
                                card.type === "model" ? "模型ID:" : "想定ID:"
                              }}
                              {{ card.id }}
                            </span>
                            <button
                              @click="handleViewCard(card)"
                              class="scenario-card-button"
                            >
                              {{
                                card.type === "model" ? "查看模型" : "进入想定"
                              }}
                              →
                            </button>
                          </div>
                        </div>
                      </div>
                    </div>
                  </div>
                </div>

                <!-- 用户消息下的卡片显示 -->
                <div
                  v-if="
                    msg.isUser &&
                    msg.content &&
                    getMessageCards(msg.content).length > 0
                  "
                  class="mt-4 mr-4 ml-4"
                >
                  <div
                    v-for="card in getMessageCards(msg.content)"
                    :key="`user-${card.type}_${card.id}`"
                    class="scenario-card"
                  >
                    <!-- 同样的卡片结构 -->
                    <div
                      v-if="card.type === 'model' || card.type === 'scenario'"
                      class="scenario-card-content"
                    >
                      <!-- 背景图片 -->
                      <div class="scenario-card-bg">
                        <img
                          :src="card.iconUrl"
                          :alt="card.title"
                          class="w-full h-32 object-cover"
                        />
                        <div class="scenario-card-overlay"></div>
                      </div>

                      <!-- 卡片内容 -->
                      <div class="scenario-card-body">
                        <div class="scenario-card-header">
                          <h3 class="scenario-card-title">{{ card.title }}</h3>
                        </div>

                        <p class="scenario-card-description">
                          {{ card.description }}
                        </p>

                        <div class="scenario-card-footer">
                          <div class="scenario-card-actions">
                            <span
                              v-if="card.createTime"
                              class="scenario-card-time"
                            >
                              {{
                                card.type === "model" ? "模型ID:" : "想定ID:"
                              }}
                              {{ card.id }}
                            </span>
                            <button
                              @click="handleViewCard(card)"
                              class="scenario-card-button"
                            >
                              {{
                                card.type === "model" ? "查看模型" : "进入想定"
                              }}
                              →
                            </button>
                          </div>
                        </div>
                      </div>
                    </div>
                  </div>
                </div>
              </div>
            </div>
          </div>
        </div>

        <!-- 底部输入区域 -->
        <div class="border-t border-gray-200 bg-white p-4">
          <div>
            <div class="daisy-card bg-base-100 shadow-sm">
              <div
                class="daisy-card-body p-2 border-1 border-base-300 rounded-lg"
              >
                <!-- 功能标签显示区域 -->
                <div v-if="selectedFunction" class="flex items-center">
                  <div
                    class="daisy-badge daisy-badge-outline daisy-badge-primary relative group inline-flex items-center gap-2"
                    @mouseenter="showDeleteIcon = true"
                    @mouseleave="showDeleteIcon = false"
                  >
                    <i :class="selectedFunction.icon"></i>
                    <span>{{ selectedFunction.name }}</span>
                    <button
                      v-if="showDeleteIcon"
                      @click="clearSelectedFunction"
                      class="w-4 h-4 rounded-full border border-primary flex items-center justify-center transition-all cursor-pointer"
                    >
                      <i class="fa-solid fa-times text-xs"></i>
                    </button>
                  </div>
                </div>

                <!-- 文件显示区域 -->
                <div v-if="uploadedFiles.length > 0" class="mb-2">
                  <div
                    class="grid gap-3"
                    :class="{
                      'grid-cols-1': currentWidthState === 0,
                      'grid-cols-1 md:grid-cols-2': currentWidthState === 1,
                      'grid-cols-1 md:grid-cols-2 lg:grid-cols-3':
                        currentWidthState === 2,
                    }"
                  >
                    <div
                      v-for="(file, index) in uploadedFiles"
                      :key="index"
                      class="daisy-card daisy-card-border bg-base-100 shadow-sm"
                    >
                      <div class="daisy-card-body p-3">
                        <div class="flex items-center">
                          <div class="flex-shrink-0 mr-3">
                            <div
                              class="w-8 h-8 bg-warning/20 rounded-lg flex items-center justify-center"
                            >
                              <i class="fa-solid fa-file text-warning"></i>
                            </div>
                          </div>
                          <div class="flex-1 min-w-0">
                            <p
                              class="text-sm font-medium text-base-content truncate break-all"
                              :title="file.name"
                            >
                              {{ file.name }}
                            </p>
                            <p class="text-xs text-base-content/60">
                              {{ formatFileSize(file.size) }}
                            </p>
                          </div>
                          <button
                            @click="removeFile(index)"
                            class="daisy-btn daisy-btn-ghost daisy-btn-xs flex-shrink-0"
                          >
                            <i class="fa-solid fa-times"></i>
                          </button>
                        </div>
                      </div>
                    </div>
                  </div>
                </div>

                <MentionInput
                  ref="mentionInputRef"
                  v-model="userInput"
                  :mention-config="mentionConfig"
                  :parent-context-props="{
                    currentScenarioId: route.query.simulationSig,
                  }"
                  placeholder="发消息，输入 @ 选择技能"
                  @mention-selected="handleMentionCompletion"
                  @keydown="handleMainKeyDown"
                  class="w-full resize-none outline-none bg-transparent"
                />

                <div class="daisy-card-actions justify-between">
                  <div class="flex items-center space-x-2">
                    <input
                      ref="fileInput"
                      type="file"
                      accept=".txt,.pdf,.doc,.docx,.md,.json,.html"
                      multiple
                      @change="handleFileSelect"
                      class="hidden"
                    />
                    <div class="daisy-tooltip daisy-tooltip-right">
                      <div class="daisy-tooltip-content">
                        <div class="text-left">
                          <div>文件数量：最多1个</div>
                          <div>文件大小：不超过10MB</div>
                          <div>
                            文件类型：txt、pdf、doc、docx、md、json、html
                          </div>
                        </div>
                      </div>
                      <button
                        @click="$refs.fileInput.click()"
                        class="daisy-btn daisy-btn-ghost daisy-btn-sm daisy-btn-square"
                      >
                        <i class="fa-solid fa-paperclip"></i>
                      </button>
                    </div>
                  </div>

                  <button
                    @click="submitTask"
                    :disabled="!canSubmit"
                    class="daisy-btn daisy-btn-primary daisy-btn-sm"
                  >
                    发送
                  </button>
                </div>
              </div>
            </div>
          </div>
        </div>
      </div>

      <!-- 右侧预览面板 -->
      <PreviewPanel
        v-if="showPreview"
        :previewType="previewType"
        :previewTitle="previewTitle"
        :currentPreview="currentPreview"
        :htmlIframeKey="htmlIframeKey"
        :htmlPreviewMode="htmlPreviewMode"
        @close="closePreview"
      />
    </div>
  </div>
</template>

<script setup>
import { ref, nextTick, onMounted, computed, watch } from "vue";
import { useRoute, useRouter } from "vue-router";
import { useStore } from "vuex";
import MarkdownIt from "markdown-it";
import hljs from "highlight.js";
import "highlight.js/styles/atom-one-dark.css";
import { saveConversation, getMsgByConversationId, selectSim } from "../../utils/cesium";
import _PDFView from "./PDFView.vue";
import mammoth from "mammoth";
import ChatHistoryNavigation from "./ChatHistoryNavigation.vue";
import PreviewPanel from "./PreviewPanel.vue";
import MentionInput from "../Common/MentionInput.vue";
import { message } from "ant-design-vue";
import { LoadingOutlined } from "@ant-design/icons-vue";

// Props 定义
const _props = defineProps({
  chatAssistantWidth: {
    type: Number,
    default: 25,
  },
  botId: {
    type: String,
    default: window.AI_BOT_ID_1 || "",
  },
});

// Emits 定义
const emits = defineEmits(["closeChatAssistant", "updateWidth"]);

// 路由相关
const route = useRoute();
const router = useRouter();
const store = useStore();

// 请求类型映射
const requestTypeMap = {
  scenarioTable: "scenario_list_operation",
  mineModelList: "lavicagent_list_operation",
  agentEditPage: "lavicagent_operation",
  situationPage: "scenario_operation",
  chatPage: "scenario_list_operation",
};

// 当前请求类型
const currentRequestType = ref("scenario_list_operation"); // 默认值

// 手动清除功能标签的标记
const isManuallyCleared = ref(false);

// 监听路由变化，更新请求类型
watch(
  () => route.name,
  (newRouteName) => {
    // 重置手动清除标记，允许在新路由中重新显示功能标签
    isManuallyCleared.value = false;

    if (newRouteName && requestTypeMap[newRouteName]) {
      currentRequestType.value = requestTypeMap[newRouteName];
    } else {
      // 如果没有匹配的路由，使用默认值
      currentRequestType.value = "scenario_list_operation";
      console.log(
        `未匹配路由: ${newRouteName}，使用默认 requestType: ${currentRequestType.value}`
      );
    }
  },
  { immediate: true }
);

// 监听选中的实例变化，自动在输入框中@实例
watch(
  () => store.getters.getSelectedInstanceForMention,
  (newInstanceData) => {
    if (newInstanceData && newInstanceData.agentName) {
      // 创建@实例的文本
      const mentionText = `@[${newInstanceData.agentName}](type: instance_pattern, instance_id: ${newInstanceData.agentId}, pattern_sig: ${newInstanceData.patternSig})`;
      
      // 如果当前输入框为空，直接添加@实例
      if (!userInput.value.trim()) {
        userInput.value = mentionText + ' ';
      } else {
        // 如果输入框有内容，在末尾添加@实例
        userInput.value += ' ' + mentionText + ' ';
      }
      
      // 聚焦到输入框并将光标移动到末尾
      nextTick(() => {
        if (mentionInputRef.value) {
          mentionInputRef.value.focus();
          mentionInputRef.value.setCursorToEnd();
        }
      });
      
      // 清除vuex中的选中实例，避免重复触发
      setTimeout(() => {
        store.commit('CLEAR_selectedInstanceForMention');
      }, 100);
    }
  },
  { immediate: false }
);

//主页显示
const userInput = ref("");
const fileList = ref([]);
const showDeleteIcon = ref(false);
const uploadedFiles = ref([]); // 添加上传文件列表

// 功能按钮配置
const functionButtons = ref([
  {
    name: "想定",
    description: "AI想定生成",
    fullDescription: "协助您构建想定，包括场景设置、实体部署、任务规划等",
    icon: "fa-solid fa-project-diagram",
    color: "#10b981",
    bgColor: "bg-success/20",
    type: "scenario_list_operation",
  },
  {
    name: "模型",
    description: "AI建模助手",
    fullDescription:
      "帮助您创建和管理仿真模型，包括实体建模、行为定义、参数配置等",
    icon: "fa-solid fa-cogs",
    color: "#3b82f6",
    bgColor: "bg-primary/20",
    type: "lavicagent_list_operation",
  },
]);

// 根据路由判断选中的功能
const selectedFunction = computed(() => {
  // 如果手动清除了，则不显示任何功能标签
  if (isManuallyCleared.value) {
    return null;
  }

  // 优先检查路由参数中的requestType
  const requestType = route.query.requestType;
  if (requestType) {
    return functionButtons.value.find((func) => func.type === requestType);
  }

  // 如果没有requestType参数，根据路由名称判断
  const routeName = route.name;
  if (routeName === "mineModelList") {
    return functionButtons.value.find(
      (func) => func.type === "lavicagent_list_operation"
    );
  } else if (
    routeName === "scenarioTable" ||
    routeName === "situationPage" ||
    routeName === "chatPage"
  ) {
    return functionButtons.value.find(
      (func) => func.type === "scenario_list_operation"
    );
  }

  return null;
});

// 计算是否可以提交消息
const canSubmit = computed(() => {
  return userInput.value.trim().length > 0 || uploadedFiles.value.length > 0;
});

// 新增：所有消息的计算属性
const allMessages = computed(() => {
  // 使用当前选中的会话ID或conversation ID
  const currentConversationId =
    selectedConversationId.value || conversationId.value;
  if (!currentConversationId || !allChats.value[currentConversationId]) {
    return [
      // 返回默认的AI欢迎消息
      {
        type: "text",
        time: new Date().toLocaleTimeString("zh-CN", {
          hour: "2-digit",
          minute: "2-digit",
        }),
        content: "您好，我是AI助手，有什么可以帮您的吗？",
        isUser: false,
      },
    ];
  }

  const messages = allChats.value[currentConversationId] || [];

  // 如果消息为空，添加欢迎消息
  if (messages.length === 0) {
    return [
      {
        type: "text",
        time: new Date().toLocaleTimeString("zh-CN", {
          hour: "2-digit",
          minute: "2-digit",
        }),
        content: "您好，我是AI助手，有什么可以帮您的吗？",
        isUser: false,
      },
    ];
  }

  return messages;
});

// 新增：是否为空对话，用于显示空态占位
const isEmptyChat = computed(() => {
  const cid = selectedConversationId.value || conversationId.value;
  if (!cid) return true;
  const arr = allChats.value[cid];
  return !arr || arr.length === 0;
});

// 新增：格式化时间
const _formatTime = (time) => {
  if (!time) return "";
  if (typeof time === "string") {
    return time;
  }
  if (time instanceof Date) {
    return time.toLocaleTimeString();
  }
  return time.toString();
};

// 新增：提取@[...]格式的mentions
const extractMentions = (text) => {
  if (!text || typeof text !== 'string') return { text, mentions: [] };
  
  const mentions = [];
  const mentionRegex = /@\[([^\]]+)\]\(([^)]+)\)/g;
  let match;
  
  while ((match = mentionRegex.exec(text)) !== null) {
    const [fullMatch, displayName, params] = match;
    mentions.push({
      fullMatch,
      displayName,
      params,
      index: match.index
    });
  }
  
  return { text, mentions };
};

// 新增：将mentions转换为HTML徽章
const renderMentionsAsHtml = (text) => {
  if (!text || typeof text !== 'string') return text;
  
  const mentionRegex = /@\[([^\]]+)\]\(([^)]+)\)/g;
  
  return text.replace(mentionRegex, (match, displayName, params) => {
    // 解析参数来确定badge类型和颜色
    let badgeClass = 'daisy-badge mx-1 ';
    
    // 检查参数中的类型信息
    if (params.includes('type: instance_pattern') || params.includes('instance_id:')) {
      // 实例类型使用绿色badge
      badgeClass += ' daisy-badge-success';
    } else if (params.includes('simulation_sig:') || params.includes('想定')) {
      // 想定类型使用蓝色badge
      badgeClass += ' daisy-badge';
    } else if (params.includes('pattern_sig:')) {
      // 模式类型使用橙色badge
      badgeClass += ' daisy-badge-warning';
    } else {
      // 默认使用灰色badge
      badgeClass += ' daisy-badge-secondary';
    }
    
    return `<span class="${badgeClass}" title="${displayName}">${displayName}</span>`;
  });
};

// 新增：处理消息内容
const processMessageContent = (message) => {
  if (!message) return { text: "", hasSteps: false, mentions: [] };

  let textContent = "";

  // 如果message直接是字符串，处理并过滤卡片标记
  if (typeof message === "string") {
    // 使用正则表达式过滤掉卡片标记
    textContent = message
      .replace(
        /\{\{card\((?:type|id)='[^']+'(?:,\s*(?:type|id)='[^']+')*\)\}\}/g,
        ""
      )
      .trim();

    const { mentions } = extractMentions(textContent);

    return {
      text: textContent,
      hasSteps: false,
      mentions
    };
  }

  // 如果是新格式有steps的消息
  if (message.steps && Array.isArray(message.steps)) {
    // 同样过滤content中的卡片标记
    textContent = (message.content || "")
      .replace(
        /\{\{card\((?:type|id)='[^']+'(?:,\s*(?:type|id)='[^']+')*\)\}\}/g,
        ""
      )
      .trim();

    const { mentions } = extractMentions(textContent);

    return {
      text: textContent,
      hasSteps: true,
      steps: message.steps,
      mentions
    };
  }

  // 兼容旧格式，也要过滤卡片标记
  const rawContent = message.content || message || "";
  textContent = (
    typeof rawContent === "string" ? rawContent : String(rawContent)
  )
    .replace(
      /\{\{card\((?:type|id)='[^']+'(?:,\s*(?:type|id)='[^']+')*\)\}\}/g,
      ""
    )
    .trim();

  const { mentions } = extractMentions(textContent);

  return {
    text: textContent,
    hasSteps: false,
    mentions
  };
};

// 新增：获取分组的步骤（只包含step_info和step_file类型）
const getGroupedSteps = (steps) => {
  if (!Array.isArray(steps)) return {};

  const grouped = {};

  steps.forEach((step) => {
    // 只处理step_info和step_file类型
    if (step.type === "step_info" || step.type === "step_file") {
      const node = step.node || "其他步骤";
      if (!grouped[node]) {
        grouped[node] = [];
      }
      grouped[node].push(step);
    }
  });

  return grouped;
};

// 新增：渲染步骤组内容（只处理step_info和step_file类型）
const renderStepGroupContent = (stepGroup) => {
  let combinedContent = "";

  stepGroup.forEach((step) => {
    if (step.type === "step_info" && step.content !== undefined) {
      // 处理 step_info 类型，直接添加内容，保留所有换行符和空格
      combinedContent += step.content;
    } else if (step.type === "step_file" && step.content) {
      // 处理 step_file 类型，只显示 sourceFileName
      if (typeof step.content === "object" && step.content.sourceFileName) {
        combinedContent += step.content.sourceFileName;
      } else {
        // 兜底处理，如果 content 不是对象格式
        combinedContent += step.content;
      }
    }
  });

  // 先处理mentions，然后使用 markdown 渲染，支持换行和格式化
  const processedContent = renderMentionsAsHtml(combinedContent || "");
  return md.render(processedContent);
};

// 新增：获取消息的标题信息
const getMessageTitle = (steps) => {
  if (!Array.isArray(steps)) return null;

  const titleStep = steps.find((step) => step.type === "title");
  return titleStep ? titleStep.content : null;
};

// 新增：获取消息中的卡片
const getMessageCards = (message) => {
  if (!message) return [];

  // 如果消息类型是cards
  if (message.type === "cards" && message.cards) {
    return message.cards;
  }

  // 如果在items中有卡片
  if (message.items && Array.isArray(message.items)) {
    return message.items
      .filter((item) => item.type === "card")
      .map((item) => item.card);
  }

  return [];
};

// 新增：处理查看卡片
const handleViewCard = async (card) => {
  if (!card) return;

  // 如果是想定卡片，跳转到想定详情页面
  if (card.type === 'scenario' && card.id) {
    try {
      const res = await selectSim({
        SmiSig: card.id
      });
      
      if (res.code === 200) {
        // 保存当前选中的conversationId，用于在想定详情页面的AI助手中恢复对话
        // 优先使用selectedConversationId，如果没有则使用conversationId，最后从路由参数获取
        let currentConversationId = selectedConversationId.value || conversationId.value;
        if (!currentConversationId && route.query.conversationId) {
          currentConversationId = route.query.conversationId;
        }
        
        if (currentConversationId) {
          sessionStorage.setItem('scenarioCaseDetailsConversationId', currentConversationId);
          console.log('从AI助手保存conversationId:', currentConversationId);
        } else {
          console.log('从AI助手没有找到conversationId，无法保存');
        }
        
        // 设置导航来源标记
        sessionStorage.setItem('navigationSource', 'Layout_scenarioCaseDetails');
        
        // 跳转到想定详情页面
        router.push({
          path: '/situationPage',
          query: {
            name: card.title,
            simulationSig: card.id,
            startType: 'simulation',
            type: 'run'
          }
        });
        
        // 更新store状态
        store.commit('SET_selectReviewDataId', '');
        store.commit('SET_reviewData', '');
        store.commit('SET_openScenarios', card.id);
      } else {
        message.error(res.message || '操作失败');
      }
    } catch (error) {
      console.error('跳转到想定详情页面失败:', error);
      message.error('操作失败');
    }
  } else {
    // 对于其他类型的卡片，保持原有的预览功能
    if (typeof _previewCard === "function") {
      _previewCard(card);
    } else {
      console.log("预览卡片:", card);
    }
  }
};

// 快捷任务
const _quickTasks = ref([
  "生成防空反导的想定",
  "生成森林灭火的想定",
  "生成空战拦截的想定",
]);

const isEditingTitle = ref(false);
const titleInput = ref(null);
const chatMessages = ref(null);
const newMessage = ref("");
const showPreview = ref(false);
const previewType = ref("");
const previewTitle = ref("");
const currentPreview = ref({});
const uploadFileList = ref([]);
const isStreaming = ref(false);
const isLoading = ref(false); // 添加加载状态
const fileInput = ref(null);
let currentController = null;
let isShowDetails = ref(true);

// 历史记录导航相关
const historyNavRef = ref(null);
const mentionInputRef = ref(null);
const selectedConversationId = ref("");
const allChats = ref({});
let messageId = ref(0);

// HTML预览相关状态
const htmlPreviewMode = ref("render"); // 'render' 或 'source'
const htmlIframeKey = ref(0);

// 全屏状态
const isFullscreen = ref(false);
const currentWidthState = ref(0); // 0: 1/4屏, 1: 1/2屏, 2: 全屏

// 宽度状态配置
const widthStates = [25, 50, 100]; // 对应四分之一、二分之一、全屏
const widthIcons = ["fa-expand", "fa-expand-arrows-alt", "fa-compress"]; // 对应的图标

// 左侧导航展开/收回状态
const isNavExpanded = ref(false);

// 切换左侧导航展开/收回
const toggleNavigation = () => {
  isNavExpanded.value = !isNavExpanded.value;
};

// 清除选中的功能
const clearSelectedFunction = () => {
  // 设置手动清除标记为true，这会让selectedFunction计算属性返回null
  isManuallyCleared.value = true;
  showDeleteIcon.value = false;
};

// 处理文件选择
const handleFileSelect = (event) => {
  const files = Array.from(event.target.files);
  // 处理文件上传逻辑
  files.forEach((file) => {
    const fileItem = {
      uid: Date.now() + Math.random(),
      name: file.name,
      size: file.size,
      file: file,
    };

    // 添加到uploadFileList（用于发送消息）
    uploadFileList.value.push(fileItem);

    // 添加到uploadedFiles（用于显示）
    uploadedFiles.value.push({
      name: file.name,
      size: file.size,
      file: file,
    });
  });
  event.target.value = ""; // 清空input
};

// 移除上传的文件
const removeFile = (index) => {
  // 从显示列表中移除
  const removedFile = uploadedFiles.value.splice(index, 1)[0];

  // 从uploadFileList中找到对应文件并移除
  const uploadIndex = uploadFileList.value.findIndex(
    (item) => item.name === removedFile.name && item.size === removedFile.size
  );
  if (uploadIndex > -1) {
    uploadFileList.value.splice(uploadIndex, 1);
  }
};

// 切换全屏功能
const toggleFullscreen = () => {
  // 循环切换三种状态
  currentWidthState.value = (currentWidthState.value + 1) % 3;

  const newWidth = widthStates[currentWidthState.value];

  // 发送事件给父组件更新宽度
  emits("updateWidth", newWidth);

  // 更新全屏状态（用于其他可能的样式调整）
  isFullscreen.value = currentWidthState.value === 2;
};

// 获取当前图标
const getCurrentIcon = () => {
  return widthIcons[currentWidthState.value];
};

// 初始化 markdown-it 配置
const md = new MarkdownIt({
  html: true,
  linkify: true,
  breaks: true,
  highlight: function (str, lang) {
    if (lang && hljs.getLanguage(lang)) {
      try {
        const highlighted = hljs.highlight(str, {
          language: lang,
          ignoreIllegals: true,
        }).value;
        return `<div class="code-block">
                <pre class="code-content"><code class="hljs p-2 ${lang}">${highlighted}</code></pre>
              </div>`;
      } catch (error) {
        console.error("高亮失败:", error);
      }
    }
    return `<pre class="code-content"><code class="hljs">${md.utils.escapeHtml(
      str
    )}</code></pre>`;
  },
});

const handleCloseChatAssistant = () => {
  emits("closeChatAssistant");
};

//想定主页内容
//上传文件时触发
const _handleUpladFile = (file) => {
  // 将文件添加到fileList
  fileList.value.push({
    uid: file.file.uid,
    name: file.file.name,
    type: file.file.type,
    file: file.file,
    size: file.file.size,
    url: URL.createObjectURL(file.file),
  });
  console.log("文件已添加到上传列表:", file.file.name);
};

let conversationId = ref("");

// AI助手提及输入配置
const mentionConfig = ref({
  trigger: "@", // 触发字符
  itemSeparator: ":", // 分隔符
  allowedTypes: [
    {
      name: "实例",
      showItemPicker: true, // 允许选择具体实例
      // 如果传入了想定ID，直接跳过类型选择，进入实例选择
      directItemPicker: true, // 开启直接选择实例功能
      loadItems: async (query, contextProps) => {
        // 这里需要实现加载实例的逻辑
        console.log(
          "Loading instances for scenario:",
          contextProps.currentScenarioId
        );
        if (contextProps.currentScenarioId) {
          // 从后端获取该想定下的实例列表
          return [
            { id: "demo1", name: "实例1" },
            { id: "demo2", name: "实例2" },
            // 实际应用中应该从API获取数据
          ];
        }
        return [];
      },
    },
  ],
});

// 通用聊天请求处理函数
const handleChatRequest = async (
  messageContent,
  files = [],
  aiMessageIndex,
  currentConversationId
) => {
  try {
    // 设置正在流式响应状态
    isStreaming.value = true;

    // 创建新的 AbortController 用于终止请求
    currentController = new AbortController();
    const signal = currentController.signal;
    // 读取 recordSig：优先路由参数，其次从 Vuex 的映射中按 simulationSig 获取；不再使用 sessionStorage
    let recordSig = null;
    try {
      const simSig = route.query?.simulationSig;
      const fromRoute = route.query?.recordSig;
      const fromStore = simSig ? (store.getters.getCurrentRecordSigMap?.[simSig] || null) : null;
      recordSig = fromRoute || fromStore || null;
    } catch (e) {
      console.warn('读取recordSig失败:', e);
    }

    // 构造内容：scenario_operation 时附带 simulation_sig；如果有 recordSig，则追加 (record_sig: ...)
    let content = "";
    if (currentRequestType.value === "scenario_operation") {
      const simPart = `@[${route.query.name}](simulation_sig:${route.query.simulationSig})`;
      const recPart = recordSig ? `(record_sig:${recordSig})` : '';
      content = `${simPart}${recPart}${messageContent}`;
    } else {
      content = messageContent;
    }

    // 使用FormData来发送文件和消息内容
    const formData = new FormData();
    formData.append("content", content);
    formData.append("botId", _props.botId);
    formData.append(
      "conversationId",
      currentConversationId || selectedConversationId.value
    );
    // 如果存在 recordSig，则本次请求类型改为 runtime_operation
    const effectiveRequestType = recordSig ? 'runtime_operation' : currentRequestType.value;
    formData.append("requestType", effectiveRequestType); // 添加请求类型参数

    // 传递 recordSig（如果存在）
    if (recordSig) {
      formData.append('recordSig', recordSig);
    }

    // 如果有文件，直接添加源文件到FormData
    if (files.length > 0) {
      console.log("正在处理文件上传，文件数量:", files.length);
      files.forEach((fileItem, index) => {
        // 获取文件对象
        const fileObj = fileItem.file || fileItem.originalFile;
        if (fileObj) {
          formData.append(`files[${index}]`, fileObj, fileObj.name);
          console.log(`添加文件 ${index}:`, fileObj.name);
        } else {
          console.warn(`文件 ${index} 没有文件对象:`, fileItem.name);
        }
      });
    }

    // 获取token
    const token = sessionStorage.getItem("token");

    console.log(`发送聊天请求，requestType: ${effectiveRequestType}`);

    // 发送请求
    const response = await fetch(`${window.BaseUrl}/lavic-core/chat`, {
      method: "POST",
      headers: {
        Authorization: "admin-Token=" + token,
      },
      body: formData,
      signal,
    });

    if (!response.ok) {
      throw new Error(`HTTP error! status: ${response.status}`);
    }

    // 处理流式响应
    const reader = response.body.getReader();
    const decoder = new TextDecoder();
    let isCompleted = false;
    let buffer = "";
    let accumulatedContent = "";
    let filesInCurrentMessage = [];

    const targetConversationId =
      currentConversationId || selectedConversationId.value;

    try {
      while (!isCompleted) {
        const { done, value } = await reader.read();
        if (done) break;

        // 解码并累加响应文本
        const chunk = decoder.decode(value, { stream: true });
        buffer += chunk;

        // 按行分割数据
        const lines = buffer.split("\n");
        buffer = lines.pop() || "";

        // 处理每一行数据
        for (const line of lines) {
          if (line.trim()) {
            const messageData = parseSSEData(line);
            if (messageData) {
              console.log("收到SSE消息:", messageData);

              // 处理不同类型的消息
              if (messageData.type) {
                try {
                  // 处理title类型 - 标题/主题
                  if (messageData.type === "title" && messageData.content) {
                    if (
                      allChats.value[targetConversationId] &&
                      allChats.value[targetConversationId][aiMessageIndex]
                    ) {
                      // 初始化steps数组
                      if (
                        !allChats.value[targetConversationId][aiMessageIndex]
                          .steps
                      ) {
                        allChats.value[targetConversationId][
                          aiMessageIndex
                        ].steps = [];
                      }

                      // 初始化items数组（兼容旧格式）
                      if (
                        !allChats.value[targetConversationId][aiMessageIndex]
                          .items
                      ) {
                        allChats.value[targetConversationId][
                          aiMessageIndex
                        ].items = [];
                      }

                      // 添加到steps数组
                      allChats.value[targetConversationId][
                        aiMessageIndex
                      ].steps.push({
                        type: "title",
                        content: messageData.content,
                        node: messageData.node || "title",
                        timestamp: Date.now(),
                      });

                      // 添加标题项（兼容旧格式）
                      allChats.value[targetConversationId][
                        aiMessageIndex
                      ].items.push({
                        type: "title",
                        content: messageData.content,
                        node: messageData.node,
                      });

                      // title类型不累加到显示内容中
                    }
                  }
                  // 处理step_info类型 - 思考过程
                  else if (
                    messageData.type === "step_info" &&
                    messageData.content
                  ) {
                    if (
                      allChats.value[targetConversationId] &&
                      allChats.value[targetConversationId][aiMessageIndex]
                    ) {
                      // 初始化steps数组
                      if (
                        !allChats.value[targetConversationId][aiMessageIndex]
                          .steps
                      ) {
                        allChats.value[targetConversationId][
                          aiMessageIndex
                        ].steps = [];
                      }

                      // 初始化items数组（兼容旧格式）
                      if (
                        !allChats.value[targetConversationId][aiMessageIndex]
                          .items
                      ) {
                        allChats.value[targetConversationId][
                          aiMessageIndex
                        ].items = [];
                      }

                      // 添加到steps数组
                      allChats.value[targetConversationId][
                        aiMessageIndex
                      ].steps.push({
                        type: "step_info",
                        content: messageData.content,
                        node: messageData.node || "default",
                        timestamp: Date.now(),
                      });

                      // 添加思考过程项（兼容旧格式）
                      allChats.value[targetConversationId][
                        aiMessageIndex
                      ].items.push({
                        type: "thinking",
                        content: messageData.content,
                        node: messageData.node,
                      });

                      // step_info类型不累加到显示内容中，只在折叠面板中显示
                    }
                  }
                  // 处理error类型 - 错误信息
                  else if (
                    messageData.type === "error" &&
                    messageData.content
                  ) {
                    if (
                      allChats.value[targetConversationId] &&
                      allChats.value[targetConversationId][aiMessageIndex]
                    ) {
                      // 初始化steps数组
                      if (
                        !allChats.value[targetConversationId][aiMessageIndex]
                          .steps
                      ) {
                        allChats.value[targetConversationId][
                          aiMessageIndex
                        ].steps = [];
                      }

                      // 初始化items数组（兼容旧格式）
                      if (
                        !allChats.value[targetConversationId][aiMessageIndex]
                          .items
                      ) {
                        allChats.value[targetConversationId][
                          aiMessageIndex
                        ].items = [];
                      }

                      // 初始化errors数组
                      if (
                        !allChats.value[targetConversationId][aiMessageIndex]
                          .errors
                      ) {
                        allChats.value[targetConversationId][
                          aiMessageIndex
                        ].errors = [];
                      }

                      // 添加到steps数组
                      allChats.value[targetConversationId][
                        aiMessageIndex
                      ].steps.push({
                        type: "error",
                        content: messageData.content,
                        node: messageData.node || "error",
                        timestamp: Date.now(),
                      });

                      // 添加到errors数组
                      allChats.value[targetConversationId][
                        aiMessageIndex
                      ].errors.push({
                        content: messageData.content,
                        type: "error",
                        timestamp: Date.now()
                      });

                      // 添加错误信息项（兼容旧格式）
                      allChats.value[targetConversationId][
                        aiMessageIndex
                      ].items.push({
                        type: "error",
                        content: messageData.content,
                        node: messageData.node,
                      });

                      // 累加错误信息到显示内容
                      if (messageData.node) {
                        accumulatedContent += `${messageData.node}${messageData.content}`;
                      } else {
                        accumulatedContent += `${messageData.content}`;
                      }
                    }
                  }
                  // 处理step_file类型 - 文件
                  else if (
                    messageData.type === "step_file" &&
                    messageData.content
                  ) {
                    const fileContent = messageData.content;

                    if (
                      typeof fileContent === "object" &&
                      fileContent.sourceFileName
                    ) {
                      // 创建文件对象
                      const file = {
                        name: fileContent.sourceFileName,
                        size: formatFileSize(
                          parseInt(fileContent.sourceFileSize || 0)
                        ),
                        type: fileContent.sourceFileType,
                        url: fileContent.sourceFileUrl || "",
                        content: fileContent.sourceFileContent || "",
                      };

                      // 将文件添加到当前消息的文件列表中
                      filesInCurrentMessage.push(file);

                      // 初始化steps和items数组
                      if (
                        allChats.value[targetConversationId] &&
                        allChats.value[targetConversationId][aiMessageIndex]
                      ) {
                        // 初始化steps数组
                        if (
                          !allChats.value[targetConversationId][aiMessageIndex]
                            .steps
                        ) {
                          allChats.value[targetConversationId][
                            aiMessageIndex
                          ].steps = [];
                        }

                        // 添加到steps数组
                        allChats.value[targetConversationId][
                          aiMessageIndex
                        ].steps.push({
                          type: "step_file",
                          content: fileContent,
                          node: messageData.node || "file",
                          timestamp: Date.now(),
                        });

                        if (
                          !allChats.value[targetConversationId][aiMessageIndex]
                            .items
                        ) {
                          allChats.value[targetConversationId][
                            aiMessageIndex
                          ].items = [];
                        }

                        // 添加文件项（兼容旧格式）
                        allChats.value[targetConversationId][
                          aiMessageIndex
                        ].items.push({
                          type: "file",
                          file: file,
                        });

                        // 更新消息类型和文件列表（兼容旧格式）
                        allChats.value[targetConversationId][
                          aiMessageIndex
                        ].type = "mixed";
                        allChats.value[targetConversationId][
                          aiMessageIndex
                        ].files = [...filesInCurrentMessage];
                      }
                    }
                  }
                  // 处理final_result类型 - 最终答案
                  else if (
                    messageData.type === "final_result" &&
                    messageData.content
                  ) {
                    if (
                      allChats.value[targetConversationId] &&
                      allChats.value[targetConversationId][aiMessageIndex]
                    ) {
                      // 初始化items数组
                      if (
                        !allChats.value[targetConversationId][aiMessageIndex]
                          .items
                      ) {
                        allChats.value[targetConversationId][
                          aiMessageIndex
                        ].items = [];
                      }

                      // 添加答案项
                      allChats.value[targetConversationId][
                        aiMessageIndex
                      ].items.push({
                        type: "answer",
                        content: messageData.content,
                      });

                      // 累加答案内容
                      accumulatedContent += messageData.content;

                      // 兼容旧格式
                      allChats.value[targetConversationId][
                        aiMessageIndex
                      ].content = accumulatedContent;

                      // 如果没有其他内容，则根据是否有文件决定消息类型
                      if (filesInCurrentMessage.length > 0) {
                        allChats.value[targetConversationId][
                          aiMessageIndex
                        ].type = "mixed";
                        allChats.value[targetConversationId][
                          aiMessageIndex
                        ].files = [...filesInCurrentMessage];
                      } else {
                        allChats.value[targetConversationId][
                          aiMessageIndex
                        ].type = "text";
                      }
                      isCompleted = true;
                    }
                  }
                  // 处理refresh类型 - 刷新操作
                  else if (messageData.type === "refresh") {
                    console.log("收到refresh指令:", messageData);
                    // 调用刷新函数
                    handleRefreshOperation(messageData);
                  }

                  // 实时更新消息内容显示（过滤掉卡片标记）
                  if (
                    allChats.value[targetConversationId] &&
                    allChats.value[targetConversationId][aiMessageIndex] &&
                    accumulatedContent
                  ) {
                    // 过滤掉卡片标记后再更新内容
                    const filteredContent = accumulatedContent
                      .replace(
                        /\{\{card\((?:type|id)='[^']+'(?:,\s*(?:type|id)='[^']+')*\)\}\}/g,
                        ""
                      )
                      .trim();
                    allChats.value[targetConversationId][
                      aiMessageIndex
                    ].content = filteredContent;
                  }
                } catch (error) {
                  console.error("处理新格式响应失败:", error);
                  if (
                    allChats.value[targetConversationId] &&
                    allChats.value[targetConversationId][aiMessageIndex]
                  ) {
                    allChats.value[targetConversationId][
                      aiMessageIndex
                    ].content = "处理响应失败，格式异常";
                  }
                }
                continue;
              }

              // 处理普通的文本响应
              if (messageData.type === "answer") {
                // 累加内容
                accumulatedContent += messageData.content;

                // 更新消息
                if (
                  allChats.value[targetConversationId] &&
                  allChats.value[targetConversationId][aiMessageIndex]
                ) {
                  allChats.value[targetConversationId][aiMessageIndex].content =
                    accumulatedContent || "正在生成回复...";
                  // 处理思维链
                  if (messageData.reasoning_content) {
                    allChats.value[targetConversationId][
                      aiMessageIndex
                    ].reasoning += messageData.reasoning_content;
                  }
                  // 默认保持折叠面板关闭状态
                  // allChats.value[targetConversationId][aiMessageIndex].collapeOpen = true;
                }
              }
            }
          }
        }
      }

      // 确保最终消息不显示"正在生成回复..."（并过滤掉卡片标记）
      if (
        allChats.value[targetConversationId] &&
        allChats.value[targetConversationId][aiMessageIndex]
      ) {
        const finalMsg = allChats.value[targetConversationId][aiMessageIndex];

        // 如果有累积内容，使用累积内容
        if (accumulatedContent.trim()) {
          // 过滤掉卡片标记后再设置最终内容
          const filteredContent = accumulatedContent
            .trim()
            .replace(
              /\{\{card\((?:type|id)='[^']+'(?:,\s*(?:type|id)='[^']+')*\)\}\}/g,
              ""
            )
            .trim();
          finalMsg.content = filteredContent;
        }
        // 如果没有累积内容，但当前内容仍然是初始状态，则显示错误信息
        // 关键修改：只有当内容还是初始状态时才显示错误，如果内容已经被其他方式更新过（比如有steps数据），就不显示错误
        else if (
          finalMsg.content === "正在思考中..." ||
          finalMsg.content === "正在生成回复..."
        ) {
          // 检查是否有有效的步骤数据，如果有步骤数据说明收到了有效响应
          const hasValidSteps = finalMsg.steps && finalMsg.steps.length > 0;
          const hasValidItems = finalMsg.items && finalMsg.items.length > 0;

          // 只有在既没有累积内容，又没有有效步骤数据时，才显示错误信息
          if (!hasValidSteps && !hasValidItems) {
            finalMsg.content = "抱歉，未能获取到完整回答。请稍后再试。";
          } else {
            // 如果有步骤数据但没有主要内容，设置为空字符串或合适的默认内容
            finalMsg.content = "";
          }
        }

        // 如果有收集到文件但没有设置类型，确保设置为mixed
        if (filesInCurrentMessage.length > 0 && finalMsg.type === "text") {
          finalMsg.type = "mixed";
          finalMsg.files = [...filesInCurrentMessage];
        }
      }
    } catch (error) {
      if (error.name === "AbortError") {
        if (
          allChats.value[targetConversationId] &&
          allChats.value[targetConversationId][aiMessageIndex]
        ) {
          allChats.value[targetConversationId][aiMessageIndex].content =
            "对话已被终止。如需继续，请重新发送问题。";
        }
      } else {
        console.error("读取流数据错误:", error);
        if (
          allChats.value[targetConversationId] &&
          allChats.value[targetConversationId][aiMessageIndex]
        ) {
          const currentContent =
            allChats.value[targetConversationId][aiMessageIndex].content;
          if (
            currentContent === "正在生成回复..." ||
            currentContent === "正在思考中..."
          ) {
            allChats.value[targetConversationId][aiMessageIndex].content =
              "连接中断，请刷新页面后重试。";
          }
        }
      }
      throw error;
    } finally {
      reader.releaseLock();
    }
  } catch (error) {
    if (error.name !== "AbortError") {
      console.error("聊天请求失败:", error);
      const targetConversationId =
        currentConversationId || selectedConversationId.value;
      if (
        allChats.value[targetConversationId] &&
        allChats.value[targetConversationId][aiMessageIndex]
      ) {
        const aiMessage = allChats.value[targetConversationId][aiMessageIndex];
        if (!aiMessage.content || aiMessage.content === "正在思考中...") {
          aiMessage.content =
            "请求失败，可能是网络问题或服务器繁忙。请稍后再试。";
        }
      }
    }
  } finally {
    isStreaming.value = false;
    currentController = null;

    // 刷新会话列表并更新当前会话显示名称
    if (historyNavRef.value) {
      await historyNavRef.value.getAllConversationList();
      // 更新当前会话的显示名称
      const currentConversation = historyNavRef.value.conversations?.find(
        (conv) =>
          conv.conversationId ===
          (currentConversationId || selectedConversationId.value)
      );
      if (
        currentConversation &&
        currentConversation.title !== conversName.value
      ) {
        conversName.value = currentConversation.title;
      }
    }

    // 滚动到最新消息
    nextTick(() => {
      if (chatMessages.value) {
        chatMessages.value.scrollTop = chatMessages.value.scrollHeight;
      }
    });
  }
};
const conversName = ref("");
// 提交任务
const submitTask = async () => {
  if (userInput.value.trim() || uploadFileList.value.length > 0) {
    // 收集上传的文件
    const uploadedFiles = uploadFileList.value.map((file) => {
      return {
        name: file.name,
        type: file.file ? file.file.type : getFileType(file.name),
        size: file.size || formatFileSize(file.file ? file.file.size : 0),
        url: file.url || (file.file ? URL.createObjectURL(file.file) : ""),
        file: file.file, // 保存原始文件对象
      };
    });

    try {
      let currentConversationId =
        selectedConversationId.value || conversationId.value;

      console.log("提交任务时的会话状态:", {
        selectedConversationId: selectedConversationId.value,
        conversationId: conversationId.value,
        currentConversationId,
      });

      // 只有在没有选中会话时才创建新会话
      if (!currentConversationId) {
        console.log("没有选中会话，创建新会话...");
        // 调用创建会话API
        const res = await saveConversation({
          botId: window.AI_BOT_ID_1,
          requestType: currentRequestType.value, // 添加请求类型参数
        });
        currentConversationId = res.data.conversationId;
        conversationId.value = currentConversationId;
        selectedConversationId.value = currentConversationId;
        conversName.value = res.data.createOn + "的对话";

        // 初始化当前会话的消息数组
        if (!allChats.value[currentConversationId]) {
          allChats.value[currentConversationId] = [];
        }
      } else {
        // 使用已选中的会话，确保消息数组已初始化
        if (!allChats.value[currentConversationId]) {
          allChats.value[currentConversationId] = [];
        }
        console.log("使用已选中的会话:", currentConversationId);
      }

      // 创建包含文本和文件的单一消息
      allChats.value[currentConversationId].push({
        type: uploadedFiles.length > 0 ? "mixed" : "text",
        time: new Date().toLocaleTimeString("zh-CN", {
          hour: "2-digit",
          minute: "2-digit",
        }),
        content:
          userInput.value.trim() ||
          (uploadedFiles.length > 0 ? "发送了文件" : ""),
        files: uploadedFiles.length > 0 ? uploadedFiles : undefined,
        isUser: true,
      });

      // 保存用户输入内容用于发送请求
      const messageContent = userInput.value;

      // 清空输入和文件列表
      console.log("开始清空输入框，当前内容:", userInput.value);

      // 首先清空数据绑定
      userInput.value = "";

      // 然后清空 MentionInput 组件的内容
      nextTick(() => {
        if (mentionInputRef.value) {
          console.log("清空 MentionInput 组件内容");

          // 使用组件的强制清空方法
          if (typeof mentionInputRef.value.forceCleanContent === "function") {
            mentionInputRef.value.forceCleanContent();
            console.log("使用 forceCleanContent 方法清空");
          } else {
            console.log("使用兜底方案清空");
            // 兜底方案：直接操作 DOM
            if (mentionInputRef.value.textareaRef) {
              mentionInputRef.value.textareaRef.innerText = "";
              mentionInputRef.value.textareaRef.textContent = "";

              const inputEvent = new Event("input", {
                bubbles: true,
                cancelable: true,
              });
              mentionInputRef.value.textareaRef.dispatchEvent(inputEvent);
            }
          }

          // 最后再次确保数据绑定同步
          userInput.value = "";
          console.log("清空完成，检查内容:", userInput.value);
        }
      });

      uploadFileList.value = [];
      uploadedFiles.value = [];

      // 切换到详情视图
      isShowDetails.value = false;

      // 确保视图更新后滚动到最新消息
      nextTick(() => {
        if (chatMessages.value) {
          chatMessages.value.scrollTop = chatMessages.value.scrollHeight;
        }
      });

      // 创建AI回复占位消息
      const aiMessageIndex =
        allChats.value[currentConversationId].push({
          type: "text",
          time: new Date().toLocaleTimeString("zh-CN", {
            hour: "2-digit",
            minute: "2-digit",
          }),
          content: "正在思考中...",
          reasoning: "",
          collapeOpen: false,
          steps: [], // 初始化steps数组
          items: [], // 初始化items数组（兼容旧格式）
          errors: [], // 初始化errors数组
        }) - 1;

      // 调用通用聊天请求函数
      await handleChatRequest(
        messageContent,
        uploadedFiles,
        aiMessageIndex,
        currentConversationId
      );
    } catch (error) {
      console.error("提交任务失败:", error);
      // 处理错误状态
    }
  }
};

// 开始编辑标题
const startEditingTitle = () => {
  isEditingTitle.value = true;
  nextTick(() => {
    titleInput.value.focus();
  });
};

// 完成标题编辑
const _finishEditingTitle = () => {
  isEditingTitle.value = false;
};

// 处理文件上传
const _handleUploadFile = (file) => {
  // 将文件添加到上传列表
  uploadFileList.value.push({
    uid: Date.now() + Math.random().toString(36).substring(2),
    name: file.file.name,
    status: "done",
    size: formatFileSize(file.file.size),
    file: file.file,
    url: URL.createObjectURL(file.file),
  });
};

// 删除详情页上传文件
const _handleRemoveUploadFile = (file) => {
  const index = uploadFileList.value.findIndex((item) => item.uid === file.uid);
  if (index > -1) {
    uploadFileList.value.splice(index, 1);
  }
};

// 格式化文件大小
const formatFileSize = (bytes) => {
  if (!bytes || isNaN(bytes)) return "未知大小";
  if (bytes < 1024) return bytes + "B";
  else if (bytes < 1024 * 1024) return (bytes / 1024).toFixed(1) + "KB";
  else if (bytes < 1024 * 1024 * 1024)
    return (bytes / (1024 * 1024)).toFixed(1) + "MB";
  else return (bytes / (1024 * 1024 * 1024)).toFixed(1) + "GB";
};

// 渲染Markdown内容
const renderMarkdown = (content) => {
  if (!content) return "";
  // 先处理mentions，然后渲染markdown
  const processedContent = renderMentionsAsHtml(content);
  return md.render(processedContent);
};

// 发送消息
const sendMessage = async () => {
  if (newMessage.value.trim() || uploadFileList.value.length > 0) {
    // 处理文件
    const uploadedFiles = [];
    if (uploadFileList.value.length > 0) {
      uploadFileList.value.forEach((file) => {
        uploadedFiles.push({
          name: file.name,
          size: file.size,
          type: getFileType(file.name),
          url: file.url,
          file: file.file,
        });
      });
    }

    // 如果没有选中会话，需要先创建一个新会话
    let currentConversationId = selectedConversationId.value;
    if (!currentConversationId) {
      try {
        const res = await saveConversation({
          botId: window.AI_BOT_ID_1,
          requestType: currentRequestType.value, // 添加请求类型参数
        });

        if (res.code === 200) {
          currentConversationId = res.data.conversationId;
          selectedConversationId.value = currentConversationId;
          conversName.value = "新对话";

          // 刷新历史记录导航
          if (historyNavRef.value) {
            historyNavRef.value.getAllConversationList();
          }
        } else {
          message.error(res.message || "创建会话失败");
          return;
        }
      } catch (error) {
        console.error("创建会话失败:", error);
        message.error("创建会话失败");
        return;
      }
    }

    // 初始化当前会话的消息数组
    if (!allChats.value[currentConversationId]) {
      allChats.value[currentConversationId] = [];
    }

    // 创建包含文本和文件的单一消息
    allChats.value[currentConversationId].push({
      type: uploadedFiles.length > 0 ? "mixed" : "text",
      time: new Date().toLocaleTimeString("zh-CN", {
        hour: "2-digit",
        minute: "2-digit",
      }),
      content:
        newMessage.value.trim() ||
        (uploadedFiles.length > 0 ? "发送了文件" : ""),
      files: uploadedFiles.length > 0 ? uploadedFiles : undefined,
      isUser: true,
    });

    // 保存用户消息内容
    const userMessageContent = newMessage.value;

    // 清空输入框
    newMessage.value = "";

    // 清空上传列表
    uploadFileList.value = [];

    // 滚动到最新消息
    nextTick(() => {
      if (chatMessages.value) {
        chatMessages.value.scrollTop = chatMessages.value.scrollHeight;
      }
    });

    // 创建AI回复占位消息
    const aiMessageIndex =
      allChats.value[currentConversationId].push({
        type: "text",
        time: new Date().toLocaleTimeString("zh-CN", {
          hour: "2-digit",
          minute: "2-digit",
        }),
        content: "正在思考中...",
        reasoning: "",
        collapeOpen: false,
        steps: [], // 初始化steps数组
        items: [], // 初始化items数组（兼容旧格式）
        errors: [], // 初始化errors数组
      }) - 1;

    // 调用通用聊天请求函数
    await handleChatRequest(
      userMessageContent,
      uploadedFiles,
      aiMessageIndex,
      currentConversationId
    );
  }
};

// 终止正在进行的流式响应
const _stopStreaming = () => {
  if (currentController) {
    // 终止当前请求
    currentController.abort();

    // 设置状态为非请求中
    isStreaming.value = false;
    currentController = null;

    // 找到最后一个AI消息并更新其内容
    const currentConversationId =
      selectedConversationId.value || conversationId.value;
    if (currentConversationId && allChats.value[currentConversationId]) {
      const messages = allChats.value[currentConversationId];
      const aiMessages = messages.filter((m) => m.type === "text" && !m.isUser);
      if (aiMessages.length > 0) {
        const lastAiMessage = aiMessages[aiMessages.length - 1];
        if (
          lastAiMessage.content === "正在思考中..." ||
          lastAiMessage.content === "正在生成回复..."
        ) {
          lastAiMessage.content = "对话已被终止。如需继续，请重新发送问题。";
        }
      }
    }
  }
};

// 解析SSE数据
const parseSSEData = (data) => {
  if (!data) return null;
  // 移除"data:"前缀
  if (data.startsWith("data:")) {
    data = data.slice(5);
  }
  try {
    return JSON.parse(data);
  } catch (e) {
    console.debug("无法解析的数据片段:", e);
    return null;
  }
};

// 解析Create类型的内容 - 添加下划线前缀表示未使用
const _parseCreateContent = (content) => {
  if (!content) return { content: "", reasoning: "" };

  // 检测是否包含"深度思考"
  const hasThinking = content.includes("# 深度思考");

  if (hasThinking) {
    // 使用"# 深度思考"分割内容
    const parts = content.split("# 深度思考");

    if (parts.length > 1) {
      return {
        content: parts[0].trim(),
        reasoning: parts[1].trim(),
      };
    }
  }

  // 如果没有深度思考部分或分割失败，返回整个内容
  return {
    content: content.trim(),
    reasoning: "",
  };
};

// 预览文件
const _previewFile = async (file) => {
  const fileType = file.type || getFileType(file.name);

  showPreview.value = true;
  previewType.value = "file";
  previewTitle.value = file.name;

  // 创建预览对象
  currentPreview.value = {
    name: file.name,
    type: fileType,
    size: file.size,
    url: file.url,
    content: file.content || (fileType === "html" ? "" : "正在加载文件内容..."),
  };

  // 对于PDF文件，确保URL可以在iframe中显示
  if (fileType === "pdf" && currentPreview.value.url) {
    currentPreview.value.content = "";
    return;
  }

  // 如果是图片，不需要额外处理内容
  if (fileType === "image") {
    currentPreview.value.content = "";
    return;
  }

  // 如果已经有内容（从step_file类型的消息中获取的），则直接使用
  if (file.content) {
    currentPreview.value.content = file.content;
    // 对于HTML文件，重置预览模式为渲染模式
    if (fileType === "html") {
      htmlPreviewMode.value = "render";
    }
    return;
  }

  // 获取文件对象
  const fileObj = file.file || file;

  if (
    fileObj &&
    ["docx", "doc", "text", "code", "markdown", "html"].includes(fileType)
  ) {
    // 避免多次读取相同文件导致闪烁
    if (typeof fileObj === "string" || fileObj instanceof String) {
      // 直接更新内容，避免重新创建对象
      if (currentPreview.value.content !== fileObj) {
        currentPreview.value.content = fileObj;
      }
    } else if (fileObj instanceof File || fileObj instanceof Blob) {
      // 对于Word文档，使用mammoth库读取
      if (
        (fileType === "docx" || fileType === "doc") &&
        (fileObj.type.includes("word") ||
          fileObj.type.includes("officedocument") ||
          file.name.toLowerCase().endsWith(".docx") ||
          file.name.toLowerCase().endsWith(".doc"))
      ) {
        try {
          const arrayBuffer = await fileObj.arrayBuffer();
          const result = await mammoth.convertToHtml({ arrayBuffer });
          currentPreview.value.content = result.value;
        } catch (error) {
          console.error("读取Word文档失败:", error);
          currentPreview.value.content =
            "无法读取Word文档内容，请确认文件格式正确。错误信息: " +
            error.message;
        }
        return;
      }

      // 对于HTML和其他文本文件，使用FileReader
      const reader = new FileReader();
      reader.onload = (e) => {
        try {
          // 避免多次设置相同内容
          const content = e.target.result;
          if (currentPreview.value.content !== content) {
            currentPreview.value.content = content;
          }
        } catch (error) {
          currentPreview.value.content = "无法读取文件内容";
          console.error("读取文件失败:", error);
        }
      };
      reader.onerror = () => {
        currentPreview.value.content = "读取文件失败";
      };

      // 尝试读取为文本
      reader.readAsText(fileObj);
    } else if (typeof fileObj === "object" && fileObj.url) {
      // 对于Word文档，从URL获取文件并用mammoth处理
      if (
        (fileType === "docx" || fileType === "doc") &&
        (file.name.toLowerCase().endsWith(".docx") ||
          file.name.toLowerCase().endsWith(".doc"))
      ) {
        try {
          const response = await fetch(fileObj.url);
          if (!response.ok) {
            throw new Error(`HTTP error! status: ${response.status}`);
          }
          const arrayBuffer = await response.arrayBuffer();

          const result = await mammoth.convertToHtml({ arrayBuffer });

          currentPreview.value.content = result.value;
        } catch (error) {
          console.error("从URL读取Word文档失败:", error);
          currentPreview.value.content =
            "无法从URL读取Word文档内容。错误信息: " + error.message;
        }
        return;
      }

      // 对于HTML和其他类型的文件，从URL获取文本内容
      try {
        const response = await fetch(fileObj.url);
        if (!response.ok) {
          throw new Error(`HTTP error! status: ${response.status}`);
        }
        const textContent = await response.text();
        // 避免多次设置相同内容
        if (currentPreview.value.content !== textContent) {
          currentPreview.value.content = textContent;
        }
      } catch (error) {
        console.error("从URL读取文件失败:", error);
        currentPreview.value.content =
          "无法从URL读取文件内容。错误信息: " + error.message;
      }
    } else {
      currentPreview.value.content = "无法读取此文件的内容";
    }
  } else {
    currentPreview.value.content = "无法读取此文件的内容";
  }
};

// 预览卡片（想定或智能体） - 添加下划线前缀表示未使用
const _previewCard = (card) => {
  showPreview.value = true;
  previewType.value = card.type;
  previewTitle.value = card.title;
  currentPreview.value = card;
};

// 关闭预览
const closePreview = () => {
  showPreview.value = false;
};

// 获取文件图标
const getFileIcon = (type) => {
  const icons = {
    document: "fas fa-file-word",
    image: "fas fa-file-image",
    spreadsheet: "fas fa-file-excel",
    pdf: "fas fa-file-pdf",
    md: "fab fa-markdown",
    html: "fab fa-html5",
    text: "fas fa-file-alt",
    code: "fas fa-file-code",
    default: "fas fa-file",
    docx: "fas fa-file-word",
    doc: "fas fa-file-word",
  };

  return icons[type] || icons.default;
};

// 获取卡片图标
const _getCardIcon = (type) => {
  const icons = {
    situation: "fas fa-globe-asia",
    agent: "fas fa-microchip",
    instance: "fas fa-cube",
  };

  return icons[type] || icons.situation;
};

// 获取卡片徽章类型
const _getCardBadgeClass = (type) => {
  const classes = {
    situation: "daisy-badge-success",
    agent: "daisy-badge-primary",
    instance: "daisy-badge-info",
  };

  return classes[type] || classes.situation;
};

// 获取卡片类型名称
const _getCardTypeName = (type) => {
  const names = {
    situation: "想定",
    agent: "智能体",
    instance: "实例",
  };

  return names[type] || names.situation;
};

// 获取文件类型
const getFileType = (fileName) => {
  if (!fileName) return "default";

  const extension = fileName.split(".").pop().toLowerCase();
  const types = {
    doc: "doc",
    docx: "docx",
    txt: "text",
    md: "markdown",
    markdown: "markdown",
    pdf: "pdf",
    jpg: "image",
    jpeg: "image",
    png: "image",
    gif: "image",
    svg: "image",
    xlsx: "spreadsheet",
    xls: "spreadsheet",
    json: "code",
    js: "code",
    html: "html",
    htm: "html",
    css: "code",
    py: "code",
  };
  return types[extension] || "default";
};

// 渲染Markdown内容 - 添加下划线前缀表示未使用
const _renderMarkdown = (content) => {
  if (!content) return "";
  return md.render(content);
};

// 移除文件
const _removeFile = (index) => {
  uploadFileList.value.splice(index, 1);
};

// 预览上传文件 - 添加下划线前缀表示未使用
const _previewUploadFile = async (file) => {
  showPreview.value = true;
  previewType.value = "file";
  previewTitle.value = file.name;

  // 创建预览对象
  currentPreview.value = {
    name: file.name,
    type: getFileType(file.name),
    size: formatFileSize(file.file.size),
    url: file.url || URL.createObjectURL(file.file),
    content: "正在加载文件内容...",
  };

  // 如果是图片或PDF，不需要额外处理内容
  if (["image", "pdf"].includes(currentPreview.value.type)) {
    currentPreview.value.content = "";
    return;
  }

  if (
    ["docx", "doc", "text", "code", "markdown"].includes(
      currentPreview.value.type
    )
  ) {
    // 对于Word文档，使用mammoth库读取
    if (
      (currentPreview.value.type === "docx" ||
        currentPreview.value.type === "doc") &&
      (file.file.type.includes("word") ||
        file.file.type.includes("officedocument") ||
        file.name.toLowerCase().endsWith(".docx") ||
        file.name.toLowerCase().endsWith(".doc"))
    ) {
      try {
        const arrayBuffer = await file.file.arrayBuffer();
        const result = await mammoth.convertToHtml({ arrayBuffer });
        currentPreview.value.content = result.value;
        if (result.messages && result.messages.length > 0) {
          console.warn("Mammoth转换警告:", result.messages);
        }
      } catch (error) {
        console.error("读取Word文档失败:", error);
        currentPreview.value.content =
          "无法读取Word文档内容，请确认文件格式正确。错误信息: " +
          error.message;
      }
      return;
    }

    // 对于其他文本文件，使用FileReader
    const reader = new FileReader();
    reader.onload = (e) => {
      try {
        currentPreview.value.content = e.target.result;
      } catch (error) {
        currentPreview.value.content = "无法读取文件内容";
        console.error("读取文件失败:", error);
      }
    };
    reader.onerror = () => {
      currentPreview.value.content = "读取文件失败";
      console.error("FileReader读取错误");
    };

    // 尝试读取为文本
    reader.readAsText(file.file);
  } else {
    console.log("文件类型不在支持列表中:", currentPreview.value.type);
    currentPreview.value.content = "无法读取此文件的内容";
  }
};

// 下载文件 - 添加下划线前缀表示未使用
const _downloadFile = (file) => {
  if (file.url) {
    const link = document.createElement("a");
    link.href = file.url;
    link.download = file.name;
    document.body.appendChild(link);
    link.click();
    document.body.removeChild(link);
  } else {
    console.error("无法下载文件，URL不存在");
  }
};

onMounted(async () => {
  // 初始化时滚动到最新消息
  if (chatMessages.value) {
    chatMessages.value.scrollTop = chatMessages.value.scrollHeight;
  }

  // 检查路由参数，如果有conversationId，则加载之前的会话
  if (route.query.conversationId) {
    conversationId.value = route.query.conversationId;
    isShowDetails.value = false; // 直接显示对话详情

    // 这里可以添加加载历史消息的逻辑
    // loadConversationHistory(conversationId.value);
  } else {
    // 如果没有指定会话ID，检查是否有从scenarioCaseDetails保存的conversationId
    const savedConversationId = sessionStorage.getItem('scenarioCaseDetailsConversationId');
    console.log('页面初始化 - 检查保存的conversationId:', savedConversationId);
    
    // 增加延时，确保组件完全初始化
    setTimeout(async () => {
      try {
        // 确保历史记录导航组件已经挂载和初始化
        if (!historyNavRef.value) {
          console.log('historyNavRef 未准备好，等待...');
          // 再等待一段时间
          await new Promise(resolve => setTimeout(resolve, 500));
        }
        
        if (historyNavRef.value) {
          console.log('开始获取历史会话列表');
          // 获取历史会话列表
          await historyNavRef.value.getAllConversationList();
          
          // 等待多个tick确保数据更新完成
          await nextTick();
          await nextTick();
          
          let targetConversation = null;
          
          // 优先查找从scenarioCaseDetails保存的conversationId
          if (savedConversationId) {
            console.log('开始查找保存的会话:', savedConversationId);
            
            const conversationList = historyNavRef.value.conversationList;
            console.log('历史会话列表:', conversationList);
            
            if (conversationList && Array.isArray(conversationList)) {
              // 遍历所有分类，查找指定的会话
              for (const category of conversationList) {
                if (category.conversations && Array.isArray(category.conversations)) {
                  console.log(`在分类 "${category.name || '未知'}" 中查找，会话数量:`, category.conversations.length);
                  const found = category.conversations.find(conv => conv.conversationId === savedConversationId);
                  if (found) {
                    targetConversation = found;
                    console.log('✅ 找到保存的会话:', found.name, found.conversationId);
                    break;
                  }
                }
              }
            }
            
            if (!targetConversation) {
              console.log('❌ 没有找到保存的会话:', savedConversationId);
            }
            
            // 清除保存的conversationId，避免下次重复使用
            sessionStorage.removeItem('scenarioCaseDetailsConversationId');
          }
          
          // 如果没有找到保存的会话，且没有当前选中的会话，则选择最新的会话
          if (!targetConversation && !selectedConversationId.value) {
            console.log('没有找到保存的会话，选择最新的会话');
            
            const conversationList = historyNavRef.value.conversationList;
            if (conversationList && Array.isArray(conversationList)) {
              // 遍历所有分类，寻找最新的会话
              for (const category of conversationList) {
                if (category.conversations && Array.isArray(category.conversations) && category.conversations.length > 0) {
                  // 假设会话列表已按时间排序，第一个是最新的
                  targetConversation = category.conversations[0];
                  break;
                }
              }
            }
          }
          
          // 如果找到目标会话，自动选中它
          if (targetConversation) {
            
            // 确保导航栏是展开的，这样用户可以看到选中的会话
            isNavExpanded.value = true;
            
            // 添加短暂延时确保界面更新
            await new Promise(resolve => setTimeout(resolve, 200));
            
            // 调用历史导航组件的选择方法
            try {
              await historyNavRef.value.selectNavItem(targetConversation.name, targetConversation.conversationId);
              console.log('✅ 成功选中会话:', targetConversation.conversationId);
            } catch (selectError) {
              console.error('选中会话失败:', selectError);
            }
          } else if (!selectedConversationId.value) {
            console.log('没有找到任何会话，保持新对话状态');
            // 如果没有历史会话，可以考虑收起导航栏节省空间
            // isNavExpanded.value = false;
          }
          
          // 如果已有选中会话，确保导航栏展开以显示选中状态
          if (selectedConversationId.value) {
            console.log('已有选中会话，跳过自动选择:', selectedConversationId.value);
            isNavExpanded.value = true;
          }
        } else {
          console.error('historyNavRef 仍然未准备好');
        }
      } catch (error) {
        console.error('自动选择会话失败:', error);
        // 如果出错，保持默认的新对话状态
      }
    }, 100); // 初始延时100ms
  }
});

// 处理键盘快捷键
const _handleKeyDown = (event) => {
  // Enter发送，Shift+Enter换行
  if (event.key === "Enter") {
    if (!event.shiftKey) {
      // 如果按下Enter但没有按Shift，则发送消息
      event.preventDefault(); // 阻止默认的换行行为
      if (newMessage.value.trim() || uploadFileList.value.length > 0) {
        sendMessage();
      }
    }
    // 如果同时按下Shift+Enter，则使用默认行为（插入换行符）
  }
};

// 处理主页输入框的键盘事件
const handleMainKeyDown = (event) => {
  // Enter发送，Shift+Enter换行
  if (event.key === "Enter") {
    if (!event.shiftKey) {
      // 如果按下Enter但没有按Shift，则提交任务
      event.preventDefault(); // 阻止默认的换行行为
      if (userInput.value.trim() || fileList.value.length > 0) {
        submitTask();
      }
    }
    // 如果同时按下Shift+Enter，则使用默认行为（插入换行符）
  }
};

// 处理选择会话
const handleSelectConversation = async ({ title, conversationId }) => {
  selectedConversationId.value = conversationId;
  conversName.value = title;

  console.log("选择了历史会话:", { conversationId, title });

  if (conversationId) {
    // 检查是否已经获取过此会话的消息
    if (
      allChats.value[conversationId] &&
      allChats.value[conversationId].length > 0
    ) {
      console.log("使用已有消息记录:", conversationId);
      return;
    }

    try {
      // 获取该会话的消息列表
      const res = await getMsgByConversationId({
        conversationId: conversationId,
      });

      if (res.code === 200) {
        const messages = res.data || [];
        allChats.value[conversationId] = [];

        if (messages.length === 0) {
          return;
        }

        // 按照消息创建时间排序
        const sortedMessages = [...messages].sort((a, b) => {
          const timeA = new Date(a.createOn || a.createTime || 0).getTime();
          const timeB = new Date(b.createOn || b.createTime || 0).getTime();
          return timeA - timeB;
        });

        // 转换消息格式
        sortedMessages.forEach((msg) => {
          if (msg.role === "User" || msg.role === "user") {
            // 处理用户消息
            const userMessage = {
              id: messageId.value++,
              time: new Date(
                msg.createOn || msg.createTime || 0
              ).toLocaleTimeString("zh-CN", {
                hour: "2-digit",
                minute: "2-digit",
              }),
              type: "text",
              content: msg.content || "",
              isUser: true,
            };

            // 如果用户消息有文件，添加文件信息
            if (msg.sourceFiles && msg.sourceFiles.length > 0) {
              userMessage.type = "mixed";
              userMessage.files = msg.sourceFiles.map((file) => ({
                name: file.sourceFileName,
                size: formatFileSize(parseInt(file.sourceFileSize || 0)),
                type: getFileType(file.sourceFileName),
                url: file.sourceFileUrl || "",
                content: file.sourceFileContent || "",
              }));
            }

            allChats.value[conversationId].push(userMessage);
          } else if (msg.role === "Assistant" || msg.role === "assistant") {
            // 处理AI消息
            const aiMessage = {
              id: messageId.value++,
              time: new Date(
                msg.createOn || msg.createTime || 0
              ).toLocaleTimeString("zh-CN", {
                hour: "2-digit",
                minute: "2-digit",
              }),
              type: "text",
              content: msg.content || "",
              items: [],
              reasoning: "",
              collapeOpen: false,
              steps: [],
              errors: [], // 初始化errors数组
              isHistorical: true,
            };

            // 解析think字段中的内容到steps数组
            if (msg.think && Array.isArray(msg.think)) {
              msg.think.forEach((thinkItem) => {
                if (thinkItem.type === "step_info") {
                  // 添加思考过程到steps
                  aiMessage.steps.push({
                    type: "step_info",
                    content: thinkItem.content,
                    node: thinkItem.node || "default",
                    timestamp: thinkItem.timestamp || Date.now(),
                  });

                  // 兼容旧格式
                  aiMessage.items.push({
                    type: "thinking",
                    content: thinkItem.content,
                  });
                } else if (
                  thinkItem.type === "step_file" &&
                  thinkItem.content
                ) {
                  // 添加文件步骤到steps
                  aiMessage.steps.push({
                    type: "step_file",
                    content: thinkItem.content,
                    node: thinkItem.node || "default",
                    timestamp: thinkItem.timestamp || Date.now(),
                  });

                  // 添加思考过程中的文件到items（兼容旧格式）
                  const fileContent = thinkItem.content;
                  if (
                    typeof fileContent === "object" &&
                    fileContent.sourceFileName
                  ) {
                    aiMessage.items.push({
                      type: "file",
                      file: {
                        name: fileContent.sourceFileName,
                        size: formatFileSize(
                          parseInt(fileContent.sourceFileSize || 0)
                        ),
                        type: getFileType(fileContent.sourceFileName),
                        url: fileContent.sourceFileUrl || "",
                        content: fileContent.sourceFileContent || "",
                      },
                    });
                  }
                } else if (thinkItem.type === "title") {
                  // 添加标题到steps
                  aiMessage.steps.push({
                    type: "title",
                    content: thinkItem.content,
                    node: thinkItem.node || "default",
                    timestamp: thinkItem.timestamp || Date.now(),
                  });
                } else if (thinkItem.type === "error") {
                  // 添加错误到steps
                  aiMessage.steps.push({
                    type: "error",
                    content: thinkItem.content,
                    node: thinkItem.node || "default",
                    timestamp: thinkItem.timestamp || Date.now(),
                  });
                  
                  // 添加错误到errors数组
                  aiMessage.errors.push({
                    content: thinkItem.content,
                    type: "error",
                    timestamp: thinkItem.timestamp || Date.now()
                  });
                }
              });
            }

            // 最终答案不添加到steps中，直接使用content字段显示
            // 兼容旧格式
            if (msg.content) {
              aiMessage.items.push({
                type: "answer",
                content: msg.content,
              });
            }

            // 处理sourceFiles字段中的文件
            if (msg.sourceFiles && msg.sourceFiles.length > 0) {
              aiMessage.type = "mixed";
              // 如果没有通过think添加过文件，则从sourceFiles添加
              const filesFromThink = aiMessage.items.filter(
                (item) => item.type === "file"
              ).length;
              if (filesFromThink === 0) {
                msg.sourceFiles.forEach((file) => {
                  aiMessage.items.push({
                    type: "file",
                    file: {
                      name: file.sourceFileName,
                      size: formatFileSize(parseInt(file.sourceFileSize || 0)),
                      type: getFileType(file.sourceFileName),
                      url: file.sourceFileUrl || "",
                      content: file.sourceFileContent || "",
                    },
                  });
                });
              }

              // 兼容旧格式，保留files字段
              aiMessage.files = msg.sourceFiles.map((file) => ({
                name: file.sourceFileName,
                size: formatFileSize(parseInt(file.sourceFileSize || 0)),
                type: getFileType(file.sourceFileName),
                url: file.sourceFileUrl || "",
                content: file.sourceFileContent || "",
              }));
            }

            // 根据是否有items确定消息类型
            if (aiMessage.items.length > 0) {
              // 检查是否有文件相关的items
              const hasFiles = aiMessage.items.some(
                (item) => item.type === "file"
              );
              if (hasFiles) {
                aiMessage.type = "mixed";
              } else {
                aiMessage.type = "text";
              }
            }

            allChats.value[conversationId].push(aiMessage);
          }
        });

        console.log(
          "已加载消息:",
          conversationId,
          allChats.value[conversationId].length
        );
      } else {
        message.error(res.message || "加载消息失败");
      }
    } catch (error) {
      console.error("获取会话消息失败:", error);
      message.error("获取消息时出错");
    }
  } else {
    // 清空当前选择 - 不需要操作，因为allMessages会自动响应selectedConversationId的变化
  }
};

// 处理新会话
const handleNewChat = ({ conversationId }) => {
  selectedConversationId.value = conversationId;
  conversName.value = "新对话";
  allChats.value[conversationId] = [];
};

// 新增：快捷填充示例问题
const quickAsk = (text) => {
  userInput.value = text;
  // 可选：聚焦到输入框
  nextTick(() => {
    if (mentionInputRef.value && mentionInputRef.value.$el) {
      try {
        mentionInputRef.value.$el.focus?.();
      } catch (e) {}
    }
  });
};

// 新增：开始一个新的对话（清空选中ID，首条消息时自动创建）
const startNewDialog = () => {
  selectedConversationId.value = "";
  conversName.value = "新对话";
};

// 处理提及完成事件
const handleMentionCompletion = (mentionDetails) => {
  console.log(
    "Mention completed in Layout_scenarioCaseDetails:",
    mentionDetails
  );
  // 在实际应用中，可以根据提及的实例执行特定操作
};

// 处理刷新操作
const handleRefreshOperation = (messageData) => {
  console.log("执行刷新操作:", messageData);
  // 触发Vuex中的刷新状态，通知其他组件刷新数据
  store.commit('TRIGGER_refresh');
  console.log("已触发刷新状态更新");
};

</script>

<style>
.chat-container {
  height: 100vh;
  overflow: hidden;
  flex-shrink: 0;
  transition: width 0.4s cubic-bezier(0.4, 0, 0.2, 1);
  transform-origin: right;
}

/* 宽度状态过渡效果 */
.chat-container.width-quarter {
  box-shadow: 0 4px 6px -1px rgba(0, 0, 0, 0.1);
}

.chat-container.width-half {
  box-shadow: 0 10px 15px -3px rgba(0, 0, 0, 0.1);
}

.chat-container.width-full {
  box-shadow: 0 20px 25px -5px rgba(0, 0, 0, 0.1);
  z-index: 60;
}

.nav-sidebar {
  transition: width 0.4s cubic-bezier(0.4, 0, 0.2, 1);
  flex-shrink: 0;
  height: 100vh;
  width: 0;
}

/* 导航栏展开状态 */
.nav-sidebar.nav-expanded {
  width: 12rem; /* w-48 equivalent (192px) */
}

/* 导航栏收缩状态 */
.nav-sidebar.nav-collapsed {
  width: 0;
}

.chat-messages {
  height: calc(100% - 220px);
  overflow-y: auto;
  padding: 1rem;
  transition: opacity 0.3s ease-in-out;
}

/* 聊天内容区域过渡效果 */
.flex.flex-col.container,
.content-transition {
  transition: all 0.4s cubic-bezier(0.4, 0, 0.2, 1);
}

/* 宽度变化时的内容动画 */
.chat-container.width-quarter .content-transition {
  transform: translateX(0);
}

.chat-container.width-half .content-transition {
  transform: translateX(-2px);
}

.chat-container.width-full .content-transition {
  transform: translateX(-4px);
}

/* 全屏按钮过渡效果 */
.daisy-btn {
  transition: all 0.2s ease-in-out;
}

.daisy-btn:hover {
  transform: scale(1.05);
}

/* 图标旋转动画 */
.fas {
  transition: transform 0.3s ease-in-out;
}

/* 面板初次进入动画 */
.chat-panel-entrance {
  animation: panelSlideIn 0.5s cubic-bezier(0.4, 0, 0.2, 1) both;
}

@keyframes panelSlideIn {
  0% {
    transform: translateX(100%);
    opacity: 0;
  }
  100% {
    transform: translateX(0);
    opacity: 1;
  }
}

.preview-container {
  height: 100vh;
  overflow-y: auto;
}

.task-list {
  max-height: 0;
  overflow: hidden;
  transition: max-height 0.3s ease;
}

.task-list.expanded {
  max-height: 200px;
}

.clickable {
  cursor: pointer;
  transition: transform 0.2s, box-shadow 0.2s;
}

.clickable:hover {
  transform: translateY(-2px);
  box-shadow: 0 4px 6px -1px rgba(0, 0, 0, 0.1),
    0 2px 4px -1px rgba(0, 0, 0, 0.06);
}

.message {
  animation: fadeIn 0.3s ease-in;
}

@keyframes fadeIn {
  from {
    opacity: 0;
    transform: translateY(10px);
  }
  to {
    opacity: 1;
    transform: translateY(0);
  }
}

.attachment-item {
  transition: background-color 0.2s;
}

.attachment-item:hover {
  background-color: rgba(59, 130, 246, 0.1);
}

.task-item {
  transition: background-color 0.2s;
}

.task-item:hover {
  background-color: rgba(59, 130, 246, 0.05);
}

/* 自定义滚动条 */
::-webkit-scrollbar {
  width: 8px;
}

::-webkit-scrollbar-track {
  background: var(--color-neutral-100);
}

::-webkit-scrollbar-thumb {
  background: var(--color-neutral-500);
  border-radius: 4px;
}

::-webkit-scrollbar-thumb:hover {
  background: var(--color-neutral-600);
}

/* Markdown样式 */
.text-gray-700 p {
  margin-bottom: 1rem;
}

/* 响应式聊天气泡样式 */
.daisy-chat-bubble {
  word-wrap: break-word;
  word-break: break-word;
  overflow-wrap: break-word;
  max-width: 100%;
}

/* 最窄模式下的特殊处理 */
.chat-container.width-quarter .daisy-chat-bubble {
  max-width: calc(100vw - 120px);
  min-width: 0;
}

.chat-container.width-quarter .prose {
  max-width: none;
  font-size: 0.875rem;
}

.chat-container.width-quarter .daisy-chat-header {
  font-size: 0.75rem;
}

.chat-container.width-quarter .scenario-card {
  font-size: 0.875rem;
}

/* 确保所有文本内容可以换行 */
.daisy-chat-bubble * {
  word-wrap: break-word;
  word-break: break-word;
  overflow-wrap: break-word;
}

/* 最窄模式下聊天头像的处理 */
.chat-container.width-quarter .daisy-chat-image {
  width: 2rem;
  height: 2rem;
}

.chat-container.width-quarter .daisy-chat-image > div {
  width: 2rem !important;
  height: 2rem !important;
  font-size: 0.75rem;
}

/* 最窄模式下底部输入区域的优化 */
.chat-container.width-quarter .daisy-card-body {
  padding: 0.75rem;
}

.chat-container.width-quarter .daisy-card-actions {
  padding-top: 0.5rem;
}

.chat-container.width-quarter .daisy-btn {
  font-size: 0.75rem;
  padding: 0.375rem 0.75rem;
}

.chat-container.width-quarter .daisy-tooltip .daisy-tooltip-content {
  font-size: 0.75rem;
  max-width: 200px;
}

/* 加载动画 */
.loading-icon {
  display: inline-flex;
  align-items: center;
  margin-left: 4px;
  color: #6b7280;
  font-size: 1rem;
}

/* 代码块样式 */
.code-block {
  position: relative;
  margin: 1rem 0;
}

.code-content {
  margin: 0;
  border-radius: 0.5rem;
}

.Layout_scenarioCaseDetails .hljs {
  background-color: #1e293b;
  color: #e2e8f0;
  border-radius: 0.5rem;
  width: 100%;
  max-width: 100%;
  overflow-x: auto;
  font-size: 0.875rem;
}

/* 最窄模式下的代码块特殊处理 */
.chat-container.width-quarter .hljs {
  font-size: 0.75rem;
  padding: 0.75rem;
}

.chat-container.width-quarter pre {
  white-space: pre-wrap;
  word-break: break-all;
  overflow-wrap: break-word;
}

/* 聊天消息中的mention标签样式优化 */
.Layout_scenarioCaseDetails .daisy-badge {
  max-width: 120px !important;
  overflow: hidden !important;
  text-overflow: ellipsis !important;
  white-space: nowrap !important;
  display: inline-flex !important;
  align-items: center !important;
  justify-content: flex-start !important;
  text-align: left !important;
  direction: ltr !important;
  margin-right: 4px !important;
  padding-left: 6px !important;
  padding-right: 8px !important;
  min-width: 0 !important;
  flex-shrink: 1 !important;
  box-sizing: border-box !important;
}

/* 用户消息气泡样式 */
.user-message-bubble {
  margin-left: auto;
  margin-right: 0;
  color: hsl(var(--pc)) !important;
}

/* AI消息气泡样式 */
.ai-message-bubble {
  /* border-bottom-left-radius: 0.25rem !important; */
  margin-left: 0;
  margin-right: auto;
  background-color: #f3f4f6 !important;
  color: #374151 !important;
}

/* 确保DaisyUI聊天气泡样式正确应用 */
.Layout_scenarioCaseDetails .daisy-chat-bubble {
  min-height: 2.75rem;
  min-width: 2.75rem;
  word-wrap: break-word;
  word-break: break-word;
  overflow-wrap: break-word;
}

.Layout_scenarioCaseDetails .daisy-chat-bubble.bg-gray-100 {
  background-color: #f3f4f6 !important;
  color: #374151 !important;
}

/* 在最窄模式下进一步限制mention标签宽度 */
.chat-container.width-quarter .daisy-badge {
  max-width: 80px !important;
  font-size: 0.75rem !important;
}

/* 消息容器样式 */
.message-container {
  display: flex;
  flex-direction: column;
  gap: 1rem;
}

/* 响应式调整 */
.chat-container.width-quarter .message-container {
  padding: 0.75rem;
}

.chat-container.width-half .message-container {
  padding: 1rem;
}

.chat-container.width-full .message-container {
  padding: 1.5rem;
}

/* 确保mention标签在聊天气泡中不会撑破布局 */
.user-message-bubble .daisy-badge,
.ai-message-bubble .daisy-badge {
  max-width: min(120px, 30vw) !important;
}

.chat-container.width-quarter .user-message-bubble .daisy-badge,
.chat-container.width-quarter .ai-message-bubble .daisy-badge {
  max-width: min(80px, 25vw) !important;
}

/* 确保聊天消息中的标签内容从左开始显示 */
.Layout_scenarioCaseDetails .daisy-badge * {
  text-align: left !important;
  direction: ltr !important;
  overflow: hidden !important;
  text-overflow: ellipsis !important;
  white-space: nowrap !important;
  max-width: 100% !important;
  min-width: 0 !important;
}

/* 针对所有聊天消息容器中的mention标签 */
.message-container .daisy-badge {
  text-align: left !important;
  justify-content: flex-start !important;
  align-items: center !important;
  display: inline-flex !important;
}

.message-container .daisy-badge span {
  display: block !important;
  width: 100% !important;
  text-align: left !important;
  overflow: hidden !important;
  text-overflow: ellipsis !important;
  white-space: nowrap !important;
}

/* 强制聊天气泡内的badge从左开始显示文本 */
.daisy-chat-bubble .daisy-badge,
.user-message-bubble .daisy-badge,
.ai-message-bubble .daisy-badge {
  text-align: left !important;
  justify-content: flex-start !important;
  align-items: center !important;
  display: inline-flex !important;
  direction: ltr !important;
}

/* 最高优先级：确保prose内容中的badge也正确对齐 */
.prose .daisy-badge,
.prose-sm .daisy-badge {
  text-align: left !important;
  justify-content: flex-start !important;
  align-items: center !important;
  display: inline-flex !important;
  direction: ltr !important;
  overflow: hidden !important;
  text-overflow: ellipsis !important;
  white-space: nowrap !important;
}

/* 最终保障：针对所有可能的badge容器 */
.Layout_scenarioCaseDetails [class*="badge"],
.Layout_scenarioCaseDetails .daisy-badge-success,
.Layout_scenarioCaseDetails .daisy-badge-primary,
.Layout_scenarioCaseDetails .daisy-badge-warning,
.Layout_scenarioCaseDetails .daisy-badge-secondary {
  text-align: left !important;
  justify-content: flex-start !important;
  padding-left: 6px !important;
  padding-right: 8px !important;
}

/* 确保flex布局正确应用 */
.Layout_scenarioCaseDetails .mx-1 {
  margin-left: 0.25rem !important;
  margin-right: 0.25rem !important;
  display: inline-flex !important;
  align-items: center !important;
  justify-content: flex-start !important;
}

/* 确保聊天消息正确对齐 */
.daisy-chat {
  display: flex;
  flex-direction: row;
  align-items: flex-end;
  gap: 0.5rem;
  margin-bottom: 1rem;
  width: 100%;
}

.daisy-chat-start {
  justify-content: flex-start;
}

.daisy-chat-end {
  justify-content: flex-end;
  flex-direction: row-reverse;
}

.daisy-chat-image {
  flex-shrink: 0;
}

.daisy-chat-header {
  font-size: 0.75rem;
  opacity: 0.6;
  margin-bottom: 0.125rem;
}

.daisy-chat-end .daisy-chat-header {
  text-align: right;
}

.daisy-chat-bubble {
  position: relative;
  display: block;
  padding: 0.75rem 1rem;
  border-radius: 1rem;
  min-height: 2.75rem;
  min-width: 2.75rem;
  word-wrap: break-word;
  word-break: break-word;
  overflow-wrap: break-word;
}

.daisy-chat-start .daisy-chat-bubble {
  border-bottom-left-radius: 0.25rem;
  margin-left: 0;
  margin-right: auto;
}

.daisy-chat-end .daisy-chat-bubble {
  border-bottom-right-radius: 0.25rem;
  margin-right: 0;
  margin-left: auto;
}

.daisy-chat-bubble-primary {
  color: hsl(var(--pc));
}

/* 响应式消息气泡宽度 */
.chat-container.width-quarter .daisy-chat-bubble {
  max-width: calc(100% - 3rem);
}

.chat-container.width-half .daisy-chat-bubble {
  max-width: calc(100% - 4rem);
}

.chat-container.width-full .daisy-chat-bubble {
  max-width: calc(100% - 5rem);
}
</style>