const getAgentId = (agent) => {
  if (typeof agent === 'string' || typeof agent === 'number') return String(agent)
  return String(agent?.agentId ?? agent?.key ?? agent?.agentid ?? agent?.agentRuntimeId ?? '')
}

const getConfiguredChildren = (agent) => {
  if (Array.isArray(agent?.children)) return agent.children
  if (Array.isArray(agent?.subAgentInstances)) return agent.subAgentInstances
  return []
}

const createRegistry = (agents) => {
  const agentsById = new Map()
  const configuredParentByChild = new Map()
  const orderById = new Map()
  const topLevelIds = []
  let order = 0

  const visit = (agent, parentId = '') => {
    const agentId = getAgentId(agent)
    if (!agentId) return
    if (!agentsById.has(agentId)) {
      agentsById.set(agentId, agent)
      orderById.set(agentId, order++)
    }
    if (parentId && !configuredParentByChild.has(agentId)) configuredParentByChild.set(agentId, parentId)
    getConfiguredChildren(agent).forEach(child => visit(child, agentId))
  }

  ;(Array.isArray(agents) ? agents : []).forEach(agent => {
    const agentId = getAgentId(agent)
    if (agentId) topLevelIds.push(agentId)
    visit(agent)
  })
  return { agentsById, configuredParentByChild, orderById, topLevelIds }
}

const createTreeNode = (agent) => {
  const key = getAgentId(agent)
  const generatedTitle = [agent?.agentName, agent?.instanceName].filter(Boolean).join('(')
  return {
    ...agent,
    key,
    agentId: agent?.agentId ?? key,
    title: agent?.title || generatedTitle + (agent?.agentName && agent?.instanceName ? ')' : '') || key,
    campSig: agent?.campSig ?? agent?.agentCamp,
    children: [],
    waypoints: agent?.waypoints,
    healthPoint: agent?.healthPoint || 0
  }
}

const applyRuntimeSnapshot = (node, runtimeAgent) => {
  if (!runtimeAgent) return node
  const runtimeSpeed = Number(runtimeAgent.speed)
  if (Number.isFinite(runtimeSpeed)) node.speed = runtimeSpeed

  const position = runtimeAgent.position
  const longitude = Number(position?.lon)
  const latitude = Number(position?.lat)
  const height = Number(position?.alt)
  if (Number.isFinite(longitude) && Number.isFinite(latitude) && (longitude !== 0 || latitude !== 0)) {
    node.longitude = longitude
    node.latitude = latitude
    if (Number.isFinite(height)) node.height = height
  }
  return node
}

const sortByConfiguredOrder = (nodes, orderById) => {
  nodes.sort((left, right) => {
    const leftOrder = orderById.get(String(left.key)) ?? Number.MAX_SAFE_INTEGER
    const rightOrder = orderById.get(String(right.key)) ?? Number.MAX_SAFE_INTEGER
    return leftOrder - rightOrder
  })
  nodes.forEach(node => sortByConfiguredOrder(node.children || [], orderById))
  return nodes
}

export const buildConfiguredAgentTree = (agents) => {
  const registry = createRegistry(agents)
  const nodesById = new Map()
  registry.agentsById.forEach((agent, agentId) => nodesById.set(agentId, createTreeNode(agent)))

  const childIds = new Set()
  registry.configuredParentByChild.forEach((parentId, childId) => {
    const parent = nodesById.get(parentId)
    const child = nodesById.get(childId)
    if (!parent || !child || parent === child) return
    parent.children.push(child)
    childIds.add(childId)
  })

  const roots = []
  registry.topLevelIds.forEach(agentId => {
    const node = nodesById.get(agentId)
    if (node && !childIds.has(agentId) && !roots.includes(node)) roots.push(node)
  })
  nodesById.forEach((node, agentId) => {
    if (!childIds.has(agentId) && !roots.includes(node)) roots.push(node)
  })
  return sortByConfiguredOrder(roots, registry.orderById)
}

export const reconcileRuntimeAgentTree = (agents, runtimeAgents, attachAgents) => {
  if (!Array.isArray(runtimeAgents)) return buildConfiguredAgentTree(agents)
  const registry = createRegistry(agents)
  const runtimeById = new Map(runtimeAgents
    .map(runtimeAgent => [getAgentId(runtimeAgent), runtimeAgent])
    .filter(([agentId]) => Boolean(agentId)))
  const liveIds = new Set(runtimeById.keys())
  const nodesById = new Map()
  liveIds.forEach(agentId => {
    const configuredAgent = registry.agentsById.get(agentId)
    if (configuredAgent) {
      nodesById.set(agentId, applyRuntimeSnapshot(
        createTreeNode(configuredAgent),
        runtimeById.get(agentId)
      ))
    }
  })

  const runtimeParentByChild = new Map()
  ;(Array.isArray(attachAgents) ? attachAgents : []).forEach(parent => {
    const parentId = String(parent?.parentagentId ?? '')
    ;(Array.isArray(parent?.attachchilds) ? parent.attachchilds : []).forEach(child => {
      const childId = String(child?.childagentId ?? '')
      if (parentId && childId) runtimeParentByChild.set(childId, parentId)
    })
  })

  // Gaeactor can keep mounted resource agents in a running state after their
  // carrier has been removed. They are not detached weapons: the attachment
  // snapshot still points at the missing parent, so neither they nor nested
  // mounted descendants should be promoted to root nodes.
  const suppressedAttachedIds = new Set()
  let suppressionChanged = true
  while (suppressionChanged) {
    suppressionChanged = false
    runtimeParentByChild.forEach((parentId, childId) => {
      if (suppressedAttachedIds.has(childId)) return
      if (!liveIds.has(parentId) || suppressedAttachedIds.has(parentId)) {
        suppressedAttachedIds.add(childId)
        suppressionChanged = true
      }
    })
  }
  suppressedAttachedIds.forEach(agentId => nodesById.delete(agentId))

  const attachedChildIds = new Set()
  runtimeParentByChild.forEach((parentId, childId) => {
    const parent = nodesById.get(parentId)
    const child = nodesById.get(childId)
    if (!parent || !child || parent === child) return
    parent.children.push(child)
    attachedChildIds.add(childId)
  })
  const roots = []
  nodesById.forEach((node, agentId) => {
    if (!attachedChildIds.has(agentId)) roots.push(node)
  })
  return sortByConfiguredOrder(roots, registry.orderById)
}

const detachNode = (nodes, agentId) => {
  for (const node of nodes) {
    const childIndex = (node.children || []).findIndex(child => String(child.key) === agentId)
    if (childIndex !== -1) return node.children.splice(childIndex, 1)[0]
    const nested = detachNode(node.children || [], agentId)
    if (nested) return nested
  }
  return null
}

const cloneTreeNodes = (nodes) => nodes.map(node => ({
  ...node,
  children: cloneTreeNodes(Array.isArray(node.children) ? node.children : [])
}))

export const promoteSeparatedAgents = (tree, separatedAgentIds) => {
  const sourceTree = Array.isArray(tree) ? tree : []
  const rootIds = new Set(sourceTree.map(node => String(node.key)))
  const idsToPromote = [...new Set((Array.isArray(separatedAgentIds) ? separatedAgentIds : [])
    .map(String).filter(agentId => agentId && !rootIds.has(agentId)))]
  if (idsToPromote.length === 0) return sourceTree

  const nextTree = cloneTreeNodes(sourceTree)
  let changed = false
  idsToPromote.forEach(agentId => {
    const detached = detachNode(nextTree, agentId)
    if (detached) {
      nextTree.push(detached)
      changed = true
    }
  })
  return changed ? nextTree : sourceTree
}

export const countAgentTreeNodes = (tree) => (Array.isArray(tree) ? tree : []).reduce(
  (count, node) => count + 1 + countAgentTreeNodes(node.children || []), 0
)

export const flattenRuntimeAgentTree = (tree) => {
  const result = []
  const seen = new Set()
  const visit = (node) => {
    const id = getAgentId(node)
    if (!id || seen.has(id)) return
    seen.add(id)
    result.push({ ...node, children: [] })
    getConfiguredChildren(node).forEach(visit)
  }
  ;(Array.isArray(tree) ? tree : []).forEach(visit)
  return result
}
