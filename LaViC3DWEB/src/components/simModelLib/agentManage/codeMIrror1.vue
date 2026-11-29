<template>
  <div class="in-coder-panel">
    <textarea ref="textareaRef" v-model="code" autofocus="true"></textarea>
  </div>
</template>

<script setup>
import { ref, onMounted, defineEmits, defineProps, watch } from 'vue';
import CodeMirror from 'codemirror';
// import 'codemirror/lib/codemirror.css';
// import 'codemirror/theme/idea.css';
// import 'codemirror/mode/javascript/javascript.js'; // 根据需要调整模式
import { basicSetup } from "codemirror";
  import { indentWithTab } from "@codemirror/commands";
  import { EditorView, keymap } from "@codemirror/view";
  import "codemirror/lib/codemirror.css";

  import "codemirror/theme/solarized.css";
  import "codemirror/theme/idea.css";
  import "codemirror/theme/darcula.css";
  //提示工具依赖包
  import "codemirror/addon/hint/show-hint.css";
  import "codemirror/addon/hint/show-hint.js";
  import "codemirror/addon/hint/sql-hint.js";
  import "codemirror/mode/sql/sql.js";
  import "codemirror/mode/lua/lua.js";

const emits = defineEmits(['codeValue']);
const props = defineProps({
  codeM: String,
});

let code = ref('');
const textareaRef = ref(null);
let coder = null;

const options = {
  tabSize: 2,
  lineNumbers: true,
  mode: 'text/x-lua', // 根据需要调整模式
  theme: 'idea',
  readOnly: false,
  autofocus: true,
  styleActiveLine: true,
  matchBrackets: true,
};

onMounted(() => {
  initialize();
  if (props.codeM) {
    coder.setValue(props.codeM);
  }
});

const initialize = () => {
  coder = CodeMirror.fromTextArea(textareaRef.value, options);
  coder.setSize('100%', '400px');
  coder.setValue(code.value);
  coder.on('change', (editor) => {
    code.value = editor.getValue();
    emits('codeValue', code.value);
  });
};

watch(() => props.codeM, (newValue) => {
  if (coder && newValue !== coder.getValue()) {
    coder.setValue(newValue);
  }
});
</script>

<style scoped>
.in-coder-panel {
  flex-grow: 1;
  display: flex;
  position: relative;
}
.CodeMirror {
  flex-grow: 1;
  height: auto;
}
.CodeMirror-code {
  line-height: 22px;
  font-size: 17px;
}
</style>
