/** Detection proposes a connection for the next run; it never moves a live battle. */
export const decisionCenterDiscoveryClient=String.raw`
let engineChoice=null,engineCandidates=[],bindingScan=0;
const connectionFields=c=>({hubUrl:c?.hubUrl||'',hubManagerUrl:c?.hubManagerUrl||'',...(c?.wsUrl?{wsUrl:c.wsUrl}:{}),...(c?.lavicBaseUrl?{lavicBaseUrl:c.lavicBaseUrl}:{})});
const connectionKey=c=>JSON.stringify(connectionFields(c));
const withLavic=c=>({...c,...(bindingConnection().lavicBaseUrl?{lavicBaseUrl:bindingConnection().lavicBaseUrl}:{})});
const engineKey=c=>JSON.stringify([c.hubUrl,c.hubManagerUrl,c.wsUrl||'']);
function bindingConnection(){return connectionFields(engineChoice||currentBattle()?.connection||setupInfo?.connection);}
function readEngineFields(){return connectionFields({hubUrl:$('engineHub').value.trim(),hubManagerUrl:$('engineManager').value.trim(),wsUrl:$('engineWs').value.trim(),lavicBaseUrl:$('engineLavic').value.trim()});}
function fillEngineFields(c){$('engineHub').value=c.hubUrl||'';$('engineManager').value=c.hubManagerUrl||'';$('engineWs').value=c.wsUrl||'';$('engineLavic').value=c.lavicBaseUrl||'';}
function validConnection(c){for(const [key,protocols] of [['hubUrl',['http:','https:']],['hubManagerUrl',['http:','https:']],['wsUrl',['ws:','wss:']],['lavicBaseUrl',['http:','https:']]]){if(['wsUrl','lavicBaseUrl'].includes(key)&&!c[key])continue;let u;try{u=new URL(c[key]);}catch{throw Error('请填写有效的 '+key);}if(!protocols.includes(u.protocol)||u.username||u.password||u.search||u.hash)throw Error(key+' 需使用无凭据、查询参数或片段的端点地址');}return c;}
async function detectEngines(){
  $('detectEngine').disabled=true;$('detectEngineStatus').textContent='扫描本机进程…';
  try{const result=await api('/battles/setup/detect');engineCandidates=result.groups;const current=engineKey(readEngineFields()),match=engineCandidates.find(g=>engineKey(g)===current);choices($('engineGroups'),[['','选择引擎组'],...engineCandidates.map((g,i)=>[String(i),(g.groupName==='static'?'静态组':'动态组')+' · '+g.groupName+' · '+g.hubUrl])],match?String(engineCandidates.indexOf(match)):'');
    $('detectEngineStatus').textContent=engineCandidates.length?'发现 '+engineCandidates.length+' 个引擎组；选择后填充地址':'本机未发现引擎组；远程或其他容器中的引擎请手填地址';
    if(!engineChoice){const dynamic=engineCandidates.filter(g=>g.groupName!=='static');const candidate=dynamic.length===1?dynamic[0]:engineCandidates.length===1?engineCandidates[0]:null;if(candidate){$('engineGroups').value=String(engineCandidates.indexOf(candidate));fillEngineFields({...candidate,lavicBaseUrl:$('engineLavic').value.trim()});}else if(dynamic.length>1)$('detectEngineStatus').textContent+=' · 多个动态组，请明确选择';}
  }catch(e){$('detectEngineStatus').textContent=e.message;}finally{$('detectEngine').disabled=false;}
}
async function openDiscoveryConnection(){
  $('connectionDialog').showModal();$('probeResult').textContent='';
  try{await loadSetupInfo();fillEngineFields(bindingConnection());const active=currentBattle();$('connectionInfo').textContent=active?.connection?'当前运行连接：'+active.connection.hubUrl:'服务默认连接：'+(setupInfo?.connection.hubUrl||'未配置');await detectEngines();}catch(e){$('probeResult').textContent=e.message;}
}
$('detectEngine').onclick=()=>action(detectEngines);
$('engineGroups').onchange=()=>{const i=$('engineGroups').value;if(i!=='')fillEngineFields({...engineCandidates[Number(i)],lavicBaseUrl:$('engineLavic').value.trim()});};
$('probeEngine').onclick=async()=>{$('probeEngine').disabled=true;$('probeResult').textContent='检查中…';try{const result=await api('/battles/setup/connection','POST',validConnection(readEngineFields()));$('probeResult').textContent=(result.ok?'HTTP 连接可用':'连接不可用：'+(result.error||'请检查地址'))+' · '+time(result.checkedAt);$('probeResult').className=result.ok?'good':'error';}catch(e){$('probeResult').textContent=e.message;$('probeResult').className='error';}finally{$('probeEngine').disabled=false;}};
$('useEngine').onclick=()=>{try{engineChoice=validConnection(readEngineFields());$('engineSummary').textContent='待绑定：'+engineChoice.hubUrl;$('connectionDialog').close();}catch(e){$('probeResult').textContent=e.message;$('probeResult').className='error';}};
async function prepareBindingEngine(){
  if(engineChoice)return;
  try{const result=await api('/battles/setup/detect'),dynamic=result.groups.filter(g=>g.groupName!=='static');if(dynamic.length===1)engineChoice=connectionFields(withLavic(dynamic[0]));else if(result.groups.length===1)engineChoice=connectionFields(withLavic(result.groups[0]));else if(dynamic.length>1)throw Error('检测到多个动态引擎组，请先在“引擎连接”中选择本次目标');}
  catch(e){$('bindingDetection').textContent=e.message;throw e;}
}
async function detectBinding(){
  const version=++bindingScan;let connection;try{connection=validConnection(bindingConnection());}catch(e){$('bindingDetection').textContent=e.message;return;}
  $('detectBinding').disabled=true;$('bindingDetection').textContent='读取所选引擎的运行标识及已加载实例…';
  try{const result=await api('/battles/setup/inspect','POST',connection);if(version!==bindingScan||connectionKey(connection)!==connectionKey(bindingConnection()))return;
    if((!$('setupRecord').value.trim()||$('setupRecord').dataset.detectedConnection)&&result.recordSig){$('setupRecord').value=result.recordSig;$('setupRecord').dataset.detectedConnection=connectionKey(connection);}
    const rows=[...$('factionEntries').children],untouched=rows.every(box=>box.dataset.detectedConnection||['factionId','iffcodes','displayName'].every(name=>!box.querySelector('[name="'+name+'"]').value.trim()));
    if(untouched&&result.factions.length){$('factionEntries').replaceChildren();for(const faction of result.factions.slice(0,16)){addFactionEntry();const box=$('factionEntries').lastElementChild;box.querySelector('[name="factionId"]').value=faction.factionId;box.querySelector('[name="displayName"]').value=faction.displayName;box.querySelector('[name="iffcodes"]').value=faction.engineIffCodes.join(',');box.dataset.detectedConnection=connectionKey(connection);box.addEventListener('input',()=>{delete box.dataset.detectedConnection;});}}
    $('bindingDetection').replaceChildren(node('p'));
    $('bindingDetection').firstChild.textContent='发现 '+result.instanceCount+' 个实例 · recordSig 来源：'+(({engine:'引擎有效运行绑定',process_group:'动态引擎组名'})[result.recordSource]||'未识别');
    if(result.factionSources){const s=result.factionSources;$('bindingDetection').append(node('p','阵营归属：引擎 '+s.engineCampInstances+' 个 / LaViC 实例关联 '+s.lavicCampInstances+' 个 / 未确认 '+s.missingCampInstances+' 个；缺少实时 iffcode '+s.missingIffInstances+' 个'));}
    for(const warning of result.warnings)$('bindingDetection').append(node('p',warning,'warn'));
    if(!untouched)$('bindingDetection').append(node('p','已保留手工填写的阵营映射；检测结果供核对。'));
    if(result.factions.length)$('bindingDetection').append(json('检测到的阵营与识别码',result.factions));
  }catch(e){if(version===bindingScan)$('bindingDetection').textContent=e.message;}finally{if(version===bindingScan)$('detectBinding').disabled=false;}
}
$('setupRecord').addEventListener('input',()=>{delete $('setupRecord').dataset.detectedConnection;});
$('detectBinding').onclick=()=>action(detectBinding);
`;
