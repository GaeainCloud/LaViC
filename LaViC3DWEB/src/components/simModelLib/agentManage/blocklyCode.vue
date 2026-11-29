<template>
  <div class="demo1">
    <a-row>
      <a-col :span="12">
        <div id="blockly-div"></div>
      </a-col>
      <a-col :span="12">
        <div id="code-box">
          <code>
            {{ code }}
          </code>
        </div>
      </a-col>
    </a-row>
  </div>
</template>

<script setup>
import { ref, reactive, onMounted } from 'vue';
import * as Blockly from 'blockly';
import {javascriptGenerator} from 'blockly/javascript';
import * as Ch from 'blockly/msg/zh-hans';   // 中文语言包

const workspace = ref(null);
const code = ref('');
// 工具箱
const toolbox = reactive({
  kind: 'flyoutToolbox',
  contents: [
    {
      kind: 'block',
      type: 'controls_if'
    },
    {
      kind: 'block',
      type: 'controls_whileUntil'
    },
    {
      kind: 'block',
      type: 'logic_compare'
    },
    {
      kind: 'block',
      type: 'logic_operation'
    },
    {
      kind: 'block',
      type: 'logic_negate'
    },
    {
      kind: 'block',
      type: 'logic_boolean'
    },
    {
      kind: 'block',
      type: 'logic_null'
    },
    {
      kind: 'block',
      type: 'logic_ternary'
    },
    {
      kind: 'block',
      type: 'text_print'
    }
  ]
});
Blockly.setLocale(Ch);
// 初始化 Blockly
const initBlockly = () => {
  workspace.value = Blockly.inject('blockly-div', {
    toolbox: toolbox
  });
  workspace.value.addChangeListener(updateCode);
};

// 更新代码
const updateCode = () => {
  if (workspace.value) {
    code.value = javascriptGenerator.workspaceToCode(workspace.value);
  } else {
    console.error('Workspace is not initialized');
  }
};

onMounted(() => {
  initBlockly();
});
</script>

<style scoped>
  #blockly-div {
    width: 800px;
    height: 400px;
    margin-left: 80px;
  }

  #code-box {
    width: 700px;
    height: 378px;
    padding: 10px;
    border: 1px solid #c6c6c6;
  }
</style>