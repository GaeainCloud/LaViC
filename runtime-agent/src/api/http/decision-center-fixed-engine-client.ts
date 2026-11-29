/** Browser-only, uncredentialed localhost telemetry preview. */
export const decisionCenterFixedEngineClient = String.raw`
let fixedEngineGroup='';
async function readFixedEngine(){
  $('fixedEngineRefresh').disabled=true;
  $('fixedEngineStatus').className='spaced';
  $('fixedEngineStatus').textContent='读取本机引擎组与实时实例…';
  $('fixedEngineData').replaceChildren();
  try{
    const url='/api/runtime/fixed-engine'+(fixedEngineGroup?'?group='+encodeURIComponent(fixedEngineGroup):'');
    const response=await fetch(url,{credentials:'omit'});
    const result=await response.json();
    if(!response.ok)throw Error(['LOCAL_READ_ONLY_ONLY','OPERATOR_AUTH_REQUIRED'].includes(result.code)?'只读固定连接仅允许从服务所在机器的 localhost 页面访问':result.code||'读取失败');
    choices($('fixedEngineGroups'),[['','自动选择'],...result.groups.map(g=>[g.groupName,(g.groupName==='static'?'静态组':'动态组')+' · '+g.groupName+' · '+g.hubUrl])],fixedEngineGroup);
    if(!result.selectedGroup){$('fixedEngineStatus').textContent=result.requiresSelection?'发现多个动态组，请明确选择本次引擎组':'未发现可读取的本机 V1 引擎组';return;}
    const live=result.live;
    $('fixedEngineStatus').textContent=result.selectedGroup.groupName+' · '+result.selectedGroup.hubUrl+' · '+(live.ok?'实时实例 '+live.instanceCount+' 个':'读取失败：'+live.error)+' · '+time(result.checkedAt);
    if(!live.ok)return;
    const data=$('fixedEngineData');
    data.append(node('p','以下是引擎 AgentRuntimeState 的只读摘要；阵营归属仅以引擎实际返回的 campSig 为准。','muted'));
    const table=node('table'),head=node('tr');for(const title of ['实例 ID','状态','实时 iffcode','引擎 campSig'])head.append(node('th',title));table.append(head);
    for(const item of live.instances){const tr=node('tr');for(const key of ['agentId','status','iffcode','campSig'])tr.append(node('td',item[key]||'—'));table.append(tr);}
    const wrapper=node('div',undefined,'table-wrap');wrapper.append(table);data.append(wrapper);
    if(live.instanceCount>live.instances.length)data.append(node('p','仅显示前 '+live.instances.length+' 个实例','muted'));
  }catch(e){$('fixedEngineStatus').textContent=e.message;$('fixedEngineStatus').className='error';}
  finally{$('fixedEngineRefresh').disabled=false;}
}
$('fixedReadOnly').onclick=()=>{$('notice').textContent='';$('fixedEngineDialog').showModal();readFixedEngine();};
$('fixedEngineRefresh').onclick=readFixedEngine;
$('fixedEngineGroups').onchange=()=>{fixedEngineGroup=$('fixedEngineGroups').value;readFixedEngine();};
`;
