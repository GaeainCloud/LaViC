import { NodeEditor, ClassicPreset } from "rete"; // 导入 Rete.js 的核心模块和经典预设
import { AreaPlugin, AreaExtensions} from "rete-area-plugin"; // 导入区域插件和扩展
import {
  ConnectionPlugin,
  Presets as ConnectionPresets,
  ClassicFlow,
  getSourceTarget,
} from "rete-connection-plugin"; // 导入连接插件和预设
import { VuePlugin, Presets } from "rete-vue-plugin"; // 导入 Vue 插件和预设
import {
  AutoArrangePlugin,
  Presets as ArrangePresets,
  ArrangeAppliers
} from "rete-auto-arrange-plugin"; // 导入自动排列插件
import initRete_NodeContent from "./initRete_NodeContent.vue"; // 导入节点内容

import CustomNode from "./CustomNode.vue"; // 导入自定义节点
import CustomConnection from "./CustomConnection.vue"; // 导入自定义连接
// import SelectableConnection from "./SelectableConnection.vue";
import CustomSocket from "./CustomSocket.vue"; // 导入自定义插槽
import { addCustomBackground } from "./custom-background"; // 导入自定义背景

import { message, Modal } from 'ant-design-vue';
import { ElStep } from "element-plus";

export async function createEditor(container,handleConnectionMade) {
  // 确保 log 是一个函数
  // 创建一个新的插槽
  const socket = new ClassicPreset.Socket("socket");

  // 创建一个新的节点编辑器
  const editor = new NodeEditor('demo@0.1.0'); // 确保传入一个唯一的ID

  // 创建一个新的区域插件并将其附加到容器
  const area = new AreaPlugin(container);

  // 创建一个新的连接插件
  const connection = new ConnectionPlugin();

  // 创建一个新的 Vue 渲染插件
  const render = new VuePlugin();

  // 创建一个新的自动排列插件
  const arrange = new AutoArrangePlugin();

  AreaExtensions.selectableNodes(area, AreaExtensions.selector(), {
    accumulating: AreaExtensions.accumulateOnCtrl()
  });


  // function SelectableConnectionBind(props) {
  //   const id = props.data.id;
  //   const label = 'connection';
  
  //   return {
  //     components: {
  //       SelectableConnection
  //     },
  //     render(h) {
  //       return h(SelectableConnection, {
  //         props: {
  //           ...props
  //         },
  //         on: {
  //           click() {
  //             selector.add(
  //               {
  //                 id,
  //                 label,
  //                 translate() {},
  //                 unselect() {
  //                   props.data.selected = false;
  //                   area.update('connection', id);
  //                 }
  //               },
  //               accumulating.active()
  //             );
  //             props.data.selected = true;
  //             area.update('connection', id);
  //           }
  //         }
  //       });
  //     }
  //   };
  // }
  

  render.addPreset(
    Presets.classic.setup({
      customize: {
        // control(data) {
        //   return initRete_NodeContent;
        // },
        node(context) {
          // if (context.payload.label === "Custom") {
            return CustomNode;
          // }
          // return Presets.classic.Node;
        },
        socket(context) {
          return CustomSocket;
        },
        connection(context) {
          return CustomConnection;
          // return SelectableConnectionBind;
        }
      }
    })
  );
  arrange.addPreset(ArrangePresets.classic.setup());

  //连接线时的判断
  const classicFlow = new ClassicFlow({
    canMakeConnection(from, to) {
      const [source, target] = getSourceTarget(from, to) || [null, null];
      if (!source || !target || from === to) return false;
  
      let sourceNode = editor.getNode(source.nodeId);
      let targetNode = editor.getNode(target.nodeId);
  
      // 检查 sourceNode 和 targetNode 的端口类型是否匹配
      const isMatchingPortType = sourceNode.child.outputPortType.some(outputType =>
        targetNode.child.inputPortType.includes(outputType)
      );
  
      if (!isMatchingPortType) {
        message.error("节点类型不匹配");
        connection.drop();
        return false;
      } else {
        // 当连接成功时，调用传入的回调
        handleConnectionMade({ source: sourceNode, target: targetNode });
        return { source: sourceNode, target: targetNode };
      }
    },
  });

  // connection.addPreset(ConnectionPresets.classic.setup());
  // 将 ClassicFlow 实例添加到 connection 插件
  connection.addPreset(() => classicFlow);
  
  addCustomBackground(area);

  editor.use(area);
  area.use(connection);
  area.use(render);
  area.use(arrange);

  AreaExtensions.simpleNodesOrder(area);

  // 缩放到适合区域内的所有节点
  AreaExtensions.zoomAt(area, editor.getNodes());

  // 自动排列配置
  const applier = new ArrangeAppliers.TransitionApplier({
    duration: 500,
    timingFunction: (t) => t,
    async onTick() {
      await AreaExtensions.zoomAt(area, editor.getNodes());
    }
  });

  // 返回编辑器实例
  let reteConfig = {
    editor,
    render,
    area,
    arrange,
    applier,
    layout: async (animate) => {
      try {
        await arrange.layout({ applier: animate ? applier : undefined });
        AreaExtensions.zoomAt(area, editor.getNodes());
      } catch (error) {
        console.error("Error during layout:", error);
      }
    },
    destroy: () => area.destroy(),
    classicFlow,
  };
  return reteConfig;
}