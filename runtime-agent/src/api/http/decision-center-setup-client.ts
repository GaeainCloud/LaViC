/** Forms for the V1 faction workflow; no browser storage or credential persistence. */
export const decisionCenterSetupClient = String.raw`
let setupInfo = null, setupToken = null, missionTarget = '';
let workspaceLibrary = [], selectedWorkspaceId = '', workspacePreview = false;
async function loadSetupInfo() {
  const token = $('token').value;
  const data = await api('/battles/setup');
  if (token !== $('token').value) return;
  setupInfo = data; setupToken = token;
  $('modelSummary').textContent = data.model ? '模型：' + data.model.planner + (data.model.provider === 'mock' ? ' · Mock 只返回空计划' : '') : '模型配置未提供';
  $('engineSummary').textContent = engineChoice ? '待绑定：'+engineChoice.hubUrl : data.connection.hubUrl ? 'V1 · 自动检测 / 选择引擎' : '自动检测引擎';
  return data;
}
async function openConnection(){return openDiscoveryConnection();}
function field(title, input){const label=node('label',title);label.append(input);return label;}
function inputField(name, placeholder){const input=node('input');input.name=name;input.required=true;input.placeholder=placeholder;return input;}
function updateWorkspaceLibrary(items){
  workspaceLibrary=items;
  if(!items.some(w=>w.workspaceId===selectedWorkspaceId))selectedWorkspaceId=items[0]?.workspaceId||'';
  choices($('workspaceSelect'),[['','选择已加载团队'],...items.map(w=>[w.workspaceId,w.name+' · '+w.version.slice(0,8)])],selectedWorkspaceId);
}
function renderWorkspacePreview(){
  const workspace=workspaceLibrary.find(w=>w.workspaceId===selectedWorkspaceId);if(!workspace)return;
  clearPanels();workspacePreview=true;
  $('overview').replaceChildren(row(badge('团队定义 · 未进入本次运行'),node('h2',workspace.name),node('small','版本 '+workspace.version.slice(0,8)),button('绑定想定运行',openBinding,'primary')));
  $('workspaceSummary').textContent=workspace.agents.length+' 个 Agent · 可复用团队';$('bindingSummary').textContent='绑定时再指定运行与阵营';$('missionSummary').textContent='绑定运行后创建最终目标';$('agentCount').textContent=workspace.agents.length+' 个角色 · 已加载';$('decisionCount').textContent='当前查看角色定义';
  $('agents').replaceChildren();for(const a of workspace.agents){const card=button('',()=>{agentId=agentId===a.agentId?'':a.agentId;renderWorkspacePreview();},'card selectable '+(agentId===a.agentId?'selected':''));card.append(row(node('span',a.displayName.slice(0,1),'agent-avatar'),node('h3',a.displayName)),node('p',({supervisor:'统筹岗位',coordinator:'协作岗位',frontline:'执行岗位',human_required:'人工岗位'})[a.authorityLevel]),node('p','职责：'+a.missionScope.join(' / '),'muted'),badge('角色已就绪'));$('agents').append(card);}
  const guide=node('div',undefined,'empty-guide');guide.append(node('h3','Agent 团队已加载，可以复用于不同想定'),node('p','此时尚未为这个视图启动决策。选择“绑定想定运行”，为本次运行映射阵营；之后创建并激活最终目标。','muted'),node('p','每次运行独立读取实例与执行器，独立保存任务和决策。想定规模变化不要求重建同一套角色定义。','muted'),button('使用这套团队绑定想定',openBinding,'primary'));
  const role=workspace.agents.find(a=>a.agentId===agentId);if(role)guide.append(json('角色合同来源与职责',role));guide.append(node('small','Workspace：'+workspace.path));$('decisions').replaceChildren(guide);
  $('usageSummary').textContent='角色定义没有运行用量；查看具体运行的统计';$('usage').replaceChildren(node('p','绑定并执行后，按运行和阵营独立统计。','muted'));$('history').replaceChildren(node('p','加载角色不创建决策或执行事件。','muted'));
}
function previewDirectory(){const path=$('workspacePath').value.trim(),ws=setupInfo?.workspaces.find(w=>w.path===path);$('workspacePreview').replaceChildren();if(ws){for(const a of ws.agents)$('workspacePreview').append(badge(a.displayName+' · '+({supervisor:'统筹',coordinator:'协作',frontline:'执行',human_required:'人工'})[a.authorityLevel]));for(const message of ws.errors)$('workspacePreview').append(node('p',message,'error'));}else $('workspacePreview').append(node('small','加载时校验 .agents 角色文件。'));}
async function openWorkspace(){
  $('workspaceDialog').showModal();$('workspaceError').textContent='';$('loadWorkspace').disabled=true;
  try{await loadSetupInfo();$('workspaceRoot').textContent='runtime-agent Workspace 根目录：'+(setupInfo?.workspaceRoot||'未配置');const items=setupInfo?.workspaces||[];choices($('workspaceDirectory'),[['','选择目录，或手填路径'],...items.map(w=>[w.path,w.name+' · '+w.agents.length+' 个 Agent'+(w.valid?'':' · 合同需修复')])],$('workspacePath').value);previewDirectory();if(setupInfo?.errors.length)$('workspaceError').textContent=setupInfo.errors.join('；');}
  catch(e){$('workspaceError').textContent=e.message;}finally{$('loadWorkspace').disabled=false;}
}
$('workspaceDirectory').onchange=()=>{$('workspacePath').value=$('workspaceDirectory').value;previewDirectory();};$('workspacePath').oninput=previewDirectory;
$('workspaceForm').onsubmit=async event=>{event.preventDefault();$('loadWorkspace').disabled=true;$('workspaceError').textContent='';try{const workspace=await api('/agent-workspaces','POST',{path:$('workspacePath').value.trim()});selectedWorkspaceId=workspace.workspaceId;workspacePreview=true;agentId=runId='';generation++;$('workspaceDialog').close();await refresh();}catch(e){$('workspaceError').textContent=e.message;}finally{$('loadWorkspace').disabled=false;}};
function addFactionEntry(){
  const box=node('section',undefined,'faction-entry'),heading=row(node('h3','本次阵营映射'));heading.classList.add('spread');heading.append(button('移除',()=>{if($('factionEntries').children.length===1)throw Error('至少保留一个阵营');box.remove();}));box.append(heading);
  const grid=node('div',undefined,'form-grid');grid.append(field('阵营名称',inputField('displayName','例如：红方')),field('本次真实 campSig',inputField('factionId','只用于本次运行的阵营绑定')),field('本次 iffcode',inputField('iffcodes','多个值用逗号分隔')));
  const select=node('select');select.name='workspaceId';select.setAttribute('aria-label','选择已加载团队');choices(select,[['','不启用 Agent'],...workspaceLibrary.map(w=>[w.workspaceId,w.name+' · '+w.version.slice(0,8)])],'');grid.append(field('已加载的 Agent Workspace',select));box.append(grid);const preview=node('div',undefined,'preview-agents');box.append(preview);const update=()=>{preview.replaceChildren();for(const a of workspaceLibrary.find(w=>w.workspaceId===select.value)?.agents||[])preview.append(badge(a.displayName));};select.onchange=update;update();$('factionEntries').append(box);
}
async function openBinding(){
  if(!workspaceLibrary.length)throw Error('请先加载 runtime-agent Workspace；加载本身不需要引擎或 recordSig');
  $('bindingError').textContent='';$('bindingDialog').showModal();
  if(!setupInfo)await loadSetupInfo();
  await prepareBindingEngine();
  $('bindingEngine').textContent=bindingConnection().hubUrl||'尚未配置引擎';
  if(!$('factionEntries').children.length)addFactionEntry();
  else for(const select of $('factionEntries').querySelectorAll('select[name="workspaceId"]')){const previous=select.value;choices(select,[['','不启用 Agent'],...workspaceLibrary.map(w=>[w.workspaceId,w.name+' · '+w.version.slice(0,8)])],workspaceLibrary.some(w=>w.workspaceId===previous)?previous:'');select.onchange();}
  if(!$('setupRecord').value.trim()||($('setupRecord').dataset.detectedConnection&&$('setupRecord').dataset.detectedConnection!==connectionKey(bindingConnection())))await detectBinding();
}
function battleFormValue(){
  const factions=[],workspaceBindings=[];
  for(const box of $('factionEntries').children){const value=name=>box.querySelector('[name="'+name+'"]').value.trim(),factionId=value('factionId');const engineIffCodes=value('iffcodes').split(/[,，\s]+/).filter(Boolean);if(!engineIffCodes.length)throw Error('至少填写一个真实 iffcode');factions.push({factionId,displayName:value('displayName'),engineIffCodes,relations:{}});if(value('workspaceId'))workspaceBindings.push({factionId,workspaceId:value('workspaceId')});}
  if(new Set(factions.map(f=>f.factionId)).size!==factions.length)throw Error('本次运行的阵营 campSig 不能重复');
  if(!workspaceBindings.length)throw Error('请为需要决策的阵营明确选择 Agent Workspace');
  return {connection:bindingConnection(),recordSig:$('setupRecord').value.trim(),mode:$('setupMode').value,factions,agents:[],workspaceBindings,autoTick:true,tickIntervalMs:1000};
}
$('bindingForm').onsubmit=async event=>{event.preventDefault();$('bindWorkspace').disabled=true;$('bindingError').textContent='';try{const b=await api('/battles','POST',battleFormValue());battleId=b.battleRunId;factionId='';workspacePreview=false;generation++;$('bindingDialog').close();await refresh();}catch(e){$('bindingError').textContent=e.message;}finally{$('bindWorkspace').disabled=false;}};
$('addFaction').onclick=addFactionEntry;
$('advancedBattle').onclick=()=>{let value;try{value=battleFormValue();}catch{value={recordSig:'',mode:'shadow',factions:[],agents:[],workspaceBindings:[],autoTick:true,tickIntervalMs:1000};}$('bindingDialog').close();openEditor('本次想定运行 · 高级配置',value,'运行绑定配置独立于 Workspace；用于内联角色、自定义阵营关系等。',async input=>{const b=await api('/battles','POST',input);battleId=b.battleRunId;factionId='';workspacePreview=false;generation++;});};
function openMission(){
  if(workspacePreview||!state||!currentBattle())throw Error('请先绑定想定运行，或切换到已有运行后创建目标');
  if(currentBattle().status!=='running')throw Error('当前运行已停止，不能创建目标');
  resetIntentDraft();missionTarget=path();$('missionError').textContent='';$('missionFaction').textContent='当前阵营：'+currentBattle().factions.find(f=>f.factionId===factionId).displayName;
  $('goalId').value='mission-'+Date.now();$('goalPlanningMode').value='decompose';for(const id of ['goalObjective','goalOutcomes','goalConstraints','goalDimensions'])$(id).value='';
  $('missionDialog').showModal();
}
function missionFormValue(){
  const lines=id=>$(id).value.split(/\r?\n/).map(s=>s.trim()).filter(Boolean);
  const expectedOutcomes=lines('goalOutcomes'),guidanceConstraints=lines('goalConstraints'),dimensions=lines('goalDimensions');
  if([expectedOutcomes,guidanceConstraints,dimensions].some(items=>items.length>32||items.some(item=>item.length>2000)))throw Error('每类最多 32 项，每项最多 2000 字符');
  return {missionGoalId:$('goalId').value.trim(),objective:$('goalObjective').value.trim(),planningMode:$('goalPlanningMode').value,expectedOutcomes,guidanceConstraints,assessmentDimensions:dimensions.map((title,i)=>({id:'dimension-'+(i+1),title}))};
}
$('missionForm').onsubmit=async event=>{event.preventDefault();$('saveMission').disabled=true;$('missionError').textContent='';try{if(missionTarget!==path())throw Error('所选阵营已变化，请重新打开目标表单');const value=missionFormValue();await api(missionTarget+'/missions','POST',value);missionId=value.missionGoalId;$('missionDialog').close();await refresh();}catch(e){$('missionError').textContent=e.message;}finally{$('saveMission').disabled=false;}};
function editMissionEvidence(value,title){const target=missionTarget;$('missionDialog').close();openEditor(title,value,'任务意图独立于机器验收。评估维度的 criterion 可选；人工意见不改变机器验证状态。',async input=>{if(target!==path())throw Error('所选阵营已变化，请重新打开目标表单');await api(target+'/missions','POST',input);missionId=input.missionGoalId;});}
$('advancedMission').onclick=()=>action(()=>editMissionEvidence(missionFormValue(),'最终目标 · 高级证据配置'));
$('diagnosticMission').onclick=()=>action(()=>{
  const instance=state.snapshot?.platforms?.[0];if(!instance)throw Error('当前没有本方实例观测，暂不能填充诊断样例');
  editMissionEvidence({missionGoalId:'diagnostic-'+Date.now(),objective:'诊断：连续 30 秒检查所选实例的速度观测是否有效',planningMode:'review_only',assessmentDimensions:[{id:'speed-observation',title:'单实例速度观测连续有效',criterion:{op:'maintain',condition:{op:'metric',metricId:'entity.state.v1',args:{instanceId:String(instance.agentId??instance.id),field:'speed'},compare:'gte',value:0,maxEvidenceAgeMs:5000},duration:{clock:'wall',seconds:30}}}]},'诊断样例 · 非任务级默认目标');
});
let missionReviewTarget=null;
function openMissionReview(mission,dimension){
  missionReviewTarget={base:path(),missionGoalId:mission.missionGoalId,dimensionId:dimension.id,expectedCriterionRevision:mission.criterionRevision};
  $('reviewDimension').textContent=dimension.title;$('reviewNote').value='';$('reviewAssessment').value='insufficient_evidence';$('reviewError').textContent='';$('reviewDialog').showModal();
}
$('reviewForm').onsubmit=async event=>{
  event.preventDefault();$('saveReview').disabled=true;$('reviewError').textContent='';
  try{const target=missionReviewTarget;if(!target||target.base!==path())throw Error('所选阵营已变化，请重新打开评估表单');
    await api(target.base+'/missions/'+encodeURIComponent(target.missionGoalId)+'/reviews','POST',{expectedCriterionRevision:target.expectedCriterionRevision,dimensionId:target.dimensionId,assessment:$('reviewAssessment').value,note:$('reviewNote').value.trim()});
    $('reviewDialog').close();await refresh();
  }catch(e){$('reviewError').textContent=e.message;}finally{$('saveReview').disabled=false;}
};
function showModelConfig(config){
  $('modelProvider').value=config.provider;$('modelBaseUrl').value=config.baseUrl;$('modelPlanner').value=config.planner;$('modelKey').value='';
  $('modelKeyStatus').textContent=config.apiKeyConfigured?'服务已配置模型密钥；留空保留。':'服务尚未配置密钥，可填写或设置环境变量 '+config.apiKeyEnv;
  $('modelSource').textContent=(config.source==='faction_override'?'当前使用页面保存的阵营配置，优先于启动配置。':'当前使用服务启动配置。')+(config.persistent?' 配置可持久保存。':' 当前服务仅在内存保存，重启后恢复启动配置。');
}
async function openModel(){const config=await api('/battles/setup/model');showModelConfig(config);$('modelResult').textContent='';$('modelDialog').showModal();}
$('modelSetup').onclick=()=>action(openModel);
$('modelDialog').addEventListener('close',()=>{$('modelKey').value='';});
$('modelForm').onsubmit=async event=>{
  event.preventDefault();$('saveModel').disabled=$('testModel').disabled=true;$('modelResult').textContent='';
  try{const key=$('modelKey').value.trim();const config=await api('/battles/setup/model','PUT',{provider:$('modelProvider').value,baseUrl:$('modelBaseUrl').value.trim(),planner:$('modelPlanner').value.trim(),...(key?{apiKey:key}:{})});showModelConfig(config);await loadSetupInfo();$('modelResult').textContent='已保存，下一次决策请求使用此配置。';}
  catch(e){$('modelResult').textContent=e.message;}finally{$('saveModel').disabled=$('testModel').disabled=false;}
};
$('testModel').onclick=async()=>{$('saveModel').disabled=$('testModel').disabled=true;$('modelResult').textContent='正在测试已保存的配置…';try{const result=await api('/battles/setup/model/test','POST');$('modelResult').textContent=result.message+(result.latencyMs===undefined?'':' · '+result.latencyMs+' ms');}catch(e){$('modelResult').textContent=e.message;}finally{$('saveModel').disabled=$('testModel').disabled=false;}};
$('engineSetup').onclick=()=>action(openConnection);$('workspaceSetup').onclick=()=>action(openWorkspace);$('missionSetup').onclick=()=>action(openMission);$('createBattle').onclick=()=>action(openBinding);$('bindingSetup').onclick=()=>action(openBinding);
$('workspaceSelect').onchange=()=>{selectedWorkspaceId=$('workspaceSelect').value;if(!selectedWorkspaceId)return;workspacePreview=true;agentId=runId='';generation++;renderWorkspacePreview();};
$('viewRun').onclick=()=>{if(!currentBattle())return action(openBinding);workspacePreview=false;agentId=runId='';lastScope='';generation++;action(refresh);};
$('emptyStart').onclick=()=>action(openWorkspace);
$('closeExecution').onclick=()=>{runId='';render();};
for(const b of document.querySelectorAll('[data-close]'))b.onclick=()=>$(b.dataset.close).close();
`;
