import { describe, expect, it } from 'vitest'
import {
  buildConfiguredAgentTree,
  countAgentTreeNodes,
  flattenRuntimeAgentTree,
  promoteSeparatedAgents,
  reconcileRuntimeAgentTree
} from '../runtimeAgentTree.js'

const configuredAgents = [{
  agentId: 'plane-1',
  agentName: 'UAV',
  instanceName: '1',
  agentCamp: 'red',
  subAgentInstances: [
    { agentId: 'missile-1', agentName: 'FT-7B', instanceName: '1', agentCamp: 'red' },
    { agentId: 'missile-2', agentName: 'FT-7B', instanceName: '2', agentCamp: 'red' }
  ]
}, {
  agentId: 'aircraft-1',
  agentName: 'Aircraft',
  instanceName: '01',
  agentCamp: 'blue'
}]

describe('runtime agent tree', () => {
  it('preserves configured attachment and stable flattening before a simulation starts', () => {
    const tree = buildConfiguredAgentTree(configuredAgents)
    expect(tree.map(node => node.key)).toEqual(['plane-1', 'aircraft-1'])
    expect(tree[0].children.map(child => child.key)).toEqual(['missile-1', 'missile-2'])
    expect(tree[0].title).toBe('UAV(1)')
    expect(countAgentTreeNodes(tree)).toBe(4)
    expect(flattenRuntimeAgentTree(tree).map(node => node.key)).toEqual([
      'plane-1', 'missile-1', 'missile-2', 'aircraft-1'
    ])
  })

  it('promotes live detached missiles to root nodes', () => {
    const tree = reconcileRuntimeAgentTree(
      configuredAgents,
      [{ agentId: 'plane-1' }, { agentId: 'missile-1' }],
      []
    )
    expect(tree.map(node => node.key)).toEqual(['plane-1', 'missile-1'])
    expect(tree[0].children).toEqual([])
  })

  it('keeps a live mounted missile below its runtime parent', () => {
    const tree = reconcileRuntimeAgentTree(
      configuredAgents,
      [
        { agentId: 'plane-1', speed: 23.3 },
        {
          agentId: 'missile-1',
          speed: 23.3,
          position: { lon: 119.5, lat: 25.5, alt: 4100 }
        }
      ],
      [{ parentagentId: 'plane-1', attachchilds: [{ childagentId: 'missile-1' }] }]
    )
    expect(tree).toHaveLength(1)
    expect(tree[0].children.map(child => child.key)).toEqual(['missile-1'])
    expect(tree[0].children[0]).toMatchObject({
      speed: 23.3,
      longitude: 119.5,
      latitude: 25.5,
      height: 4100
    })
  })

  it('suppresses still-mounted resource agents after their runtime parent is removed', () => {
    const tree = reconcileRuntimeAgentTree(
      configuredAgents,
      [{ agentId: 'missile-1', status: 'running' }],
      [{ parentagentId: 'plane-1', attachchilds: [{ childagentId: 'missile-1' }] }]
    )

    expect(tree).toEqual([])
  })

  it('does not replace configured coordinates with an unresolved runtime origin', () => {
    const agents = [{ agentId: 'missile-1', longitude: 119.4, latitude: 25.6, height: 100 }]
    const tree = reconcileRuntimeAgentTree(
      agents,
      [{ agentId: 'missile-1', speed: 0, position: { lon: 0, lat: 0, alt: 0 } }],
      []
    )
    expect(tree[0]).toMatchObject({ longitude: 119.4, latitude: 25.6, height: 100, speed: 0 })
  })

  it('does not resurrect recycled missiles and supports immediate streamed detach', () => {
    const refreshed = reconcileRuntimeAgentTree(configuredAgents, [{ agentId: 'plane-1' }], [])
    expect(countAgentTreeNodes(refreshed)).toBe(1)
    expect(refreshed[0].children).toEqual([])
    const promoted = promoteSeparatedAgents(buildConfiguredAgentTree(configuredAgents), ['missile-1'])
    expect(promoted.map(node => node.key)).toEqual(['plane-1', 'aircraft-1', 'missile-1'])
  })

  it('returns an empty tree when the engine has no live agents', () => {
    expect(reconcileRuntimeAgentTree(configuredAgents, [], [])).toEqual([])
  })
})
