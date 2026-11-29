export function buildTree(data) {
    const tree = [];
  
    // 辅助函数，根据 key 查找节点
    function findNodeByKey(key, nodes) {
      return nodes.find(node => node.key === key);
    }
  
    // 递归处理节点
    function processNode(nodeData, currentLevel) {
      const node = {
        title: nodeData.agentName,
        key: nodeData.agentId,
        children: []
      };
  
      // 处理子节点
      if (nodeData.subAgentInstances) {
        nodeData.subAgentInstances.forEach(subNodeData => {
          processNode(subNodeData, node.children);
        });
      }
      if(nodeData.asmParentPath){
        // 根据 asmParentPath 确定节点的位置
        const parentPath = nodeData.asmParentPath.split('/').slice(1); // 去掉第一个元素
        if (parentPath.length > 0) {
          let parentNode = null;
          parentPath.forEach(key => {
            parentNode = findNodeByKey(key, currentLevel);
            if (parentNode) {
              if (!parentNode.children) parentNode.children = [];
              currentLevel = parentNode.children;
            }
          });
          currentLevel.push(node);
        } else {
          // 根节点
          tree.push(node);
        }
  
      }
      // 清除空 children
      if (node.children.length === 0) {
        delete node.children;
      }
    }
  
    // 处理每个数据节点
    data.forEach(nodeData => {
      processNode(nodeData, tree);
    });
  
    return tree;
  }

