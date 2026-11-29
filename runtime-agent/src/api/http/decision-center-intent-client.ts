/** Optional text drafting in the mission form; applying a draft never saves a mission. */
export const decisionCenterIntentClient = String.raw`
let intentDraftController=null,intentDraftSource=null;
function resetIntentDraft(message=''){
  if(intentDraftController)intentDraftController.abort();intentDraftController=null;intentDraftSource=null;
  $('draftIntent').disabled=false;$('cancelIntentDraft').hidden=true;$('intentDraftPreview').hidden=true;
  $('intentDraftStatus').textContent=message;
  for(const id of ['draftOutcomes','draftConstraints','draftDimensions'])$(id).value='';
  $('intentDraftNotes').textContent='';$('intentDraftUsage').textContent='';
}
$('goalObjective').addEventListener('input',()=>resetIntentDraft('任务意图已修改，可重新生成建议。'));
$('missionDialog').addEventListener('close',()=>resetIntentDraft());
$('cancelIntentDraft').onclick=()=>resetIntentDraft('已取消生成；原表单内容未改变。');
$('discardIntentDraft').onclick=()=>resetIntentDraft('已丢弃建议；原表单内容未改变。');
$('draftIntent').onclick=async()=>{
  const objective=$('goalObjective').value.trim();
  if(!objective||objective.length>8000){$('intentDraftStatus').textContent='请先填写任务意图（1–8000 字符）。';return;}
  resetIntentDraft();const controller=new AbortController(),target=missionTarget;intentDraftController=controller;
  $('draftIntent').disabled=true;$('cancelIntentDraft').hidden=false;$('intentDraftStatus').textContent='LLM 正在分析任务意图…';
  try{
    const result=await api('/battles/setup/mission-intent-draft','POST',{objective},{timeoutMs:60000,signal:controller.signal});
    if(intentDraftController!==controller||!$('missionDialog').open)return;
    if(target!==missionTarget||target!==path()||objective!==$('goalObjective').value.trim()){resetIntentDraft('任务意图或阵营已变化，已丢弃过期建议。');return;}
    intentDraftSource={objective,target};
    $('draftOutcomes').value=result.draft.expectedOutcomes.join('\n');$('draftConstraints').value=result.draft.guidanceConstraints.join('\n');$('draftDimensions').value=result.draft.assessmentDimensions.join('\n');
    $('intentDraftNotes').textContent=result.draft.notes.length?'待确认：'+result.draft.notes.join('；'):'请核对建议是否准确表达你的意图。';
    $('intentDraftUsage').textContent='模型 '+result.model+' · '+result.latencyMs+' ms · 输入 '+num(result.tokens.input)+' / 缓存 '+num(result.tokens.cachedInput)+' / 输出 '+num(result.tokens.output)+' / 总 Token '+num(result.tokens.total)+'（独立草稿请求，不计入阵营决策用量）';
    $('intentDraftPreview').hidden=false;$('intentDraftStatus').textContent='建议已生成，尚未填入或保存。';
  }catch(e){if(intentDraftController===controller)$('intentDraftStatus').textContent=e.name==='AbortError'?'请求已取消或超时；原表单内容未改变。':e.message;}
  finally{if(intentDraftController===controller){intentDraftController=null;$('draftIntent').disabled=false;$('cancelIntentDraft').hidden=true;}}
};
function applyIntentDraft(onlyEmpty){
  if(!intentDraftSource||intentDraftSource.objective!==$('goalObjective').value.trim()||intentDraftSource.target!==path()){resetIntentDraft('任务意图或阵营已变化，请重新生成建议。');return;}
  const pairs=[['draftOutcomes','goalOutcomes'],['draftConstraints','goalConstraints'],['draftDimensions','goalDimensions']];
  const values=pairs.map(([from,to])=>({to,items:$(from).value.split(/\r?\n/).map(s=>s.trim()).filter(Boolean)}));
  if(values.some(v=>v.items.length>32||v.items.some(item=>item.length>2000))){$('intentDraftStatus').textContent='建议每类最多 32 项，每项最多 2000 字符，请修改后再填入。';return;}
  let count=0;for(const value of values){if(onlyEmpty&&$(value.to).value.trim())continue;$(value.to).value=value.items.join('\n');count++;}
  $('intentDraftStatus').textContent=count?'已填入 '+count+' 项内容，可继续编辑；尚未保存目标。':'原有三项均有内容，已保留你的编辑。';
}
$('applyEmptyIntentDraft').onclick=()=>applyIntentDraft(true);
$('replaceIntentDraft').onclick=()=>applyIntentDraft(false);
`;
