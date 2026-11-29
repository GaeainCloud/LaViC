<template>
    <div style="height: 100%">
      <!-- <a-button @click="codeBeauty">格式化</a-button> -->
        <codemirror
            v-model="codeM"
            :placeholder="editorPlaceholder"
            :style="{ height: resolvedHeight, fontSize: '14px' }"
            :autofocus="true"
            :indent-with-tab="true"
            :tabSize="tabSize"
            :extensions="extensions"
            :scrollbarStyle="null"
            @change="handleChange"
            @ready="onEditorReady"
        />
        <!-- <div class="sql-format">
            <span @click="formatSql">格式化代码</span>
            <span @click="clearVal">一键清空</span>
        </div> -->
    </div>
</template>

<script setup>
import { onMounted, watch, ref, defineProps, defineEmits, computed } from 'vue'
import {Codemirror} from "vue-codemirror";
import { linter, lintGutter } from '@codemirror/lint';
import { EditorSelection } from '@codemirror/state';
import {Gaea} from '../../../assets/gaeascript/gaea'
import {EditorView} from "@codemirror/view"

let diagnostics = ref([]);
let editorView = ref(null); // 用来存储 EditorView 实例

// 动态生成 JSON Linter 并保存诊断信息
const createDynamicJsonLinter = (rules) => {
  return linter(view => {
    const doc = view.state.doc;
    const jsonStr = doc.toString();
    const localDiagnostics = [];
    try {
      const json = JSON.parse(jsonStr);

      rules.forEach(rule => {
        const { key, pattern, type, message } = rule;
        const jsonKeyPath = `"${key}"`;
        const position = jsonStr.indexOf(jsonKeyPath);

        if (position !== -1) {
          let errMessage = message;
          let errSeverity = 'error';

          if (type) {
            if (typeof json[key] !== type) {
              errMessage = `${key} 错误: ${message}`;
            } else if (type === 'array' && json[key] === null) {
              errMessage = `${key} 错误: ${message}`;
              errSeverity = 'warning'; // 如果数组字段为 null，显示为警告
            }
          } else if (pattern && json[key]) {
            if (!pattern.test(json[key])) {
              errMessage = `${key} 错误: ${message}`;
            }
          }

          if (errMessage) {
            const diagnostic = {
              from: position,
              to: position + jsonKeyPath.length,
              severity: errSeverity,
              message: errMessage
            };
            localDiagnostics.push(diagnostic);
          }
        }
      });
    } catch (e) {
      const match = e.message.match(/line (\d+), col (\d+)/);
      if (match) {
        const line = Number(match[1]) - 1;
        const col = Number(match[2]) - 1;
        const diagnostic = {
          from: doc.line(line).from + col,
          to: doc.line(line).to,
          severity: 'error',
          message: e.message,
        };
        localDiagnostics.push(diagnostic);
      }
    }

    diagnostics.value = localDiagnostics; // 更新保存的诊断信息
    return localDiagnostics;
  });
};

const emit = defineEmits(['change', 'update:modelValue'])
const props = defineProps({
  modelValue: {
    type: String,
    default: "",
  },
  editorPlaceholder: {
    type: String,
    default: "请输入代码",
  },
  editorHeight: {
    type: [String, Number],
    default: "300",
  },
  tabSize: {
    type: Number,
    default: 2,
  },
  errorRules: {
    type: Array,
    default: () => []
  }
})

const resolvedHeight = computed(() => {
  const raw = props.editorHeight;
  if (typeof raw === 'number') return `${raw}px`;
  if (typeof raw !== 'string') return '300px';

  const trimmed = raw.trim();
  if (/^\d+(\.\d+)?$/.test(trimmed)) return `${trimmed}px`;
  return trimmed || '300px';
});

const codeM = ref('');
const extensions = ref([
  Gaea(),
  lintGutter(), // 用于显示诊断信息
]);

onMounted(()=>{
  codeM.value = props.modelValue || ''
  if (props.errorRules.length > 0) {
    updateExtensionsWithRules(props.errorRules);
  }
})

watch(() => props.modelValue, (newValue) => {
  if (newValue !== codeM.value) {
    codeM.value = newValue || '';
  }
});

watch(codeM, (newValue) => {
  emit('update:modelValue', newValue);
  emit('change', newValue);
});

// 监听 errorRules 的变化
watch(() => props.errorRules, (newRules) => {
  // 当 errorRules 更新时，更新 extensions
  if (newRules && newRules.length > 0) {
    // 如果 newRules 不为空，更新 extensions
    updateExtensionsWithRules(newRules);
  }else{
    updateExtensionsWithRules([]);
  }
});

// 定义一个方法来更新 extensions
const updateExtensionsWithRules = (rules) => {
  extensions.value = [
    Gaea(),
    createDynamicJsonLinter(rules), // 使用当前的 errorRules 创建 linter
    lintGutter(),
  ];
};

//编辑器完全加载并准备好后触发的一个事件
const onEditorReady = (view) => {
  editorView.value = view;
};

// 实现定位到指定错误的方法
const goToError = (index) => {
  if (diagnostics.value.length > index && editorView.value) {
    const error = diagnostics.value[index];
    editorView.value.dispatch({
      selection: EditorSelection.range(error.from, error.to),
      effects: EditorView.scrollIntoView(error.from, { y: 'center' }), // 滚动到错误位置
    });
    editorView.value.focus();
  }
};

// 暴露方法给父组件
defineExpose({
  goToError
});

const handleChange = () => {
  // codemirror 的 v-model 会自动更新 codeM，这里不需要额外处理
};
</script>
<style lang="scss">
.sql-format {
  background-color: #f7f7f7;
  text-align: right;
  color: #2a99ff;
  padding: 10px;

  span:hover {
    cursor: pointer;
    text-decoration: underline;
  }

  > span:first-child {
    margin-right: 10px;
  }
}

.cm-gutters:first-child {
  display: none !important;
}
.cm-panels:first-child{
  display: none !important;

}


</style>
