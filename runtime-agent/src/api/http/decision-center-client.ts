/** Browser-only client. Keep runtime strings out of HTML and credentials out of storage/URLs. */
export const decisionCenterClient = String.raw`
'use strict';
const $ = id => document.getElementById(id);
const node = (tag, text, cls) => { const n = document.createElement(tag); if (text !== undefined) n.textContent = String(text); if (cls) n.className = cls; return n; };
const button = (text, fn, cls = 'chip') => { const b = node('button', text, cls); b.type = 'button'; b.onclick = () => action(fn); return b; };
const row = (...items) => { const n = node('div', undefined, 'row'); n.append(...items); return n; };
const badge = (text, cls = '') => node('span', text, 'badge ' + cls);
const num = n => n === null || n === undefined ? '未报告' : Number(n).toLocaleString('zh-CN');
const time = n => n ? new Date(n).toLocaleTimeString('zh-CN', {hour12:false}) : '—';
const json = (label, value) => { const d = node('details'); d.append(node('summary', label), node('pre', JSON.stringify(value, null, 2))); return d; };
const label = s => ({running:'进行中',completed:'生成完成',failed:'失败',cancelled:'已取消',interrupted:'结果未知',pending:'等待校验',adopted:'已采纳',rejected:'被拒绝',no_changes:'无需变更',not_applicable:'未进入采纳',unknown:'未确认',active:'进行中',draft:'待激活',blocked:'缺少证据 / 已阻塞',finalizing:'核对最终结果',succeeded:'结果已验证',stopped:'已停止',archived:'已归档',released:'已释放',invalidated:'运行已失效',waiting_for_engine:'等待引擎观测',reserved:'已预占资源',submitting:'正在发送',delivery_unknown:'发送结果未知 · 正在核对',accepted:'引擎已接受 · 效果待验证',waiting_engine_ack:'等待回执',waiting_launch_confirmation:'等待确认发射',waiting_projectile_outcome:'已确认发射 · 弹体在途',waiting_engine_feedback:'弹体终态已到 · 核对目标效果',validating:'准入中 / 等待资源',validated:'校验通过',replan_required:'需要重新决策',replanning:'重新规划中'})[s] || s || '—';
const trigger = r => ({global_goal:'最终目标驱动',world_event:'状态事件触发',event:'事件触发',task_goal_failed:'任务失败后重规划',task_goal_blocked:'任务阻塞后重规划',executor_catalog_changed:'执行目录变化',approval_returned:'审核结果返回'})[r.trigger.type] || r.trigger.type;
let battles = [], state = null, activity = null, battleId = '', factionId = '', agentId = '', runId = '', missionId = '';
let disclosureContext = '', disclosures = new Map();
let history = [], historyMeta = null, busy = false, refreshPending = false, generation = 0, editSave = null, lastScope = '';
let authBlocked = false;
const path = () => '/battles/' + encodeURIComponent(battleId) + '/factions/' + encodeURIComponent(factionId);
const currentBattle = () => battles.find(b => b.battleRunId === battleId);
const agentName = id => state?.agents?.find(a => a.agentId === id)?.displayName || id || '系统';
const selectedRun = () => activity?.runs.find(r => r.agentRunId === runId);
async function api(url, method = 'GET', body, options = {}) {
  const controller = new AbortController(); const timer = setTimeout(() => controller.abort(), options.timeoutMs || 15000);
  try {
    const token = $('token').value.trim().replace(/^Bearer\s+/i, '').trim();
    const r = await fetch('/api/runtime' + url, { method, headers: { ...(body === undefined ? {} : {'Content-Type':'application/json'}), ...(token ? {Authorization:'Bearer ' + token} : {}) }, body:body === undefined ? undefined : JSON.stringify(body), signal:options.signal ? AbortSignal.any([controller.signal, options.signal]) : controller.signal });
    const data = await r.json();
    if (r.status === 401 && data.code === 'OPERATOR_AUTH_REQUIRED') {
      authBlocked = true; refreshPending = false;
      $('token').setAttribute('aria-invalid', 'true');
      throw Error(token ? '管理凭据无效。请获取当前服务的 Token，粘贴后点击“连接 / 刷新”。自动重试已暂停。' : '请先填写管理凭据。点击“获取管理凭据”查看方法，粘贴 Token 后点击“连接 / 刷新”。自动重试已暂停。');
    }
    if (!r.ok) throw Error(data.message || data.code || '请求失败 ' + r.status);
    authBlocked = false;
    $('token').removeAttribute('aria-invalid');
    return data;
  } finally { clearTimeout(timer); }
}
async function action(fn) { try { $('notice').textContent = ''; await fn(); } catch (e) { $('notice').textContent = e.message; $('notice').className = 'error'; } }
function choices(select, values, selected) {
  const signature = JSON.stringify(values); if (select.dataset.signature !== signature) {
    select.replaceChildren(...values.map(([value, text]) => { const o = node('option', text); o.value = value; return o; })); select.dataset.signature = signature;
  }
  select.value = selected;
}
function clearPanels() { state = activity = null; $('cmd-main').classList.remove('has-selection'); $('executionPanel').hidden=true; $('usageSummary').textContent='等待所选阵营数据'; $('agentCount').textContent='等待加载角色'; $('decisionLive').textContent=''; $('workspaceSummary').textContent='选择目录 · 预览 Agent'; $('missionSummary').textContent='创建任务意图与评估维度'; $('decisionCount').textContent=''; $('historyInfo').textContent=''; history = []; historyMeta = null; for (const id of ['agents','decisions','execution','usage','history']) $(id).replaceChildren(node('p','等待所选阵营数据','empty')); $('overview').replaceChildren(node('p','正在读取运行状态','muted')); }
async function refresh() {
  if (busy) { refreshPending = true; return; } busy = true; const version = generation;
  try {
    const [result,library] = await Promise.all([api('/battles'),api('/agent-workspaces')]); if (version !== generation) return;
    updateWorkspaceLibrary(library.workspaces);
    battles = result.battles;
    if (setupToken !== $('token').value) loadSetupInfo().catch(() => {});
    if (!battles.some(b => b.battleRunId === battleId)) battleId = battles[0]?.battleRunId || '';
    choices($('battleSelect'), battles.map(b => [b.battleRunId, b.recordSig + ' · ' + label(b.status)]), battleId);
    const b = currentBattle();
    $('viewRun').hidden=!b;
    if ((workspacePreview || !b) && selectedWorkspaceId) { if(!b)choices($('factionSelect'),[],''); renderWorkspacePreview(); $('updated').textContent='团队库更新 '+time(Date.now()); $('notice').textContent=result.recoveryErrors.join('；'); return; }
    if (!b) { clearPanels(); renderStartGuide(); $('overview').replaceChildren(node('p','尚未加载角色。点击“加载 Workspace”独立加载团队，无需提供想定运行信息。','muted')); if (result.recoveryErrors.length) $('notice').textContent = result.recoveryErrors.join('；'); return; }
    if (!b.factions.some(f => f.factionId === factionId)) factionId = b.factions[0]?.factionId || '';
    choices($('factionSelect'), b.factions.map(f => [f.factionId, f.displayName]), factionId);
    const scope = battleId + '/' + factionId;
    if (scope !== lastScope) { clearPanels(); agentId = runId = missionId = ''; lastScope = scope; }
    const base = path();
    const [s, a, h] = await Promise.all([api(base), api(base + '/activity'), api(base + '/history?limit=50')]);
    if (version !== generation || base !== path()) return;
    state = s; activity = a;
    if (!s.agents.some(x => x.agentId === agentId)) agentId = '';
    if (runId && !a.runs.some(x => x.agentRunId === runId)) { runId = ''; $('notice').textContent = '所选决策已超出详情保留范围。'; }
    if(history.length&&h.events.length&&Math.min(...h.events.map(e=>e.sequence))>history[0].sequence+1)history=[];
    history = [...new Map([...h.events, ...history].map(e => [e.sequence,e])).values()].sort((a,b)=>b.sequence-a.sequence);
    historyMeta = h; $('updated').textContent = '更新 ' + time(Date.now());
    $('notice').className = 'muted'; $('notice').textContent = result.recoveryErrors.join('；');
    render();
  } finally { busy = false; if (refreshPending) { refreshPending = false; queueMicrotask(() => action(refresh)); } }
}
function selectRun(id) { runId = id; const r = selectedRun(); if (r) agentId = r.agentId; render(); }
function render() {
  if(workspacePreview){renderWorkspacePreview();return;}
  if (!state || !activity) return;
  if(!state.missions.some(m=>m.missionGoalId===missionId))missionId=state.missions.find(m=>['active','blocked','finalizing'].includes(m.state))?.missionGoalId||state.missions[0]?.missionGoalId||'';
  if(disclosureContext)disclosures.set(disclosureContext,[...document.querySelectorAll('main details,#overview details,#usage details')].map((d,i)=>d.open?i:-1).filter(i=>i>=0));
  disclosureContext=lastScope+'/'+agentId+'/'+runId+'/'+missionId;
  const opened=disclosures.get(disclosureContext)||[];
  $('cmd-main').classList.toggle('has-selection',Boolean(runId)); $('executionPanel').hidden=false;
  renderOverview(); renderAgents(); renderDecisions(); renderExecution(); renderUsage(); renderHistory();
  [...document.querySelectorAll('main details,#overview details,#usage details')].forEach((d,i)=>{d.open=opened.includes(i);});
  if(disclosures.size>30)disclosures.delete(disclosures.keys().next().value);
}
function openEditor(title, value, help, save) {
  $('editorTitle').textContent = title; $('editorBody').value = JSON.stringify(value, null, 2); $('editorHelp').textContent = help; $('editorError').textContent = '';
  editSave = save; $('editorSubmit').hidden = !save; $('editorBody').readOnly = !save; $('editor').showModal();
}
function renderStartGuide(){
  const guide=node('div',undefined,'empty-guide');guide.append(node('h3','先加载 Agent 团队'),node('p','Workspace 是可复用的角色定义，可以先加载并查看团队，之后再绑定具体想定与最终目标。','muted'),button('加载 Agent Workspace',openWorkspace,'primary'));$('decisions').replaceChildren(guide);
}
async function enableGoalDecomposition(mission){
  const base=path(),target=base+'/missions/'+encodeURIComponent(mission.missionGoalId);
  const latest=(await api(base)).missions.find(item=>item.missionGoalId===mission.missionGoalId);
  if(!latest||latest.state!=='active'||latest.planningMode!=='review_only')throw Error('目标状态已变化，请刷新后重试');
  const fields=['missionGoalId','objective','expectedOutcomes','guidanceConstraints','assessmentDimensions','successCriteria','failureCriteria','constraints','deadline','evaluationAuthority','planningBudget'];
  const input=Object.fromEntries(fields.filter(key=>latest[key]!==undefined).map(key=>[key,latest[key]]));input.planningMode='decompose';
  await api(target,'PATCH',{expectedRevision:latest.revision,mission:input});await api(target+'/activate','POST');await refresh();
}
function renderOverview() {
  const b=currentBattle(),f=b.factions.find(f=>f.factionId===factionId),root=$('overview');root.replaceChildren();
  const list=state.missions||[];
  if(!list.some(m=>m.missionGoalId===missionId))missionId=list.find(m=>['active','blocked','finalizing'].includes(m.state))?.missionGoalId||list[0]?.missionGoalId||'';
  const mission=list.find(m=>m.missionGoalId===missionId),line=node('div',undefined,'mission-line');
  line.append(badge(b.mode==='shadow'?'SHADOW · 不下发':'ACTIVE',b.mode==='shadow'?'warn':'good'));
  const select=node('select');select.setAttribute('aria-label','最终目标');choices(select,list.length?list.map(m=>[m.missionGoalId,m.objective]):[['','尚未创建最终目标']],missionId);select.onchange=()=>{missionId=select.value;render();};line.append(select);
  if(mission)line.append(badge(mission.state==='active'&&mission.planningMode==='review_only'?'目标已激活 · 仅评估':mission.state==='active'&&mission.planningMode==='decompose'?'目标已激活 · 拆解模式':label(mission.state)));
  if(b.status==='running'){
    if(mission?.state==='draft')line.append(button(mission.planningMode==='review_only'?'启动目标评估':'激活目标，开始决策',async()=>{const target=path()+'/missions/'+encodeURIComponent(mission.missionGoalId);await api(target+'/activate','POST');await refresh();},'primary'));
    if(mission?.state==='active'&&mission.planningMode==='review_only')line.append(button('开始目标拆解',()=>enableGoalDecomposition(mission),'primary'));
    line.append(button(mission?'新增目标':'创建最终目标',openMission,mission?'chip':'primary'));
  }
  line.append(node('small',state.agents.length+' 个 Agent · Tick '+state.tickId));root.append(line);
  const binding=b.workspaceBindings?.find(x=>x.factionId===factionId),source=workspaceLibrary.find(w=>w.workspaceId===binding?.workspaceId);
  if(source){selectedWorkspaceId=source.workspaceId;$('workspaceSelect').value=selectedWorkspaceId;}
  $('workspaceSummary').textContent=source?source.name+' · '+source.version.slice(0,8):state.agents.length+' 个运行角色';
  $('bindingSummary').textContent=b.recordSig+' · '+f.displayName;
  $('missionSummary').textContent=mission?(mission.state==='active'&&mission.planningMode==='review_only'?'仅评估 · 不生成 TaskGoal':mission.state==='active'&&mission.planningMode==='decompose'?'目标拆解':label(mission.state))+' · '+mission.objective:'创建任务意图与评估维度';
  if(mission){const readiness=state.planningReadiness?.find(item=>item.missionGoalId===mission.missionGoalId);
    if(readiness){const reasons={FACTION_STOPPED:'本方运行已停止',MISSION_NOT_ACTIVE:'目标尚未激活',REVIEW_ONLY:'目标为仅评估模式',SUCCESS_CRITERIA_MISSING:'缺少结构化验收条件',WORLD_STATE_STALE:'世界状态尚未就绪或已过期',NO_PLANNING_AGENT:'没有可规划的 Agent',PLANNING_BUDGET_EXHAUSTED:'规划轮次已达上限；可修订目标后重新激活'};
      const message=readiness.ready?(mission.planningMode==='decompose'?'持续规划中 · 已生成 '+readiness.generatedGoals+' 个 TaskGoal · 已启动 '+readiness.planningRuns+' 轮规划；由本方角色逐轮推进':'规划入口就绪 · 已启动 '+readiness.planningRuns+' 轮规划'):'规划暂停 · '+readiness.blockers.map(code=>reasons[code]||code).join('；')+' · 已启动 '+readiness.planningRuns+' 轮规划';
      root.append(node('p',message,'setup-note spaced'));
    }else if(mission.state==='active'&&mission.planningMode==='review_only')root.append(node('p','当前目标处于仅评估模式，不会调用规划模型或生成 TaskGoal。','setup-note spaced'));
  }
  if(mission)renderMissionAssessment(root,mission);
  const manage=node('details');manage.append(node('summary','运行管理'+(mission?.progress?.reason?' · '+mission.progress.reason:'')));
  const controls=row(node('small',f.displayName+' · '+b.recordSig+' · '+label(state.status)+' · 仿真时间 '+(state.snapshot?.simulationTime??'未知')));
  if(b.status==='running'){
    controls.append(button(state.status==='running'?'停止本方运行':'启动本方运行',async()=>{await api(path()+(state.status==='running'?'/stop':'/start'),'POST');await refresh();}));
    controls.append(button('停止全部阵营',async()=>{await api('/battles/'+encodeURIComponent(battleId)+'/stop','POST');await refresh();}));
    if(mission&&!['succeeded','failed','cancelled'].includes(mission.state)){
      controls.append(button('修订目标与证据',()=>{const fields=['missionGoalId','objective','expectedOutcomes','guidanceConstraints','assessmentDimensions','planningMode','successCriteria','failureCriteria','constraints','deadline','evaluationAuthority','planningBudget'];const value=Object.fromEntries(fields.filter(k=>mission[k]!==undefined).map(k=>[k,mission[k]]));const base=path(),target=base+'/missions/'+encodeURIComponent(mission.missionGoalId),revision=mission.criterionRevision;
        openEditor('修订最终目标',value,'保存后返回草稿；在途任务继续核对。',async input=>{const latest=(await api(base)).missions.find(m=>m.missionGoalId===mission.missionGoalId);if(!latest||latest.criterionRevision!==revision)throw Error('条件版本已变化，请刷新后重试');await api(target,'PATCH',{expectedRevision:latest.revision,mission:input});});}));
      controls.append(button('取消目标',async()=>{await api(path()+'/missions/'+encodeURIComponent(mission.missionGoalId)+'/cancel','POST');await refresh();}));
    }
  }
  if(b.status==='stopped')controls.append(button('释放绑定',async()=>{await api('/battles/'+encodeURIComponent(battleId)+'/release','POST');await refresh();}));
  if(b.status==='invalidated')controls.append(button('归档已终止运行',async()=>{await api('/battles/'+encodeURIComponent(battleId)+'/abandon','POST',{confirmation:'ENGINE_RUN_TERMINATED'});await refresh();}));
  manage.append(controls,button('查看本方状态与已加载角色',()=>$('showWorld').click()));root.append(manage);
}
function renderMissionAssessment(root,mission){
  const box=node('details');box.append(node('summary','任务意图与整体评估 · '+(mission.assessmentDimensions?.length||0)+' 个维度'));
  box.append(node('p',mission.objective,'decision-content spaced'));
  if(mission.planningMode==='review_only')box.append(node('p','评估模式 · 不自动规划或下发动作；人工意见与机器证据分别记录。','muted'));
  for(const [title,items] of [['期望结果',mission.expectedOutcomes],['任务约束',mission.guidanceConstraints]])if(items?.length){box.append(node('h3',title,'spaced'));const list=node('ul');for(const item of items)list.append(node('li',item));box.append(list);}
  const snapshot=state.snapshot;
  box.append(node('p',snapshot?'本方可见态势：'+(snapshot.platforms?.length||0)+' 个本方实例 · '+(snapshot.recentEvents?.length||0)+' 条近期事件 · 证据版本 '+(snapshot.snapshotRef||'未提供'):'尚无本方可见态势','muted spaced'));
  for(const dimension of mission.assessmentDimensions||[]){
    const card=node('div',undefined,'card spaced'),evaluation=mission.dimensionProgress?.find(d=>d.id===dimension.id)?.evaluation;
    card.append(node('h3',dimension.title),badge(!dimension.criterion?'尚未绑定证据':({satisfied:'条件已验证',not_satisfied:'条件尚未满足',unknown:'证据不足'})[evaluation?.result]||'尚未验证'),node('p',evaluation?.reason||'等待证据评估','muted'));
    if(evaluation?.evidenceRefs?.length)card.append(node('small','证据：'+evaluation.evidenceRefs.join('、')));
    const review=[...(mission.reviews||[])].reverse().find(r=>r.dimensionId===dimension.id&&r.expectedCriterionRevision===mission.criterionRevision);
    if(review)card.append(node('p','人工评估：'+({supported:'认为有证据支持',not_yet:'认为尚未达到',insufficient_evidence:'认为证据不足'})[review.assessment]+' · '+review.note),node('small',time(review.recordedAtMs)+' · 记录时态势 '+(review.snapshotRef||'无观测版本')));
    if(currentBattle().status==='running'&&!['succeeded','failed','cancelled'].includes(mission.state))card.append(button('记录人工评估',()=>openMissionReview(mission,dimension)));box.append(card);
  }
  if(!(mission.assessmentDimensions||[]).length)box.append(node('p','尚未定义整体评估维度，可通过“修订目标与证据”补充。','muted'));
  box.append(json('整体机器判据与评估记录',{successCriteria:mission.successCriteria??null,progress:mission.progress,criterionRevision:mission.criterionRevision,reviews:mission.reviews||[]}));root.append(box);
}
function renderAgents() {
  const root=$('agents');root.replaceChildren();$('agentCount').textContent=state.agents.length+' 个角色 · '+activity.runs.filter(r=>r.status==='running').length+' 个正在规划';
  for(const a of state.agents){const runs=activity.runs.filter(r=>r.agentId===a.agentId);const latest=runs.find(r=>r.status==='running')||runs[0];
    const card=button('',()=>{agentId=agentId===a.agentId?'':a.agentId;runId='';render();},'card selectable '+(agentId===a.agentId?'selected':''));
    card.append(row(node('span',a.displayName.slice(0,1),'agent-avatar'),node('h3',a.displayName)),node('small',({supervisor:'统筹岗位',coordinator:'协作岗位',frontline:'执行岗位',human_required:'人工岗位'})[a.authorityLevel]||a.authorityLevel));
    card.append(node('p',state.status!=='running'?'规划已停止':latest?label(latest.status):'等待最终目标触发',latest?.status==='running'?'good':''));
    if(latest)card.append(node('small',trigger(latest)+' · '+time(latest.completedAt||latest.startedAt)),node('p',latest.output.patches.length+' 项任务变更 · '+label(latest.adoption),'muted'));
    card.append(node('p','职责：'+a.missionScope.join(' / '),'agent-scope'));root.append(card);
  }
}
function renderDecisions(){const root=$('decisions');root.replaceChildren();const runs=activity.runs.filter(r=>!agentId||r.agentId===agentId);$('decisionCount').textContent='保留 '+runs.length+' 轮';
  $('decisionLive').textContent=currentBattle().status==='waiting_for_engine'?'● 等待引擎观测':state.status==='running'?(activity.runs.some(r=>r.status==='running')?'● 正在生成决策':'● 等待下一次触发'):'规划已停止';
  if(!runs.length){const guide=node('div',undefined,'empty-guide');const reviewOnly=state.missions.length>0&&state.missions.every(m=>m.planningMode==='review_only');guide.append(node('h3',reviewOnly?'任务级目标处于评估模式':'团队已就绪，等待目标驱动'),node('p',reviewOnly?'在上方查看任务意图、评估维度和本方可见态势，记录人工意见。当前目标不会触发自动规划。':'结构化目标激活后，可查看各角色的任务拆分、结论和后续执行。','muted'));if(!state.missions.length&&currentBattle().status==='running')guide.append(button('创建最终目标',openMission,'primary'));else if(state.missions.some(m=>m.state==='draft'))guide.append(node('p','上方目标栏中有待激活草稿。','warn'));if(setupInfo?.model?.provider==='mock')guide.append(node('p','当前模型为 Mock，仅返回空计划。请点击顶部“决策模型”配置 LLM。','warn'));root.append(guide);}
  for(const r of runs.slice(0,100)){
    const card=button('',()=>selectRun(r.agentRunId),'card selectable '+(runId===r.agentRunId?'selected':''));
    card.append(row(node('h3',agentName(r.agentId)),badge(label(r.status)),badge(label(r.adoption),r.adoption==='rejected'?'warn':'')));
    card.append(node('small',time(r.startedAt)+' · '+trigger(r)+' · '+(r.completedAt?Math.max(0,Date.parse(r.completedAt)-Date.parse(r.startedAt))+' ms':'运行中')));
    const counts={create:0,update:0,cancel:0};for(const p of r.output.patches)counts[p.op]++;
    const output=r.status==='running'?'正在生成 TaskGoal 变更':r.status==='failed'?'本轮生成失败，没有可采纳 TaskGoal':r.adoption==='rejected'?'提出 '+r.output.patches.length+' 项 TaskGoal 变更，但整批被拒绝':r.output.patches.length?(r.adoption==='adopted'?'已采纳 ':'提出 ')+r.output.patches.length+' 项 TaskGoal 变更':'本轮未产生 TaskGoal 变更';
    card.append(node('p','决策产物：'+output,r.adoption==='rejected'?'warn':r.output.patches.length?'good':'muted'));
    card.append(node('small','新增 '+counts.create+' · 修订 '+counts.update+' · 取消 '+counts.cancel));
    for(const note of r.output.notes.slice(0,3))card.append(node('p',note,'decision-content'));
    for(const patch of r.output.patches.slice(0,4)){const change=r.changes.find(c=>c.taskGoalId===patch.taskGoalId);card.append(node('p',({create:'新增目标',update:'修订目标',cancel:'取消目标'})[patch.op]+' · '+(patch.objective||change?.after?.objective||change?.before?.objective||patch.taskGoalId),'decision-target'));}
    if(r.status==='running')card.append(node('p','正在根据最终目标和本方观测生成任务变更…','good'));
    card.append(node('small','点击查看本轮任务变更、采纳结果与执行记录'));
    if(r.adoptionReason||r.error)card.append(node('p',r.adoptionReason||r.error,r.adoption==='rejected'||r.error?'warn':'muted'));
    const req=activity.requests.filter(q=>q.agentRunId===r.agentRunId);const known=req.filter(q=>q.tokens.total!==null);card.append(node('small',req.length?'模型请求 '+req.length+' 次 · 已知 Token '+(known.length?num(known.reduce((n,q)=>n+q.tokens.total,0)):'未报告')+' · 用量报告 '+known.length+'/'+req.length:'没有模型请求用量记录（可能为 mock 或历史记录）'));
    root.append(card);
  }
  if(runs.length>100)root.append(node('p','当前展示最近 100 轮；切换 Agent 缩小范围。','muted'));
}
function commandLabel(c){return c.state==='completed'?'实际结果已验证':label(c.state);}
function renderExecution(){const root=$('execution');root.replaceChildren();const r=selectedRun();
  renderGoalTree(root,state.goals.filter(g=>!missionId||g.parentGlobalGoalId===missionId));
  if(!r){root.append(node('p','选择左侧决策卡片，可查看该轮任务变更与执行记录。','muted'));return;}
  root.append(node('h3','所选决策的 TaskGoal 产物'),row(node('strong',agentName(r.agentId)),badge(label(r.adoption))));
  if(r.input.summary){const s=r.input.summary;
    root.append(node('p','输入：本方平台 '+s.visiblePlatforms+' · 目标 '+s.visibleTargets+' · 航迹 '+s.visibleTracks+' · 事件 '+s.visibleEvents+' · 现有 TaskGoal '+s.visibleTaskGoals+' · 可用执行器 '+s.availableExecutors,'muted'));
    root.append(node('small','最终目标 '+(s.missionGoalId||'未关联')+' · 观测 '+(s.snapshotRef||'未提供引用')+' · 角色状态配置 '+s.worldStatePolicy.join('/')+' · 角色事件配置 '+s.eventPolicy.join('/')));
  }else root.append(node('p','历史决策未记录输入摘要；可查看观测哈希和角色配置。','muted'));
  root.append(json('决策依据与关联标识',{trigger:r.trigger,input:r.input,agentRunId:r.agentRunId}));
  if(r.adoption==='rejected')root.append(node('p','本批变更未被采纳：'+r.adoptionReason,'warn'));
  if(currentBattle().mode==='shadow')root.append(node('p','Shadow 模式不下发动作；里程碑仍可通过观察求值。','warn'));
  const ids=[...new Set(r.output.patches.map(p=>p.taskGoalId))];
  if(!ids.length)root.append(node('p','本轮没有生成 TaskGoal 变更；上方当前 TaskGoal 不会因此消失。','empty'));
  for(const id of ids){const goal=state.goals.find(g=>g.taskGoalId===id),change=r.changes.find(c=>c.taskGoalId===id);const box=node('article',undefined,'card stack');
    box.append(node('h3',goal?.objective||change?.after?.objective||id),node('small',id));
    if(goal)box.append(row(badge(goal.kind==='milestone'?'非执行里程碑':'行动任务'),badge(label(goal.state))));
    const attempts=state.commands.filter(c=>c.agentRunId===r.agentRunId&&c.command.taskGoalId===id || !c.agentRunId&&c.command.taskGoalId===id);
    if(!attempts.length){box.append(node('p',goal?.kind==='milestone'?'由观测判据求值，无引擎命令':currentBattle().mode==='shadow'?'本模式不下发':r.adoption==='adopted'?'尚未下发：检查依赖、资源与当前最终目标状态':'没有已采纳的执行记录','muted'));}
    for(const c of attempts){const step=node('div',undefined,'stack');step.append(row(badge(commandLabel(c),c.state==='delivery_unknown'?'warn':''),node('small',time(c.createdAt))));
      const stages=['任务生成','资源预占','请求发送','引擎接受','结果验证'];let n=c.state==='reserved'?1:c.state==='submitting'||c.state==='delivery_unknown'?2:c.state==='accepted'?3:c.state==='completed'?4:1;
      const chain=node('div',undefined,'pipeline');stages.forEach((t,i)=>chain.append(node('span',t,i<n?'passed':i===n?'current':'')));step.append(chain);
      if(c.state==='failed'||c.state==='cancelled')step.append(node('p','尝试已结束；阶段图不表示其余阶段成功','warn'));
      step.append(node('p',c.diagnostic||'等待下一次结果核对','muted'));
      if(c.cancelRequested)step.append(node('p','已请求停止后续工作；在途动作尚未确认撤销','warn'));
      step.append(node('small','引擎回执：'+label(c.engineStatus?.state)+'；回执不等于实际效果'));
      step.append(json('本次尝试、资源和反馈',{commandId:c.command.commandId,invocationId:c.command.runtimeContext?.invocationId,taskGoalRevision:c.command.runtimeContext?.taskGoalRevision,resources:c.resourceIds,feedback:c.feedback,engineStatus:c.engineStatus}));box.append(step);
    }
    if(change)box.append(json('本次采纳的任务前后差异',change));else box.append(json('模型提出的变更',r.output.patches.filter(p=>p.taskGoalId===id)));
    if(goal)box.append(json('当前判据与依赖',{successCriteria:goal.successCriteria,dependsOn:goal.dependsOn,revision:goal.revision}));root.append(box);
  }
  const newer=activity.runs.filter(q=>q.agentRunId!==r.agentRunId&&q.output.patches.some(p=>ids.includes(p.taskGoalId)));
  if(newer.length){root.append(node('h3','同一任务的其他决策'));for(const q of newer.slice(0,10))root.append(button(time(q.startedAt)+' · '+agentName(q.agentId)+' · '+label(q.adoption),()=>selectRun(q.agentRunId)));}
}
function renderGoalTree(root,goals){
  const milestones=goals.filter(g=>g.kind==='milestone').length,actions=goals.length-milestones;
  root.append(node('h3','当前最终目标的 TaskGoal · '+goals.length+' 项'),node('p','非执行里程碑 '+milestones+' · 行动任务 '+actions,'muted'));
  const mission=state.missions.find(m=>m.missionGoalId===missionId);
  if(mission?.planningMode==='decompose')root.append(node('p','当前目标使用拆解模式：角色将逐轮生成阶段目标；本方执行器、目标证据与约束齐全时可生成行动任务。Shadow 只规划不下发。','setup-note'));
  if(!goals.length){root.append(node('p','尚未采纳 TaskGoal。查看右侧决策记录中的模型输出与拒绝原因。','empty'));return;}
  const seen=new Set();
  const visit=(g,depth)=>{
    if(seen.has(g.taskGoalId))return;seen.add(g.taskGoalId);
    const commands=state.commands.filter(c=>c.command?.taskGoalId===g.taskGoalId);
    const latest=commands.at(-1),source=activity.runs.find(r=>r.agentRunId===g.sourceAgentRunId);
    const milestone=g.kind==='milestone',criterion=Object.keys(g.successCriteria||{}).length>0;
    const card=node('article',undefined,'card stack');card.style.marginLeft=Math.min(depth,5)*14+'px';
    card.append(row(node('h3',g.objective),badge(milestone?'非执行里程碑':'行动任务'),badge(milestone&&g.state==='validating'?'等待证据':label(g.state))));
    card.append(node('small','TaskGoal '+g.taskGoalId+' · '+agentName(g.ownerAgentId)+' · 修订 '+g.revision));
    if(g.contribution)card.append(node('p','对最终目标的贡献：'+g.contribution));
    const stages=milestone?['生成','采纳','证据核验','结果确认']:['生成','采纳','执行准入','引擎动作','结果验证'];
    const completed=milestone?(g.state==='succeeded'?4:2):(g.state==='succeeded'?5:latest?.state==='completed'?4:latest?3:2);
    const pipeline=node('div',undefined,'pipeline');stages.forEach((stage,index)=>pipeline.append(node('span',stage,index<completed?'passed':index===completed?'current':'')));card.append(pipeline);
    if(milestone)card.append(node('p',criterion?'等待本方观测满足已注册判据；无引擎动作':'尚无机器判据，无法自动确认完成；需补充可验证条件','muted'));
    else if(currentBattle().mode==='shadow')card.append(node('p','当前为 Shadow 模式，行动任务不会下发引擎','warn'));
    else card.append(node('p',g.executorId?'执行器：'+g.executorId:'尚未绑定执行器','muted'));
    if(latest)card.append(node('p','最近执行：'+label(latest.state)+(latest.diagnostic?' · '+latest.diagnostic:''),latest.state==='failed'?'warn':'muted'));
    if(g.failureReason)card.append(node('p','阻塞原因：'+g.failureReason,'warn'));
    if(g.dependsOn?.length)card.append(node('small','依赖：'+g.dependsOn.join('、')));
    if(source)card.append(button('查看生成此目标的决策',()=>selectRun(source.agentRunId),'chip'));
    root.append(card);
    for(const child of goals.filter(c=>c.parentTaskGoalId===g.taskGoalId))visit(child,depth+1);
  };
  for(const g of goals.filter(g=>!g.parentTaskGoalId))visit(g,0);
  for(const g of goals)visit(g,0);
}
function emptyTotals(){return {calls:0,terminal:0,failed:0,cancelled:0,input:0,output:0,cachedInput:0,uncachedInput:0,reasoning:0,total:0,reported:0,inputReported:0,outputReported:0,cacheReported:0,reasoningReported:0,cacheEligibleInput:0,cacheEligibleCachedInput:0,reuse:0,deduped:0,coalesced:0};}
function sumRequests(requests){const t=emptyTotals();for(const r of requests){t.calls++;if(r.status!=='running')t.terminal++;if(r.status==='failed')t.failed++;if(['cancelled','interrupted'].includes(r.status))t.cancelled++;const u=r.tokens;for(const k of ['input','output','cachedInput','uncachedInput','reasoning','total'])t[k]+=u[k]??0;if(u.total!==null)t.reported++;if(u.input!==null)t.inputReported++;if(u.output!==null)t.outputReported++;if(u.reasoning!==null)t.reasoningReported++;if(u.input!==null&&u.cachedInput!==null){t.cacheReported++;t.cacheEligibleInput+=u.input;t.cacheEligibleCachedInput+=u.cachedInput;}}return t;}
function renderUsage(){const root=$('usage');root.replaceChildren();const overall=agentId?(activity.byAgent[agentId]||emptyTotals()):activity.totals;const hit=overall.cacheEligibleInput>0?(100*overall.cacheEligibleCachedInput/overall.cacheEligibleInput).toFixed(1)+'%':'未报告';$('usageSummary').textContent='调用 '+overall.calls+' · 已知 Token '+(overall.reported?num(overall.total):overall.calls?'未报告':'0')+' · 提示缓存 '+hit+' · 决策复用 '+overall.reuse;const range=$('usageRange').value;let requests=activity.requests.filter(r=>!agentId||r.agentId===agentId);let events=activity.cacheEvents.filter(e=>!agentId||e.agentId===agentId);let totals;
  if(range==='all')totals=agentId?(activity.byAgent[agentId]||emptyTotals()):activity.totals;
  else{const cutoff=Date.now()-300000;requests=requests.filter(r=>range==='run'?Boolean(runId)&&r.agentRunId===runId:r.startedAt>=cutoff);events=events.filter(e=>range==='run'?e.agentRunId===runId:e.timestamp>=cutoff);totals=sumRequests(requests);for(const e of events){if(e.type==='agent.run.noop_cache_hit')totals.reuse++;if(e.type==='agent.run.semantic_deduped')totals.deduped++;if(e.type==='agent.run.coalesced')totals.coalesced++;}}
  const ratio=totals.cacheEligibleInput>0?100*totals.cacheEligibleCachedInput/totals.cacheEligibleInput:null;
  const metrics=node('div',undefined,'metrics');
  for(const [title,value,help] of [['模型调用',num(totals.calls),'失败 '+totals.failed+' · 取消/中断 '+totals.cancelled],['运行时复用',num(totals.reuse),'避免调用，不估算节省 Token'],['提示缓存命中率',ratio===null?'未报告':ratio.toFixed(1)+'%','缓存字段已报告 '+totals.cacheReported+'/'+totals.calls],['已知 Token 总量',totals.reported?num(totals.total):totals.calls?'未报告':'0','已报告 '+totals.reported+'/'+totals.calls+' 次请求'],['输入 / 输出',(totals.inputReported?num(totals.input):totals.calls?'—':'0')+' / '+(totals.outputReported?num(totals.output):totals.calls?'—':'0'),'缓存计入输入，推理计入输出']]){const m=node('div',undefined,'metric');m.append(node('small',title),node('strong',value),node('small',help));metrics.append(m);}root.append(metrics);
  root.append(node('small','语义去重 '+totals.deduped+' 次 · 请求合并 '+totals.coalesced+' 次（不计缓存命中） · 统计起点 '+new Date(activity.since).toLocaleString('zh-CN')));
  if(range==='run'&&!runId)root.append(node('p','请先选择一条决策。','warn'));
  if(range!=='all')root.append(node('p','此范围按保留的请求详情和保留的缓存事件统计，可能不完整；全场累计不受详情截断影响。','warn'));
  const amounts=[Math.max(0,totals.input-totals.cacheEligibleCachedInput),totals.cacheEligibleCachedInput,totals.output],colors=['#80b6fa','#65d5c0','#b29af4'];const total=amounts.reduce((a,b)=>a+b,0);const bar=node('div',undefined,'tokenbar');amounts.forEach((n,i)=>{const part=node('span');part.style.width=(total?n/total*100:0)+'%';part.style.background=colors[i];bar.append(part);});root.append(bar);
  root.append(node('small','蓝：输入中未确认缓存的部分（含未报告缓存细节） · 绿：已报告缓存输入 · 紫：已报告输出'));
  root.append(node('small','缓存输入 '+(totals.cacheReported?num(totals.cachedInput):'未报告')+' · 推理输出 '+(totals.reasoningReported?num(totals.reasoning):'未报告')+'；子项不能再次加进总量。'));
  renderTrend(root,requests);
  const table=node('table');const head=node('tr');['Agent','调用','决策复用','输入','缓存输入','输出'].forEach(t=>head.append(node('th',t)));table.append(head);
  const byAgent=range==='all'?activity.byAgent:Object.fromEntries([...new Set([...requests.map(r=>r.agentId),...events.map(e=>e.agentId)].filter(Boolean))].map(id=>[id,sumRequests(requests.filter(r=>r.agentId===id))]));
  if(range!=='all')for(const e of events){const t=byAgent[e.agentId];if(t&&e.type==='agent.run.noop_cache_hit')t.reuse++;}
  for(const [id,t] of Object.entries(byAgent)){const tr=node('tr');const name=node('td');name.append(button(agentName(id),()=>{agentId=id;runId='';render();}));tr.append(name);[num(t.calls),num(t.reuse),t.inputReported?num(t.input):'未报告',t.cacheReported?num(t.cachedInput):'未报告',t.outputReported?num(t.output):'未报告'].forEach(v=>tr.append(node('td',v)));table.append(tr);}const wrap=node('div',undefined,'table-wrap');wrap.append(table);root.append(wrap);
  const cache=node('details');cache.append(node('summary','缓存命中与触发合并汇报（最近记录）'));
  for(const e of events.slice(0,50)){const title=e.type==='agent.run.noop_cache_hit'?'复用无需变更结果':e.type==='agent.run.semantic_deduped'?'语义去重':'请求合并';const item=node('div',undefined,'card spaced');item.append(node('p',time(e.timestamp)+' · '+agentName(e.agentId)+' · '+title),node('small',e.reason||'触发满足复用或合并条件'));if(e.referenceRunId&&activity.runs.some(r=>r.agentRunId===e.referenceRunId))item.append(button('查看被复用决策',()=>selectRun(e.referenceRunId)));else item.append(node('small',' · 来源决策未保留或无唯一关联'));cache.append(item);}if(!events.length)cache.append(node('p','当前范围没有保留的缓存事件','muted'));root.append(cache);
  const details=node('details');details.append(node('summary','模型请求明细 · '+requests.length+' 条保留记录'));
  for(const r of [...requests].reverse().slice(0,80)){const item=node('div',undefined,'card spaced');item.append(node('p',agentName(r.agentId)+' · '+r.model+' · '+label(r.status)),node('small',time(r.startedAt)+' · '+(r.latencyMs===undefined?'等待响应':r.latencyMs+' ms')+' · 请求 '+r.requestId),node('p','输入 '+num(r.tokens.input)+' / 缓存 '+num(r.tokens.cachedInput)+' / 输出 '+num(r.tokens.output)+' / 总量 '+num(r.tokens.total)));if(activity.runs.some(q=>q.agentRunId===r.agentRunId))item.append(button('关联决策',()=>selectRun(r.agentRunId)));details.append(item);}root.append(details);
}
function renderTrend(root,requests){const chart=node('div',undefined,'trend');chart.setAttribute('role','img');chart.setAttribute('aria-label','最近十分钟已报告 Token 用量，缺失报告不作为零用量结论');const end=Math.floor(Date.now()/60000)*60000;const bins=Array.from({length:10},(_,i)=>({at:end-(9-i)*60000,input:0,output:0,known:0,calls:0}));for(const r of requests){const b=bins.find(b=>r.startedAt>=b.at&&r.startedAt<b.at+60000);if(b){b.input+=r.tokens.input??0;b.output+=r.tokens.output??0;b.calls++;if(r.tokens.total!==null)b.known++;}}const max=Math.max(1,...bins.map(b=>b.input+b.output));for(const b of bins){const c=node('div');const bars=node('div',undefined,'bars');for(const [n,color] of [[b.input,'#80b6fa'],[b.output,'#b29af4']]){const seg=node('div');seg.style.height=(n/max*65)+'px';seg.style.background=color;bars.append(seg);}c.title=time(b.at)+' · 已知输入 '+b.input+' / 输出 '+b.output+' · 已报告 '+b.known+'/'+b.calls;c.append(bars,node('small',new Date(b.at).toLocaleTimeString('zh-CN',{hour:'2-digit',minute:'2-digit',hour12:false})));chart.append(c);}root.append(node('small','最近十分钟已知用量趋势（仅保留的请求详情）'),chart);}
function eventName(type){return ({'agent.run.started':'开始生成决策','agent.run.completed':'生成结束','agent.run.cancelled':'规划已停止','decision.adopted':'任务变更已采纳','decision.rejected':'任务变更被拒绝','task_goal.state.changed':'任务状态变化','agent.run.noop_cache_hit':'复用已有决策','agent.run.semantic_deduped':'语义去重','agent.run.coalesced':'请求合并','llm.request.running':'发起模型请求','llm.request.completed':'模型请求完成','llm.request.failed':'模型请求失败','llm.request.cancelled':'模型请求已取消','llm.request.interrupted':'请求结果未知','execution.transition':'执行状态变化'})[type]||type;}
function renderHistory(){const root=$('history');root.replaceChildren();const events=history.filter(e=>(!agentId||e.agentId===agentId)&&(!runId||e.agentRunId===runId||e.referenceRunId===runId));for(const e of events){const r=node('div',undefined,'event-row');r.append(node('small',time(e.timestamp)),node('span',eventName(e.type)));const content=node('div');content.append(node('p',(e.agentId?agentName(e.agentId)+' · ':'')+(e.reason||'')));if(e.agentRunId&&activity.runs.some(r=>r.agentRunId===e.agentRunId))content.append(button('查看决策',()=>selectRun(e.agentRunId)));r.append(content);root.append(r);}if(!events.length)root.append(node('p','所选范围暂无已加载事件','empty'));$('historyInfo').textContent='墙钟事件时间 · 已加载 '+history.length+' 条'+(historyMeta?.truncated?' · 更早历史已超出保留范围':'');$('older').disabled=!history.length||history.at(-1).sequence<=historyMeta.oldestSequence;}
$('older').onclick=()=>action(async()=>{const base=path(),before=history.at(-1)?.sequence;if(!before)return;const page=await api(base+'/history?limit=50&before='+before);if(base!==path())return;history=[...new Map([...history,...page.events].map(e=>[e.sequence,e])).values()].sort((a,b)=>b.sequence-a.sequence);historyMeta=page;renderHistory();});
$('battleSelect').onchange=()=>{workspacePreview=false;battleId=$('battleSelect').value;factionId='';generation++;clearPanels();action(refresh);};
$('factionSelect').onchange=()=>{workspacePreview=false;factionId=$('factionSelect').value;generation++;clearPanels();action(refresh);};
$('refresh').onclick=()=>action(refresh);$('allAgents').onclick=()=>{agentId=runId='';render();};$('clearDecision').onclick=()=>{agentId=runId='';render();};$('usageRange').onchange=()=>{if(activity)renderUsage();};
$('token').onkeydown=event=>{if(event.key==='Enter'){event.preventDefault();action(refresh);}};
$('showWorld').onclick=()=>{if(state)openEditor('本方状态与诊断',{agents:state.agents,snapshot:state.snapshot,resources:currentBattle().resources,diagnostics:state.diagnostics,executors:state.executors},'仅供操作员查看的本方状态；不是模型思考过程。',null);};
$('editorClose').onclick=()=>$('editor').close();$('editorForm').onsubmit=async event=>{event.preventDefault();if(!editSave)return;$('editorSubmit').disabled=true;try{const value=JSON.parse($('editorBody').value);await editSave(value);$('editor').close();await refresh();}catch(e){$('editorError').textContent=e.message;}finally{$('editorSubmit').disabled=false;}};
setInterval(()=>{if($('auto').checked&&!authBlocked&&!document.hidden)action(refresh);},2500);
action(refresh);
`;
