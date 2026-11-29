export function renderCommandCenterPage() {
  return String.raw`<!doctype html>
<html lang="zh-CN">
<head>
<meta charset="utf-8" />
<meta name="viewport" content="width=device-width, initial-scale=1" />
<title>作战指挥室 — Agent 决策观察</title>
<style>
/* ── Variables ── */
:root {
  --bg-root: #0a0f1a;
  --bg-panel: #111827;
  --bg-card: #182032;
  --bg-card-hover: #1e2640;
  --bg-input: #0c1320;
  --border-subtle: #1e2a3a;
  --border-mid: #263348;
  --border-active: #3d5068;
  --clr-cyan: #00bcd4;
  --clr-green: #4caf50;
  --clr-amber: #ff9800;
  --clr-red: #ef5350;
  --clr-purple: #b388ff;
  --clr-white: #c8d6e5;
  --clr-dim: #5a6a7a;
  --clr-mid: #8a9aab;
  --clr-cyan-muted: rgba(0,188,212,0.08);
  --clr-green-muted: rgba(76,175,80,0.08);
  --clr-amber-muted: rgba(255,152,0,0.08);
  --clr-red-muted: rgba(239,83,80,0.08);
  --clr-purple-muted: rgba(179,136,255,0.08);
  --font-mono: Consolas,"Fira Code",monospace;
  --font-sans: -apple-system,BlinkMacSystemFont,"Segoe UI",sans-serif;
  --radius: 4px;
  --radius-sm: 3px;
}
/* ── Reset & Base ── */
*{box-sizing:border-box;margin:0;padding:0}
html,body{height:100%}
body{
  background:var(--bg-root);color:var(--clr-white);
  font:12px/1.4 var(--font-sans);overflow:hidden;
}
::-webkit-scrollbar{width:4px;height:4px}
::-webkit-scrollbar-track{background:var(--bg-root)}
::-webkit-scrollbar-thumb{background:var(--clr-dim);border-radius:2px}

/* ── App Shell ── */
#app{position:relative;z-index:1;display:flex;flex-direction:column;height:100vh}

/* ── Header (44px) ── */
#cmd-header{
  flex-shrink:0;height:40px;
  background:var(--bg-panel);border-bottom:1px solid var(--border-mid);
  padding:0 10px;display:flex;align-items:center;gap:8px;flex-wrap:nowrap;
}
#cmd-header h1{
  font-size:11px;font-weight:700;letter-spacing:2px;
  color:var(--clr-cyan);text-transform:uppercase;white-space:nowrap;
  margin-right:4px;
}
#cmd-header select{
  height:24px;border:1px solid var(--border-mid);border-radius:var(--radius-sm);
  background:var(--bg-input);color:var(--clr-white);font:11px var(--font-mono);padding:0 6px;
  cursor:pointer;outline:none;
}
#cmd-header select:focus{border-color:var(--clr-cyan)}
#final-goal-bar{display:flex;align-items:center;gap:8px;padding:5px 10px;background:var(--bg-panel);border-bottom:1px solid var(--border-mid);flex-shrink:0}
#final-goal-bar label{color:var(--clr-cyan);font-weight:700;white-space:nowrap}
#txtFinalGoal{flex:1;min-width:120px;height:30px;resize:none;background:var(--bg-input);border:1px solid var(--border-mid);border-radius:var(--radius-sm);color:var(--clr-white);font:11px var(--font-sans);padding:5px 7px}
#final-goal-bar button{height:26px;padding:0 10px;background:var(--clr-cyan-muted);border:1px solid var(--clr-cyan);border-radius:var(--radius-sm);color:var(--clr-cyan);cursor:pointer;white-space:nowrap}
.usage-strip{display:flex;flex-wrap:wrap;gap:6px;margin-bottom:8px;padding:6px;border:1px solid var(--border-mid);border-radius:var(--radius-sm);color:var(--clr-mid);font:10px var(--font-mono)}
.usage-strip b{color:var(--clr-cyan)}
.agent-run-card{border-left:2px solid var(--clr-purple);padding:6px 8px;margin-bottom:6px;background:var(--bg-input);cursor:pointer}
.agent-run-card .run-title{font-weight:700;color:var(--clr-purple)}
.agent-run-card .run-patch{font:10px var(--font-mono);color:var(--clr-mid);margin-top:4px}
#cmd-header button{
  height:24px;padding:0 8px;border:1px solid var(--border-mid);
  border-radius:var(--radius-sm);background:var(--bg-input);
  color:var(--clr-white);font:10px var(--font-mono);font-weight:600;
  cursor:pointer;text-transform:uppercase;letter-spacing:0.5px;
  white-space:nowrap;
}
#cmd-header button:hover{border-color:var(--clr-cyan)}
#btnRefresh{border-color:var(--clr-green);color:var(--clr-green);background:var(--clr-green-muted)}
#btnRefresh:hover{border-color:var(--clr-green)}
#btnAutoPlay{border-color:var(--clr-purple);color:var(--clr-purple)}
#btnAutoPlay:hover{border-color:var(--clr-purple)}
#btnAutoPlay.playing{border-color:var(--clr-amber);color:var(--clr-amber);background:var(--clr-amber-muted)}
#btnFollow{font-size:10px;border-color:var(--clr-cyan);color:var(--clr-cyan);background:var(--clr-cyan-muted)}
#btnFollow.off{border-color:var(--border-mid);color:var(--clr-dim);background:var(--bg-input)}
#btnStart{font-size:10px;font-weight:700;border-color:var(--clr-green);color:var(--clr-green);background:var(--clr-green-muted);padding:0 12px}
#btnStartDecision{font-size:10px;font-weight:700;border-color:var(--clr-purple);color:var(--clr-purple);background:var(--clr-purple-muted);padding:0 12px}
#btnReset{font-size:10px;font-weight:700;border-color:var(--clr-amber);color:var(--clr-amber);background:var(--clr-amber-muted);padding:0 12px}
#btnFinalReport{font-size:10px;font-weight:700;border-color:var(--clr-green);color:var(--clr-green);background:var(--clr-green-muted);padding:0 12px}
#btnFinalReport.pending{border-color:var(--border-mid);color:var(--clr-mid);background:var(--bg-input)}
#btnConfig{font-size:14px;min-width:24px;padding:0 8px;border-color:var(--clr-cyan);color:var(--clr-cyan);background:var(--clr-cyan-muted)}
#btnToggleMode{font-size:9px;min-width:auto;padding:0 8px;border-color:var(--clr-cyan);color:var(--clr-cyan);background:var(--clr-cyan-muted)}

/* Header badges */
.llm-badge{
  display:inline-flex;align-items:center;gap:4px;
  border-radius:3px;padding:1px 7px;
  font-size:9px;font:9px var(--font-mono);font-weight:700;
  background:var(--clr-cyan-muted);border:1px solid rgba(0,188,212,0.2);color:var(--clr-cyan);
}
.llm-badge.live{background:var(--clr-green-muted);border-color:rgba(76,175,80,0.2);color:var(--clr-green)}
.status-dot{display:inline-block;width:5px;height:5px;border-radius:50%;margin-right:3px}
.status-dot.active{background:var(--clr-green)}
.status-dot.idle{background:var(--clr-amber)}
.status-dot.stopped{background:var(--clr-red)}
.header-badge{
  display:inline-flex;align-items:center;gap:3px;
  border-radius:999px;padding:1px 8px;
  font-size:9px;font-weight:700;text-transform:uppercase;letter-spacing:0.5px;
}
.header-badge.running{background:var(--clr-green-muted);color:var(--clr-green)}
.header-badge.idle{background:var(--clr-amber-muted);color:var(--clr-amber)}
.header-badge.stopped{background:var(--clr-red-muted);color:var(--clr-red)}

/* ── Architecture Bar ── */
#arch-bar{
  flex-shrink:0;height:26px;
  background:var(--bg-panel);
  border-bottom:1px solid var(--border-subtle);
  padding:0 10px;display:flex;align-items:center;gap:12px;
  font-size:9px;color:var(--clr-dim);overflow:hidden;
}
#arch-bar span{white-space:nowrap}
#arch-bar b{color:var(--clr-white)}

/* ── Main Grid ── */
#cmd-main{
  flex:1;min-height:0;
  display:grid;
  grid-template-columns:minmax(250px,290px) minmax(360px,1fr) minmax(400px,0.8fr);
  grid-template-rows:1fr auto;
  gap:6px;padding:6px;
}
#zone-situation{grid-column:1;grid-row:1;min-height:0}
#zone-graph{grid-column:2;grid-row:1;min-height:0}
#zone-decision{grid-column:3;grid-row:1;min-height:0}
#zone-ticks{grid-column:1/-1;grid-row:2}

/* ── Panels ── */
.cmd-panel{
  background:var(--bg-panel);
  border:1px solid var(--border-mid);
  border-radius:6px;overflow:hidden;
  display:flex;flex-direction:column;
}
.cmd-panel-header{
  flex-shrink:0;padding:5px 8px;
  border-bottom:1px solid var(--border-subtle);
  font-size:9px;font-weight:700;text-transform:uppercase;letter-spacing:1px;
  color:var(--clr-cyan);display:flex;align-items:center;gap:6px;
  background:rgba(0,188,212,0.03);
}
.cmd-panel-body{flex:1;overflow-y:auto;padding:6px 8px}

/* ── Tabs (hidden: show decision directly) ── */
.tab-bar{display:none}
.tab-panel{display:none}
.tab-panel.active{display:block}
#tab-architecture{display:none!important}
.tab-btn{display:none}

/* ── Empty ── */
.empty-msg{color:var(--clr-dim);font-size:10px;padding:12px;text-align:center}

/* ═══ GAEA-285 Command Room ═══ */
.panel-actions{margin-left:auto;display:flex;align-items:center;gap:4px;min-width:0}
.mini-input,.mini-select{
  height:20px;border:1px solid var(--border-mid);border-radius:3px;
  background:var(--bg-input);color:var(--clr-white);
  font:9px var(--font-mono);padding:0 5px;min-width:0;
}
.mini-input:focus,.mini-select:focus{outline:none;border-color:var(--clr-cyan)}
.mini-input{width:96px}
.filter-row{display:flex;gap:4px;flex-wrap:wrap;margin-bottom:6px}
.filter-chip{
  height:20px;border:1px solid var(--border-subtle);border-radius:999px;
  padding:0 7px;background:rgba(255,255,255,0.02);
  color:var(--clr-mid);font:8px var(--font-mono);cursor:pointer;
}
.filter-chip:hover{border-color:var(--border-active);color:var(--clr-cyan)}
.filter-chip.active{border-color:rgba(0,188,212,0.35);background:var(--clr-cyan-muted);color:var(--clr-cyan)}
.summary-strip{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:4px;margin-bottom:6px}
.summary-cell{
  border:1px solid var(--border-subtle);border-radius:4px;background:rgba(255,255,255,0.02);
  padding:4px 5px;min-width:0;
}
.summary-cell .k{font:8px var(--font-mono);color:var(--clr-dim);text-transform:uppercase}
.summary-cell .v{font:13px var(--font-mono);font-weight:700;margin-top:1px}
.summary-cell.ok .v{color:var(--clr-green)}
.summary-cell.warn .v{color:var(--clr-amber)}
.summary-cell.err .v{color:var(--clr-red)}
.executor-list{display:flex;flex-direction:column;gap:7px}
.executor-group{display:flex;flex-direction:column;gap:4px}
.executor-group-head{display:flex;align-items:center;gap:6px;color:var(--clr-mid);font:9px var(--font-mono);font-weight:700;text-transform:uppercase}
.executor-group-head:after{content:"";height:1px;background:var(--border-subtle);flex:1}
.executor-group-count{color:var(--clr-dim);font-weight:400;text-transform:none}
.executor-folded{border:1px solid var(--border-subtle);border-radius:5px;background:rgba(255,255,255,0.02);padding:4px 6px}
.executor-folded summary{cursor:pointer;color:var(--clr-dim);font:9px var(--font-mono);font-weight:700}
.executor-folded[open] summary{margin-bottom:5px;color:var(--clr-mid)}
.executor-card{
  min-height:76px;border:1px solid var(--border-subtle);border-left:3px solid var(--clr-cyan);
  border-radius:5px;background:var(--bg-card);padding:6px 7px;cursor:pointer;
  display:flex;flex-direction:column;gap:3px;
}
.executor-card:hover{background:var(--bg-card-hover);border-color:var(--border-active)}
.executor-card.selected{border-color:rgba(0,188,212,0.45);box-shadow:inset 0 0 0 1px rgba(0,188,212,0.12)}
.executor-card.busy{border-left-color:var(--clr-purple)}
.executor-card.error,.executor-card.offline{border-left-color:var(--clr-red);background:var(--clr-red-muted)}
.executor-card.warning{border-left-color:var(--clr-amber)}
.executor-card.fallback{border-left-color:var(--clr-amber)}
.executor-title-row{display:flex;align-items:center;gap:5px;min-width:0}
.executor-name{font:11px var(--font-mono);font-weight:700;color:var(--clr-white);overflow:hidden;text-overflow:ellipsis;white-space:nowrap;min-width:0}
.short-id{font:8px var(--font-mono);color:var(--clr-dim);border:1px solid var(--border-subtle);border-radius:3px;padding:0 3px;flex-shrink:0}
.copy-btn{
  border:1px solid var(--border-subtle);background:var(--bg-input);color:var(--clr-mid);
  border-radius:3px;height:17px;min-width:18px;font:8px var(--font-mono);cursor:pointer;padding:0 4px;
}
.copy-btn:hover{color:var(--clr-cyan);border-color:var(--clr-cyan)}
.status-pill{
  display:inline-flex;align-items:center;gap:3px;border-radius:999px;padding:1px 6px;
  font:8px var(--font-mono);font-weight:700;white-space:nowrap;
}
.status-pill.available,.status-pill.success{background:var(--clr-green-muted);color:var(--clr-green)}
.status-pill.busy,.status-pill.running{background:var(--clr-purple-muted);color:var(--clr-purple)}
.status-pill.pending{background:var(--clr-amber-muted);color:var(--clr-amber)}
.status-pill.error,.status-pill.offline{background:var(--clr-red-muted);color:var(--clr-red)}
.status-pill.warning{background:var(--clr-amber-muted);color:var(--clr-amber)}
.status-pill.history{background:rgba(158,158,158,.12);color:var(--clr-mid);border-color:rgba(158,158,158,.25)}
.status-pill.approval{background:rgba(255,79,216,0.16);color:#ff76df;border-color:rgba(255,79,216,0.38)}
.executor-meta{display:flex;gap:4px;flex-wrap:wrap;font:8px var(--font-mono);color:var(--clr-mid)}
.executor-line{font:9px var(--font-sans);color:var(--clr-mid);white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.tag-list{display:flex;gap:3px;flex-wrap:wrap;min-height:16px;overflow:hidden}
.tag{
  max-width:88px;overflow:hidden;text-overflow:ellipsis;white-space:nowrap;
  border:1px solid var(--border-subtle);border-radius:3px;background:rgba(255,255,255,0.03);
  color:var(--clr-mid);font:8px var(--font-mono);padding:1px 4px;
}
.tag.primary{color:var(--clr-cyan);background:var(--clr-cyan-muted);border-color:rgba(0,188,212,0.16)}
.tag.quality{color:var(--clr-amber);background:var(--clr-amber-muted);border-color:rgba(255,193,7,0.18)}
.left-stack{display:flex;flex-direction:column;gap:8px}
.side-tabs{
  display:grid;grid-template-columns:1fr 1fr;gap:4px;padding:6px 8px 0;
}
.side-tab{
  height:24px;border:1px solid var(--border-subtle);border-radius:4px;
  background:rgba(255,255,255,0.02);color:var(--clr-mid);
  font:9px var(--font-mono);font-weight:700;cursor:pointer;
}
.side-tab:hover{border-color:var(--border-active);color:var(--clr-cyan)}
.side-tab.active{border-color:rgba(0,188,212,0.35);background:var(--clr-cyan-muted);color:var(--clr-cyan)}
.left-tab-panel{display:none;min-height:0}
.left-tab-panel.active{display:block}
.left-tab-toolbar{display:flex;gap:4px;margin-bottom:6px}
.left-tab-toolbar .mini-input{flex:1;width:auto}
.left-section{min-height:0}
.left-section-title{
  display:flex;align-items:center;gap:5px;margin:0 0 5px;
  font:9px var(--font-mono);font-weight:700;color:var(--clr-mid);
  text-transform:uppercase;letter-spacing:0.7px;
}
.world-summary{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:4px;margin-bottom:6px}
.world-stat{
  border:1px solid var(--border-subtle);border-radius:4px;background:rgba(255,255,255,0.02);
  padding:4px 5px;min-width:0;
}
.world-stat .k{font:7px var(--font-mono);color:var(--clr-dim);text-transform:uppercase}
.world-stat .v{font:12px var(--font-mono);font-weight:700;color:var(--clr-white)}
.world-mini-list{display:flex;flex-direction:column;gap:4px}
.world-mini-row{
  border:1px solid var(--border-subtle);border-left:3px solid var(--clr-red);
  border-radius:4px;background:var(--bg-card);padding:5px 6px;cursor:pointer;
}
.world-mini-row:hover{background:var(--bg-card-hover);border-color:var(--border-active)}
.world-mini-row.platform{border-left-color:var(--clr-cyan)}
.world-mini-row.event{border-left-color:var(--clr-purple)}
.world-mini-head{display:flex;align-items:center;gap:5px;min-width:0}
.world-mini-name{font:10px var(--font-mono);font-weight:700;color:var(--clr-white);white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.world-mini-meta{font:8px var(--font-mono);color:var(--clr-mid);white-space:nowrap;overflow:hidden;text-overflow:ellipsis;margin-top:2px}
.executor-section{border-top:1px solid var(--border-subtle);padding-top:7px}
.main-workarea{height:100%;min-height:0;display:grid;grid-template-rows:minmax(160px,42%) minmax(220px,58%);gap:6px}
.work-section{
  min-height:0;border:1px solid var(--border-subtle);border-radius:5px;
  background:rgba(255,255,255,0.02);display:flex;flex-direction:column;overflow:hidden;
}
.section-head{
  flex-shrink:0;display:flex;align-items:center;gap:6px;padding:6px 8px;
  border-bottom:1px solid var(--border-subtle);font:10px var(--font-mono);
  font-weight:700;color:var(--clr-white);
}
.section-sub{margin-left:auto;font:8px var(--font-mono);color:var(--clr-dim);font-weight:500}
.section-body{flex:1;min-height:0;overflow:auto;padding:6px}
.task-goal-list{display:flex;flex-direction:column;gap:5px}
.task-goal-node{position:relative;margin-left:calc(var(--goal-depth,0) * 18px)}
.task-goal-node.child:before{content:"";position:absolute;left:-11px;top:-5px;width:8px;height:19px;border-left:1px solid var(--border-active);border-bottom:1px solid var(--border-active);border-radius:0 0 0 4px;pointer-events:none}
.task-goal-level{display:inline-flex;align-items:center;border:1px solid rgba(158,158,158,.2);border-radius:3px;padding:1px 4px;color:var(--clr-dim);background:rgba(158,158,158,.06)}
.task-goal-card{
  border:1px solid var(--border-subtle);border-left:3px solid var(--clr-amber);
  border-radius:5px;background:var(--bg-card);padding:6px 7px;cursor:pointer;
}
.task-goal-card:hover{background:var(--bg-card-hover);border-color:var(--border-active)}
.task-goal-card.running{border-left-color:var(--clr-purple)}
.task-goal-card.done{border-left-color:var(--clr-green)}
.task-goal-card.history{border-left-color:var(--clr-dim);background:rgba(158,158,158,.05);opacity:.82}
.task-goal-card.warning{border-left-color:var(--clr-amber);background:var(--clr-amber-muted)}
.task-goal-card.error{border-left-color:var(--clr-red);background:var(--clr-red-muted)}
.task-goal-card.approval{border-color:rgba(255,79,216,0.42);border-left-color:#ff4fd8;background:rgba(255,79,216,0.10);box-shadow:inset 0 0 0 1px rgba(255,79,216,0.07)}
.task-goal-head{display:flex;align-items:center;gap:6px;min-width:0}
.task-check{
  width:16px;height:16px;border-radius:50%;border:1px solid var(--border-active);
  display:inline-flex;align-items:center;justify-content:center;flex:0 0 auto;
  font:10px var(--font-mono);color:var(--clr-dim);background:rgba(0,0,0,0.16);
}
.task-goal-card.done .task-check{border-color:rgba(76,175,80,0.45);background:var(--clr-green-muted);color:var(--clr-green)}
.task-title{font:11px var(--font-mono);font-weight:700;color:var(--clr-white);white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.task-goal-meta{display:flex;gap:4px;align-items:center;flex-wrap:wrap;margin-top:4px;font:8px var(--font-mono);color:var(--clr-mid)}
.task-feedback{margin-top:4px;font:9px var(--font-sans);color:var(--clr-mid);white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.goal-approval-actions{display:flex;gap:5px;margin-top:6px;padding-top:6px;border-top:1px solid rgba(255,79,216,0.22)}
.goal-approval-btn{height:24px;border-radius:4px;padding:0 12px;font:9px var(--font-mono);font-weight:700;cursor:pointer}
.goal-approval-btn.approve{border:1px solid rgba(76,175,80,0.55);background:var(--clr-green-muted);color:var(--clr-green)}
.goal-approval-btn.reject{border:1px solid rgba(244,67,54,0.55);background:var(--clr-red-muted);color:var(--clr-red)}
.goal-approval-btn:disabled{opacity:.55;cursor:wait}
.executor-token{
  display:inline-flex;align-items:center;max-width:210px;border:1px solid rgba(0,188,212,0.18);
  background:var(--clr-cyan-muted);color:var(--clr-cyan);border-radius:3px;
  padding:1px 4px;font:8px var(--font-mono);font-weight:700;white-space:nowrap;overflow:hidden;text-overflow:ellipsis;
}
.execution-table{display:flex;flex-direction:column;gap:3px;min-width:720px}
.execution-head,.execution-row{
  display:grid;grid-template-columns:minmax(150px,1.2fr) minmax(88px,0.7fr) minmax(150px,1fr) minmax(92px,0.7fr) 72px minmax(150px,1fr) 48px;
  gap:6px;align-items:center;
}
.execution-head{
  position:sticky;top:0;z-index:1;padding:0 6px 4px;background:var(--bg-panel);
  color:var(--clr-dim);font:8px var(--font-mono);font-weight:700;text-transform:uppercase;
}
.execution-row{
  min-height:34px;border:1px solid var(--border-subtle);border-left:3px solid var(--clr-cyan);
  border-radius:4px;background:var(--bg-card);padding:5px 6px;cursor:pointer;
}
.execution-row:hover{background:var(--bg-card-hover);border-color:var(--border-active)}
.execution-row.busy,.execution-row.pending{border-left-color:var(--clr-purple)}
.execution-row.success{border-left-color:var(--clr-green)}
.execution-row.warning{border-left-color:var(--clr-amber);background:var(--clr-amber-muted)}
.execution-row.error{border-left-color:var(--clr-red);background:var(--clr-red-muted)}
.exec-cell{min-width:0;white-space:nowrap;overflow:hidden;text-overflow:ellipsis;font:9px var(--font-mono);color:var(--clr-mid)}
.exec-cell.primary{font-weight:700;color:var(--clr-white)}
.exec-cell.feedback{font-family:var(--font-sans)}
.execution-toolbar{display:flex;align-items:center;gap:6px;margin-bottom:6px}
.discovered-target-table{display:flex;flex-direction:column;gap:3px;min-width:880px}
.discovered-target-head,.discovered-target-row{
  display:grid;grid-template-columns:minmax(170px,1.2fr) minmax(140px,1fr) minmax(115px,.8fr) minmax(190px,1.15fr) 82px 86px minmax(105px,.75fr);
  gap:7px;align-items:center;
}
.discovered-target-head{
  position:sticky;top:0;z-index:1;padding:0 7px 4px;background:var(--bg-panel);
  color:var(--clr-dim);font:8px var(--font-mono);font-weight:700;text-transform:uppercase;
}
.discovered-target-row{
  min-height:38px;border:1px solid var(--border-subtle);border-left:3px solid var(--clr-red);
  border-radius:4px;background:var(--bg-card);padding:5px 7px;cursor:pointer;
}
.discovered-target-row:hover{background:var(--bg-card-hover);border-color:var(--border-active)}
.discovered-target-row.unresolved{border-left-color:var(--clr-amber);background:var(--clr-amber-muted)}
.target-cell{min-width:0;white-space:nowrap;overflow:hidden;text-overflow:ellipsis;font:9px var(--font-mono);color:var(--clr-mid)}
.target-cell.primary{font-weight:700;color:var(--clr-white)}
.target-cell .sub{display:block;margin-top:2px;color:var(--clr-dim);font-size:8px;overflow:hidden;text-overflow:ellipsis}
.target-role-value{color:var(--clr-amber);font-weight:700}
.graph-counts{font:9px var(--font-mono);color:var(--clr-dim);margin-left:auto}
.graph-status-grid{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:6px;height:100%;min-height:0}
.graph-status-card{
  min-width:0;border:1px solid var(--border-subtle);border-radius:5px;
  background:rgba(255,255,255,0.02);padding:6px;display:flex;flex-direction:column;gap:5px;
}
.graph-status-card.pending{border-top:2px solid var(--clr-amber)}
.graph-status-card.running{border-top:2px solid var(--clr-purple)}
.graph-status-card.completed{border-top:2px solid var(--clr-green)}
.graph-state-title{display:flex;align-items:center;gap:5px;font:10px var(--font-mono);font-weight:700}
.graph-state-title .count{margin-left:auto;color:var(--clr-dim);font-weight:600}
.graph-mini-list{display:flex;flex-direction:column;gap:4px;min-height:0;overflow:auto}
.graph-mini-row{
  border:1px solid var(--border-subtle);border-radius:4px;background:var(--bg-card);
  padding:5px 6px;cursor:pointer;min-width:0;
}
.graph-mini-row:hover{background:var(--bg-card-hover);border-color:var(--border-active)}
.graph-mini-flow{font:9px var(--font-mono);font-weight:700;color:var(--clr-white);white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.graph-mini-meta{display:flex;gap:4px;align-items:center;margin-top:3px;font:8px var(--font-mono);color:var(--clr-dim);min-width:0}
.graph-mini-meta .status-pill{margin-left:auto}
.graph-section{margin-bottom:8px}
.graph-section-title{
  display:flex;align-items:center;gap:5px;font:9px var(--font-mono);font-weight:700;
  color:var(--clr-mid);text-transform:uppercase;letter-spacing:0.6px;margin:3px 0 4px;
}
.graph-lane{
  border:1px solid var(--border-subtle);border-left:3px solid var(--clr-cyan);
  border-radius:5px;background:var(--bg-card);padding:6px;margin-bottom:5px;
}
.graph-lane:hover{background:var(--bg-card-hover)}
.graph-lane.success{border-left-color:var(--clr-green)}
.graph-lane.pending{border-left-color:var(--clr-amber)}
.graph-lane.running{border-left-color:var(--clr-purple)}
.graph-lane.error{border-left-color:var(--clr-red);background:var(--clr-red-muted)}
.graph-lane.warning{border-left-color:var(--clr-amber);background:var(--clr-amber-muted)}
.graph-row{display:grid;grid-template-columns:minmax(0,1fr) 22px minmax(0,1fr) 22px minmax(0,1fr);gap:5px;align-items:center}
.graph-node{
  min-height:54px;border:1px solid var(--border-subtle);border-radius:5px;
  background:rgba(0,0,0,0.14);padding:5px 6px;cursor:pointer;min-width:0;
}
.graph-node:hover{border-color:var(--border-active)}
.graph-node.executor{border-top:2px solid var(--clr-cyan)}
.graph-node.action{border-top:2px solid var(--clr-purple)}
.graph-node.target{border-top:2px solid var(--clr-red)}
.graph-node .node-kind{font:7px var(--font-mono);color:var(--clr-dim);text-transform:uppercase;letter-spacing:0.7px}
.graph-node .node-title{font:10px var(--font-mono);font-weight:700;white-space:nowrap;overflow:hidden;text-overflow:ellipsis;margin-top:1px}
.graph-node .node-sub{font:8px var(--font-sans);color:var(--clr-mid);white-space:nowrap;overflow:hidden;text-overflow:ellipsis;margin-top:2px}
.graph-edge{
  height:2px;border-top:2px solid var(--clr-cyan);position:relative;cursor:pointer;
}
.graph-edge:after{content:"";position:absolute;right:-1px;top:-5px;border-left:6px solid var(--clr-cyan);border-top:4px solid transparent;border-bottom:4px solid transparent}
.graph-edge.pending{border-top-style:dashed;border-color:var(--clr-amber)}
.graph-edge.pending:after{border-left-color:var(--clr-amber)}
.graph-edge.success{border-color:var(--clr-green)}
.graph-edge.success:after{border-left-color:var(--clr-green)}
.graph-edge.running{border-color:var(--clr-purple)}
.graph-edge.running:after{border-left-color:var(--clr-purple)}
.graph-edge.warning{border-color:var(--clr-amber)}
.graph-edge.warning:after{border-left-color:var(--clr-amber)}
.graph-edge.error{border-color:var(--clr-red)}
.graph-edge.error:after{border-left-color:var(--clr-red)}
.graph-lane-meta{display:flex;gap:6px;flex-wrap:wrap;margin-top:5px;font:8px var(--font-mono);color:var(--clr-dim)}
.timeline{display:flex;flex-direction:column;gap:5px}
.timeline-msg{
  border:1px solid var(--border-subtle);border-left:3px solid var(--clr-cyan);
  border-radius:5px;background:var(--bg-card);padding:6px 7px;cursor:pointer;
}
.timeline-msg:hover{background:var(--bg-card-hover)}
.timeline-msg.observation{border-left-color:var(--clr-cyan)}
.timeline-msg.reasoning{border-left-color:var(--clr-purple)}
.timeline-msg.assignment{border-left-color:var(--clr-amber)}
.timeline-msg.command{border-left-color:var(--clr-green)}
.timeline-msg.feedback{border-left-color:var(--clr-green)}
.timeline-msg.error{border-left-color:var(--clr-red);background:var(--clr-red-muted)}
.msg-head{display:flex;align-items:center;gap:5px;margin-bottom:3px}
.msg-type{font:8px var(--font-mono);font-weight:700;text-transform:uppercase;color:var(--clr-cyan)}
.timeline-msg.reasoning .msg-type{color:var(--clr-purple)}
.timeline-msg.assignment .msg-type{color:var(--clr-amber)}
.timeline-msg.command .msg-type,.timeline-msg.feedback .msg-type{color:var(--clr-green)}
.timeline-msg.error .msg-type{color:var(--clr-red)}
.msg-tick{margin-left:auto;font:8px var(--font-mono);color:var(--clr-dim)}
.msg-summary{font:10px/1.4 var(--font-sans);color:var(--clr-white)}
.msg-links{margin-top:4px;display:flex;gap:3px;flex-wrap:wrap}
.msg-link{font:7px var(--font-mono);color:var(--clr-dim);border:1px solid var(--border-subtle);border-radius:3px;padding:0 3px}
.model-final{
  margin-top:6px;border:1px solid rgba(76,175,80,0.18);border-left:3px solid var(--clr-green);
  border-radius:5px;background:var(--clr-green-muted);padding:7px 8px;
}
.model-final.error{border-color:rgba(239,83,80,0.22);border-left-color:var(--clr-red);background:var(--clr-red-muted)}
.model-final-title{font:9px var(--font-mono);font-weight:700;color:var(--clr-green);margin-bottom:3px;text-transform:uppercase}
.model-final.error .model-final-title{color:var(--clr-red)}
.model-final-text{font:10px/1.4 var(--font-sans);color:var(--clr-white)}
#finalReportDialog{width:min(900px,94vw);max-height:88vh;padding:0;border:1px solid var(--border-mid);border-radius:8px;background:var(--bg-panel);color:var(--clr-white);box-shadow:0 18px 70px rgba(0,0,0,.65)}
#finalReportDialog::backdrop{background:rgba(0,0,0,.72)}
.final-report-head{position:sticky;top:0;z-index:1;display:flex;align-items:center;gap:10px;padding:12px 14px;background:var(--bg-panel);border-bottom:1px solid var(--border-mid)}
.final-report-head h2{margin:0;color:var(--clr-green);font:700 13px var(--font-mono);letter-spacing:1px}
.final-report-close{margin-left:auto;height:26px;min-width:30px;border:1px solid var(--border-mid);border-radius:4px;background:var(--bg-input);color:var(--clr-white);cursor:pointer}
.final-report-body{padding:14px;display:grid;gap:12px;overflow:auto}
.final-report-objective{padding:10px;border-left:3px solid var(--clr-cyan);background:var(--bg-input);font:11px/1.55 var(--font-sans)}
.final-report-metrics{display:grid;grid-template-columns:repeat(6,minmax(90px,1fr));gap:7px}
.final-report-metric{padding:9px;border:1px solid var(--border-subtle);border-radius:5px;background:var(--bg-card)}
.final-report-metric b{display:block;color:var(--clr-cyan);font:700 17px var(--font-mono)}
.final-report-metric span{color:var(--clr-dim);font:9px var(--font-mono)}
.final-report-section{padding:10px;border:1px solid var(--border-subtle);border-radius:5px;background:var(--bg-card)}
.final-report-section h3{margin:0 0 7px;color:var(--clr-mid);font:700 10px var(--font-mono);text-transform:uppercase}
.final-report-section p{margin:4px 0;font:11px/1.55 var(--font-sans)}
.final-report-list{margin:0;padding-left:18px;color:var(--clr-white);font:11px/1.6 var(--font-sans)}
.final-report-pending{padding:18px;border:1px dashed var(--border-mid);color:var(--clr-mid);font:11px/1.6 var(--font-sans)}
.decision-input-dock{
  margin-top:6px;border-top:1px solid var(--border-subtle);padding-top:6px;
  display:grid;grid-template-columns:minmax(0,1fr) 52px;gap:5px;
}
.decision-input{
  height:32px;resize:none;border:1px solid var(--border-subtle);border-radius:4px;
  background:var(--bg-input);color:var(--clr-mid);padding:6px 7px;font:10px var(--font-sans);
}
.decision-input:disabled{opacity:0.72}
.decision-send{
  height:32px;border:1px solid var(--border-subtle);border-radius:4px;
  background:rgba(255,255,255,0.02);color:var(--clr-dim);font:9px var(--font-mono);font-weight:700;
}
#detailOverlay{
  display:none;position:fixed;inset:0;z-index:50;background:rgba(3,7,12,0.38);
}
#detailOverlay.open{display:block}
#detailDrawer{
  position:fixed;right:0;top:0;height:100vh;width:min(520px,92vw);
  background:var(--bg-panel);border-left:1px solid var(--border-mid);
  box-shadow:-14px 0 32px rgba(0,0,0,0.35);
  display:flex;flex-direction:column;
}
.drawer-head{flex-shrink:0;padding:10px;border-bottom:1px solid var(--border-subtle);display:flex;gap:8px;align-items:flex-start}
.drawer-title{font:13px var(--font-mono);font-weight:700;color:var(--clr-cyan);line-height:1.3;word-break:break-word}
.drawer-sub{font:9px var(--font-mono);color:var(--clr-dim);margin-top:2px;word-break:break-all}
.drawer-close{margin-left:auto;border:1px solid var(--border-mid);border-radius:4px;background:var(--bg-input);color:var(--clr-mid);height:24px;min-width:28px;cursor:pointer}
.drawer-close:hover{color:var(--clr-red);border-color:var(--clr-red)}
.drawer-body{flex:1;overflow:auto;padding:10px}
.drawer-section{border:1px solid var(--border-subtle);border-radius:5px;background:rgba(255,255,255,0.02);padding:8px;margin-bottom:8px}
.drawer-section h3{font:10px var(--font-mono);color:var(--clr-mid);margin-bottom:6px;text-transform:uppercase;letter-spacing:0.7px}
.kv-grid{display:grid;grid-template-columns:96px minmax(0,1fr);gap:4px 8px;font:10px var(--font-mono)}
.kv-grid .k{color:var(--clr-dim)}
.kv-grid .v{color:var(--clr-white);word-break:break-word;white-space:pre-wrap}
.raw-details summary{font:10px var(--font-mono);color:var(--clr-amber);cursor:pointer}
.raw-json{margin-top:8px;white-space:pre-wrap;word-break:break-word;font:9px/1.45 var(--font-mono);color:var(--clr-mid);max-height:420px;overflow:auto}
.raw-json.collapsed{display:none}

/* ═══ LEFT: World State ═══ */
.ws-section{margin-bottom:8px}
.ws-section:last-child{margin-bottom:0}
.ws-section-title{
  font-size:9px;font-weight:700;text-transform:uppercase;
  letter-spacing:1px;padding:2px 6px;margin-bottom:4px;border-radius:2px;
}
.ws-section-title.platforms{color:var(--clr-cyan);background:var(--clr-cyan-muted)}
.ws-section-title.targets{color:var(--clr-red);background:var(--clr-red-muted)}
.ws-section-title.events{color:var(--clr-purple);background:var(--clr-purple-muted)}

/* Platform card - compact */
.pl-card{
  background:var(--bg-card);border:1px solid var(--border-subtle);
  border-left:3px solid var(--clr-cyan);
  border-radius:var(--radius-sm);padding:4px 6px;margin-bottom:3px;
}
.pl-card:hover{background:var(--bg-card-hover)}
.pl-card .pl-name{font:11px var(--font-mono);font-weight:700;margin-bottom:1px}
.pl-card .pl-stats{font-size:9px;color:var(--clr-mid);line-height:1.4}
.pl-card .pl-stats b{color:var(--clr-white);font-weight:600}
.pl-card .pl-fuel{
  margin-top:2px;height:2px;background:rgba(255,255,255,0.05);border-radius:1px;overflow:hidden;
}
.pl-card .pl-fuel-inner{
  height:100%;border-radius:1px;
  background:linear-gradient(90deg,var(--clr-green),var(--clr-amber),var(--clr-red));
}
.pl-tag{
  font:8px var(--font-mono);color:var(--clr-dim);background:rgba(255,255,255,0.03);
  padding:1px 3px;border-radius:2px;margin-left:3px;
}
.pl-tag.pl-tag-eq{color:var(--clr-cyan);background:var(--clr-cyan-muted);font-weight:600}

/* Formation */
.fm-group{margin-bottom:4px}
.fm-group-header{
  font-size:10px;color:var(--clr-green);padding:2px 0 3px 4px;
  font-weight:600;
}

/* Target card - compact */
.tg-card{
  background:var(--bg-card);border:1px solid var(--border-subtle);
  border-radius:var(--radius-sm);padding:4px 6px;margin-bottom:3px;
  border-left:3px solid var(--clr-cyan);
}
.tg-card.hi-conf{border-left-color:var(--clr-red)}
.tg-card.md-conf{border-left-color:var(--clr-amber)}
.tg-card.lo-conf{border-left-color:var(--clr-cyan)}
.tg-card:hover{background:var(--bg-card-hover)}
.tg-card .tg-name{font:11px var(--font-mono);font-weight:700;margin-bottom:1px}
.tg-card .tg-relation{
  display:grid;grid-template-columns:minmax(0,1fr) 16px minmax(0,1fr);
  align-items:center;gap:4px;margin-bottom:2px;
}
.tg-card .tg-party{min-width:0}
.tg-card .tg-party-label{display:block;font-size:7px;color:var(--clr-dim);text-transform:uppercase}
.tg-card .tg-party-name{display:block;font-size:11px;font-weight:700;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.tg-card .tg-party-name.source{color:var(--clr-cyan)}
.tg-card .tg-party-name.target{color:var(--clr-red)}
.tg-card .tg-arrow{color:var(--clr-amber);font-size:12px;text-align:center}
.tg-card .tg-id-row{display:flex;flex-wrap:wrap;gap:3px;margin:2px 0}
.tg-card .tg-chip{
  display:inline-flex;align-items:center;gap:2px;
  max-width:100%;padding:1px 4px;border-radius:3px;
  background:rgba(255,255,255,0.03);border:1px solid var(--border-subtle);
  color:var(--clr-mid);font:8px var(--font-mono);
}
.tg-card .tg-chip b{color:var(--clr-white);font-weight:600}
.tg-card .tg-meta{font:9px var(--font-sans);color:var(--clr-mid);line-height:1.4}
.tg-card .tg-conf{
  margin-top:2px;height:3px;background:rgba(255,255,255,0.05);border-radius:2px;overflow:hidden;
}
.tg-card .tg-conf-inner{height:100%;border-radius:2px}
.tg-card .tg-conf-inner.hi{background:var(--clr-red)}
.tg-card .tg-conf-inner.md{background:var(--clr-amber)}
.tg-card .tg-conf-inner.lo{background:var(--clr-cyan);opacity:0.6}

/* Events */
.event-card{
  border:1px solid var(--border-subtle);border-left:3px solid var(--clr-purple);
  border-radius:var(--radius-sm);background:var(--bg-card);
  padding:6px 7px;margin-bottom:5px;cursor:pointer;
}
.event-card:hover{background:var(--bg-card-hover);border-color:var(--border-active)}
.event-card.observe{border-left-color:var(--clr-red);background:var(--clr-red-muted)}
.event-card.orient{border-left-color:var(--clr-amber);background:var(--clr-amber-muted)}
.event-card.decide{border-left-color:var(--clr-purple);background:var(--clr-purple-muted)}
.event-card.act{border-left-color:var(--clr-green);background:var(--clr-green-muted)}
.event-card.remove{border-left-color:var(--clr-amber);background:var(--clr-amber-muted)}
.event-card.error{border-left-color:var(--clr-red);background:var(--clr-red-muted)}
.event-card.info{border-left-color:var(--clr-cyan)}
.event-card.warning{border-left-color:var(--clr-amber);background:var(--clr-amber-muted)}
.event-card.critical{border-left-color:var(--clr-red);background:var(--clr-red-muted)}
.event-card.aggregated{border-style:solid;background:rgba(0,188,212,0.05)}
.event-head{display:flex;align-items:center;gap:5px;min-width:0}
.event-severity{flex-shrink:0;width:15px;height:15px;border-radius:50%;display:inline-flex;align-items:center;justify-content:center;border:1px solid var(--border-subtle);font:9px var(--font-mono);font-weight:700;color:var(--clr-mid)}
.event-card.info .event-severity{color:var(--clr-cyan);border-color:rgba(0,188,212,0.35);background:var(--clr-cyan-muted)}
.event-card.warning .event-severity{color:var(--clr-amber);border-color:rgba(255,152,0,0.35);background:var(--clr-amber-muted)}
.event-card.critical .event-severity{color:var(--clr-red);border-color:rgba(239,83,80,0.35);background:var(--clr-red-muted)}
.event-title{font:10px var(--font-mono);font-weight:700;color:var(--clr-white);white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.event-badge{margin-left:auto;flex-shrink:0;border:1px solid var(--border-subtle);border-radius:999px;padding:1px 5px;font:8px var(--font-mono);color:var(--clr-mid);background:rgba(255,255,255,0.04)}
.event-time{flex-shrink:0;font:8px var(--font-mono);color:var(--clr-dim)}
.event-summary{font:9px var(--font-sans);color:var(--clr-white);line-height:1.35;margin-top:4px}
.event-route{font:8px var(--font-mono);color:var(--clr-mid);white-space:nowrap;overflow:hidden;text-overflow:ellipsis;margin-top:2px}
.event-route b{color:var(--clr-cyan);font-weight:700}
.event-meta{display:flex;gap:3px;flex-wrap:wrap;margin-top:3px}
.event-chip{
  max-width:100%;overflow:hidden;text-overflow:ellipsis;white-space:nowrap;
  border:1px solid var(--border-subtle);border-radius:3px;background:rgba(255,255,255,0.03);
  color:var(--clr-mid);font:8px var(--font-mono);padding:1px 4px;
}
.event-actions{display:flex;gap:4px;margin-top:5px}
.event-action{height:17px;border:1px solid var(--border-subtle);border-radius:3px;padding:0 5px;background:rgba(255,255,255,0.03);color:var(--clr-mid);font:8px var(--font-mono)}
.event-quality{color:var(--clr-amber)}
.world-event-strip{display:flex;gap:4px;flex-wrap:wrap;margin:0 0 6px}
.world-event-filter{border:1px solid var(--border-subtle);border-radius:999px;background:rgba(255,255,255,0.02);color:var(--clr-mid);font:8px var(--font-mono);padding:2px 6px}
.world-event-filter.key{color:var(--clr-red);background:var(--clr-red-muted);border-color:rgba(239,83,80,0.22)}

/* ═══ RIGHT: Decision Panel ═══ */
.disc-block{margin-bottom:6px}

/* Slow decision card - compact badge */
.slow-card{
  background:var(--bg-card);border:1px solid var(--border-subtle);
  border-left:3px solid var(--clr-purple);border-radius:var(--radius-sm);
  padding:4px 8px;margin-bottom:4px;
}
.slow-card.thinking{border-left-color:var(--clr-purple);background:var(--clr-purple-muted)}
.slow-card.completed{border-left-color:var(--clr-green)}
.slow-card.timeout{border-left-color:var(--clr-amber)}
.slow-card.error{border-left-color:var(--clr-red)}
.slow-title{
  font:10px var(--font-mono);color:var(--clr-purple);font-weight:700;margin-bottom:2px;
}
.slow-card.timeout .slow-title{color:var(--clr-amber)}
.slow-card.error .slow-title{color:var(--clr-red)}
.slow-card.completed .slow-title{color:var(--clr-green)}
.slow-meta{font:9px var(--font-mono);color:var(--clr-mid);line-height:1.4}
.slow-fast-lane{
  margin-top:3px;padding:2px 6px;border-radius:var(--radius-sm);
  background:var(--clr-green-muted);border:1px solid rgba(76,175,80,0.12);
  font:9px var(--font-mono);color:var(--clr-green);
}

/* LLM trace - collapsible */
.llm-trace-card{
  background:var(--bg-card);border:1px solid var(--border-subtle);
  border-left:3px solid var(--clr-cyan);border-radius:var(--radius-sm);
  padding:4px 8px;margin-bottom:4px;
}
.llm-trace-title{font:10px var(--font-mono);color:var(--clr-cyan);font-weight:700;margin-bottom:3px}
.llm-line{
  font:8px var(--font-mono);color:var(--clr-mid);padding:2px 0;
  border-top:1px solid var(--border-subtle);line-height:1.3;
}
.llm-line:first-of-type{border-top:0}
.llm-line b{color:var(--clr-white);font-weight:600}
.llm-line .stage{color:var(--clr-amber)}

/* Agent discussion cards - compact */
.agent-disc{
  background:var(--bg-card);border:1px solid var(--border-subtle);
  border-left:3px solid var(--clr-cyan);border-radius:var(--radius-sm);
  padding:4px 6px;margin-bottom:2px;
}
.agent-disc:hover{background:var(--bg-card-hover)}
.agent-disc[data-kind="tactic"]{border-left-color:var(--clr-amber)}
.agent-disc[data-kind="coordinator"]{border-left-color:var(--clr-purple)}
.agent-disc[data-kind="reviewer"]{border-left-color:var(--clr-green)}
.agent-disc[data-kind="dispatcher"]{border-left-color:var(--clr-purple)}
.agent-disc[data-kind="state"]{border-left-color:var(--clr-cyan)}

.ad-header{display:flex;align-items:center;gap:6px;margin-bottom:2px}
.ad-icon{
  width:22px;height:22px;border-radius:50%;
  display:flex;align-items:center;justify-content:center;
  font-size:11px;font-weight:700;flex-shrink:0;line-height:1;
}
.ad-icon.ki-state{background:var(--clr-cyan-muted);color:var(--clr-cyan)}
.ad-icon.ki-tactic{background:var(--clr-amber-muted);color:var(--clr-amber)}
.ad-icon.ki-coordinator{background:var(--clr-purple-muted);color:var(--clr-purple)}
.ad-icon.ki-dispatcher{background:var(--clr-purple-muted);color:var(--clr-purple)}
.ad-icon.ki-reviewer{background:var(--clr-green-muted);color:var(--clr-green)}
.ad-icon.ki-custom{background:var(--clr-red-muted);color:var(--clr-red)}
.ad-meta{flex:1;min-width:0}
.ad-name{font:11px var(--font-mono);font-weight:700}
.ad-role{font:8px var(--font-mono);color:var(--clr-dim)}

.ad-rationale{
  background:rgba(0,0,0,0.25);border-radius:var(--radius-sm);
  padding:4px 8px;margin:2px 0;font:11px/1.5 var(--font-sans);
  color:var(--clr-mid);border-left:2px solid var(--clr-amber);
  max-height:60px;overflow:hidden;
}
.ad-rationale:hover{max-height:none}
.ad-ref{font:8px var(--font-mono);color:var(--clr-dim);margin-bottom:2px}
.ad-ref b{color:var(--clr-cyan)}
.ad-cmd{
  display:inline-flex;align-items:center;gap:3px;
  font:8px var(--font-mono);padding:1px 5px;margin:1px 2px;
  border-radius:3px;background:var(--clr-cyan-muted);
  border:1px solid rgba(0,188,212,0.12);color:var(--clr-cyan);
}
.ad-cmd .cmd-act{font-weight:700}
.ad-cmd .cmd-tgt{font-size:7px;color:var(--clr-dim)}
.ad-art{
  display:inline-block;font:8px var(--font-mono);padding:1px 5px;margin:1px;
  border-radius:999px;background:var(--clr-purple-muted);
  color:var(--clr-purple);border:1px solid rgba(179,136,255,0.2);
}
.ad-direct{font:9px var(--font-mono);color:var(--clr-dim);padding:1px 0}
.ad-direct b{color:var(--clr-amber)}
.ad-conf{
  display:inline-block;font-size:8px;font-weight:700;padding:1px 4px;
  border-radius:3px;margin-right:3px;
}
.ad-conf.high{background:var(--clr-green-muted);color:var(--clr-green)}
.ad-conf.med{background:var(--clr-amber-muted);color:var(--clr-amber)}
.ad-conf.low{background:var(--clr-red-muted);color:var(--clr-red)}

/* Flow arrows */
.flow-arrow{text-align:center;font-size:8px;color:var(--clr-dim);margin:2px 0;padding:1px 0}

/* Review block - compact */
.review-block{
  background:var(--bg-card);border:1px solid var(--border-subtle);
  border-left:3px solid var(--clr-green);border-radius:var(--radius-sm);
  padding:4px 8px;margin-bottom:4px;
}
.review-block .rv-header{font:10px var(--font-mono);font-weight:700;color:var(--clr-green);margin-bottom:2px}
.rv-item{font:9px var(--font-mono);padding:1px 4px;margin:1px 0;display:flex;align-items:center;gap:4px}
.rv-item.ok{color:var(--clr-green)}
.rv-item.ng{color:var(--clr-red)}
.rv-note{
  font:9px/1.4 var(--font-sans);padding:2px 6px;color:var(--clr-mid);
  border-left:2px solid var(--clr-green);margin-top:2px;
}

/* Dispatch block - compact */
.dispatch-block{
  background:var(--bg-card);border:1px solid var(--border-subtle);
  border-left:3px solid var(--clr-purple);border-radius:var(--radius-sm);
  padding:4px 8px;margin-bottom:4px;
}
.dispatch-block .dp-header{font:10px var(--font-mono);font-weight:700;color:var(--clr-purple);margin-bottom:2px}
.dp-item{font:9px var(--font-mono);padding:1px 0;color:var(--clr-mid)}
.dp-item .ok{color:var(--clr-green)}
.dp-item .ng{color:var(--clr-red)}

/* ═══ Architecture Tab Styles (kept for buildArchitecture() output) ═══ */
.arch-section{margin-bottom:8px}
.arch-section:last-child{margin-bottom:0}
.arch-strategy-card{
  background:var(--bg-card);border:1px solid var(--border-subtle);
  border-left:3px solid var(--clr-purple);border-radius:var(--radius-sm);
  padding:4px 8px;margin-bottom:4px;
}
.arch-strategy-card .arch-strat-name{font:12px var(--font-mono);font-weight:700;color:var(--clr-purple)}
.arch-strategy-card .arch-strat-type{
  display:inline-block;font:8px var(--font-mono);font-weight:600;padding:1px 6px;
  border-radius:999px;margin-left:6px;
  background:var(--clr-purple-muted);color:var(--clr-purple);
  border:1px solid rgba(179,136,255,0.2);vertical-align:middle;
}
.arch-ticks-grid{display:grid;grid-template-columns:1fr 1fr;gap:4px;margin-bottom:4px}
.arch-tick-card{
  background:var(--bg-card);border:1px solid var(--border-subtle);
  border-radius:var(--radius-sm);padding:4px 6px;
}
.arch-tick-card .arch-tick-label{font:8px var(--font-mono);text-transform:uppercase;letter-spacing:0.5px;margin-bottom:2px}
.arch-tick-card .arch-tick-label.bb{color:var(--clr-cyan)}
.arch-tick-card .arch-tick-label.mb{color:var(--clr-amber)}
.arch-tick-card .arch-tick-val{font:14px var(--font-mono);font-weight:700}
.arch-tick-card .arch-tick-val.bb-val{color:var(--clr-cyan)}
.arch-tick-card .arch-tick-val.mb-val{color:var(--clr-amber)}
.arch-pipeline{margin-bottom:4px}
.arch-pipeline-title{font:9px var(--font-mono);font-weight:700;color:var(--clr-mid);margin-bottom:4px}
.pipeline-row{display:flex;gap:3px;flex-wrap:wrap}
.pipeline-agent{
  padding:3px 6px;border-radius:var(--radius-sm);
  border:1px solid var(--border-subtle);background:var(--bg-card);
  font:9px var(--font-mono);font-weight:600;
}
.pipeline-agent.active{background:var(--clr-green-muted);border-color:rgba(76,175,80,0.2);color:var(--clr-green)}
.pipeline-agent.idle{color:var(--clr-dim)}
.pipeline-agent .pl-dot{display:inline-block;width:4px;height:4px;border-radius:50%;margin-right:3px}
.pipeline-agent.active .pl-dot{background:var(--clr-green)}
.pipeline-agent.idle .pl-dot{background:var(--clr-dim)}
.lane-group{display:grid;grid-template-columns:1fr 1fr;gap:4px;margin-bottom:4px}
.lane-card{
  background:var(--bg-card);border:1px solid var(--border-subtle);
  border-radius:var(--radius-sm);padding:4px 6px;
}
.lane-card .lane-title{font:9px var(--font-mono);font-weight:700;margin-bottom:2px}
.lane-card .lane-title.fast{color:var(--clr-green)}
.lane-card .lane-title.slow{color:var(--clr-purple)}
.lane-card .lane-status{
  font:8px var(--font-mono);padding:1px 5px;border-radius:999px;display:inline-block;
}
.lane-card .lane-status.fast-active{background:var(--clr-green-muted);color:var(--clr-green);border:1px solid rgba(76,175,80,0.2)}
.lane-card .lane-status.slow-active{background:var(--clr-purple-muted);color:var(--clr-purple);border:1px solid rgba(179,136,255,0.2)}
.lane-card .lane-status.idle{background:rgba(255,255,255,0.03);color:var(--clr-dim)}

/* ═══ BOTTOM: Tick Timeline ═══ */
#zone-ticks{max-height:64px}
#tickStrip{display:flex;gap:2px;overflow-x:auto;padding:2px 0;align-items:center;flex-wrap:nowrap}
#tickPagination{display:flex;align-items:center;gap:4px;margin-left:6px;flex-shrink:0}
#tickPagination button{
  height:18px;border:1px solid var(--border-subtle);border-radius:3px;
  background:var(--bg-input);color:var(--clr-mid);font:8px var(--font-mono);
  cursor:pointer;padding:0 5px;
}
#tickPagination button:hover{color:var(--clr-cyan);border-color:var(--border-active)}
#tickPagination button:disabled{opacity:0.25;cursor:default}
#tickPagination span{font-size:8px;color:var(--clr-dim);white-space:nowrap}
.tick-chip{
  flex-shrink:0;width:24px;height:18px;text-align:center;line-height:18px;
  border:1px solid transparent;border-radius:3px;
  cursor:pointer;font:9px var(--font-mono);font-weight:700;color:var(--clr-dim);
  background:var(--bg-card);transition:background .15s,transform .15s;
}
.tick-chip:hover{transform:translateY(-1px);border-color:var(--border-active)}
.tick-chip.current{color:var(--clr-white);border-color:var(--clr-cyan);background:var(--clr-cyan-muted)}
.tick-chip.has-cmd{color:var(--clr-green);background:#0d2612;border-color:#1a4a1a}
.tick-chip.has-prop{color:var(--clr-amber);background:#261a0d;border-color:#2a1c0a}

/* ═══ CONFIG PANEL ═══ */
#config-panel{
  display:none;flex-shrink:0;
  border-bottom:1px solid var(--border-mid);
  background:var(--bg-panel);padding:10px 14px;
  overflow:hidden;max-height:0;transition:max-height 0.25s ease;
}
#config-panel.open{display:block;max-height:800px}
#config-panel .cfg-title{
  font-size:11px;font-weight:700;color:var(--clr-cyan);
  margin-bottom:8px;letter-spacing:1px;
}
.cfg-row{display:flex;align-items:center;gap:8px;margin-bottom:5px;flex-wrap:wrap}
.cfg-row label{font-size:10px;color:var(--clr-mid);min-width:80px;text-align:right}
.cfg-row input,.cfg-row select{
  height:24px;border:1px solid var(--border-mid);
  border-radius:var(--radius);background:var(--bg-input);
  color:var(--clr-white);font:10px var(--font-mono);padding:0 6px;min-width:200px;
}
.cfg-row input[type="password"]{letter-spacing:2px}
.cfg-row input[type="number"]{width:80px;min-width:80px}
.cfg-row input:focus,.cfg-row select:focus{
  outline:none;border-color:var(--clr-cyan);
}
.cfg-row .toggle-group{display:flex;gap:0}
.cfg-row .toggle-group button{
  height:24px;border:1px solid var(--border-mid);
  background:var(--bg-input);color:var(--clr-dim);
  font:10px var(--font-mono);cursor:pointer;padding:0 10px;
}
.cfg-row .toggle-group button:first-child{border-radius:var(--radius)0 0 var(--radius)}
.cfg-row .toggle-group button:last-child{border-radius:0 var(--radius)var(--radius)0}
.cfg-row .toggle-group button.active{
  background:var(--clr-cyan-muted);border-color:var(--clr-cyan);color:var(--clr-cyan);
}
.cfg-actions{margin-top:8px;display:flex;gap:6px}
.cfg-actions button{
  height:24px;border:1px solid var(--clr-cyan);border-radius:var(--radius);
  background:var(--clr-cyan-muted);color:var(--clr-cyan);
  font:10px var(--font-mono);font-weight:700;cursor:pointer;padding:0 12px;
  text-transform:uppercase;letter-spacing:1px;
}
.cfg-actions button:hover{border-color:var(--clr-cyan)}
.cfg-actions button.reset-btn{border-color:var(--border-mid);background:var(--bg-input);color:var(--clr-mid)}

/* ── Animations ── */
.thinking{animation:pulse 1.5s ease-in-out infinite}
@keyframes pulse{
  0%,100%{border-left-color:var(--clr-purple)}
  50%{border-left-color:var(--clr-amber)}
}
@media(max-width:900px){
  #cmd-main{grid-template-columns:1fr;grid-template-rows:auto minmax(0,1fr) auto}
  #zone-situation{grid-column:1;grid-row:1;max-height:260px}
  #zone-graph{grid-column:1;grid-row:2;min-height:360px}
  #zone-decision{grid-column:1;grid-row:3;max-height:360px}
  #zone-ticks{grid-column:1;grid-row:4}
  .main-workarea{grid-template-rows:minmax(180px,auto) minmax(240px,auto)}
  .graph-status-grid{grid-template-columns:1fr}
  .graph-row{grid-template-columns:1fr;gap:4px}
  .graph-edge{height:18px;width:2px;border-top:0;border-left:2px solid var(--clr-cyan);margin-left:14px}
  .graph-edge:after{right:auto;left:-5px;top:14px;border-left:4px solid transparent;border-right:4px solid transparent;border-top:6px solid var(--clr-cyan);border-bottom:0}
}
@media(min-width:901px) and (max-width:1380px){
  #cmd-main{grid-template-columns:minmax(210px,250px) minmax(340px,1fr) minmax(360px,0.8fr)}
  .mini-input{width:76px}
}
</style>
</head>
<body>
<div id="app">

  <!-- ═══ HEADER ═══ -->
  <div id="cmd-header">
    <h1>[ 作战指挥室 ]</h1>
    <select id="selWorkspace" style="min-width:180px" title="选择 runtime-agent 的 Agent workspace；引擎想定将单独检测"><option value="">— 选择 Agent workspace —</option></select>
    <select id="selFaction" style="min-width:110px"><option value="">— 选择阵营 —</option></select>
    <button id="btnBindFaction" title="读取所选 Agent workspace 的角色文件并绑定到当前引擎阵营">绑定阵营并加载</button>
    <select id="selSession" hidden><option value="">自动选择</option></select>
    <select id="selTick" hidden><option value="">最新 Tick</option></select>
    <button id="btnRefresh" hidden>刷新列表/状态</button>
    <button id="btnAutoPlay" hidden>&#9654; 自动</button>
    <button id="btnFollow" hidden>&#10539; 跟随</button>
    <button id="btnToggleMode" hidden>切换模式</button>
    <button id="btnConfig" class="config-btn" title="LLM 配置">&#9881;</button>
    <button id="btnOperatorToken" class="config-btn" title="输入本机 runtime-agent 的 API 管理凭据">凭据</button>
    <span style="flex:1"></span>
    <span id="bdgLlm" class="llm-badge">LLM: —</span>
    <span id="bdgFaction" class="header-badge idle">阵营: 未绑定</span>
    <span id="bdgCp" class="header-badge idle" style="background:var(--clr-cyan-muted);color:var(--clr-cyan)">CP: —</span>
    <span id="bdgSim" style="display:none;font-size:9px;color:var(--clr-dim)"></span>
    <button id="btnReset" title="释放旧运行绑定并重新读取 workspace 与当前引擎">&#8635; 重置</button>
    <button id="btnStart" class="start-btn">&#9654; 接入想定</button>
    <button id="btnStartDecision" class="start-decision-btn">&#9654; 开始决策</button>
    <button id="btnFinalReport" class="pending" title="查看最终目标执行结果与当前收束状态">最终结果汇总</button>
    <span id="bdgStatus" class="header-badge idle"><span class="status-dot idle"></span>就绪</span>
    <span id="bdgTick" class="header-badge idle" style="background:var(--clr-cyan-muted);color:var(--clr-cyan)">Tick: —</span>
    <span style="font-size:9px;color:var(--clr-dim)">simTime: <b id="simTime">—</b>s</span>
  </div>

  <div id="final-goal-bar">
    <label for="txtFinalGoal">本方最终目标</label>
    <textarea id="txtFinalGoal" placeholder="接入本方阵营后，填写整个任务的最终态势目标；Agent 将依据本方有限观测持续拆解 TaskGoal。"></textarea>
    <button id="btnSaveFinalGoal">保存目标</button>
  </div>

  <!-- ═══ ARCHITECTURE BAR (compacted) ═══ -->
  <div id="arch-bar">
    <span>Strategy: <b id="archStrategy">—</b></span>
    <span style="color:var(--clr-dim)">|</span>
    <span>Fast Lane: <b style="color:var(--clr-green)" id="archBbVersion">IDLE</b></span>
    <span style="color:var(--clr-dim)">|</span>
    <span>Agents: <b id="archAgents">0/0</b></span>
    <span style="display:none" id="archBbEntries">0</span>
    <span style="display:none" id="archMsgCount">0</span>
  </div>

  <!-- ═══ CONFIG PANEL (unchanged fields) ═══ -->
  <div id="config-panel">
    <div class="cfg-title">&#9889; LLM 配置</div>
    <div class="cfg-row">
      <label>Provider</label>
      <span class="toggle-group" id="cfgProvider">
        <button data-val="mock" class="active">mock</button>
        <button data-val="openai-compatible">openai</button>
      </span>
    </div>
    <div class="cfg-row">
      <label>Planner 模型</label>
      <input id="cfgPlanner" type="text" value="mock-planner" />
    </div>
    <div class="cfg-row">
      <label>Reviewer 模型</label>
      <input id="cfgReviewer" type="text" value="mock-reviewer" />
    </div>
    <div class="cfg-row">
      <label>API Base URL</label>
      <input id="cfgBaseUrl" type="text" value="https://api.openai.com/v1" />
    </div>
    <div class="cfg-row">
      <label>API Key</label>
      <input id="cfgApiKey" type="password" value="" placeholder="输入 API Key..." />
      <button id="btnShowKey" style="height:24px;border:1px solid var(--border-mid);background:var(--bg-input);color:var(--clr-mid);cursor:pointer;border-radius:var(--radius);">&#128065;</button>
    </div>
    <div class="cfg-row">
      <label>Temperature</label>
      <input id="cfgTemperature" type="number" value="0.2" min="0" max="2" step="0.1" />
    </div>
    <div class="cfg-actions">
      <button id="btnToggleSaveConfig">切换并保存</button>
      <button id="btnSaveConfig">保存配置</button>
      <button id="btnResetConfig" class="reset-btn">重置默认</button>
      <button id="btnPingLLM" style="height:24px;border:1px solid var(--clr-green);background:var(--clr-green-muted);color:var(--clr-green);cursor:pointer;font:10px var(--font-mono);padding:0 10px;border-radius:var(--radius);">Test LLM</button>
      <span id="pingResult" style="font-size:9px;color:var(--clr-dim);"></span>
    </div>
    <div style="margin-top:10px;padding-top:8px;border-top:1px solid var(--border-mid)">
      <div class="cfg-title">&#9889; 控制平面 (LaViC)</div>
      <div class="cfg-row">
        <label>连接模式</label>
        <span id="cpMode" style="font-size:10px;color:var(--clr-cyan);font-weight:700;">—</span>
        <span id="cpUrl" style="font-size:9px;color:var(--clr-dim);">—</span>
      </div>
      <div class="cfg-row">
        <label>LaViC URL</label>
        <input id="cfgLaViCUrl" type="text" value="http://127.0.0.1:30001" placeholder="http://127.0.0.1:30001" />
        <select id="cfgMode" style="height:24px;border:1px solid var(--border-mid);background:var(--bg-input);color:var(--clr-white);font:10px var(--font-mono);padding:0 4px;border-radius:var(--radius);">
          <option value="v1">v1 (C++)</option>
        </select>
        <button id="btnDetectCP" style="height:24px;border:1px solid var(--clr-green);background:var(--clr-green-muted);color:var(--clr-green);cursor:pointer;font:10px var(--font-mono);padding:0 10px;border-radius:var(--radius);">自动检测</button>
        <button id="btnReconnectCP" style="height:24px;border:1px solid var(--clr-cyan);background:var(--clr-cyan-muted);color:var(--clr-cyan);cursor:pointer;font:10px var(--font-mono);padding:0 10px;border-radius:var(--radius);">切换连接</button>
      </div>
      <div class="cfg-row" id="rowV1HmUrl">
        <label>Hub-Mgr URL</label>
        <input id="cfgV1HmUrl" type="text" value="http://127.0.0.1:30005" placeholder="http://127.0.0.1:30005" style="flex:1;min-width:0" />
      </div>
      <div class="cfg-row" id="rowV1WsUrl">
        <label>WS URL</label>
        <input id="cfgV1WsUrl" type="text" placeholder="ws://IP:PORT (可选，实时位置数据流，不填则自动从Hub获取)" style="flex:1;min-width:0" />
      </div>
      <div class="cfg-row" style="align-items:flex-start">
        <label>诊断</label>
        <div style="flex:1;min-width:0">
          <div style="display:flex;gap:6px;align-items:center;margin-bottom:4px">
            <button id="btnDiagnoseCP" style="height:24px;border:1px solid var(--clr-purple);background:var(--clr-purple-muted);color:var(--clr-purple);cursor:pointer;font:10px var(--font-mono);padding:0 10px;border-radius:var(--radius);">&#128269; 诊断连接</button>
            <span id="diagStatus" style="font-size:9px;color:var(--clr-dim);">点击检测仿真状态</span>
          </div>
          <pre id="diagDetail" style="display:none;font-size:9px;color:var(--clr-mid);background:var(--bg-card);border:1px solid var(--border-mid);border-radius:var(--radius);padding:6px 8px;margin:0;max-height:200px;overflow-y:auto;white-space:pre-wrap;word-break:break-all"></pre>
        </div>
      </div>
      <div class="cfg-row" style="align-items:flex-start">
        <label>WS 探针</label>
        <div style="flex:1;min-width:0">
          <div style="display:flex;gap:4px;align-items:center;margin-bottom:4px;flex-wrap:wrap">
            <input id="cfgWsTestUrl" type="text" placeholder="ws://IP:PORT" style="flex:1;min-width:140px;height:24px;border:1px solid var(--border-mid);background:var(--bg-input);color:var(--clr-white);font:10px var(--font-mono);padding:0 6px;border-radius:var(--radius);" />
            <input id="wsProbeFilter" type="text" placeholder="datatype" value="0x10" style="width:48px;height:24px;border:1px solid var(--border-mid);background:var(--bg-input);color:var(--clr-white);font:10px var(--font-mono);padding:0 4px;border-radius:var(--radius);" />
            <button id="btnWsProbe" style="height:24px;border:1px solid var(--clr-green);background:var(--clr-green-muted);color:var(--clr-green);cursor:pointer;font:10px var(--font-mono);padding:0 8px;border-radius:var(--radius);white-space:nowrap;">抓包</button>
            <label style="font-size:9px;color:var(--clr-dim);margin-left:2px;display:flex;align-items:center;gap:2px;cursor:pointer;"><input type="checkbox" id="wsProbeLive" style="margin:0;" /> 持续</label>
          </div>
          <pre id="wsProbeResult" style="display:none;font-size:9px;color:var(--clr-mid);background:var(--bg-card);border:1px solid var(--border-mid);border-radius:var(--radius);padding:6px 8px;margin:0;max-height:300px;overflow-y:auto;white-space:pre-wrap;word-break:break-all"></pre>
        </div>
      </div>
    </div>
  </div>

  <!-- ═══ MAIN GRID ═══ -->
  <div id="cmd-main">

    <!-- LEFT: WorldStateTab + ExecutorCatalogTab -->
    <div id="zone-situation" class="cmd-panel">
      <div class="cmd-panel-header">
        <span class="status-dot" style="background:var(--clr-cyan)"></span>状态面板
      </div>
      <div class="side-tabs" role="tablist" aria-label="状态面板">
        <button class="side-tab active" data-left-tab="world" type="button">世界状态</button>
        <button class="side-tab" data-left-tab="executors" type="button">可用执行器</button>
      </div>
      <div class="cmd-panel-body left-stack">
        <section id="leftWorldTab" class="left-section left-tab-panel active">
          <div class="left-section-title"><span class="status-dot" style="background:var(--clr-green)"></span>世界状态</div>
          <div id="worldBody"><div class="empty-msg">等待世界状态...</div></div>
        </section>
        <section id="leftExecutorTab" class="left-section left-tab-panel">
          <div class="left-section-title"><span class="status-dot" style="background:var(--clr-cyan)"></span>可用执行器</div>
          <div class="left-tab-toolbar">
            <input id="executorSearch" class="mini-input" placeholder="搜索执行器" />
            <select id="executorFilter" class="mini-select">
              <option value="all">全部</option>
              <option value="available">空闲</option>
              <option value="busy">执行中</option>
              <option value="error">异常</option>
            </select>
          </div>
          <div id="executorBody"><div class="empty-msg">等待数据...</div></div>
        </section>
      </div>
    </div>

    <!-- CENTER: TaskGoalBoard + ExecutorExecutionPanel -->
    <div id="zone-graph" class="cmd-panel">
      <div class="cmd-panel-header">
        <span class="status-dot" style="background:var(--clr-purple)"></span>任务目标与目标识别
        <span id="graphSubtitle" style="margin-left:auto;font-size:8px;color:var(--clr-dim)">Todo / Discovered Targets</span>
      </div>
      <div class="cmd-panel-body main-workarea">
        <section class="work-section task-board-section">
          <div class="section-head">
            <span class="status-dot" style="background:var(--clr-amber)"></span>任务目标 Todo
            <span id="taskGoalSubtitle" class="section-sub">等待目标</span>
          </div>
          <div class="section-body" id="taskGoalBody"><div class="empty-msg">等待任务目标...</div></div>
        </section>
        <section class="work-section target-discovery-section">
          <div class="section-head">
            <span class="status-dot" style="background:var(--clr-red)"></span>当前阵营发现目标
            <span id="executionSubtitle" class="section-sub">Target ID | Location | Target Role | Distance | Last Update Tick</span>
          </div>
          <div class="section-body" id="executionBody"><div class="empty-msg">等待本方观测目标...</div></div>
        </section>
      </div>
    </div>

    <!-- RIGHT: ModelThinkingPanel -->
    <div id="zone-decision" class="cmd-panel">
      <div class="cmd-panel-header">
        <span class="status-dot" style="background:var(--clr-amber)"></span>模型思考过程
        <span style="margin-left:auto;font-size:8px;color:var(--clr-dim)">
          Phase: <b id="decPhase">—</b>
        </span>
      </div>
      <div class="cmd-panel-body">
        <div class="filter-row" id="decisionFilters">
          <button class="filter-chip active" data-filter="all">全部</button>
          <button class="filter-chip" data-filter="agent">模型/智能体</button>
          <button class="filter-chip" data-filter="system">系统</button>
          <button class="filter-chip" data-filter="feedback">执行反馈</button>
          <button class="filter-chip" data-filter="error">异常</button>
        </div>
        <div id="decisionBody">
          <div class="empty-msg">开局后选择一个 Tick 以查看决策过程</div>
        </div>
        <div id="decisionFinal"></div>
        <div id="decisionInputDock" class="decision-input-dock">
          <textarea class="decision-input" disabled placeholder="询问模型或输入人工干预指令..."></textarea>
          <button class="decision-send" disabled>发送</button>
        </div>
        <div id="blackboardBody" style="display:none"></div>
        <div id="architectureBody" style="display:none"></div>
      </div>
    </div>

    <!-- BOTTOM: Tick Timeline -->
    <div id="zone-ticks" class="cmd-panel">
      <div class="cmd-panel-header">
        <span class="status-dot" style="background:var(--clr-purple)"></span>Tick 时间线
        <span style="margin-left:auto;font-size:8px;color:var(--clr-dim)">&larr; &rarr; 滚动选择</span>
      </div>
      <div class="cmd-panel-body" style="overflow-y:hidden;overflow-x:auto;">
        <div style="display:flex;align-items:center;gap:0">
          <div id="tickStrip" style="display:flex;gap:2px"><div class="empty-msg">等待数据...</div></div>
          <div id="tickPagination"><button id="pgPrev" disabled>&lt;</button><span id="pgInfo">0/0</span><button id="pgNext" disabled>&gt;</button></div>
        </div>
      </div>
    </div>

  </div>
</div>

<dialog id="finalReportDialog" aria-label="最终目标执行汇总">
  <div class="final-report-head">
    <h2>最终目标执行汇总</h2>
    <span id="finalReportStatus" class="header-badge idle">尚未生成</span>
    <button id="finalReportClose" class="final-report-close" title="关闭">×</button>
  </div>
  <div id="finalReportBody" class="final-report-body"></div>
</dialog>

<div id="detailOverlay">
  <aside id="detailDrawer" role="dialog" aria-label="Entity detail drawer">
    <div class="drawer-head">
      <div style="min-width:0;flex:1">
        <div class="drawer-title" id="detailTitle">详情</div>
        <div class="drawer-sub" id="detailSubtitle">—</div>
      </div>
      <button class="drawer-close" id="detailClose" title="关闭">×</button>
    </div>
    <div class="drawer-body" id="detailBody"></div>
  </aside>
</div>
<script>
  var E = function(id) { return document.getElementById(id); };
  function esc(s) { return String(s).replace(/&/g,'&amp;').replace(/</g,'&lt;').replace(/>/g,'&gt;'); }
  function apiFetch(url, options) {
    var headers = new Headers(options && options.headers || {});
    var token = sessionStorage.getItem("runtimeAgentOperatorToken");
    if (token) headers.set("Authorization", "Bearer " + token);
    return fetch(url, Object.assign({}, options || {}, { headers: headers }));
  }
  function g(url) { return apiFetch(url).then(function(r) { if(!r.ok) throw new Error(String(r.status)); return r.json(); }); }

  var S = { sig: "", factionId: "", legacyBound: false, legacySessionAvailable: false, awaitingFreshBinding: false, resetting: false, workspacePath: "", detectedFactions: [], detectedConnection: null, decisionFlow: null, modelUsage: null, tickId: null, timer: null, worldTimer: null, autoTimer: null, ticks: [], tickDetail: null, session: null, llmEntries: [], slowDecisionOutput: null, executorState: null, blackboard: null, autoFollow: true, llmConfig: null, configOpen: false, cp: null, cpFormDirty: false, leftTab: "world", executorFilter: "all", executorSearch: "", decisionFilter: "all", selectedExecutorId: "", detailItems: {}, detailSeq: 0, worldPolling: false, lastWorldRenderKey: "", worldRenderSource: "none" };
  function factionApi(suffix) { return "/api/runtime/legacy-factions/" + encodeURIComponent(S.factionId) + suffix; }
  function activeApi(oldUrl, suffix) { return S.legacyBound && S.factionId ? factionApi(suffix) : oldUrl; }
  var WORLD_REFRESH_MS = 1000;

  var KI = { state: "◇", tactic: "◆", coordinator: "◈", dispatcher: "◎", reviewer: "◉", custom: "◊" };

  function toShortId(id) {
    id = String(id || "—");
    return id.length > 8 ? id.slice(-6) : id;
  }

  function stringifySafe(value) {
    try { return JSON.stringify(value, null, 2); }
    catch(e) { return String(value); }
  }

  function todoExecutionCommandText(raw) {
    var todo = raw && (raw.todo || raw.task || raw);
    var metadata = (todo && todo.metadata) || {};
    var execution = metadata.execution || {};
    var dispatch = execution.lastDispatch || {};
    var commands = Array.isArray(dispatch.executionCommands) ? dispatch.executionCommands : [];
    if (!commands.length) return "—";
    return commands.map(function(cmd, idx){
      cmd = cmd || {};
      var head = [
        "#" + (idx + 1),
        cmd.commandId ? ("commandId=" + cmd.commandId) : "",
        (cmd.method || "POST") + " " + (cmd.endpoint || "unknown-endpoint"),
        cmd.action ? ("action=" + cmd.action) : "",
        cmd.agentId ? ("agentId=" + cmd.agentId) : "",
        cmd.targetId ? ("targetId=" + cmd.targetId) : "",
        cmd.status ? ("status=" + cmd.status) : "",
      ].filter(Boolean).join(" · ");
      return cmd.requestBody ? (head + "\\n" + stringifySafe(cmd.requestBody)) : head;
    }).join("\\n\\n");
  }

  function normalizeStatus(status) {
    var s = String(status || "available").toLowerCase();
    if (s === "in_progress" || s === "assigned" || s === "running" || s === "busy") return "busy";
    if (s === "completed" || s === "accepted" || s === "applied" || s === "success" || s === "ok") return "success";
    if (s === "blocked" || s === "replan_required" || s === "manual_required" || s === "escalated") return "warning";
    if (s === "rejected" || s === "failed" || s === "cancelled" || s === "error" || s === "offline") return "error";
    if (s === "pending" || s === "waiting") return "pending";
    if (s === "approval" || s === "waiting_approval") return "approval";
    if (s === "warning" || s === "timeout") return "warning";
    if (s === "history") return "history";
    return s || "available";
  }

  function statusText(status) {
    var s = normalizeStatus(status);
    if (s === "available") return "available";
    if (s === "busy") return "busy";
    if (s === "success") return "success";
    if (s === "pending") return "pending";
    if (s === "warning") return "warning";
    if (s === "error") return "error";
    if (s === "approval") return "等待人工确认";
    if (s === "history") return "历史替代";
    return s;
  }

  function statusBadge(status) {
    var s = normalizeStatus(status);
    return '<span class="status-pill ' + esc(s) + '">' + esc(statusText(s)) + '</span>';
  }

  function taskGoalStatusBadge(goal) {
    var badge = goal.status === "done" ? "success"
      : goal.status === "running" ? "running"
      : goal.status === "warning" ? "warning"
      : goal.status === "error" ? "error"
      : goal.status === "history" ? "history"
      : goal.status === "approval" ? "approval"
      : "pending";
    return '<span class="status-pill ' + esc(badge) + '">' + esc(goal.statusLabel || taskStatusLabel(goal.status)) + '</span>';
  }

  function eventPayload(evt) {
    return evt && evt.payload && typeof evt.payload === "object" ? evt.payload : {};
  }

  function pushUniqueString(list, value) {
    if (Array.isArray(value)) {
      value.forEach(function(entry){ pushUniqueString(list, entry); });
      return;
    }
    var text = String(value || "").trim();
    if (!text || list.indexOf(text) >= 0) return;
    list.push(text);
  }

  function entityCandidateIds(raw) {
    raw = raw || {};
    var ids = [];
    [
      raw.targetId,
      raw.target_id,
      raw.id,
      raw.agentId,
      raw.agent_id,
      raw.entityId,
      raw.entity_id,
      raw.fireSourceId,
      raw.fire_source_id,
      raw.canonicalTargetId,
      raw.semanticId,
      raw.agentInstId,
      raw.runtime_agent_id,
      raw.entitySignature,
      raw.agentKeyword,
      raw.agentKey,
      raw.targetAliases
    ].forEach(function(value){ pushUniqueString(ids, value); });
    return ids;
  }

  function eventTargetIds(evt) {
    evt = evt || {};
    var p = eventPayload(evt);
    var target = (evt.target && typeof evt.target === "object" ? evt.target : (p.target && typeof p.target === "object" ? p.target : {}));
    var ids = [];
    [
      evt.targetId,
      evt.target_id,
      evt.entityId,
      evt.entity_id,
      evt.fireSourceId,
      evt.fire_source_id,
      evt.canonicalTargetId,
      evt.semanticId,
      p.targetId,
      p.target_id,
      p.entityId,
      p.entity_id,
      p.fireSourceId,
      p.fire_source_id,
      p.canonicalTargetId,
      p.semanticId,
      target.targetId,
      target.target_id,
      target.entityId,
      target.entity_id,
      target.fireSourceId,
      target.fire_source_id,
      target.canonicalTargetId,
      target.semanticId,
      target.id,
      evt.targetAliases,
      p.targetAliases,
      target.targetAliases
    ].forEach(function(value){ pushUniqueString(ids, value); });
    return ids;
  }

  function eventTargetId(evt) {
    var ids = eventTargetIds(evt);
    return ids.length ? ids[0] : "";
  }

  function eventSourceId(evt) {
    var p = eventPayload(evt);
    return String(evt.sourceAgentId || evt.detectedBy || evt.sensorId || evt.agentId || evt.agent_id || p.sourceAgentId || p.detectedBy || p.sensorId || p.agentId || p.agent_id || "");
  }

  function eventOodaStage(evt) {
    var p = eventPayload(evt);
    var o = p.ooda && typeof p.ooda === "object" ? p.ooda : {};
    return String(evt.oodaStage || p.oodaStage || p.ooda_phase || o.stage || "");
  }

  function eventOperation(evt) {
    var p = eventPayload(evt);
    var o = p.ooda && typeof p.ooda === "object" ? p.ooda : {};
    return String(evt.operation || p.operation || o.operation || p.eventTypeName || "");
  }

  function eventStageLabel(stage) {
    stage = String(stage || "").toLowerCase();
    if (stage === "observe") return "感知";
    if (stage === "orient") return "研判";
    if (stage === "decide") return "决策";
    if (stage === "act") return "执行";
    return stage || "事件";
  }

  function eventOperationLabel(op, type) {
    var text = String(op || type || "").toLowerCase();
    if (text === "add" || text.indexOf("detected") >= 0) return "新增";
    if (text === "update" || text.indexOf("updated") >= 0) return "更新";
    if (text === "remove" || text.indexOf("removed") >= 0) return "移除";
    if (text.indexOf("dispatch") >= 0) return "下发";
    if (text.indexOf("completed") >= 0 || text.indexOf("success") >= 0) return "完成";
    if (text.indexOf("error") >= 0 || text.indexOf("fail") >= 0) return "异常";
    return String(op || type || "事件");
  }

  function eventTypeLabel(evt) {
    var type = String(evt.type || "");
    var opLabel = eventOperationLabel(eventOperation(evt), type);
    if (type === "target_detected") return "目标进入感知域";
    if (type === "target_updated") return "目标回波更新";
    if (type === "target_removed") return "目标离开感知域";
    if (type === "decision_proposed") return "决策方案生成";
    if (type === "decision_reviewed") return "决策复核完成";
    if (type === "decision_dispatched") return "命令已下发";
    if (type === "slow_decision_started") return "慢决策启动";
    if (type === "slow_decision_completed") return "慢决策完成";
    if (type === "slow_decision_error") return "慢决策异常";
    if (type === "runtime_agent_stopped") return "运行会话停止";
    return opLabel + " · " + type;
  }

  function eventEntityLabel(id, snapshot) {
    if (!id) return "—";
    var rec = findTargetById(id, snapshot);
    if (rec) return String(rec.targetName || rec.label || rec.agentName || rec.displayName || rec.name || toShortId(id));
    return "#" + toShortId(id);
  }

  function eventLocationText(evt) {
    var p = eventPayload(evt);
    var loc = p.location || p.position || p.detectionLocation || evt.location || evt.position || evt.detectionLocation;
    if (!loc || typeof loc !== "object") return "";
    return locationText(loc);
  }

  function eventSummary(evt, snapshot) {
    var display = evt && evt.display && typeof evt.display === "object" ? evt.display : null;
    if (display) {
      var dSeverity = String(display.severity || "info");
      return {
        title: String(display.title || display.eventTypeLabel || "态势事件"),
        stageLabel: display.oodaPhaseLabel ? ("OODA-" + display.oodaPhaseLabel) : "态势事件",
        operationLabel: String(display.eventTypeLabel || display.rawEventType || "事件"),
        targetId: String(display.targetId || ""),
        targetLabel: String(display.targetLabel || (display.targetId ? ("#" + toShortId(display.targetId)) : "—")),
        sourceId: String(display.sourceId || ""),
        sourceLabel: String(display.sourceLabel || (display.sourceId ? ("#" + toShortId(display.sourceId)) : "—")),
        confidenceText: String(display.confidenceLabel || ""),
        locationText: String(display.locationLabel || ""),
        type: String(display.rawEventType || evt.type || "event"),
        className: dSeverity + (display.isAggregated ? " aggregated" : ""),
        severity: dSeverity,
        severityLabel: String(display.severityLabel || ""),
        summaryText: String(display.summary || ""),
        timeLabel: String(display.timeLabel || ""),
        metrics: display.metrics || [],
        quality: String(display.quality || ""),
        missingFields: display.missingFields || [],
        isAggregated: Boolean(display.isAggregated),
        aggregateCount: display.aggregateCount || 0,
        relatedEntityIds: display.relatedEntityIds || [],
      };
    }
    var p = eventPayload(evt);
    var stage = eventOodaStage(evt);
    var phase = String(stage || "").toLowerCase();
    var op = eventOperation(evt);
    var targetId = eventTargetId(evt);
    var sourceId = eventSourceId(evt);
    var confidence = evt.confidence != null ? evt.confidence : p.confidence;
    var type = String(evt.type || p.eventType || "event");
    var cls = phase || "";
    if (type.indexOf("removed") >= 0 || String(op).toLowerCase() === "remove") cls = "remove";
    if (type.indexOf("error") >= 0 || type.indexOf("fail") >= 0) cls = "error";
    return {
      title: eventTypeLabel(evt),
      stageLabel: stage ? ("OODA-" + eventStageLabel(stage)) : "事件",
      operationLabel: eventOperationLabel(op, type),
      targetId: targetId,
      targetLabel: eventEntityLabel(targetId, snapshot),
      sourceId: sourceId,
      sourceLabel: eventEntityLabel(sourceId, snapshot),
      confidenceText: confidence != null ? confidenceText(confidence) : "",
      locationText: eventLocationText(evt),
      type: type,
      className: cls,
      severity: cls === "error" ? "critical" : "info",
      severityLabel: cls === "error" ? "关键" : "信息",
      summaryText: "",
      timeLabel: evt.simTime != null ? ("T+" + evt.simTime) : (evt.tickId != null ? ("Tick " + evt.tickId) : ""),
      metrics: [],
      quality: "fallback",
      missingFields: [],
      isAggregated: false,
      aggregateCount: 0,
      relatedEntityIds: [sourceId, targetId].filter(Boolean),
    };
  }

  function eventSeverityIcon(severity) {
    severity = String(severity || "info");
    if (severity === "critical") return "!";
    if (severity === "warning") return "!";
    return "i";
  }

  function renderEventCard(evt, snapshot) {
    var summary;
    try {
      summary = eventSummary(evt, snapshot);
    } catch (err) {
      var fallbackType = evt && evt.type ? String(evt.type) : "event";
      summary = {
        title: "事件 · " + fallbackType,
        stageLabel: "事件",
        operationLabel: fallbackType,
        targetId: "",
        targetLabel: "—",
        sourceId: "",
        sourceLabel: "—",
        confidenceText: "",
        locationText: "",
        type: fallbackType,
        className: "error",
        severity: "critical",
        severityLabel: "关键",
        summaryText: "事件语义解析失败，已保留原始上下文。",
        timeLabel: "",
        metrics: [],
        quality: "fallback",
        missingFields: ["display"],
        isAggregated: false,
        aggregateCount: 0,
        relatedEntityIds: [],
      };
    }
    var detailTitle = summary.title;
    var detailSub = summary.targetId ? ("目标 " + toShortId(summary.targetId)) : summary.stageLabel;
    var key = registerDetail("event", evt.eventId || summary.type, detailTitle, detailSub, evt, [
      ["事件", summary.title],
      ["OODA", summary.stageLabel],
      ["严重度", summary.severityLabel || summary.severity],
      ["动作", summary.operationLabel],
      ["探测/来源", summary.sourceId || "—"],
      ["目标", summary.targetId || "—"],
      ["位置", summary.locationText || "—"],
      ["置信度", summary.confidenceText || "—"],
      ["质量", summary.quality || "—"],
      ["聚合", summary.isAggregated ? (summary.aggregateCount + " 条") : "否"],
      ["原始类型", summary.type],
    ]);
    var h = '<div class="event-card ' + esc(summary.className) + '" data-detail-key="' + esc(key) + '">';
    h += '<div class="event-head"><span class="event-severity">' + esc(eventSeverityIcon(summary.severity)) + '</span><span class="event-title" title="' + esc(summary.title) + '">' + esc(summary.title) + '</span><span class="event-badge">' + esc(summary.stageLabel) + '</span>';
    if (summary.timeLabel) h += '<span class="event-time">' + esc(summary.timeLabel) + '</span>';
    h += '</div>';
    if (summary.summaryText) h += '<div class="event-summary">' + esc(summary.summaryText) + '</div>';
    h += '<div class="event-route"><b>' + esc(summary.sourceLabel) + '</b> &rarr; <b>' + esc(summary.targetLabel) + '</b></div>';
    h += '<div class="event-meta">';
    h += '<span class="event-chip">' + esc(summary.operationLabel) + '</span>';
    if (summary.severityLabel) h += '<span class="event-chip">' + esc(summary.severityLabel) + '</span>';
    if (summary.targetId) h += '<span class="event-chip">目标 #' + esc(toShortId(summary.targetId)) + '</span>';
    if (summary.confidenceText) h += '<span class="event-chip">置信 ' + esc(summary.confidenceText) + '</span>';
    if (summary.locationText) h += '<span class="event-chip">' + esc(summary.locationText) + '</span>';
    (summary.metrics || []).slice(0, 3).forEach(function(metric){
      h += '<span class="event-chip">' + esc(metric.label) + ' ' + esc(metric.value) + '</span>';
    });
    if (summary.quality && summary.quality !== "exact") h += '<span class="event-chip event-quality">' + esc(summary.quality) + '</span>';
    h += '</div><div class="event-actions"><span class="event-action">定位</span><span class="event-action">查看链路</span><span class="event-action">详情</span></div></div>';
    return h;
  }

  function locationText(raw) {
    raw = raw || {};
    var pos = raw.position || raw.location || raw.detectionLocation || raw.entityLocation || raw;
    var lon = pos && pos.lon != null ? Number(pos.lon).toFixed(4) : "—";
    var lat = pos && pos.lat != null ? Number(pos.lat).toFixed(4) : "—";
    var hgtRaw = pos && (pos.hgt != null ? pos.hgt : (pos.alt != null ? pos.alt : pos.height));
    var hgt = hgtRaw != null && isFinite(Number(hgtRaw)) ? Number(hgtRaw).toFixed(0) : "—";
    return "位置 " + lon + ", " + lat + " H=" + hgt;
  }

  function sensingDomainsOf(raw) {
    raw = raw || {};
    if (Array.isArray(raw.sensingDomains)) return raw.sensingDomains;
    if (Array.isArray(raw.fldmds)) {
      var domains = [];
      raw.fldmds.forEach(function(field){
        var smds = Array.isArray(field && field.smds) ? field.smds : [];
        smds.forEach(function(smd){
          domains.push({
            label: (field && (field.fldmdName || field.name)) || "感知域",
            rangeMeters: smd && (smd.radius != null ? smd.radius : smd.rangeMeters),
            radius: smd && smd.radius,
            emgwpty: smd && smd.emgwpty,
            frqusage: smd && smd.frqusage,
            type: smd && smd.emgwpty === 64 ? "visual" : "sensing"
          });
        });
      });
      return domains;
    }
    return [];
  }

  function sensingRangeText(raw) {
    var domains = sensingDomainsOf(raw);
    if (!domains.length && raw && raw.sensingRangeMeters != null) {
      return Number(raw.sensingRangeMeters).toFixed(0) + "m";
    }
    if (!domains.length) return "";
    return domains.map(function(domain){
      var label = domain.label || domain.fldmdName || (domain.type === "visual" ? "肉眼感知" : "感知域");
      var rangeRaw = domain.rangeMeters != null ? domain.rangeMeters : (domain.radius != null ? domain.radius : domain.range);
      var range = rangeRaw != null && isFinite(Number(rangeRaw)) ? Number(rangeRaw).toFixed(0) + "m" : "—";
      return label + " " + range;
    }).join(" / ");
  }

  function findPlatformById(id, snapshot) {
    id = String(id || "");
    var platforms = (snapshot && snapshot.platforms) || [];
    for (var i=0; i<platforms.length; i++) {
      var p = platforms[i];
      if (entityCandidateIds(p).indexOf(id) >= 0) return p;
    }
    return null;
  }

  function findTargetById(id, snapshot) {
    id = String(id || "");
    var targets = ((snapshot && snapshot.targets) || []).concat((snapshot && snapshot.tracks) || [], (snapshot && snapshot.platforms) || []);
    for (var i=0; i<targets.length; i++) {
      var t = targets[i];
      if (entityCandidateIds(t).indexOf(id) >= 0) return t;
    }
    return null;
  }

  function registerDetail(kind, id, title, subtitle, raw, kv) {
    var key = kind + ":" + (++S.detailSeq);
    S.detailItems[key] = { kind: kind, id: String(id || ""), title: title || kind, subtitle: subtitle || "", raw: raw, kv: kv || [] };
    return key;
  }

  function copyText(text) {
    text = String(text || "");
    if (navigator.clipboard && navigator.clipboard.writeText) {
      navigator.clipboard.writeText(text).catch(function(){});
      return;
    }
    var ta = document.createElement("textarea");
    ta.value = text;
    ta.style.position = "fixed";
    ta.style.left = "-9999px";
    document.body.appendChild(ta);
    ta.select();
    try { document.execCommand("copy"); } catch(e) {}
    document.body.removeChild(ta);
  }

  function openDetailByKey(key) {
    var item = S.detailItems[key];
    if (!item) return;
    E("detailTitle").textContent = item.title || "详情";
    E("detailSubtitle").textContent = item.subtitle || item.id || item.kind;
    var h = '';
    h += '<div class="drawer-section">';
    h += '<h3>基础信息</h3>';
    h += '<div class="kv-grid">';
    h += '<div class="k">类型</div><div class="v">' + esc(item.kind) + '</div>';
    if (item.id) {
      h += '<div class="k">完整 ID</div><div class="v">' + esc(item.id) + ' <button class="copy-btn" data-copy="' + esc(item.id) + '">复制</button></div>';
    }
    (item.kv || []).forEach(function(row){
      h += '<div class="k">' + esc(row[0]) + '</div><div class="v">' + esc(row[1] == null ? "—" : row[1]) + '</div>';
    });
    h += '</div></div>';
    h += '<div class="drawer-section">';
    h += '<h3>原始上下文</h3>';
    h += '<details class="raw-details"><summary>展开原始 JSON / trace / debug 字段</summary><pre class="raw-json">' + esc(stringifySafe(item.raw)) + '</pre></details>';
    h += '</div>';
    E("detailBody").innerHTML = h;
    E("detailOverlay").classList.add("open");
    wireDetailControls();
  }

  function closeDetail() {
    E("detailOverlay").classList.remove("open");
  }

  function wireDetailControls() {
    document.querySelectorAll("[data-copy]").forEach(function(btn){
      btn.onclick = function(ev) {
        ev.stopPropagation();
        copyText(this.getAttribute("data-copy") || "");
      };
    });
  }

  // Phase detection
  var P = [
    { id: "search", label: "搜索" },
    { id: "transit", label: "飞抵" },
    { id: "detect", label: "发现" },
    { id: "assign", label: "装订" },
    { id: "strike", label: "打击" },
    { id: "struck", label: "评估" },
  ];
  function phaseOf(td) {
    if (!td) return P[0];
    var evts = (td.snapshot||{}).recentEvents || [];
    if (evts.some(function(e){ return e.type==="battle_damage_assessment"; })) return P[5];
    var allCmds = []; (td.proposals||[]).forEach(function(p){ (p.commands||[]).forEach(function(c){ allCmds.push(c); }); });
    if (allCmds.some(function(c){ var a=(c.payload||{}).action; return a==="wTWpSCUl"||a==="STRIKE"; })) return P[4];
    if (allCmds.some(function(c){ return (c.payload||{}).action==="ASSIGN_HANDLE_AGENTS"; })) return P[3];
    var hasDet = (td.proposals||[]).some(function(p){ return (p.artifacts||[]).some(function(a){ return a.type&&a.type.indexOf("detect")>=0; }); });
    var tg = ((td.snapshot||{}).targets||[]).concat(((td.snapshot||{}).tracks||[])||[]);
    if (hasDet || tg.length>0) return P[2];
    if (allCmds.some(function(c){ var a=(c.payload||{}).action; return a==="Heading"||a==="Height"||a==="Speed"||a==="flying"; })) return P[1];
    return P[0];
  }

  function slowStatusText(status) {
    if (status === "todo_running") return "TODO运行中";
    if (status === "todo_ready") return "TODO就绪";
    if (status === "todo_disabled") return "TODO未启用";
    if (status === "running") return "运行中";
    if (status === "completed") return "已完成";
    if (status === "timeout") return "超时";
    if (status === "error") return "错误";
    return "空闲";
  }

  function todoStateText(state) {
    if (state === "pending") return "待执行";
    if (state === "assigned") return "已分配";
    if (state === "in_progress") return "执行中";
    if (state === "completed") return "已完成";
    if (state === "blocked") return "阻塞";
    if (state === "cancelled") return "取消";
    return state || "—";
  }

  function todoStateColor(state) {
    if (state === "completed") return "var(--clr-green)";
    if (state === "blocked") return "var(--clr-amber)";
    if (state === "cancelled") return "var(--clr-red)";
    if (state === "in_progress" || state === "assigned") return "var(--clr-purple)";
    return "var(--clr-amber)";
  }

  function todoCountsText(todo) {
    todo = todo || {};
    return '总数 ' + (todo.total || 0) +
      ' · 待 ' + (todo.pending || 0) +
      ' · 执行 ' + (todo.inProgress || 0) +
      ' · 完成 ' + (todo.completed || 0) +
      ' · 阻塞 ' + (todo.blocked || 0);
  }

  function buildTodoSlowDecisionCard(output) {
    if (!output || output.mode !== "todo") return "";
    var todo = output.todoOutput || {};
    var runtimeExecutors = output.runtimeExecutors ||
      (output.executors || []).filter(function(ex){ return ex.runtimeBinding; });
    var cls = output.status === "todo_running" ? "thinking" : "completed";
    var h = '<div class="slow-card ' + cls + '">';
    h += '<div class="slow-title">慢决策 · TODO 产出</div>';
    h += '<div class="slow-meta">';
    h += '状态 <b>' + esc(slowStatusText(output.status)) + '</b>';
    h += ' · Tick <b>#' + esc(output.tickId || "—") + '</b>';
    h += ' · ' + esc(todoCountsText(todo));
    h += ' · LaViC 动作执行器 <b>' + esc(runtimeExecutors.length) + '</b>';
    h += '</div>';
    (todo.activeItems || todo.items || []).slice(0, 4).forEach(function(item){
      h += '<div class="slow-meta" style="border-top:1px solid var(--border-subtle);padding-top:2px;margin-top:2px">';
      h += '<span style="color:' + todoStateColor(item.state) + ';font-weight:700">' + esc(todoStateText(item.state)) + '</span> ';
      h += esc(item.todoId) + ' → <b>' + esc(item.executorId) + '</b>';
      if (item.lastCommandIds && item.lastCommandIds.length) h += ' · cmd ' + esc(item.lastCommandIds.join(","));
      if (item.blockedReason) h += ' · ' + esc(item.blockedReason).slice(0, 80);
      h += '</div>';
    });
    return h + '</div>';
  }

  function buildSlowDecisionCard(session) {
    var todoCard = buildTodoSlowDecisionCard(S.slowDecisionOutput);
    if (todoCard) return todoCard;
    var slow = session && session.slowDecision ? session.slowDecision : null;
    if (!slow || slow.status === "idle") return "";
    var cls = slow.status === "completed" ? "completed" : slow.status === "timeout" ? "timeout" : slow.status === "error" ? "error" : slow.status === "running" ? "thinking" : "";
    var h = '<div class="slow-card ' + cls + '">';
    h += '<div class="slow-title">慢决策 · ' + esc(slowStatusText(slow.status)) + '</div>';
    h += '<div class="slow-meta">';
    h += '触发 Tick <b>#' + esc(slow.tickId || "—") + '</b>';
    if (slow.durationMs != null) h += ' · 耗时 <b>' + esc(slow.durationMs) + 'ms</b>';
    if (slow.proposalCount != null) h += ' · 提案 <b>' + esc(slow.proposalCount) + '</b>';
    if (slow.approvedCommandCount != null) h += ' · 批准命令 <b>' + esc(slow.approvedCommandCount) + '</b>';
    if (slow.error) h += '<br>原因：<b>' + esc(slow.error) + '</b>';
    h += '</div>';
    if (slow.status === "running") {
      h += '<div class="slow-fast-lane">快速通道独立处理常规命令</div>';
    }
    h += '</div>';
    return h;
  }

  function summarizeLlmEntry(entry) {
    var p = entry.payload || {};
    if (entry.stage === "request") {
      var ps = p.promptStats || {};
      return 'prompt system=' + (ps.systemChars || 0) + ' chars, user=' + (ps.userChars || 0) + ' chars';
    }
    if (entry.stage === "raw" && p.content) {
      return String(p.content).replace(/\s+/g, ' ').slice(0, 260);
    }
    if (entry.stage === "normalized") {
      var commands = (p.commands || []).map(function(c){ return ((c.payload || {}).action || c.name || "cmd"); }).join(",");
      var artifacts = (p.artifacts || []).map(function(a){ return a.type || "artifact"; }).join(",");
      return [p.rationale || "", commands ? "commands=" + commands : "", artifacts ? "artifacts=" + artifacts : ""].filter(Boolean).join(" · ").slice(0, 260);
    }
    return JSON.stringify(p).slice(0, 260);
  }

  function buildLlmTraceCard(entries, selectedTick) {
    if (!entries || !entries.length) {
      return '<div class="llm-trace-card"><div class="llm-trace-title">LLM I/O</div><div class="slow-meta">暂无 LLM 调试日志；确认已切到 openai-compatible 并开始决策。</div></div>';
    }
    var exact = selectedTick != null ? entries.filter(function(e){ return e.tickId === selectedTick; }) : [];
    var shown = exact.length ? exact : entries.slice(-6);
    var h = '<div class="llm-trace-card"><div class="llm-trace-title">LLM I/O';
    if (selectedTick != null && !exact.length) h += ' · 当前 Tick 无慢决策，显示最近记录';
    h += '</div>';
    shown.forEach(function(entry){
      h += '<div class="llm-line"><b>#' + esc(entry.tickId || "—") + '</b> ';
      h += esc(entry.agentId || "agent") + ' <span class="stage">' + esc(entry.stage || "?") + '</span>';
      h += ' · ' + esc(entry.model || entry.kind || "—") + '<br>' + esc(summarizeLlmEntry(entry)) + '</div>';
    });
    h += '</div>';
    return h;
  }

  function getTodoItems() {
    var out = S.slowDecisionOutput || {};
    var todo = out.todoOutput || {};
    return todo.items || [];
  }

  function getTodoMappings() {
    return (S.slowDecisionOutput && S.slowDecisionOutput.todoMappings) || [];
  }

  function getExecutorRecords() {
    var records = [];
    var seen = {};
    function addAll(list) {
      (list || []).forEach(function(ex){
        var binding = ex.runtimeBinding || {};
        var id = ex.executorId || ex.id || binding.instanceId || binding.actionKey || ("executor-" + records.length);
        if (seen[id]) return;
        seen[id] = true;
        records.push(ex);
      });
    }
    addAll(S.executorState && S.executorState.runtimeExecutors);
    addAll(S.executorState && S.executorState.agentExecutors);
    addAll(S.executorState && S.executorState.executors);
    addAll(S.slowDecisionOutput && S.slowDecisionOutput.runtimeExecutors);
    addAll(S.slowDecisionOutput && S.slowDecisionOutput.agentExecutors);
    addAll(S.slowDecisionOutput && S.slowDecisionOutput.executors);
    return records;
  }

  function formatExecutorSummaries(td, slowOutput) {
    var snapshot = (td && td.snapshot) || {};
    var executors = getExecutorRecords();
    var todos = ((slowOutput && slowOutput.todoOutput) || {}).items || [];
    var mappings = (S.executorState && S.executorState.todoMappings) ||
      (slowOutput && slowOutput.todoMappings) ||
      [];
    var summaries = [];
    var seen = {};

    function todoForExecutor(ex) {
      var exId = ex.executorId;
      var instanceId = ex.runtimeBinding && ex.runtimeBinding.instanceId;
      for (var i=0; i<todos.length; i++) {
        var t = todos[i];
        if (t.executorId === exId) return t;
      }
      for (var j=0; j<mappings.length; j++) {
        var m = mappings[j];
        if (m.executorId === exId) return m;
        if (instanceId && m.runtimeBinding && m.runtimeBinding.instanceId === instanceId) return m;
      }
      return null;
    }

    executors.forEach(function(ex){
      var binding = ex.runtimeBinding || {};
      var contract = ex.contract || {};
      var isAgentExecutor = ex.catalogSource === "agent_api";
      var display = ex.display || {};
      var instanceId = binding.instanceId || ex.agentId || contract.agentId || "";
      var platform = instanceId ? findPlatformById(instanceId, snapshot) : null;
      var currentTodo = todoForExecutor(ex);
      var state = ex.status || (ex.availability === "temporarily_unavailable" || ex.availability === "disabled" || ex.available === false ? "error" : "available");
      var status = normalizeStatus(state === "pending" ? "busy" : state);
      if (!currentTodo && ex.executorId && ex.executorId.indexOf("runtime-action:") === 0) status = "available";
      var caps = [];
      if (display.capabilityCategory) caps.push(display.capabilityCategory);
      if (display.actionLabel && caps.indexOf(display.actionLabel) < 0) caps.push(display.actionLabel);
      if (display.quality && display.quality !== "exact") caps.push(display.quality);
      if (!display.actionLabel && binding.actionKeyword) caps.push(binding.actionKeyword);
      if (isAgentExecutor && (ex.agentType || contract.agentType)) caps.push(ex.agentType || contract.agentType);
      if (isAgentExecutor && ex.invocationKind) caps.push(ex.invocationKind);
      if (isAgentExecutor && ex.riskLevel) caps.push("risk:" + ex.riskLevel);
      (ex.handlesTodoTypes || ex.handlesGoalTypes || []).forEach(function(tag){
        if (caps.indexOf(tag) < 0 && caps.length < 5) caps.push(tag);
      });
      var id = ex.executorId || ex.id || instanceId || binding.actionKey || ("executor-" + summaries.length);
      if (seen[id]) return;
      seen[id] = true;
      var actionName = binding.actionName || binding.actionKeyword || contract.actionKeyword || ex.actionName || ex.name || id;
      var instanceLabel = binding.instanceLabel || ex.instanceLabel || (instanceId ? toShortId(instanceId) : "");
      summaries.push({
        id: id,
        shortId: toShortId(id),
        name: display.title || (instanceLabel ? (instanceLabel + " / " + actionName) : actionName),
        type: display.subtitle || (isAgentExecutor ? ("Agent API · " + (ex.agentType || contract.agentType || "executor")) : (binding.source ? ((binding.dynamicKind || "runtime") + " · " + binding.source) : (ex.kind || ex.type || "system executor"))),
        side: display.sideLabel || (platform ? String(platform.iffcode || platform.group || platform.role || "") : ""),
        status: status,
        statusLabel: display.statusLabel || statusText(status),
        locationText: display.locationText || (platform ? locationText(platform) : ""),
        sensingText: display.sensingText || (platform ? sensingRangeText(platform) : ""),
        capabilityTags: caps,
        currentTask: display.currentTaskLabel || (currentTodo ? (currentTodo.title || currentTodo.goalId || currentTodo.todoId) : "空闲"),
        currentAction: display.actionLabel || binding.actionKeyword || binding.actionName || contract.actionKeyword || ex.actionName || ex.name || "空闲",
        targetLabel: display.targetLabel || "",
        groupLabel: display.groupLabel || (isAgentExecutor ? ("Agent 执行器 / " + (ex.agentType || contract.agentType || "未分类")) : "未分类/需补充元数据"),
        isUserFacing: display.isUserFacing !== false,
        quality: display.quality || (isAgentExecutor ? "exact" : "fallback"),
        missingFields: display.missingFields || [],
        rawExecutorId: display.rawExecutorId || id,
        entityTypeLabel: display.entityTypeLabel || "",
        instanceId: instanceId,
        raw: { display: display, executor: ex, platform: platform, currentTask: currentTodo },
      });
    });
    return summaries.sort(function(a,b){
      var rank = { error: 0, warning: 1, busy: 2, pending: 3, available: 4, success: 5 };
      return (rank[a.status] == null ? 9 : rank[a.status]) - (rank[b.status] == null ? 9 : rank[b.status]) || a.name.localeCompare(b.name);
    });
  }

  function commandAction(command) {
    var payload = (command && command.payload) || {};
    return payload.action || command.name || "command";
  }

  function commandTarget(command) {
    var payload = (command && command.payload) || {};
    var params = payload.params || {};
    return params.targetId || payload.targetId || payload.target_id || "";
  }

  function commandExecutor(command) {
    var payload = (command && command.payload) || {};
    return payload.agent_id || payload.agentId || (command.actor && command.actor.actorId) || command.agentId || "";
  }

  function graphStatusFromTodo(todo) {
    if (!todo) return "pending";
    if (todo.state === "completed") return "success";
    if (todo.state === "blocked") return "warning";
    if (todo.state === "cancelled") return "error";
    if (todo.state === "in_progress" || todo.state === "assigned") return "running";
    return "pending";
  }

  function statusFromDispatch(commandId, dispatchResult) {
    var results = (dispatchResult && dispatchResult.results) || [];
    for (var i=0; i<results.length; i++) {
      if (String(results[i].commandId) === String(commandId)) return normalizeStatus(results[i].status);
    }
    return "pending";
  }

  function formatExecutionGraph(td, slowOutput) {
    var snapshot = (td && td.snapshot) || {};
    var todos = ((slowOutput && slowOutput.todoOutput) || {}).items || [];
    var mappings = (slowOutput && slowOutput.todoMappings) || [];
    var lanes = [];
    var byTodo = {};
    todos.forEach(function(t){ byTodo[t.todoId] = t; });

    function executorForTodo(todo) {
      var map = null;
      for (var i=0; i<mappings.length; i++) {
        if (mappings[i].todoId === todo.todoId) { map = mappings[i]; break; }
      }
      return map || {};
    }

    todos.forEach(function(todo){
      var map = executorForTodo(todo);
      var binding = map.runtimeBinding || {};
      var executorId = todo.executorId || map.executorId || binding.instanceId || "executor";
      var targetId = String((todo.executorParams || {}).targetId || "");
      var target = targetId ? findTargetById(targetId, snapshot) : null;
      var status = graphStatusFromTodo(todo);
      var action = binding.actionKeyword || (todo.executorParams && todo.executorParams.action) || todo.goalId || "task";
      lanes.push({
        id: "todo:" + todo.todoId,
        status: status,
        group: status === "success" ? "completed" : status === "error" ? "error" : "current",
        title: todo.title || todo.goalId,
        executor: {
          id: executorId,
          title: binding.instanceLabel || binding.actionName || executorId,
          subtitle: binding.instanceId ? ("实例 " + toShortId(binding.instanceId)) : toShortId(executorId),
          raw: { todo: todo, mapping: map },
        },
        action: {
          id: todo.todoId + ":action",
          title: String(action),
          subtitle: paramsSummary(todo.executorParams || {}),
          raw: { todo: todo, binding: binding },
        },
        target: {
          id: targetId || (todo.todoId + ":target"),
          title: target ? String(target.targetName || target.label || target.agentName || targetId) : (targetId || "目标待定"),
          subtitle: target ? locationText(target) : "无目标参数",
          raw: { todo: todo, target: target },
        },
        raw: { todo: todo, mapping: map },
      });
    });

    if (lanes.length === 0 && td) {
      var commands = [];
      (td.proposals || []).forEach(function(p){
        (p.commands || []).forEach(function(c){ commands.push({ command: c, proposal: p }); });
      });
      (td.reviewDecision && td.reviewDecision.approvedCommands || []).forEach(function(c){
        if (!commands.some(function(entry){ return entry.command.commandId === c.commandId; })) {
          commands.push({ command: c, proposal: null });
        }
      });
      commands.slice(0, 12).forEach(function(entry){
        var cmd = entry.command;
        var executorId = commandExecutor(cmd) || (entry.proposal && entry.proposal.agentId) || "agent";
        var targetId = commandTarget(cmd);
        var target = targetId ? findTargetById(targetId, snapshot) : null;
        var status = statusFromDispatch(cmd.commandId, td.dispatchResult);
        lanes.push({
          id: "cmd:" + cmd.commandId,
          status: status,
          group: status === "success" ? "completed" : status === "error" ? "error" : "current",
          title: commandAction(cmd),
          executor: {
            id: executorId,
            title: executorId || "agent",
            subtitle: toShortId(executorId),
            raw: { command: cmd, proposal: entry.proposal },
          },
          action: {
            id: cmd.commandId + ":action",
            title: commandAction(cmd),
            subtitle: paramsSummary(((cmd.payload || {}).params) || {}),
            raw: cmd,
          },
          target: {
            id: targetId || (cmd.commandId + ":target"),
            title: target ? String(target.targetName || target.label || target.agentName || targetId) : (targetId || "无目标"),
            subtitle: target ? locationText(target) : "direct command",
            raw: { command: cmd, target: target },
          },
          raw: { command: cmd, proposal: entry.proposal },
        });
      });
    }
    return lanes;
  }

  function paramsSummary(params) {
    params = params || {};
    var parts = [];
    if (params.targetId) parts.push("target " + toShortId(params.targetId));
    if (params.LaunchWpk) parts.push("route " + params.LaunchWpk);
    if (params.heading != null) parts.push("heading " + params.heading);
    if (params.height != null || params.alt != null) parts.push("alt " + (params.height != null ? params.height : params.alt));
    if (params.Location || params.location) parts.push("Location");
    return parts.length ? parts.join(" · ") : "参数收纳在详情";
  }

  function formatDecisionMessages(td, slowOutput, llmEntries) {
    var messages = [];
    function push(m) {
      m.id = m.id || ("msg-" + messages.length);
      messages.push(m);
    }
    var traces = (slowOutput && slowOutput.decisionTrace) || [];
    traces.slice(0, 3).forEach(function(trace){
      (trace.steps || []).forEach(function(step, idx){
        var title = String(step.title || "").toLowerCase();
        var type = title.indexOf("输入") >= 0 ? "observation" :
          title.indexOf("判断") >= 0 ? "reasoning" :
          title.indexOf("规划") >= 0 ? "assignment" :
          title.indexOf("参数") >= 0 ? "command" : "reasoning";
        push({
          id: trace.traceId + ":" + idx,
          tick: trace.tickId,
          type: type,
          actor: "todo-planner",
          summary: step.text || step.title || trace.status,
          status: trace.status,
          raw: { trace: trace, step: step },
        });
      });
    });
    var todos = ((slowOutput && slowOutput.todoOutput) || {}).items || [];
    todos.forEach(function(todo){
      if (todo.state === "blocked") {
        push({
          id: "todo-warning:" + todo.todoId,
          tick: todo.updatedAtTick,
          type: "warning",
          actor: todo.executorId,
          summary: "TODO 阻塞: " + (todo.blockedReason || todo.title || todo.todoId),
          relatedExecutorIds: [todo.executorId],
          relatedTargetIds: [(todo.executorParams || {}).targetId].filter(Boolean),
          status: "warning",
          raw: todo,
        });
      } else if (todo.state === "completed") {
        push({
          id: "todo-feedback:" + todo.todoId,
          tick: todo.completedAtTick || todo.updatedAtTick,
          type: "feedback",
          actor: todo.executorId,
          summary: "执行完成: " + (todo.title || todo.todoId),
          relatedExecutorIds: [todo.executorId],
          relatedTargetIds: [(todo.executorParams || {}).targetId].filter(Boolean),
          status: "success",
          raw: todo,
        });
      }
    });
    if (td) {
      (td.proposals || []).forEach(function(p){
        push({
          id: "proposal:" + p.proposalId,
          tick: p.tickId,
          type: "reasoning",
          actor: p.agentId,
          summary: p.rationale || ("生成 " + ((p.commands || []).length) + " 条指令"),
          relatedExecutorIds: [p.agentId],
          status: p.confidence >= 0.5 ? "success" : "warning",
          raw: p,
        });
        (p.commands || []).forEach(function(cmd){
          push({
            id: "command:" + cmd.commandId,
            tick: p.tickId,
            type: "command",
            actor: p.agentId,
            summary: commandAction(cmd) + (commandTarget(cmd) ? (" -> " + toShortId(commandTarget(cmd))) : ""),
            relatedExecutorIds: [commandExecutor(cmd)].filter(Boolean),
            relatedTargetIds: [commandTarget(cmd)].filter(Boolean),
            status: "pending",
            raw: cmd,
          });
        });
      });
      ((td.dispatchResult && td.dispatchResult.results) || []).forEach(function(r){
        var ok = normalizeStatus(r.status) === "success";
        push({
          id: "dispatch:" + r.commandId,
          tick: td.tickId,
          type: ok ? "feedback" : "error",
          actor: r.handledBy || "control-plane",
          summary: "分发结果: " + r.commandId + " -> " + r.status,
          status: ok ? "success" : "error",
          raw: r,
        });
      });
    }
    (llmEntries || []).slice(-6).forEach(function(entry){
      if (entry.stage !== "response_full" && entry.stage !== "agent_error" && entry.stage !== "http_error" && entry.stage !== "slow_error" && entry.stage !== "slow_timeout") return;
      var isErr = String(entry.stage).indexOf("error") >= 0 || String(entry.stage).indexOf("timeout") >= 0;
      push({
        id: "llm:" + (entry.traceId || entry.roundId || entry.ts || messages.length),
        tick: entry.tickId,
        type: isErr ? "error" : "reasoning",
        actor: entry.agentId || entry.model || "llm",
        summary: isErr ? summarizeLlmEntry(entry) : "模型输出已完成: " + summarizeLlmEntry(entry),
        status: isErr ? "error" : "success",
        raw: entry,
      });
    });
    messages.sort(function(a,b){ return Number(b.tick || 0) - Number(a.tick || 0); });
    return messages.slice(0, 24);
  }

  function getWorldEventState(snapshot) {
    snapshot = snapshot || {};
    var state = snapshot.worldEventState || {};
    var displayEvents = Array.isArray(state.events) && state.events.length
      ? state.events
      : (snapshot.recentEvents || []).map(function(evt){ return evt && evt.display; }).filter(Boolean);
    var keyEvents = Array.isArray(state.keyEvents) && state.keyEvents.length
      ? state.keyEvents
      : displayEvents.filter(function(evt){ return evt.severity === "critical" || evt.severity === "warning"; });
    return {
      rawCount: state.rawCount != null ? state.rawCount : (snapshot.recentEvents || []).length,
      displayCount: state.displayCount != null ? state.displayCount : displayEvents.length,
      keyEventCount: state.keyEventCount != null ? state.keyEventCount : keyEvents.length,
      aggregatedCount: state.aggregatedCount || 0,
      events: displayEvents,
      keyEvents: keyEvents,
      groups: Array.isArray(state.groups) ? state.groups : [],
      counts: state.counts || {},
    };
  }

  function eventWrapperFromDisplay(display) {
    return {
      eventId: display.eventId,
      type: display.rawEventType || "world_event",
      display: display,
      payload: display.raw || {},
    };
  }

  function renderWorldEventDisplayList(events, snapshot, limit) {
    var shown = typeof limit === "number" ? events.slice(0, limit) : events;
    var h = '';
    shown.forEach(function(display){
      h += renderEventCard(eventWrapperFromDisplay(display), snapshot);
    });
    return h;
  }

  function renderWorldEventStrip(state) {
    var h = '<div class="world-event-strip">';
    h += '<span class="world-event-filter key">关键 ' + esc(state.keyEventCount || 0) + '</span>';
    h += '<span class="world-event-filter">原始 ' + esc(state.rawCount || 0) + '</span>';
    h += '<span class="world-event-filter">聚合 ' + esc(state.aggregatedCount || 0) + '</span>';
    if (state.counts && state.counts.critical) h += '<span class="world-event-filter key">严重 ' + esc(state.counts.critical) + '</span>';
    if (state.counts && state.counts.warning) h += '<span class="world-event-filter">关注 ' + esc(state.counts.warning) + '</span>';
    h += '</div>';
    return h;
  }

  function formatWorldStateSummary(td) {
    var snapshot = (td && td.snapshot) || {};
    var targets = mergeTargets(snapshot);
    var worldEvents = getWorldEventState(snapshot);
    return {
      tickId: td && td.tickId != null ? td.tickId : "LIVE",
      phase: phaseOf(td).label,
      platformCount: (snapshot.platforms || []).length,
      targetCount: targets.length,
      executorCount: getExecutorRecords().length,
      eventCount: worldEvents.rawCount,
      displayEventCount: worldEvents.displayCount,
      alertCount: worldEvents.keyEventCount,
      keyAlerts: worldEvents.keyEvents.slice(0, 3),
      targets: targets,
      events: worldEvents.events,
      worldEvents: worldEvents,
    };
  }

  function findTodoMapping(todo, mappings) {
    mappings = mappings || [];
    for (var i=0; i<mappings.length; i++) {
      if (mappings[i].todoId === todo.todoId) return mappings[i];
    }
    for (var j=0; j<mappings.length; j++) {
      if (mappings[j].executorId === todo.executorId) return mappings[j];
    }
    return null;
  }

  function taskStatusFromTodo(todo) {
    if (!todo) return "pending";
    if (todo.state === "completed") return "done";
    if (todo.state === "blocked") return "warning";
    if (todo.state === "cancelled") return "error";
    if (todo.state === "in_progress" || todo.state === "assigned") return "running";
    return "pending";
  }

  function taskStatusLabel(status) {
    if (status === "done") return "执行完成";
    if (status === "running") return "执行中";
    if (status === "warning") return "阻塞/等待";
    if (status === "error") return "执行失败";
    if (status === "history") return "历史替代";
    return "待执行";
  }

  function taskGoalStatusFromState(state, kind) {
    if (state === "waiting_approval") return "approval";
    if (state === "succeeded") return "done";
    if (state === "failed") return "error";
    if (state === "cancelled") return "history";
    if (kind === "milestone" && state === "validating") return "warning";
    if (state === "blocked" || state === "escalated" || state === "replan_required" || state === "manual_required") return "warning";
    if (
      state === "dispatch_planned" ||
      state === "ready_to_dispatch" ||
      state === "waiting_engine_ack" ||
      state === "waiting_launch_confirmation" ||
      state === "waiting_projectile_outcome" ||
      state === "waiting_engine_feedback" ||
      state === "feedback_received" ||
      state === "outcome_evaluated" ||
      state === "queued" ||
      state === "assigned" ||
      state === "executing"
    ) return "running";
    return "pending";
  }

  function taskGoalStateText(state, kind) {
    if (state === "proposed") return "决策已生成";
    if (state === "validating" && kind === "milestone") return "等待阶段条件";
    if (state === "validating") return "平台校验中";
    if (state === "validated") return "平台已校验";
    if (state === "dispatch_planned") return "平台已规划";
    if (state === "waiting_approval") return "等待审批";
    if (state === "ready_to_dispatch") return "资源已锁定";
    if (state === "waiting_engine_ack") return "命令已下发";
    if (state === "waiting_launch_confirmation") return "等待确认发射";
    if (state === "waiting_projectile_outcome") return "已确认发射 · 弹体在途";
    if (state === "waiting_engine_feedback") return "弹体终态已到 · 核对目标效果";
    if (state === "feedback_received") return "已收到执行反馈";
    if (state === "outcome_evaluated") return "平台已判定结果";
    if (state === "succeeded" && kind === "milestone") return "阶段条件已满足";
    if (state === "succeeded") return "执行完成";
    if (state === "failed") return "执行失败";
    if (state === "replan_required") return "需要下一轮决策";
    if (state === "manual_required") return "需要人工处理";
    if (state === "blocked") return "阻塞";
    if (state === "cancelled") return "取消";
    if (state === "escalated") return "已升级";
    return taskStatusLabel(taskGoalStatusFromState(state, kind));
  }

  function stageGateForTaskGoal(taskGoal) {
    var successCriteria = (taskGoal && taskGoal.successCriteria) || {};
    var stageGate = successCriteria.stageGate;
    return stageGate && typeof stageGate === "object" ? stageGate : null;
  }

  function stageGateWaitingText(stageGate) {
    if (!stageGate) return "等待世界状态满足阶段条件";
    var maxDistance = Number(stageGate.maxDistanceMeters || 0);
    if (maxDistance > 0) {
      var km = Math.round(maxDistance / 1000 * 10) / 10;
      return "等待进入 " + km + " km 范围或收到有效压制效果";
    }
    return "等待有效态势证据";
  }

  function aggregateMilestoneWaitingText(taskGoal, taskGoals, activeCommandCount) {
    var children = (taskGoals || []).filter(function(candidate){
      return candidate.parentTaskGoalId === taskGoal.taskGoalId && (candidate.kind || "action") === "action";
    });
    var superseded = {};
    children.forEach(function(candidate){
      if (candidate.supersedesTaskGoalId) superseded[candidate.supersedesTaskGoalId] = true;
    });
    var leaves = children.filter(function(candidate){ return !superseded[candidate.taskGoalId]; });
    var succeeded = leaves.filter(function(candidate){ return candidate.state === "succeeded"; }).length;
    var needsPlanning = leaves.filter(function(candidate){
      return ["replan_required", "failed", "blocked", "escalated", "manual_required"].indexOf(candidate.state) >= 0;
    }).length;
    var executing = leaves.filter(function(candidate){
      return ["dispatch_planned", "ready_to_dispatch", "waiting_engine_ack", "waiting_launch_confirmation", "waiting_projectile_outcome", "waiting_engine_feedback", "feedback_received", "outcome_evaluated", "queued", "assigned", "executing"].indexOf(candidate.state) >= 0;
    }).length;
    if (needsPlanning > 0 && executing === 0 && Number(activeCommandCount || 0) === 0) {
      return "批次暂停：" + needsPlanning + " 个子目标待重规划，当前无在途命令";
    }
    return "批次进度 " + succeeded + "/" + leaves.length + "；在途行动 " + executing + "；实际在途命令 " + Number(activeCommandCount || 0);
  }

  function commandForTaskGoal(taskGoalId) {
    var runtime = (S.session && S.session.taskGoalRuntime) || {};
    var entries = (runtime.commandLedger || []).filter(function(entry){
      return entry.taskGoalId === taskGoalId;
    });
    entries.sort(function(a,b){
      return Number(b.updatedAtTick || 0) - Number(a.updatedAtTick || 0);
    });
    return entries[0] || null;
  }

  function targetLabelById(targetId, snapshot) {
    if (!targetId) return "目标待定";
    var target = findTargetById(targetId, snapshot);
    return target ? String(target.targetName || target.label || target.agentName || target.name || targetId) : String(targetId);
  }

  function targetRoleLabel(role) {
    var labels = {
      fire_control_radar: "火控雷达",
      engagement_control: "交战控制节点",
      long_range_launcher: "远程防空发射单元",
      short_range_air_defense: "近程防空",
      air_defense_support: "防空保障节点",
      airfield_fixed_target: "机场固定目标",
      incoming_weapon: "来袭武器",
      other: "其他已识别目标",
      unknown: "身份待识别"
    };
    return labels[String(role || "unknown")] || String(role || "身份待识别");
  }

  function targetAffiliationLabel(value) {
    var labels = { friendly: "本方", opposing: "对方", neutral: "中立", unknown: "阵营未知" };
    return labels[String(value || "unknown")] || String(value || "阵营未知");
  }

  function getTodoDisplayItems(slowOutput) {
    var direct = slowOutput && slowOutput.todoDisplay && slowOutput.todoDisplay.items;
    if (Array.isArray(direct)) return direct;
    var todo = slowOutput && slowOutput.todoOutput;
    return Array.isArray(todo && todo.displayItems) ? todo.displayItems : [];
  }

  function taskStatusFromDisplayStatus(status) {
    if (status === "completed") return "done";
    if (status === "failed") return "error";
    if (status === "cancelled") return "history";
    if (status === "blocked" || status === "waiting") return "warning";
    if (status === "running") return "running";
    return "pending";
  }

  function compactDisplayRaw(display) {
    var raw = display && display.raw;
    if (raw && typeof raw === "object" && !Array.isArray(raw)) {
      return Object.assign({ display: display }, raw);
    }
    return { display: display, raw: raw };
  }

  function formatTaskGoals(td, slowOutput) {
    var snapshot = (td && td.snapshot) || {};
    var taskRuntime = (S.session && S.session.taskGoalRuntime) || {};
    var runtimeTaskGoals = taskRuntime.taskGoals || [];
    var displayItems = getTodoDisplayItems(slowOutput);
    if (displayItems.length && !runtimeTaskGoals.length) {
      return displayItems.map(function(display, index){
        var raw = compactDisplayRaw(display);
        var target = display.target || {};
        var executor = display.executor || {};
        var action = display.action || {};
        var dependencies = display.dependencies || {};
        var execution = display.execution || {};
        var feedback = display.statusReason || execution.feedback || display.statusLabel || "等待反馈";
        return {
          id: display.id || ("todo-display-" + index),
          parentTaskGoalId: display.parentTaskGoalId || raw.parentTaskGoalId || "",
          supersedesTaskGoalId: display.supersedesTaskGoalId || raw.supersedesTaskGoalId || "",
          coordinationGroupId: display.coordinationGroupId || raw.coordinationGroupId || "",
          attemptNo: display.attemptNo || raw.attemptNo || 0,
          parentGlobalGoalId: display.parentGlobalGoalId || raw.parentGlobalGoalId || "",
          title: display.title || "任务目标",
          status: taskStatusFromDisplayStatus(display.status),
          statusLabel: display.statusLabel || taskStatusLabel(taskStatusFromDisplayStatus(display.status)),
          targetId: target.id || "",
          targetLabel: target.label || target.id || "目标待定",
          targetLocation: target.locationText || "",
          executorId: executor.id || "",
          executorLabel: executor.label || executor.id || "未绑定执行器",
          actionLabel: action.label || action.key || "任务动作",
          actionKey: action.key || "",
          priority: display.priority || "normal",
          tick: display.tick || "—",
          feedback: feedback,
          statusReason: display.statusReason || "",
          dependencyText: dependencies.total ? (dependencies.completed + "/" + dependencies.total + " 已完成") : "无依赖",
          waitingDependencies: dependencies.waiting || [],
          lastCommandIds: execution.lastCommandIds || [],
          finalCommandPreview: execution.finalCommandPreview || "",
          diagnostics: display.diagnostics || [],
          raw: raw,
        };
      });
    }
    var todo = (slowOutput && slowOutput.todoOutput) || {};
    var items = runtimeTaskGoals.length ? [] : (todo.items || []).slice();
    var mappings = (slowOutput && slowOutput.todoMappings) || getTodoMappings();
    var executors = formatExecutorSummaries(td, slowOutput);
    var exById = {};
    executors.forEach(function(ex){ exById[ex.id] = ex; });
    var goals = [];
    var seenGoalIds = {};

    items.forEach(function(item){
      var map = findTodoMapping(item, mappings) || {};
      var binding = map.runtimeBinding || {};
      var executorId = item.executorId || map.executorId || "";
      var ex = exById[executorId];
      var params = item.executorParams || {};
      var targetId = String(params.targetId || params.target_id || "");
      var target = targetId ? findTargetById(targetId, snapshot) : null;
      var status = taskStatusFromTodo(item);
      var feedback = item.blockedReason || (item.lastCommandIds && item.lastCommandIds.length ? ("已下发命令 " + item.lastCommandIds.join(",")) : todoStateText(item.state));
      goals.push({
        id: item.todoId || item.goalId || ("todo-" + goals.length),
        parentTaskGoalId: item.parentTaskGoalId || "",
        supersedesTaskGoalId: item.supersedesTaskGoalId || "",
        coordinationGroupId: item.coordinationGroupId || "",
        attemptNo: item.attemptNo || 0,
        parentGlobalGoalId: item.parentGlobalGoalId || "",
        title: item.title || item.goalId || item.todoId || "任务目标",
        status: status,
        statusLabel: taskStatusLabel(status),
        targetId: targetId,
        targetLabel: target ? String(target.targetName || target.label || target.agentName || targetId) : (targetId || "目标待定"),
        executorId: executorId,
        executorLabel: ex ? ex.name : (binding.instanceLabel || binding.actionName || executorId || "未绑定执行器"),
        actionLabel: ex ? ex.currentAction : (binding.actionName || binding.actionKeyword || params.action || item.goalId || "任务动作"),
        priority: item.priority || item.weight || "normal",
        tick: item.updatedAtTick || item.completedAtTick || (td && td.tickId) || "—",
        feedback: feedback,
        raw: { todo: item, mapping: map, target: target, executor: ex },
      });
      if (item.goalId) seenGoalIds[item.goalId] = true;
    });

    var approvalByGoal = {};
    (taskRuntime.approvals || []).forEach(function(approval){ approvalByGoal[approval.taskGoalId] = approval; });
    runtimeTaskGoals.forEach(function(taskGoal){
      if (!taskGoal || seenGoalIds[taskGoal.taskGoalId]) return;
      var params = taskGoal.executorParams || {};
      var stageGate = stageGateForTaskGoal(taskGoal);
      var isMilestone = taskGoal.kind === "milestone";
      var targetId = String(params.targetId || params.target_id || params.fireSourceId || params.TargetFireSourceId || (stageGate && stageGate.targetId) || "");
      var command = commandForTaskGoal(taskGoal.taskGoalId);
      var outcome = command && command.outcome;
      var attempts = taskGoal.attemptSummary || {};
      var dispatchIssue = taskGoal.dispatchIssue || null;
      var status = dispatchIssue ? "warning" : taskGoalStatusFromState(taskGoal.state, taskGoal.kind);
      var target = targetId ? findTargetById(targetId, snapshot) : null;
      var actualTargetId = String((attempts.lastActualTargetRefs || [])[0] || "");
      var actualTarget = actualTargetId ? findTargetById(actualTargetId, snapshot) : null;
      var contributionTargetRefs = (outcome && outcome.contributionTargetRefs) || [];
      var attemptFeedback = contributionTargetRefs.length
        ? ("范围毁伤贡献：已影响 " + contributionTargetRefs.map(function(id){ return targetLabelById(id, snapshot); }).join("、") + "；指定目标仍需重规划")
        : attempts.lastAttemptResult === "off_target"
          ? ("偏离目标：实际影响 " + (actualTarget ? String(actualTarget.targetName || actualTarget.label || actualTargetId) : actualTargetId || "未知目标"))
          : attempts.lastAttemptResult === "launch_not_established"
            ? "发射未建立：当前执行器未形成物理发射，正在换用其他执行器"
            : "";
      var milestoneFeedback = isMilestone && taskGoal.state === "validating"
        ? (taskGoal.completionPolicy
          ? aggregateMilestoneWaitingText(taskGoal, runtimeTaskGoals, ((taskRuntime.projections || {}).activeCommandCount || 0))
          : stageGateWaitingText(stageGate))
        : "";
      goals.push({
        id: taskGoal.taskGoalId,
        parentTaskGoalId: taskGoal.parentTaskGoalId || "",
        supersedesTaskGoalId: taskGoal.supersedesTaskGoalId || "",
        coordinationGroupId: taskGoal.coordinationGroupId || "",
        executionMode: taskGoal.executionMode || "",
        maxConcurrency: taskGoal.maxConcurrency || 0,
        completionPolicy: taskGoal.completionPolicy || "",
        attemptNo: taskGoal.attemptNo || 0,
        parentGlobalGoalId: taskGoal.parentGlobalGoalId || "",
        kind: taskGoal.kind || "action",
        title: taskGoal.objective || taskGoal.taskGoalId || "任务目标",
        status: status,
        statusLabel: dispatchIssue
          ? "等待执行器契约"
          : attempts.lastAttemptResult === "launch_not_established" && ["replan_required", "cancelled", "replanning"].indexOf(taskGoal.state) >= 0
            ? "发射未建立 · 正在换用执行器"
            : taskGoalStateText(taskGoal.state, taskGoal.kind),
        targetId: targetId,
        targetLabel: target ? String(target.targetName || target.label || target.agentName || targetId) : (targetId || "目标待定"),
        executorId: taskGoal.executorId || "",
        executorLabel: isMilestone ? (taskGoal.executionMode === "parallel" ? "并行协调组（无需执行器）" : "态势门控（无需执行器）") : (taskGoal.executorId || "未绑定执行器"),
        actionLabel: isMilestone ? (taskGoal.executionMode === "parallel" ? ("并行上限 " + (taskGoal.maxConcurrency || "未指定")) : "确定性态势核验") : (command ? String(command.semanticKey || command.dispatchPlanId || "平台命令") : "等待平台调度"),
        acceptedAtTick: command && command.acceptedAtTick,
        launchConfirmedAtTick: command && command.launchConfirmedAtTick,
        launchEvidence: command && command.launchEvidence,
        projectileTerminalAtTick: command && command.projectileTerminalAtTick,
        projectileOutcome: command && command.projectileOutcome,
        projectileTerminalEvidence: command && command.projectileTerminalEvidence,
        targetEffectAtTick: command && command.targetEffectAtTick,
        replanRequestedAtTick: command && command.replanRequestedAtTick,
        priority: taskGoal.priority || "normal",
        tick: taskGoal.updatedAtTick || (td && td.tickId) || "—",
        feedback: attemptFeedback || milestoneFeedback || (dispatchIssue && dispatchIssue.reason) || (outcome ? (outcome.reason || outcome.result) : taskGoalStateText(taskGoal.state, taskGoal.kind)),
        dispatchIssue: dispatchIssue,
        attemptSummary: attempts,
        actualTargetId: actualTargetId,
        actualTargetLabel: actualTarget ? String(actualTarget.targetName || actualTarget.label || actualTargetId) : actualTargetId,
        approval: approvalByGoal[taskGoal.taskGoalId] || null,
        raw: { taskGoal: taskGoal, stageGate: stageGate, command: command, outcome: outcome, attemptSummary: attempts, approval: approvalByGoal[taskGoal.taskGoalId] || null, dispatchIssue: dispatchIssue },
      });
      seenGoalIds[taskGoal.taskGoalId] = true;
    });

    return goals;
  }

  function orderTaskGoalTree(goals) {
    var byId = {};
    var children = {};
    goals.forEach(function(goal){
      byId[goal.id] = goal;
      children[goal.id] = [];
    });
    var roots = [];
    goals.forEach(function(goal){
      var parentId = goal.supersedesTaskGoalId || goal.parentTaskGoalId;
      goal.displayParentTaskGoalId = parentId;
      if (parentId && parentId !== goal.id && byId[parentId]) children[parentId].push(goal);
      else roots.push(goal);
    });
    var ordered = [];
    var visited = {};
    function visit(goal, depth) {
      if (!goal || visited[goal.id]) return;
      visited[goal.id] = true;
      ordered.push({ goal: goal, depth: depth, parent: goal.displayParentTaskGoalId ? byId[goal.displayParentTaskGoalId] : null });
      (children[goal.id] || []).forEach(function(child){ visit(child, depth + 1); });
    }
    roots.forEach(function(goal){ visit(goal, 0); });
    goals.forEach(function(goal){ visit(goal, 0); });
    return ordered;
  }

  function formatExecutorExecutionRows(td, slowOutput) {
    var snapshot = (td && td.snapshot) || {};
    var rows = [];
    var executors = formatExecutorSummaries(td, slowOutput);
    executors.forEach(function(ex){
      var task = ex.raw && ex.raw.currentTask;
      var params = (task && task.executorParams) || {};
      var targetId = String(params.targetId || params.target_id || "");
      var status = task ? graphStatusFromTodo(task) : ex.status;
      var feedback = "idle";
      if (task) {
        feedback = task.blockedReason ||
          (task.lastCommandIds && task.lastCommandIds.length ? ("cmd " + task.lastCommandIds.join(",")) : todoStateText(task.state));
      } else if (ex.status === "error" || ex.status === "warning") {
        feedback = "执行器异常或不可用";
      }
      rows.push({
        id: ex.id,
        executor: ex.name,
        currentAction: task ? (ex.currentAction || params.action || task.goalId || "executeTodo") : (ex.currentAction || "空闲"),
        task: task ? (task.title || task.goalId || task.todoId) : (ex.currentTask || "空闲"),
        targetId: targetId,
        targetLabel: ex.targetLabel || (targetId ? targetLabelById(targetId, snapshot) : ""),
        status: normalizeStatus(status),
        feedback: feedback,
        tick: (task && (task.updatedAtTick || task.completedAtTick)) || (td && td.tickId) || "—",
        raw: { executor: ex.raw, task: task },
      });
    });

    if (rows.length === 0) {
      formatExecutionGraph(td, slowOutput).forEach(function(lane){
        rows.push({
          id: lane.id,
          executor: lane.executor.title || lane.executor.id,
          currentAction: lane.action.title,
          task: lane.title || lane.id,
          targetId: lane.target.id,
          targetLabel: lane.target.title,
          status: normalizeStatus(lane.status),
          feedback: lane.action.subtitle || "来自已批准命令",
          tick: td && td.tickId || "—",
          raw: lane.raw,
        });
      });
    }
    return rows;
  }

  function formatModelMessages(td, slowOutput, llmEntries) {
    var snapshot = (td && td.snapshot) || {};
    var messages = formatDecisionMessages(td, slowOutput, llmEntries);
    var targets = mergeTargets(snapshot)
      .sort(function(a,b){ return Number(b.confidence || 0) - Number(a.confidence || 0); })
      .slice(0, 3);
    targets.reverse().forEach(function(t){
      var tid = String(t.targetId || t.id || t.agentId || "");
      messages.unshift({
        id: "observation:" + tid,
        tick: td && td.tickId,
        type: "observation",
        actor: "world-state",
        summary: "输入态势: 发现目标 " + toShortId(tid) + "，" + locationText(t) + "，置信度 " + confidenceText(t.confidence),
        relatedTargetIds: [tid].filter(Boolean),
        status: "success",
        raw: t,
      });
    });
    return messages.slice(0, 24);
  }

  function formatTickTimeline(ticks) {
    return (ticks || []).map(function(t){
      return {
        tickId: t.tickId,
        proposalCount: t.proposalCount || 0,
        dispatchCount: t.dispatchCount || 0,
        approvedCommandCount: t.approvedCommandCount || 0,
        raw: t,
      };
    });
  }

  function renderExecutorPanel(td) {
    var executors = formatExecutorSummaries(td, S.slowDecisionOutput);
    var query = String(S.executorSearch || "").toLowerCase();
    var filtered = executors.filter(function(ex){
      var okFilter = S.executorFilter === "all" ||
        (S.executorFilter === "available" && (ex.status === "available" || ex.status === "success")) ||
        (S.executorFilter === "busy" && (ex.status === "busy" || ex.status === "pending")) ||
        (S.executorFilter === "error" && (ex.status === "error" || ex.status === "warning" || ex.status === "offline"));
      if (!okFilter) return false;
      if (!query) return true;
      return [ex.id, ex.name, ex.type, ex.side, ex.currentTask, ex.currentAction, ex.groupLabel, ex.targetLabel].concat(ex.capabilityTags || [])
        .join(" ").toLowerCase().indexOf(query) >= 0;
    });
    var available = executors.filter(function(ex){ return ex.status === "available" || ex.status === "success"; }).length;
    var busy = executors.filter(function(ex){ return ex.status === "busy" || ex.status === "pending"; }).length;
    var errors = executors.filter(function(ex){ return ex.status === "error" || ex.status === "warning"; }).length;
    var h = '';
    h += '<div class="summary-strip">';
    h += '<div class="summary-cell ok"><div class="k">available</div><div class="v">' + available + '</div></div>';
    h += '<div class="summary-cell warn"><div class="k">busy</div><div class="v">' + busy + '</div></div>';
    h += '<div class="summary-cell err"><div class="k">alerts</div><div class="v">' + errors + '</div></div>';
    h += '</div>';
    if (!filtered.length) {
      h += '<div class="empty-msg">未发现 LaViC 实例动作执行器</div>';
      return h;
    }
    h += '<div class="executor-list">';
    var limited = filtered.slice(0, 80);
    var visible = limited.filter(function(ex){ return ex.isUserFacing; });
    var folded = limited.filter(function(ex){ return !ex.isUserFacing; });
    h += renderExecutorGroups(visible);
    if (folded.length) {
      h += '<details class="executor-folded"' + (query ? ' open' : '') + '>';
      h += '<summary>维护/低优先动作 ' + folded.length + '</summary>';
      h += '<div class="executor-list">' + renderExecutorGroups(folded) + '</div>';
      h += '</details>';
    }
    h += '</div>';
    return h;
  }

  function renderExecutorGroups(executors) {
    var groups = {};
    executors.forEach(function(ex){
      var label = ex.groupLabel || "未分类/需补充元数据";
      if (!groups[label]) groups[label] = [];
      groups[label].push(ex);
    });
    return Object.keys(groups).sort(function(a,b){
      return executorGroupRank(a) - executorGroupRank(b) || a.localeCompare(b);
    }).map(function(label){
      var list = groups[label].slice().sort(function(a,b){ return a.name.localeCompare(b.name); });
      var h = '<div class="executor-group">';
      h += '<div class="executor-group-head"><span>' + esc(label) + '</span><span class="executor-group-count">' + list.length + '</span></div>';
      list.forEach(function(ex){ h += renderExecutorCard(ex); });
      h += '</div>';
      return h;
    }).join("");
  }

  function executorGroupRank(label) {
    var ranks = {
      "灭火飞机": 1,
      "灭火弹": 2,
      "感知平台": 3,
      "火情目标": 4,
      "系统执行器": 8,
      "维护动作": 9,
      "未分类/需补充元数据": 10
    };
    return ranks[label] || 20;
  }

  function renderExecutorCard(ex) {
    var detailBinding = ((ex.raw && ex.raw.executor) || {}).runtimeBinding || {};
    var detailExecutor = (ex.raw && ex.raw.executor) || {};
    var detailContract = detailExecutor.contract || {};
    var detailDispatch = detailContract.dispatch || {};
    var detailInvocation = detailContract.invocation || {};
    var key = registerDetail("executor", ex.id, ex.name, ex.type + " · " + (ex.side || "unknown"), ex.raw, [
      ["短 ID", ex.shortId],
      ["状态", ex.statusLabel || statusText(ex.status)],
      ["分组", ex.groupLabel || "—"],
      ["类型", ex.entityTypeLabel || ex.type || "—"],
      ["阵营", ex.side || "—"],
      ["位置", ex.locationText || "—"],
      ["感知范围", ex.sensingText || "—"],
      ["当前任务", ex.currentTask || "空闲"],
      ["目标", ex.targetLabel || "—"],
      ["当前动作", ex.currentAction || "—"],
      ["展示质量", ex.quality || "—"],
      ["缺失字段", (ex.missingFields || []).join(", ") || "—"],
      ["绑定实例", ex.instanceId || "—"],
      ["原始执行器 ID", ex.rawExecutorId || ex.id],
      ["动作关键字", detailBinding.actionKeyword || "—"],
      ["动作键", detailBinding.actionKey || "—"],
      ["动作来源", detailBinding.source || "—"],
      ["Agent ID", detailExecutor.agentId || detailContract.agentId || "—"],
      ["Agent 类型", detailExecutor.agentType || detailContract.agentType || "—"],
      ["命令执行器 ID", detailExecutor.commandExecutorId || "—"],
      ["契约 ID", detailExecutor.contractId || detailContract.contractId || "—"],
      ["契约版本", detailContract.contractVersion == null ? "—" : detailContract.contractVersion],
      ["调用语义", detailExecutor.invocationKind || detailInvocation.kind || "—"],
      ["并发策略", detailInvocation.concurrency || "—"],
      ["幂等策略", detailInvocation.idempotency || "—"],
      ["派发类型", detailDispatch.kind || "—"],
      ["Direct Capable", detailDispatch.directCapable == null ? "—" : String(detailDispatch.directCapable)],
      ["风险等级", detailExecutor.riskLevel || detailContract.riskLevel || "—"],
      ["需要审批", detailContract.requiresApproval == null ? "—" : String(detailContract.requiresApproval)],
      ["动力学", detailContract.dynKeyword ? detailContract.dynKeyword + " / mode " + detailContract.dynMode : "—"],
      ["参数 Schema", detailContract.paramSchema ? JSON.stringify(detailContract.paramSchema) : "—"],
      ["参数映射", detailContract.paramMapping ? JSON.stringify(detailContract.paramMapping) : "—"],
      ["资源绑定", detailContract.resourceBinding ? JSON.stringify(detailContract.resourceBinding) : "—"],
      ["前置条件", (detailContract.preconditions || []).join("；") || "—"],
      ["成功条件", detailContract.successCriteria ? JSON.stringify(detailContract.successCriteria) : "—"],
      ["能力", (ex.capabilityTags || []).join(", ") || "—"],
    ]);
    var qualityClass = ex.quality === "fallback" ? " fallback" : "";
    var h = '<div class="executor-card ' + esc(ex.status) + qualityClass + (S.selectedExecutorId === ex.id ? ' selected' : '') + '" data-detail-key="' + esc(key) + '" data-executor-id="' + esc(ex.id) + '">';
    h += '<div class="executor-title-row">';
    h += '<div class="executor-name" title="' + esc(ex.name) + '">' + esc(ex.name) + '</div>';
    h += '<span class="short-id">#' + esc(ex.shortId) + '</span>';
    h += '<button class="copy-btn" data-copy="' + esc(ex.id) + '" title="复制完整 ID">ID</button>';
    h += '<span style="margin-left:auto">' + statusBadge(ex.status) + '</span>';
    h += '</div>';
    h += '<div class="executor-meta">';
    if (ex.type) h += '<span>' + esc(ex.type) + '</span>';
    if (ex.side) h += '<span>' + esc(ex.side) + '</span>';
    if (ex.statusLabel) h += '<span>' + esc(ex.statusLabel) + '</span>';
    h += '</div>';
    h += '<div class="executor-line">' + esc(ex.locationText || "位置未上报") + '</div>';
    if (ex.sensingText) h += '<div class="executor-line">感知: <b>' + esc(ex.sensingText) + '</b></div>';
    h += '<div class="tag-list">';
    (ex.capabilityTags || []).slice(0, 4).forEach(function(tag, idx){
      var cls = idx === 0 ? 'primary' : (tag === ex.quality ? 'quality' : '');
      h += '<span class="tag ' + cls + '">' + esc(tag) + '</span>';
    });
    h += '</div>';
    h += '<div class="executor-line">任务: <b>' + esc(ex.currentTask || "空闲") + '</b>' + (ex.targetLabel ? ' · 目标: <b>' + esc(ex.targetLabel) + '</b>' : '') + '</div>';
    h += '</div>';
    return h;
  }

  function renderWorldStateTab(td) {
    return buildCompactWorldState(td);
  }

  function renderTaskGoalBoard(td) {
    var goals = formatTaskGoals(td, S.slowDecisionOutput);
    var counts = {
      pending: goals.filter(function(g){ return g.kind !== "milestone" && g.status === "pending"; }).length,
      running: goals.filter(function(g){ return g.kind !== "milestone" && g.status === "running"; }).length,
      stageWaiting: goals.filter(function(g){ return g.kind === "milestone" && g.status !== "done" && g.status !== "error" && g.status !== "approval"; }).length,
      done: goals.filter(function(g){ return g.status === "done"; }).length,
      warning: goals.filter(function(g){ return g.kind !== "milestone" && g.status === "warning"; }).length,
      error: goals.filter(function(g){ return g.status === "error"; }).length,
      history: goals.filter(function(g){ return g.status === "history"; }).length,
      approval: goals.filter(function(g){ return g.status === "approval"; }).length,
    };
    var activeCommandCount = Number(((((S.session || {}).taskGoalRuntime || {}).projections || {}).activeCommandCount) || 0);
    var subtitle = "实际在途命令 " + activeCommandCount + " · 行动待执行 " + counts.pending + " · 行动执行中 " + counts.running + " · 阶段等待 " + counts.stageWaiting + " · 执行完成 " + counts.done;
    if (counts.warning) subtitle += " · 阻塞/等待 " + counts.warning;
    if (counts.error) subtitle += " · 异常 " + counts.error;
    if (counts.history) subtitle += " · 历史替代 " + counts.history;
    if (counts.approval) subtitle += " · 待人工确认 " + counts.approval;
    if (E("taskGoalSubtitle")) E("taskGoalSubtitle").textContent = subtitle;
    if (!goals.length) return '<div class="empty-msg">暂无 TaskGoal。保存本方最终目标并开始决策后，Agent 将依据可见状态和事件生成任务；生成受阻时请查看右侧 Agent 决策记录。</div>';

    var h = '<div class="task-goal-list">';
    orderTaskGoalTree(goals).forEach(function(entry){
      var goal = entry.goal;
      var depth = entry.depth;
      var parent = entry.parent;
      var key = registerDetail("taskGoal", goal.id, goal.title, goal.statusLabel + " · 目标 " + (goal.targetLabel || "—"), goal.raw, [
        ["状态", goal.statusLabel],
        ["状态原因", goal.statusReason || goal.feedback || "—"],
        ["父 TaskGoal", parent ? (parent.title + " · " + parent.id) : (goal.parentTaskGoalId || "最终任务目标")],
        ["重规划来源", goal.supersedesTaskGoalId || "—"],
        ["协调组", goal.coordinationGroupId || "—"],
        ["执行模式", goal.executionMode || "—"],
        ["并行上限", goal.maxConcurrency || "—"],
        ["尝试序号", goal.attemptNo || "—"],
        ["目标", goal.targetLabel || "—"],
        ["目标 ID", goal.targetId || "—"],
        ["目标位置", goal.targetLocation || "—"],
        ["实际受效目标", goal.actualTargetLabel || "—"],
        ["实际目标 ID", goal.actualTargetId || "—"],
        ["绑定执行器", goal.executorLabel || "未绑定执行器"],
        ["执行器 ID", goal.executorId || "—"],
        ["当前动作", goal.actionLabel || "—"],
        ["动作 key", goal.actionKey || "—"],
        ["依赖", goal.dependencyText || "—"],
        ["等待依赖", (goal.waitingDependencies || []).join(",") || "—"],
        ["最近命令", (goal.lastCommandIds || []).join(",") || "—"],
        ["引擎接受 Tick", goal.acceptedAtTick === undefined ? "—" : goal.acceptedAtTick],
        ["发射确认 Tick", goal.launchConfirmedAtTick === undefined ? "—" : goal.launchConfirmedAtTick],
        ["弹体终态 Tick", goal.projectileTerminalAtTick === undefined ? "—" : goal.projectileTerminalAtTick],
        ["弹体结果", goal.projectileOutcome || "—"],
        ["目标效果 Tick", goal.targetEffectAtTick === undefined ? "—" : goal.targetEffectAtTick],
        ["重规划请求 Tick", goal.replanRequestedAtTick === undefined ? "—" : goal.replanRequestedAtTick],
        ["发射至终态", goal.launchConfirmedAtTick !== undefined && goal.projectileTerminalAtTick !== undefined ? ((goal.projectileTerminalAtTick - goal.launchConfirmedAtTick) + " tick") : "—"],
        ["发射证据", goal.launchEvidence ? JSON.stringify(goal.launchEvidence) : "—"],
        ["弹体终态证据", goal.projectileTerminalEvidence ? JSON.stringify(goal.projectileTerminalEvidence) : "—"],
        ["最终执行指令", goal.finalCommandPreview || todoExecutionCommandText(goal.raw)],
        ["优先级", goal.priority || "—"],
        ["Tick", goal.tick || "—"],
        ["诊断", (goal.diagnostics || []).join("；") || "—"],
        ["反馈", goal.feedback || "—"],
        ["打击尝试", goal.attemptSummary ? ((goal.attemptSummary.attemptCount || 0) + " 次 · 在途 " + (goal.attemptSummary.activeAttemptCount || 0) + " · 偏靶 " + (goal.attemptSummary.offTargetAttemptCount || 0)) : "—"],
      ]);
      var mark = goal.status === "done" ? "✓" : goal.status === "history" ? "↺" : (goal.status === "warning" || goal.status === "error" || goal.status === "approval") ? "!" : "";
      h += '<div class="task-goal-node' + (depth ? ' child' : '') + '" style="--goal-depth:' + esc(Math.min(depth, 8)) + '">';
      h += '<div class="task-goal-card ' + esc(goal.status) + '" data-detail-key="' + esc(key) + '">';
      h += '<div class="task-goal-head">';
      h += '<span class="task-check">' + esc(mark) + '</span>';
      h += '<div class="task-title" title="' + esc(goal.title) + '">' + esc(goal.title) + '</div>';
      h += '<span style="margin-left:auto">' + taskGoalStatusBadge(goal) + '</span>';
      h += '</div>';
      h += '<div class="task-goal-meta">';
      h += '<span class="task-goal-level">' + (depth ? ('子目标 L' + esc(depth)) : '阶段目标') + '</span>';
      if (goal.executionMode === "parallel") h += '<span class="msg-link">并行组 · 上限 ' + esc(goal.maxConcurrency || "—") + '</span>';
      if (goal.supersedesTaskGoalId) h += '<span class="msg-link">重规划尝试 #' + esc(goal.attemptNo || "—") + '</span>';
      if (parent) h += '<span class="msg-link" title="' + esc(parent.id) + '">隶属 ' + esc(parent.title) + '</span>';
      h += '<span class="msg-link">目标 ' + esc(goal.targetLabel || toShortId(goal.targetId || "")) + '</span>';
      h += '<span class="executor-token" title="' + esc(goal.executorId || goal.executorLabel) + '">' + esc(goal.executorLabel || "未绑定执行器") + '</span>';
      h += '<span class="msg-link">' + esc(goal.actionLabel || "动作待定") + '</span>';
      h += '<span class="msg-link">T' + esc(goal.tick || "—") + '</span>';
      if (goal.attemptSummary && goal.attemptSummary.attemptCount) {
        h += '<span class="msg-link">尝试 ' + esc(goal.attemptSummary.attemptCount) + ' · 在途 ' + esc(goal.attemptSummary.activeAttemptCount || 0) + ' · 偏靶 ' + esc(goal.attemptSummary.offTargetAttemptCount || 0) + '</span>';
      }
      h += '</div>';
      h += '<div class="task-feedback" title="' + esc(goal.feedback || "") + '">' + esc(goal.feedback || "等待反馈") + '</div>';
      if (goal.approval && goal.approval.status === "pending") {
        h += '<div class="goal-approval-actions">';
        h += '<button class="goal-approval-btn approve" data-goal-approval="approve" data-task-goal-id="' + esc(goal.id) + '">允许并继续</button>';
        h += '<button class="goal-approval-btn reject" data-goal-approval="reject" data-task-goal-id="' + esc(goal.id) + '">拒绝并取消</button>';
        h += '</div>';
      }
      h += '</div>';
      h += '</div>';
    });
    h += '</div>';
    return h;
  }

  function formatDiscoveredTargetRows(td) {
    var snapshot = (td && td.snapshot) || {};
    var records = Array.isArray(snapshot.currentTargets)
      ? snapshot.currentTargets.map(function(target){ return { value: target, kind: "current" }; })
      : ((snapshot.targets || []).map(function(target){ return { value: target, kind: "target" }; }))
        .concat((snapshot.tracks || []).map(function(track){ return { value: track, kind: "track" }; }));
    var terminalTargetIds = {};
    records.concat((snapshot.recentEvents || []).map(function(event){
      var payload = eventPayload(event);
      return { value: Object.assign({}, payload, event || {}), kind: "event" };
    })).forEach(function(entry){
      if (!isGloballyTerminalDiscoveredTargetRecord(entry.value)) return;
      discoveredTargetIdentityIds(entry.value).forEach(function(id){ terminalTargetIds[id] = true; });
    });
    var byTargetId = {};
    records.forEach(function(entry){
      var value = entry.value || {};
      if (!isCurrentDiscoveredTargetRecord(value)) return;
      if (discoveredTargetIdentityIds(value).some(function(id){ return terminalTargetIds[id]; })) return;
      var targetId = String(value.targetId || value.entityId || value.canonicalTargetId || value.id || "");
      if (!targetId) return;
      var lastUpdateTick = value.lastUpdateTick != null ? value.lastUpdateTick
        : value.lastSeenTick != null ? value.lastSeenTick
        : value.tickId != null ? value.tickId
        : value.simTime != null ? value.simTime
        : "—";
      var score = (value.identityStatus === "resolved" ? 2000 : 0) +
        (entry.kind === "track" || entry.kind === "current" ? 1000 : 0) +
        (value.confirmed === true ? 500 : 0) +
        (isFinite(Number(lastUpdateTick)) ? Number(lastUpdateTick) / 1000000 : 0);
      var current = byTargetId[targetId];
      if (current && current.score >= score) {
        if (isFinite(Number(lastUpdateTick)) && (!isFinite(Number(current.lastUpdateTick)) || Number(lastUpdateTick) > Number(current.lastUpdateTick))) {
          current.lastUpdateTick = lastUpdateTick;
        }
        if (entry.kind === "track" || entry.kind === "current") {
          current.trackId = String(value.trackId || value.id || current.trackId || "—");
          current.confirmed = current.confirmed || value.confirmed === true || value.discoveryStatus === "stable";
        }
        return;
      }
      byTargetId[targetId] = {
        score: score,
        targetId: targetId,
        targetName: String(value.targetName || value.label || targetId),
        location: locationText(value),
        distance: discoveredTargetDistance(value, snapshot),
        targetRole: String(value.targetRole || "unknown"),
        identityStatus: String(value.identityStatus || "unknown"),
        affiliation: String(value.affiliation || "unknown"),
        lastUpdateTick: lastUpdateTick,
        sourceAgentId: String(value.sourceAgentId || value.detectedBy || value.sensorId || "—"),
        trackId: String(value.trackId || (entry.kind === "track" || entry.kind === "current" ? value.id : "") || "—"),
        confirmed: value.confirmed === true || value.discoveryStatus === "stable",
        raw: value,
      };
      if (current) {
        if (isFinite(Number(current.lastUpdateTick)) && (!isFinite(Number(lastUpdateTick)) || Number(current.lastUpdateTick) > Number(lastUpdateTick))) {
          byTargetId[targetId].lastUpdateTick = current.lastUpdateTick;
        }
        if (byTargetId[targetId].trackId === "—" && current.trackId !== "—") byTargetId[targetId].trackId = current.trackId;
        byTargetId[targetId].confirmed = byTargetId[targetId].confirmed || current.confirmed;
      }
    });
    return Object.keys(byTargetId).map(function(id){ return byTargetId[id]; }).sort(function(a, b){
      var tickDelta = Number(b.lastUpdateTick || 0) - Number(a.lastUpdateTick || 0);
      if (tickDelta) return tickDelta;
      return String(a.targetId).localeCompare(String(b.targetId));
    });
  }

  function isCurrentDiscoveredTargetRecord(value) {
    value = value || {};
    var affiliation = String(value.affiliation || "").toLowerCase();
    if (affiliation === "friendly" || affiliation === "allied") return false;
    return !isTerminalDiscoveredTargetRecord(value);
  }

  function discoveredTargetIdentityIds(value) {
    value = value || {};
    var ids = [];
    [value.targetId, value.target_id, value.entityId, value.entity_id, value.canonicalTargetId,
      value.semanticId, value.observedEntityId].forEach(function(id){ pushUniqueString(ids, id); });
    var shared = [value.targetType, value.agentKeyword, value.agentKey, value.agentInstId, value.entitySignature]
      .map(function(id){ return String(id || ""); });
    (Array.isArray(value.targetAliases) ? value.targetAliases : []).forEach(function(id){
      id = String(id || "");
      if (!id || shared.indexOf(id) >= 0 || /^AGENTKEY_/i.test(id)) return;
      pushUniqueString(ids, id);
    });
    return ids;
  }

  function isGloballyTerminalDiscoveredTargetRecord(value) {
    value = value || {};
    var terminal = [value.discoveryStatus, value.engineStatus, value.effectState, value.effect, value.state]
      .map(function(item){ return String(item || "").toLowerCase(); });
    if (terminal.some(function(item){ return item === "terminal" || item === "removed" || item === "destroyed" || item === "disabled" || item === "invalid" || item === "dead" || item === "inactive"; })) return true;
    var eventType = String(value.type || value.eventType || value.eventTypeName || "").toLowerCase();
    return eventType === "target_destroyed" || eventType === "target_disabled";
  }

  function isTerminalDiscoveredTargetRecord(value) {
    value = value || {};
    var terminal = [value.discoveryStatus, value.engineStatus, value.effectState, value.effect, value.state]
      .map(function(item){ return String(item || "").toLowerCase(); });
    if (terminal.some(function(item){ return item === "terminal" || item === "removed" || item === "destroyed" || item === "disabled" || item === "invalid" || item === "dead" || item === "inactive"; })) return true;
    var eventType = String(value.type || value.eventType || value.eventTypeName || "").toLowerCase();
    return eventType === "target_removed" || eventType === "target_destroyed" || eventType === "target_disabled";
  }

  function discoveredTargetDistance(value, snapshot) {
    value = value || {};
    var reported = [value.distance, value.distanceMeters, value.latestDistance, value.rangeMeters]
      .map(function(item){ return Number(item); })
      .find(function(item){ return isFinite(item) && item > 0; });
    if (reported != null) return { meters: reported, source: "ooda" };
    var sourceId = String(value.sourceAgentId || value.detectedBy || value.sensorId || "");
    var source = positionOf(value.sensorLocation || value.sourceLocation) || positionOf(findPlatformById(sourceId, snapshot));
    var target = positionOf(value);
    var calculated = geographicDistanceMetersForDisplay(source, target);
    return calculated == null ? { meters: null, source: "unavailable" } : { meters: calculated, source: "calculated" };
  }

  function positionOf(value) {
    value = value || {};
    var position = value.position || value.location || value.entityLocation || value.detectionLocation || value;
    var lon = Number(position && (position.lon != null ? position.lon : position.longitude));
    var lat = Number(position && (position.lat != null ? position.lat : position.latitude));
    var hgt = Number(position && (position.hgt != null ? position.hgt : (position.alt != null ? position.alt : position.height)));
    if (!isFinite(lon) || !isFinite(lat) || Math.abs(lon) > 180 || Math.abs(lat) > 90 || (lon === 0 && lat === 0)) return null;
    return { lon: lon, lat: lat, hgt: isFinite(hgt) ? hgt : 0 };
  }

  function geographicDistanceMetersForDisplay(left, right) {
    if (!left || !right) return null;
    var rad = Math.PI / 180;
    var lat1 = left.lat * rad;
    var lat2 = right.lat * rad;
    var dLat = (right.lat - left.lat) * rad;
    var dLon = (right.lon - left.lon) * rad;
    var a = Math.sin(dLat / 2) * Math.sin(dLat / 2) + Math.cos(lat1) * Math.cos(lat2) * Math.sin(dLon / 2) * Math.sin(dLon / 2);
    var horizontal = 6371008.8 * 2 * Math.atan2(Math.sqrt(a), Math.sqrt(Math.max(0, 1 - a)));
    var vertical = Number(right.hgt || 0) - Number(left.hgt || 0);
    return Math.sqrt(horizontal * horizontal + vertical * vertical);
  }

  function distanceText(distance) {
    if (!distance || distance.meters == null || !isFinite(Number(distance.meters))) return "—";
    var meters = Number(distance.meters);
    return meters >= 1000 ? (meters / 1000).toFixed(1) + " km" : meters.toFixed(0) + " m";
  }

  function renderDiscoveredTargetPanel(td) {
    var rows = formatDiscoveredTargetRows(td);
    var resolved = rows.filter(function(row){ return row.identityStatus === "resolved"; }).length;
    var confirmed = rows.filter(function(row){ return row.confirmed; }).length;
    if (E("executionSubtitle")) {
      E("executionSubtitle").textContent = "发现 " + rows.length + " · 稳定 " + confirmed + " · 已识别 " + resolved;
    }
    if (!rows.length) return '<div class="empty-msg">当前阵营尚未发现目标；收到本方 OODA update 后将在这里显示。</div>';
    var h = '<div class="discovered-target-table">';
    h += '<div class="discovered-target-head"><span>Target ID</span><span>目标名称</span><span>Target Role</span><span>Location</span><span>Last Update Tick</span><span>Distance</span><span>探测来源</span></div>';
    rows.slice(0, 120).forEach(function(row){
      var roleLabel = targetRoleLabel(row.targetRole);
      var key = registerDetail("discoveredTarget", row.targetId, row.targetName, "当前阵营发现目标 · " + roleLabel, row.raw, [
        ["Target ID", row.targetId],
        ["目标名称", row.targetName],
        ["Location", row.location],
        ["Target Role", row.targetRole],
        ["职责", roleLabel],
        ["Last Update Tick", row.lastUpdateTick],
        ["Distance", distanceText(row.distance)],
        ["距离来源", row.distance.source === "ooda" ? "OODA 回传" : row.distance.source === "calculated" ? "同源坐标计算" : "不可用"],
        ["Track ID", row.trackId],
        ["探测来源", row.sourceAgentId],
        ["身份状态", row.identityStatus],
        ["阵营关系", targetAffiliationLabel(row.affiliation)],
        ["稳定发现", row.confirmed ? "是" : "否"],
      ]);
      h += '<div class="discovered-target-row ' + (row.identityStatus === "resolved" ? '' : 'unresolved') + '" data-detail-key="' + esc(key) + '">';
      h += '<div class="target-cell primary" title="' + esc(row.targetId) + '">' + esc(row.targetId) + '<span class="sub">Track ' + esc(row.trackId) + '</span></div>';
      h += '<div class="target-cell" title="' + esc(row.targetName) + '">' + esc(row.targetName) + '<span class="sub">' + esc(targetAffiliationLabel(row.affiliation)) + ' · ' + esc(row.identityStatus === "resolved" ? "已识别" : "待识别") + '</span></div>';
      h += '<div class="target-cell target-role-value" title="' + esc(row.targetRole) + '">' + esc(row.targetRole) + '<span class="sub">' + esc(roleLabel) + '</span></div>';
      h += '<div class="target-cell" title="' + esc(row.location) + '">' + esc(row.location) + '</div>';
      h += '<div class="target-cell primary">T' + esc(row.lastUpdateTick) + '</div>';
      h += '<div class="target-cell primary" title="' + esc(row.distance.source === "ooda" ? "OODA 回传距离" : row.distance.source === "calculated" ? "依据探测源与目标坐标计算" : "距离不可用") + '">' + esc(distanceText(row.distance)) + '<span class="sub">' + esc(row.distance.source === "ooda" ? "回传" : row.distance.source === "calculated" ? "计算" : "—") + '</span></div>';
      h += '<div class="target-cell" title="' + esc(row.sourceAgentId) + '">' + esc(row.sourceAgentId) + '</div>';
      h += '</div>';
    });
    h += '</div>';
    return h;
  }

  function renderModelThinkingPanel(td) {
    var usage = S.modelUsage;
    var usageHtml = usage ? '<div class="usage-strip"><span>Agent 请求 <b>' + esc(usage.requests) + '</b></span>' +
      '<span>输入 <b>' + esc(usage.totals.input) + '</b></span><span>输出 <b>' + esc(usage.totals.output) + '</b></span>' +
      '<span>缓存命中 <b>' + esc(usage.totals.cachedInput) + '</b></span><span>命中率 <b>' +
      esc(usage.cacheHitRate === null ? '未报告' : (usage.cacheHitRate * 100).toFixed(1) + '%') + '</b></span></div>' : '';
    var planningMetrics = S.decisionFlow && S.decisionFlow.planningMetrics;
    if (planningMetrics && planningMetrics.attempts) usageHtml += '<div class="usage-strip"><span>候选规划 <b>' + esc(planningMetrics.attempts) + '</b></span>' +
      '<span>首次通过 <b>' + esc(planningMetrics.firstPass) + '</b></span><span>修复通过 <b>' + esc(planningMetrics.repaired) + '</b></span>' +
      '<span>原子提交 <b>' + esc(planningMetrics.committed) + '</b></span><span>提交拒绝 <b>' + esc(planningMetrics.rejected) + '</b></span></div>';
    var runtime = S.session && S.session.taskGoalRuntime || {};
    var opportunity = (runtime.planningOpportunities || [])[0];
    if (opportunity) usageHtml += '<div class="usage-strip"><span>可规划目标 <b>' + esc(opportunity.targetCandidateCount || 0) + '</b></span>' +
      '<span>执行选项 <b>' + esc(opportunity.executorOptionCount || 0) + '</b></span>' +
      '<span>可用物理执行器 <b>' + esc(opportunity.uniqueExecutorResourceCount || 0) + '</b></span>' +
      '<span>续行状态 <b>' + esc(opportunity.actionable ? '可规划' : opportunity.targetCandidateCount ? '等待执行器' : '无候选目标') + '</b></span>' +
      '<span>评估 Tick <b>' + esc(opportunity.evaluatedAtTick || 0) + '</b></span></div>';
    var runHtml = '';
    if (S.decisionFlow && (S.decisionFilter === "all" || S.decisionFilter === "agent" || S.decisionFilter === "error")) {
      (S.decisionFlow.runs || []).filter(function(run){ return S.decisionFilter !== "error" || run.status === "failed"; }).slice(0, 8).forEach(function(run){
        var patchEvents = (S.decisionFlow.patchEvents || []).filter(function(event){ return event.agentRunId === run.agentRunId; });
        var patches = run.output && run.output.patches || [];
        var planning = run.output && run.output.planning;
        var accepted = (S.decisionFlow.goalEvents || []).filter(function(event){ return event.after && event.after.sourceAgentRunId === run.agentRunId && /^Patch applied/.test(event.reason || ""); }).length;
        var rejected = patchEvents.filter(function(event){ return event.type === "task_goal.patch.validation_failed" || event.type === "task_goal.patch.apply_failed" ||
          event.type === "task_goal.patch.permission_decided" && event.decision && event.decision.status !== "allowed"; }).length;
        var detail = registerDetail("agentRun", run.agentRunId, "Agent 决策 · " + run.agentId, run.status || "—", { run: run, patchEvents: patchEvents }, [
          ["Agent", run.agentId], ["触发", run.trigger && run.trigger.type || "—"], ["候选目标", planning && planning.targetCandidateCount || 0], ["执行选项", planning && planning.executorCandidateCount || 0], ["物理执行器", planning && planning.uniqueExecutorResourceCount || 0], ["Patch", patches.length], ["接受", accepted], ["拒绝", rejected],
        ]);
        runHtml += '<div class="agent-run-card" data-detail-key="' + esc(detail) + '"><div class="run-title">' + esc(run.agentId) + ' · ' + esc(run.status || "—") + '</div>';
        runHtml += '<div>' + esc((run.output && run.output.notes || []).join('；') || '无文字说明') + '</div>';
        if (planning) runHtml += '<div class="run-patch">候选计划 ' + esc(planning.decision || planning.status) + ' · 目标 ' + esc(planning.targetCandidateCount) + ' · 执行选项 ' + esc(planning.executorCandidateCount) + ' · 物理执行器 ' + esc(planning.uniqueExecutorResourceCount || 0) + ' · 分配 ' + esc(planning.assignmentCount) + ' · 修复 ' + esc(planning.repairAttempts || 0) + '</div>';
        runHtml += '<div class="run-patch">TaskGoalPatch ' + patches.length + ' · 通过 ' + accepted + ' · 拒绝 ' + rejected + '</div></div>';
      });
    }
    var all = formatModelMessages(td, S.slowDecisionOutput, S.llmEntries || []);
    var filtered = all.filter(function(m){
      if (S.decisionFilter === "all") return true;
      if (S.decisionFilter === "agent") return m.type === "reasoning" || (m.actor && m.actor !== "control-plane" && m.actor !== "todo-planner" && m.actor !== "world-state");
      if (S.decisionFilter === "system") return m.actor === "todo-planner" || m.actor === "world-state" || m.type === "observation" || m.type === "assignment";
      if (S.decisionFilter === "feedback") return m.type === "feedback" || m.type === "command";
      if (S.decisionFilter === "error") return m.type === "error" || normalizeStatus(m.status) === "error" || normalizeStatus(m.status) === "warning";
      return true;
    }).slice(0, 10);
    if (!filtered.length) return usageHtml + runHtml + (runHtml ? '' : '<div class="empty-msg">暂无匹配模型消息</div>');
    var h = '<div class="timeline">';
    filtered.forEach(function(m){
      var key = registerDetail("modelThinkingMessage", m.id, m.type + " · " + (m.actor || "system"), "Tick " + (m.tick || "—"), m.raw, [
        ["Tick", m.tick || "—"],
        ["类型", m.type],
        ["Actor", m.actor || "—"],
        ["状态", m.status || "—"],
        ["执行器", (m.relatedExecutorIds || []).join(", ") || "—"],
        ["目标", (m.relatedTargetIds || []).join(", ") || "—"],
      ]);
      h += '<div class="timeline-msg ' + esc(m.type) + '" data-detail-key="' + esc(key) + '">';
      h += '<div class="msg-head"><span class="msg-type">' + esc(m.type) + '</span>';
      if (m.actor) h += '<span class="msg-link">' + esc(toShortId(m.actor)) + '</span>';
      h += '<span class="msg-tick">T' + esc(m.tick || "—") + '</span></div>';
      h += '<div class="msg-summary">' + esc(m.summary || "—") + '</div>';
      h += '<div class="msg-links">';
      (m.relatedExecutorIds || []).slice(0, 2).forEach(function(id){ h += '<span class="msg-link">ex #' + esc(toShortId(id)) + '</span>'; });
      (m.relatedTargetIds || []).slice(0, 2).forEach(function(id){ h += '<span class="msg-link">tg #' + esc(toShortId(id)) + '</span>'; });
      if (m.status) h += '<span class="msg-link">' + esc(statusText(m.status)) + '</span>';
      h += '</div></div>';
    });
    h += '</div>';
    return usageHtml + runHtml + h;
  }

  function renderModelFinalMessage(td) {
    var finalGoal = S.session && S.session.taskGoalRuntime && S.session.taskGoalRuntime.globalGoals && S.session.taskGoalRuntime.globalGoals[0];
    var report = finalGoal && finalGoal.executionReport;
    if (report) {
      var outcomeText = report.outcome === "succeeded" ? "完成" : report.outcome === "partial" ? "部分完成" : "未完成";
      var cls = report.outcome === "succeeded" ? "" : " error";
      var task = report.taskGoals || {};
      var execution = report.execution || {};
      var h = '<div class="model-final' + cls + '">';
      h += '<div class="model-final-title">最终目标执行汇总 · ' + esc(outcomeText) + '</div>';
      h += '<div class="model-final-text">' + esc(report.summary || report.reason || "已结束本次决策过程。") + '</div>';
      h += '<div class="msg-links">';
      h += '<span class="msg-link">TaskGoal ' + esc(task.succeeded || 0) + '/' + esc(task.total || 0) + '</span>';
      h += '<span class="msg-link">命令成功 ' + esc(execution.succeeded || 0) + '/' + esc(execution.commandCount || 0) + '</span>';
      h += '<span class="msg-link">偏离目标 ' + esc(execution.offTarget || 0) + '</span>';
      h += '<span class="msg-link">剩余发现 ' + esc((report.remainingTargets || []).length) + '</span>';
      h += '<span class="msg-link">T' + esc(report.tickId) + '</span></div>';
      if ((report.assessment || []).length) {
        h += '<div class="model-final-text">评估：' + esc(report.assessment.join('；')) + '</div>';
      }
      if ((report.remainingWork || []).length) {
        h += '<div class="model-final-text">未完成事项：' + esc(report.remainingWork.join('；')) + '</div>';
      }
      if ((report.remainingTargets || []).length) {
        h += '<div class="model-final-text">仍可见目标：' + esc(report.remainingTargets.map(function(target){ return (target.targetName || target.targetId) + (target.targetRole ? ' [' + target.targetRole + ']' : ''); }).join('、')) + '</div>';
      }
      h += '<div class="model-final-text">结论依据：' + esc(report.authority === "runtime_evidence" ? "运行时证据" : "指挥 Agent 评估") + ' · ' + esc(report.assessedByAgentId || "—") + '</div>';
      return h + '</div>';
    }
    var goals = formatTaskGoals(td, S.slowDecisionOutput);
    var errors = goals.filter(function(g){ return g.status === "error"; });
    var done = goals.filter(function(g){ return g.status === "done"; });
    var running = goals.filter(function(g){ return g.status === "running"; });
    var cls = errors.length ? " error" : "";
    var text;
    if (errors.length) {
      text = "最终结果: " + errors.length + " 个任务目标异常，优先查看任务目标和执行器详情。";
    } else if (goals.length && done.length === goals.length) {
      text = "最终结果: 当前任务目标均已完成。";
    } else if (goals.length) {
      text = "最终结果: " + running.length + " 个任务执行中，" + (goals.length - done.length - running.length) + " 个待执行。";
    } else {
      text = "最终结果: 等待模型产出任务目标。";
    }
    return '<div class="model-final' + cls + '"><div class="model-final-title">Final Result</div><div class="model-final-text">' + esc(text) + '</div></div>';
  }

  function buildFinalReportModule() {
    var runtime = S.session && S.session.taskGoalRuntime || {};
    var finalGoal = runtime.globalGoals && runtime.globalGoals[0];
    var report = finalGoal && finalGoal.executionReport;
    var goals = runtime.taskGoals || [];
    var activeGoals = goals.filter(function(goal){ return ["succeeded", "cancelled"].indexOf(goal.state) < 0; });
    var approvals = (runtime.approvals || []).filter(function(approval){ return approval.status === "pending"; });
    var discovered = S.tickDetail ? formatDiscoveredTargetRows(S.tickDetail).length : 0;
    if (!finalGoal) {
      return '<div class="final-report-pending">尚未创建并激活最终目标。接入阵营、保存最终目标并开始决策后，此处将持续显示收束状态。</div>';
    }
    var h = '<div class="final-report-objective"><b>最终目标</b><br>' + esc(finalGoal.objective || "—") + '</div>';
    if (!report) {
      h += '<div class="final-report-metrics">';
      h += '<div class="final-report-metric"><b>' + esc(goals.length) + '</b><span>TaskGoal 总数</span></div>';
      h += '<div class="final-report-metric"><b>' + esc(activeGoals.length) + '</b><span>未终态目标</span></div>';
      h += '<div class="final-report-metric"><b>' + esc(discovered) + '</b><span>当前发现目标</span></div>';
      h += '<div class="final-report-metric"><b>' + esc(approvals.length) + '</b><span>待人工确认</span></div>';
      h += '<div class="final-report-metric"><b>' + esc(S.session && S.session.tickId || "—") + '</b><span>当前 Tick</span></div>';
      h += '<div class="final-report-metric"><b>' + esc(S.session && S.session.decisionPhase || "—") + '</b><span>决策阶段</span></div></div>';
      h += '<div class="final-report-pending"><b>汇总尚未生成。</b><br>';
      if (activeGoals.length) h += '仍有 ' + esc(activeGoals.length) + ' 个 TaskGoal 未进入终态；';
      if (discovered) h += '当前阵营仍发现 ' + esc(discovered) + ' 个目标；';
      if (approvals.length) h += '仍有 ' + esc(approvals.length) + ' 个待确认项；';
      if (!activeGoals.length && !discovered && !approvals.length) h += '运行时正在等待最终收束评估。';
      h += '</div>';
      if (activeGoals.length) {
        h += '<div class="final-report-section"><h3>未终态 TaskGoal</h3><ul class="final-report-list">';
        activeGoals.slice(0, 20).forEach(function(goal){ h += '<li>' + esc(goal.objective || goal.taskGoalId) + ' · ' + esc(goal.state || "—") + '</li>'; });
        h += '</ul></div>';
      }
      return h;
    }
    var task = report.taskGoals || {};
    var execution = report.execution || {};
    var outcomeText = report.outcome === "succeeded" ? "完成" : report.outcome === "partial" ? "部分完成" : "未完成";
    h += '<div class="final-report-metrics">';
    h += '<div class="final-report-metric"><b>' + esc(outcomeText) + '</b><span>最终结论</span></div>';
    h += '<div class="final-report-metric"><b>' + esc((task.succeeded || 0) + '/' + (task.total || 0)) + '</b><span>TaskGoal 成功</span></div>';
    h += '<div class="final-report-metric"><b>' + esc(task.cancelled || 0) + '</b><span>取消/收束</span></div>';
    h += '<div class="final-report-metric"><b>' + esc((execution.succeeded || 0) + '/' + (execution.commandCount || 0)) + '</b><span>命令成功</span></div>';
    h += '<div class="final-report-metric"><b>' + esc(execution.offTarget || 0) + '</b><span>偏离目标</span></div>';
    h += '<div class="final-report-metric"><b>' + esc((report.remainingTargets || []).length) + '</b><span>剩余发现</span></div></div>';
    h += '<div class="final-report-section"><h3>执行结论</h3><p><b>' + esc(report.summary || "—") + '</b></p><p>' + esc(report.reason || "—") + '</p><p>依据：' + esc(report.authority === "runtime_evidence" ? "运行时证据" : "指挥 Agent 评估") + ' · ' + esc(report.assessedByAgentId || "—") + ' · Tick ' + esc(report.tickId || "—") + '</p></div>';
    if ((report.assessment || []).length) {
      h += '<div class="final-report-section"><h3>本次决策评估</h3><ul class="final-report-list">';
      report.assessment.forEach(function(item){ h += '<li>' + esc(item) + '</li>'; });
      h += '</ul></div>';
    }
    if ((report.remainingWork || []).length || (report.remainingTargets || []).length) {
      h += '<div class="final-report-section"><h3>剩余事项</h3><ul class="final-report-list">';
      (report.remainingWork || []).forEach(function(item){ h += '<li>' + esc(item) + '</li>'; });
      (report.remainingTargets || []).forEach(function(target){ h += '<li>' + esc((target.targetName || target.targetId) + (target.targetRole ? ' [' + target.targetRole + ']' : '')) + '</li>'; });
      h += '</ul></div>';
    }
    if (S.modelUsage) {
      var usage = S.modelUsage;
      h += '<div class="final-report-section"><h3>模型与缓存用量</h3><p>请求 ' + esc(usage.requests || 0) + ' · 输入 ' + esc(usage.totals && usage.totals.input || 0) + ' · 输出 ' + esc(usage.totals && usage.totals.output || 0) + ' · 缓存命中 ' + esc(usage.totals && usage.totals.cachedInput || 0) + ' · 命中率 ' + esc(usage.cacheHitRate == null ? "未报告" : (usage.cacheHitRate * 100).toFixed(1) + "%") + '</p></div>';
    }
    if ((report.evidenceRefs || []).length) {
      h += '<details class="final-report-section"><summary>证据引用（' + esc(report.evidenceRefs.length) + '）</summary><ul class="final-report-list">';
      report.evidenceRefs.slice(0, 80).forEach(function(item){ h += '<li>' + esc(item) + '</li>'; });
      h += '</ul></details>';
    }
    return h;
  }

  function updateFinalReportModule() {
    var runtime = S.session && S.session.taskGoalRuntime || {};
    var finalGoal = runtime.globalGoals && runtime.globalGoals[0];
    var report = finalGoal && finalGoal.executionReport;
    var button = E("btnFinalReport");
    button.classList.toggle("pending", !report);
    button.textContent = report ? "最终结果汇总 · 已生成" : "最终结果汇总";
    E("finalReportStatus").textContent = report ? (report.outcome === "succeeded" ? "已完成" : report.outcome === "partial" ? "部分完成" : "未完成") : "尚未生成";
    E("finalReportStatus").className = "header-badge " + (report ? (report.outcome === "succeeded" ? "running" : "stopped") : "idle");
    E("finalReportBody").innerHTML = buildFinalReportModule();
  }

  function openFinalReport() {
    updateFinalReportModule();
    var dialog = E("finalReportDialog");
    if (!dialog.open) dialog.showModal();
  }

  function buildCompactWorldState(td) {
    if (!td || !td.snapshot) return '<div class="empty-msg">等待世界状态...</div>';
    var s = td.snapshot || {};
    var summary = formatWorldStateSummary(td);
    var targets = summary.targets;
    var events = summary.events.slice(0, 4);
    var h = '';
    h += '<div class="world-summary">';
    h += '<div class="world-stat"><div class="k">tick</div><div class="v">' + esc(summary.tickId) + '</div></div>';
    h += '<div class="world-stat"><div class="k">phase</div><div class="v">' + esc(summary.phase) + '</div></div>';
    h += '<div class="world-stat"><div class="k">platforms</div><div class="v">' + summary.platformCount + '</div></div>';
    h += '<div class="world-stat"><div class="k">targets</div><div class="v">' + summary.targetCount + '</div></div>';
    h += '<div class="world-stat"><div class="k">executors</div><div class="v">' + summary.executorCount + '</div></div>';
    h += '<div class="world-stat"><div class="k">key events</div><div class="v">' + summary.alertCount + '</div></div>';
    h += '</div>';
    h += renderWorldEventStrip(summary.worldEvents);

    if (targets.length > 0) {
      h += '<div class="world-mini-list">';
      targets
        .sort(function(a,b){ return Number(b.confidence || 0) - Number(a.confidence || 0); })
        .slice(0, 5)
        .forEach(function(t){
          var tid = String(t.targetId || t.id || t.agentId || "—");
          var sourceId = String(t.sourceAgentId || t.detectedBy || "—");
          var name = String(t.targetName || t.label || t.name || tid);
          var conf = confidenceText(t.confidence);
          var role = targetRoleLabel(t.targetRole);
          var key = registerDetail("target", tid, name, "已探测目标 · " + conf, t, [
            ["短 ID", toShortId(tid)],
            ["探测方", sourceId],
            ["类型", t.targetType || t.type || "—"],
            ["任务角色", role],
            ["身份状态", t.identityStatus || "待识别"],
            ["阵营关系", targetAffiliationLabel(t.affiliation)],
            ["置信度", conf],
            ["位置", locationText(t)],
          ]);
          h += '<div class="world-mini-row target" data-detail-key="' + esc(key) + '">';
          h += '<div class="world-mini-head"><span class="world-mini-name" title="' + esc(name) + '">' + esc(name) + '</span><span class="short-id">#' + esc(toShortId(tid)) + '</span><span style="margin-left:auto">' + esc(conf) + '</span></div>';
          h += '<div class="world-mini-meta">' + esc(role) + ' · 探测 ' + esc(toShortId(sourceId)) + ' · ' + esc(locationText(t)) + '</div>';
          h += '</div>';
        });
      h += '</div>';
    } else {
      h += '<div class="empty-msg">未发现目标</div>';
    }

    if (events.length > 0) {
      h += '<div class="world-mini-list" style="margin-top:5px">';
      h += renderWorldEventDisplayList(events, s);
      h += '</div>';
    }
    return h;
  }

  function mergeTargets(snapshot) {
    var targets = ((snapshot && snapshot.targets) || []).slice();
    var seen = {};
    targets.forEach(function(t){ seen[String(t.targetId || t.id || t.agentId || "")] = true; });
    ((snapshot && snapshot.tracks) || []).forEach(function(t){
      var id = String(t.targetId || t.id || t.agentId || "");
      if (id && !seen[id]) {
        seen[id] = true;
        targets.push(t);
      }
    });
    return targets;
  }

  function confidenceText(value) {
    var n = Number(value);
    if (!isFinite(n)) return "—";
    if (n > 1) n = n / 100;
    return Math.round(Math.max(0, Math.min(1, n)) * 100) + "%";
  }

  function renderExecutionGraph(td) {
    var lanes = formatExecutionGraph(td, S.slowDecisionOutput);
    var selected = S.selectedExecutorId;
    if (selected) {
      lanes = lanes.filter(function(l){ return l.executor.id === selected || String(l.raw && l.raw.todo && l.raw.todo.executorId) === selected; });
      E("graphSubtitle").textContent = "已高亮 " + toShortId(selected);
    } else {
      E("graphSubtitle").textContent = "当前链路";
    }
    var h = '';
    h += '<div class="execution-toolbar">';
    h += statusBadge(lanes.length ? "running" : "pending");
    h += '<div class="graph-counts">' + esc(selected ? "执行器过滤中" : "任务状态总览") + '</div>';
    if (selected) h += '<button class="filter-chip active" id="clearExecutorSelection">清除高亮</button>';
    h += '</div>';
    h += renderGraphStatusColumns(lanes);
    return h;
  }

  function renderGraphStatusColumns(lanes) {
    var groups = {
      pending: [],
      running: [],
      completed: [],
    };
    lanes.forEach(function(lane){
      var bucket = graphBucket(lane);
      groups[bucket].push(lane);
    });
    var defs = [
      ["pending", "待执行"],
      ["running", "执行中"],
      ["completed", "执行完成"],
    ];
    var h = '<div class="graph-status-grid">';
    defs.forEach(function(def){
      var key = def[0];
      var title = def[1];
      var rows = groups[key] || [];
      h += '<div class="graph-status-card ' + key + '">';
      h += '<div class="graph-state-title">' + title + '<span class="count">' + rows.length + '</span></div>';
      if (!rows.length) {
        h += '<div class="empty-msg" style="padding:8px 0">无</div>';
      } else {
        h += '<div class="graph-mini-list">';
        rows.slice(0, key === "completed" ? 8 : 12).forEach(function(lane){ h += renderGraphMiniRow(lane); });
        h += '</div>';
      }
      h += '</div>';
    });
    h += '</div>';
    return h;
  }

  function graphBucket(lane) {
    var status = normalizeStatus(lane.status);
    if (status === "success") return "completed";
    if (status === "pending") return "pending";
    return "running";
  }

  function renderGraphMiniRow(lane) {
    var laneKey = registerDetail("execution", lane.id, lane.title || lane.id, "执行链路 · " + lane.status, lane.raw, [
      ["状态", lane.status],
      ["执行器", lane.executor.title],
      ["动作", lane.action.title],
      ["目标", lane.target.title],
    ]);
    var h = '<div class="graph-mini-row" data-detail-key="' + esc(laneKey) + '" data-related-executor="' + esc(lane.executor.id) + '">';
    h += '<div class="graph-mini-flow" title="' + esc(lane.executor.title + " -> " + lane.action.title + " -> " + lane.target.title) + '">';
    h += esc(toShortId(lane.executor.id)) + ' -> ' + esc(lane.action.title) + ' -> ' + esc(toShortId(lane.target.id || lane.target.title));
    h += '</div>';
    h += '<div class="graph-mini-meta"><span>' + esc(lane.target.title || "目标待定") + '</span>' + statusBadge(lane.status) + '</div>';
    h += '</div>';
    return h;
  }

  function renderGraphLane(lane) {
    var laneKey = registerDetail("graphEdge", lane.id, lane.title || lane.id, "执行链路 · " + lane.status, lane.raw, [
      ["状态", lane.status],
      ["执行器", lane.executor.title],
      ["动作", lane.action.title],
      ["目标", lane.target.title],
    ]);
    var exKey = registerDetail("graphNode", lane.executor.id, lane.executor.title, "executor", lane.executor.raw, [["状态", lane.status], ["短 ID", toShortId(lane.executor.id)]]);
    var actionKey = registerDetail("graphNode", lane.action.id, lane.action.title, "action", lane.action.raw, [["状态", lane.status], ["参数", lane.action.subtitle]]);
    var targetKey = registerDetail("target", lane.target.id, lane.target.title, "target", lane.target.raw, [["状态", lane.status], ["位置", lane.target.subtitle]]);
    var h = '';
    h += '<div class="graph-lane ' + esc(lane.status) + '" data-detail-key="' + esc(laneKey) + '" data-related-executor="' + esc(lane.executor.id) + '">';
    h += '<div class="graph-row">';
    h += renderNode("executor", lane.executor, exKey, lane.status);
    h += '<div class="graph-edge ' + esc(lane.status) + '" data-detail-key="' + esc(laneKey) + '" title="执行器到动作"></div>';
    h += renderNode("action", lane.action, actionKey, lane.status);
    h += '<div class="graph-edge ' + esc(lane.status) + '" data-detail-key="' + esc(laneKey) + '" title="动作到目标"></div>';
    h += renderNode("target", lane.target, targetKey, lane.status);
    h += '</div>';
    h += '<div class="graph-lane-meta">';
    h += '<span>' + statusBadge(lane.status) + '</span>';
    if (lane.title) h += '<span title="' + esc(lane.title) + '">' + esc(String(lane.title).slice(0, 70)) + '</span>';
    h += '</div>';
    h += '</div>';
    return h;
  }

  function renderNode(kind, node, detailKey, status) {
    var h = '<div class="graph-node ' + esc(kind) + '" data-detail-key="' + esc(detailKey) + '" data-node-kind="' + esc(kind) + '">';
    h += '<div class="node-kind">' + esc(kind) + '</div>';
    h += '<div class="node-title" title="' + esc(node.title) + '">' + esc(node.title) + '</div>';
    h += '<div class="node-sub" title="' + esc(node.subtitle || "") + '">' + esc(node.subtitle || statusText(status)) + '</div>';
    h += '</div>';
    return h;
  }

  function renderDecisionTimeline(td) {
    var all = formatDecisionMessages(td, S.slowDecisionOutput, S.llmEntries || []);
    var filtered = all.filter(function(m){
      if (S.decisionFilter === "all") return true;
      if (S.decisionFilter === "agent") return m.type === "reasoning" || (m.actor && m.actor !== "control-plane" && m.actor !== "todo-planner");
      if (S.decisionFilter === "system") return m.actor === "todo-planner" || m.type === "observation" || m.type === "assignment";
      if (S.decisionFilter === "feedback") return m.type === "feedback" || m.type === "command";
      if (S.decisionFilter === "error") return m.type === "error" || normalizeStatus(m.status) === "error" || normalizeStatus(m.status) === "warning";
      return true;
    }).slice(0, 8);
    if (!filtered.length) {
      return '<div class="empty-msg">暂无匹配决策消息</div>';
    }
    var h = '<div class="timeline">';
    filtered.forEach(function(m){
      var key = registerDetail("decisionMessage", m.id, m.type + " · " + (m.actor || "system"), "Tick " + (m.tick || "—"), m.raw, [
        ["Tick", m.tick || "—"],
        ["类型", m.type],
        ["Actor", m.actor || "—"],
        ["状态", m.status || "—"],
        ["执行器", (m.relatedExecutorIds || []).join(", ") || "—"],
        ["目标", (m.relatedTargetIds || []).join(", ") || "—"],
      ]);
      h += '<div class="timeline-msg ' + esc(m.type) + '" data-detail-key="' + esc(key) + '">';
      h += '<div class="msg-head"><span class="msg-type">' + esc(m.type) + '</span>';
      if (m.actor) h += '<span class="msg-link">' + esc(toShortId(m.actor)) + '</span>';
      h += '<span class="msg-tick">T' + esc(m.tick || "—") + '</span></div>';
      h += '<div class="msg-summary">' + esc(m.summary || "—") + '</div>';
      h += '<div class="msg-links">';
      (m.relatedExecutorIds || []).slice(0, 2).forEach(function(id){ h += '<span class="msg-link">ex #' + esc(toShortId(id)) + '</span>'; });
      (m.relatedTargetIds || []).slice(0, 2).forEach(function(id){ h += '<span class="msg-link">tg #' + esc(toShortId(id)) + '</span>'; });
      if (m.status) h += '<span class="msg-link">' + esc(statusText(m.status)) + '</span>';
      h += '</div></div>';
    });
    h += '</div>';
    return h;
  }

  function renderCommandRoom(td, source) {
    S.detailItems = {};
    S.detailSeq = 0;
    if (td && td.snapshot) {
      E("simTime").textContent = td.snapshot.simTime != null ? td.snapshot.simTime : "—";
    }
    E("worldBody").innerHTML = renderWorldStateTab(td);
    E("executorBody").innerHTML = renderExecutorPanel(td);
    E("taskGoalBody").innerHTML = renderTaskGoalBoard(td);
    E("executionBody").innerHTML = renderDiscoveredTargetPanel(td);
    E("decisionBody").innerHTML = renderModelThinkingPanel(td);
    E("decisionFinal").innerHTML = renderModelFinalMessage(td);
    S.worldRenderSource = source || "tick";
    wireCommandRoomInteractions();
  }

  async function resolveGoalApproval(taskGoalId, decision, button) {
    if (!S.legacyBound || !S.factionId) return;
    var buttons = document.querySelectorAll('[data-task-goal-id="' + String(taskGoalId).replace(/"/g, '\\"') + '"]');
    buttons.forEach(function(item){ item.disabled = true; });
    if (button) button.textContent = decision === "approve" ? "正在允许..." : "正在拒绝...";
    try {
      var response = await apiFetch(factionApi("/task-goals/" + encodeURIComponent(taskGoalId) + "/approval"), {
        method: "POST",
        headers: {"Content-Type":"application/json"},
        body: JSON.stringify({ decision: decision }),
      });
      var result = await response.json();
      if (!response.ok || result.error || result.code) throw new Error(result.message || result.error || result.code || String(response.status));
      await refresh();
    } catch (error) {
      alert("TaskGoal 人工确认失败: " + (error.message || error));
      buttons.forEach(function(item){ item.disabled = false; });
    }
  }

  function wireCommandRoomInteractions() {
    document.querySelectorAll("[data-goal-approval]").forEach(function(btn){
      btn.onclick = function(ev) {
        ev.preventDefault();
        ev.stopPropagation();
        resolveGoalApproval(this.getAttribute("data-task-goal-id"), this.getAttribute("data-goal-approval"), this);
      };
    });
    document.querySelectorAll("[data-left-tab]").forEach(function(btn){
      btn.onclick = function(){
        S.leftTab = this.getAttribute("data-left-tab") || "world";
        document.querySelectorAll("[data-left-tab]").forEach(function(b){
          b.classList.toggle("active", b.getAttribute("data-left-tab") === S.leftTab);
        });
        E("leftWorldTab").classList.toggle("active", S.leftTab === "world");
        E("leftExecutorTab").classList.toggle("active", S.leftTab === "executors");
      };
      btn.classList.toggle("active", btn.getAttribute("data-left-tab") === S.leftTab);
    });
    E("leftWorldTab").classList.toggle("active", S.leftTab === "world");
    E("leftExecutorTab").classList.toggle("active", S.leftTab === "executors");
    document.querySelectorAll("[data-detail-key]").forEach(function(el){
      el.onclick = function(ev) {
        var copyTarget = ev.target && ev.target.getAttribute && ev.target.getAttribute("data-copy");
        if (copyTarget) return;
        ev.stopPropagation();
        var detailKey = this.getAttribute("data-detail-key");
        var executorId = this.getAttribute("data-executor-id");
        if (executorId) {
          S.selectedExecutorId = executorId;
          openDetailByKey(detailKey);
          renderCommandRoom(S.tickDetail);
          return;
        }
        openDetailByKey(detailKey);
      };
    });
    wireDetailControls();
    var clear = E("clearExecutorSelection");
    if (clear) {
      clear.onclick = function(ev) {
        ev.stopPropagation();
        S.selectedExecutorId = "";
        renderCommandRoom(S.tickDetail);
      };
    }
  }

  // ═══ LEFT: World State ═══
  function buildSituation(td) {
    if (!td || !td.snapshot) return '<div class="empty-msg">等待数据...</div>';
    var s = td.snapshot;
    E("wsTickId").textContent = td.tickId != null ? td.tickId : 'LIVE';
    E("simTime").textContent = s.simTime != null ? s.simTime : '—';
    var h = '';

    // ═══ Helpers ═══
    function platformSide(p) {
      return String(p.iffcode || p.team || p.side || p.affiliation || '').toLowerCase();
    }
    function isFriendly(p) {
      var s = platformSide(p);
      if (!s) { s = String(p.role || p.group || '').toLowerCase(); }
      return s === 'friendly' || s === 'friend' || s === 'red' || s === 'own' || s === 'ally';
    }
    function isHostile(p) {
      var s = platformSide(p);
      if (!s) { s = String(p.role || p.group || '').toLowerCase(); }
      return s === 'hostile' || s === 'enemy' || s === 'blue';
    }
    function platformName(p) {
      return p.instanceName || p.agentName || p.name || p.label || p.agentId || p.id || '—';
    }
    function platformId(p) {
      return p.agentId || p.id || '—';
    }
    function shortEntityId(id) {
      id = String(id || '—');
      return id.length > 4 ? id.slice(-4) : id;
    }
    function entityDisplayName(id, p, fallbackName) {
      id = String(id || '—');
      var shortId = shortEntityId(id);
      var fallback = fallbackName && String(fallbackName) !== id ? String(fallbackName) : '';
      var name = fallback || (p ? platformName(p) : '');
      if (name && name !== id && name.indexOf(shortId) < 0) return name + ' ' + shortId;
      if (name && name !== id) return name;
      return 'Agent ' + shortId;
    }
    function sideLabelFrom(value) {
      value = String(value || '').toLowerCase();
      if (!value) return 'unknown';
      if (value === 'red' || value === 'friendly' || value === 'friend' || value === 'own' || value === 'ally') return 'red';
      if (value === 'blue' || value === 'hostile' || value === 'enemy') return 'blue';
      return value.length > 12 ? value.slice(0, 12) : value;
    }
    function platformEquipType(p) {
      return p.agentKey || '';
    }
    function platformPos(p) {
      var pos = p.position || {};
      var lon = pos.lon != null ? Number(pos.lon).toFixed(4) : '—';
      var lat = pos.lat != null ? Number(pos.lat).toFixed(4) : '—';
      var alt = pos.hgt != null ? pos.hgt : (pos.alt != null ? pos.alt : '—');
      return { lon: lon, lat: lat, alt: alt };
    }
    function platformKinematic(p) {
      var spd = p.speed != null ? Number(p.speed).toFixed(0) : '—';
      var hdg = p.azimuth != null ? Number(p.azimuth).toFixed(0) :
                (p.heading != null ? Number(p.heading).toFixed(0) : '—');
      var st = p.status || '';
      return { speed: spd, heading: hdg, status: st };
    }

    // ═══ Split platforms by affiliation ═══
    var allPlatforms = s.platforms || [];
    var platformIndex = {};
    (s.platforms || []).forEach(function(p){
      var pid = platformId(p);
      if (pid && pid !== '—') platformIndex[pid] = p;
    });

    // Populate side filter dropdown from available iffcodes
    var sideFilter = E("sideFilter");
    if (sideFilter) {
      var seenSides = {};
      var curVal = sideFilter.value;
      sideFilter.innerHTML = '<option value="">全部</option>';
      allPlatforms.forEach(function(p){
        var side = p.iffcode || p.group || p.team || platformSide(p) || '';
        if (side && !seenSides[side]) {
          seenSides[side] = true;
          sideFilter.innerHTML += '<option value="' + esc(side) + '">' + esc(side.substring(0, 24)) + '</option>';
        }
      });
      if (curVal) sideFilter.value = curVal;
    }

    // Apply side filter
    var sideSel = sideFilter ? sideFilter.value : '';
    if (sideSel) {
      allPlatforms = allPlatforms.filter(function(p){
        return (p.iffcode || p.group || p.team || platformSide(p) || '') === sideSel;
      });
    }

    var friendlyPlatforms = [];
    var hostilePlatforms = [];
    var unknownPlatforms = [];
    allPlatforms.forEach(function(p){
      if (isFriendly(p)) friendlyPlatforms.push(p);
      else if (isHostile(p)) hostilePlatforms.push(p);
      else unknownPlatforms.push(p);
    });
    if (!friendlyPlatforms.length && !hostilePlatforms.length) {
      friendlyPlatforms = allPlatforms;
    }

    // ═══ Build formation index ═══
    var formations = s.formations || [];
    var fmIndex = {};
    var agentToFm = {};
    formations.forEach(function(fm){
      fmIndex[fm.formationSig || fm.formation_sig || ''] = fm;
      var members = fm.formationMembers || fm.formation_members || [];
      members.forEach(function(m){
        agentToFm[m.agentId || m.agent_id || m.id || ''] = fm.formationSig || fm.formation_sig || '';
      });
    });

    // ═══ Group friendly platforms by formation ═══
    var fmGroups = {};
    var noFm = [];
    friendlyPlatforms.forEach(function(p){
      var fmSig = agentToFm[platformId(p)];
      if (fmSig && fmIndex[fmSig]) {
        if (!fmGroups[fmSig]) fmGroups[fmSig] = [];
        fmGroups[fmSig].push(p);
      } else {
        noFm.push(p);
      }
    });
    if (!Object.keys(fmGroups).length && noFm.length > 0) {
      var gpMap = {};
      noFm.forEach(function(p){
        var gp = platformSide(p) || p.iffcode || p.team || 'default';
        if (!gpMap[gp]) gpMap[gp] = [];
        gpMap[gp].push(p);
      });
      Object.keys(gpMap).forEach(function(gp){
        fmGroups[gp] = gpMap[gp];  noFm = [];
      });
    }

    // ═══ ── SECTION: 平台单位 ── ═══
    h += '<div class="ws-section"><div class="ws-section-title platforms">&#9632; 平台单位 (' + friendlyPlatforms.length + ')</div>';
    if (!friendlyPlatforms.length) {
      h += '<div class="empty-msg">无己方平台数据</div>';
    }

    Object.keys(fmGroups).forEach(function(fmSig){
      var fm = fmIndex[fmSig];
      var fmName = fm ? (fm.formationName || fm.formation_name || fm.formationCode || fm.formation_code || fmSig) : fmSig;
      var members = fmGroups[fmSig];
      members.sort(function(a,b){
        var aRoot = agentToFm[platformId(a)] ? (fm && fm.formationMembers ? (fm.formationMembers.find(function(m){ return (m.agentId||m.agent_id||m.id)==='' }) || {}).isMainRoot : false) : false;
        return 0;
      });
      h += '<div class="fm-group">';
      h += '<div class="fm-group-header">&#9484; 编队: <b>' + esc(fmName) + '</b> (' + members.length + ' 平台)</div>';
      members.forEach(function(p){
        h += renderPlatformCard(p, '  ');
      });
      h += '</div>';
    });
    noFm.forEach(function(p){
      h += renderPlatformCard(p, '');
    });

    h += '</div>'; // end platforms section

    // ═══ ── SECTION: 已探测目标 ── ═══
    var targets = (s.targets||[]).slice();
    var tracks = (s.tracks||[])||[];
    var seenT = {};
    targets.forEach(function(t){ seenT[t.targetId||t.id] = true; });
    tracks.forEach(function(t){ var tid=t.targetId||t.id; if(!seenT[tid]){ seenT[tid]=true; targets.push(t); } });

    var totalTargets = targets.length;
    h += '<div class="ws-section"><div class="ws-section-title targets">&#9679; 已探测目标 (' + totalTargets + ')</div>';
    if (!totalTargets) h += '<div class="empty-msg">未发现目标</div>';

    var tgGroups = {};
    targets.forEach(function(t){
      var src = t.sourceAgentId || t.detectedBy || 'unknown';
      if (!tgGroups[src]) tgGroups[src] = [];
      tgGroups[src].push(t);
    });

    var renderTargetCard = function(t){
      var tid = t.targetId || t.id || '—';
      var detBy = t.sourceAgentId || t.detectedBy || '—';
      var targetPlatform = platformIndex[tid];
      var sourcePlatform = platformIndex[detBy];
      var tname = entityDisplayName(tid, targetPlatform, t.targetName || t.label);
      var sourceName = entityDisplayName(detBy, sourcePlatform, t.sourceName || t.detectedByName || t.sensorName);
      var ttype = t.targetType || t.type || '—';
      var targetRole = targetRoleLabel(t.targetRole);
      var sourceSide = sideLabelFrom(t.sourceIffcode || (sourcePlatform && (sourcePlatform.iffcode || sourcePlatform.group || sourcePlatform.team)));
      var targetSide = t.affiliation
        ? targetAffiliationLabel(t.affiliation)
        : sideLabelFrom(t.targetIffcode || (targetPlatform && (targetPlatform.iffcode || targetPlatform.group || targetPlatform.team)));
      var loc = t.location || t.position || {};
      var lon = loc.lon != null ? Number(loc.lon).toFixed(4) : '—';
      var lat = loc.lat != null ? Number(loc.lat).toFixed(4) : '—';
      var hgt = loc.hgt != null ? loc.hgt : (loc.alt != null ? loc.alt : '—');
      var conf = typeof t.confidence==='number' ? t.confidence : 0;
      var confPct = (conf*100).toFixed(0);
      var confCls = conf>=0.8 ? 'hi-conf' : conf>=0.5 ? 'md-conf' : 'lo-conf';
      var confBar = conf>=0.8 ? 'hi' : conf>=0.5 ? 'md' : 'lo';
      var spd = t.speed != null ? ' 速度:' + Number(t.speed).toFixed(0) : '';
      var hdg = t.heading != null ? ' 航向:' + Number(t.heading).toFixed(0) + '°' : '';
      var dist = t.distance != null ? ' 距离:' + Number(t.distance).toFixed(0) + 'm' : '';
      var extra = [spd, hdg, dist].filter(function(x){ return x; }).join(' ');
      var tag = '';
      tag += '<div class="tg-card ' + confCls + '">';
      tag += '<div class="tg-relation">';
      tag += '<div class="tg-party"><span class="tg-party-label">探测方</span><span class="tg-party-name source" title="' + esc(detBy) + '">' + esc(sourceName) + '</span></div>';
      tag += '<div class="tg-arrow">&rarr;</div>';
      tag += '<div class="tg-party"><span class="tg-party-label">目标</span><span class="tg-party-name target" title="' + esc(tid) + '">' + esc(tname) + '</span></div>';
      tag += '</div>';
      tag += '<div class="tg-id-row">';
      tag += '<span class="tg-chip">源 <b>' + esc(shortEntityId(detBy)) + '</b> ' + esc(sourceSide) + '</span>';
      tag += '<span class="tg-chip">目标 <b>' + esc(shortEntityId(tid)) + '</b> ' + esc(targetSide) + '</span>';
      tag += '<span class="tg-chip">置信 <b>' + confPct + '%</b></span>';
      tag += '<span class="tg-chip">职责 <b>' + esc(targetRole) + '</b></span>';
      tag += '<span class="tg-chip">身份 <b>' + esc(t.identityStatus === 'resolved' ? '已识别' : '待识别') + '</b></span>';
      if (t.eventTypeName) tag += '<span class="tg-chip">事件 <b>' + esc(t.eventTypeName) + '</b></span>';
      tag += '</div>';
      tag += '<div class="tg-meta">位置 <b>' + lon + ', ' + lat + '</b> H=<b>' + hgt + '</b> | 类型: <b>' + esc(ttype) + '</b> | 精确 ID: <b>' + esc(tid) + '</b>' + (extra ? ' |' + extra : '') + '</div>';
      tag += '<div class="tg-conf"><div class="tg-conf-inner ' + confBar + '" style="width:' + confPct + '%"></div></div>';
      tag += '</div>';
      return tag;
    };

    Object.keys(tgGroups).sort().forEach(function(srcId){
      var grpTargets = tgGroups[srcId];
      var srcName = entityDisplayName(srcId, platformIndex[srcId], grpTargets[0] && grpTargets[0].sourceName);
      h += '<div style="margin:6px 0 2px 0;font-size:9px;color:var(--clr-dim);border-bottom:1px solid var(--border-subtle);padding-bottom:2px">探测方: <b style="color:var(--clr-cyan)">' + esc(srcName) + '</b>  <span style="color:var(--clr-mid)">' + grpTargets.length + ' 个目标</span></div>';
      grpTargets.forEach(function(t){ h += renderTargetCard(t); });
    });
    h += '</div>';

    // ═══ ── SECTION: 态势事件流 ── ═══
    var worldEventState = getWorldEventState(s);
    var displayEvents = worldEventState.events || [];
    h += '<div class="ws-section"><div class="ws-section-title events">&#9889; 态势事件流 (' + displayEvents.length + ')</div>';
    h += renderWorldEventStrip(worldEventState);
    if (!displayEvents.length) h += '<div class="empty-msg">无事件</div>';
    if (worldEventState.keyEvents && worldEventState.keyEvents.length) {
      h += '<div style="margin:4px 0 5px;font-size:9px;color:var(--clr-red);font-weight:700">关键事件摘要</div>';
      h += renderWorldEventDisplayList(worldEventState.keyEvents, s, 3);
    }
    if (worldEventState.groups && worldEventState.groups.length) {
      worldEventState.groups.forEach(function(group){
        h += '<div style="margin:6px 0 2px 0;font-size:9px;color:var(--clr-dim);border-bottom:1px solid var(--border-subtle);padding-bottom:2px">' + esc(group.label) + ' <span style="color:var(--clr-mid)">(' + esc(group.count) + ')</span></div>';
        h += renderWorldEventDisplayList(group.events || [], s, 5);
      });
    } else {
      h += renderWorldEventDisplayList(displayEvents, s, 8);
    }
    h += '</div>';

    return h;

    // ═══ ── Inline: render one platform card ── ═══
    function renderPlatformCard(p, indent) {
      indent = indent || '';
      var pname = platformName(p);
      var pid = platformId(p);
      var pos = platformPos(p);
      var kin = platformKinematic(p);
      var eqType = platformEquipType(p);
      var sensingText = sensingRangeText(p);
      var tags = '';
      if (eqType) tags += ' <span class="pl-tag pl-tag-eq">' + esc(eqType) + '</span>';
      if (p.agentId && p.agentId !== pname && p.agentId !== eqType) tags += ' <span class="pl-tag">' + esc(p.agentId) + '</span>';
      var card = '';
      card += '<div class="pl-card">';
      card += '<div class="pl-name">' + esc(pname) + tags + '</div>';
      card += '<div class="pl-stats">';
      card += '位置 <b>' + pos.lon + ', ' + pos.lat + '</b> 高度 <b>' + pos.alt + 'm</b><br>';
      card += '航向 <b>' + kin.heading + '°</b> 速度 <b>' + kin.speed + '</b>';
      if (kin.status) card += ' 状态 <b>' + esc(kin.status) + '</b>';
      if (sensingText) card += '<br>感知 <b>' + esc(sensingText) + '</b>';
      card += '</div>';
      // Resource state
      var resources = s.resourceState || [];
      var res = null;
      for (var ri=0; ri<resources.length; ri++) {
        if (resources[ri].agentId===pid || resources[ri].agentId===p.agentId || resources[ri].id===pid) { res = resources[ri]; break; }
      }
      if (res) {
        var rf = res.fuel != null ? (res.fuel*100).toFixed(0) : null;
        var ammo = res.ammunition || {};
        var ak = Object.keys(ammo);
        if (rf != null) card += '<div class="pl-fuel"><div class="pl-fuel-inner" style="width:' + rf + '%"></div></div>';
        if (rf != null || ak.length>0) {
          card += '<div class="pl-stats">';
          card += '油量 <b>' + (rf!=null?rf+'%':'—') + '</b>';
          ak.forEach(function(k){ card += ' 弹药 <b>' + k + ':' + ammo[k] + '</b>'; });
          card += '</div>';
        }
      }
      card += '</div>';
      return card;
    }
  }

  function buildSlowDecisionOutput(output) {
    if (!output) return '<div style="font-size:9px;color:var(--clr-dim)">慢决策产出未加载</div>';
    var todo = output.todoOutput || {};
    var h = '<div style="border:1px solid var(--border-subtle);border-left:3px solid var(--clr-purple);border-radius:3px;background:rgba(0,0,0,0.16);padding:4px 6px;margin-bottom:5px">';
    h += '<div style="font-size:9px;color:var(--clr-mid);margin-bottom:3px">';
    h += '模式 <b style="color:var(--clr-purple)">' + esc(output.mode === "todo" ? "TODO调度" : "传统慢决策") + '</b>';
    h += ' · 状态 <b>' + esc(slowStatusText(output.status)) + '</b>';
    h += ' · Tick <b>#' + esc(output.tickId || "—") + '</b>';
    h += '</div>';

    if (output.mode === "todo") {
      h += '<div style="font-size:9px;color:var(--clr-mid);margin-bottom:4px">' + esc(todoCountsText(todo)) + '</div>';
      var items = todo.items || [];
      if (items.length === 0) {
        h += '<div style="font-size:9px;color:var(--clr-dim);margin-bottom:4px">暂无 TODO 产出；等待调度器初始化。</div>';
      } else {
        items.slice(0, 8).forEach(function(item){
          h += '<div style="display:flex;gap:4px;align-items:center;font-size:9px;margin-bottom:2px;min-width:0">';
          h += '<span style="color:' + todoStateColor(item.state) + ';font-weight:700;width:38px;flex:0 0 auto">' + esc(todoStateText(item.state)) + '</span>';
          h += '<span style="font-weight:600;overflow:hidden;text-overflow:ellipsis;white-space:nowrap">' + esc(item.todoId) + '</span>';
          h += '<span style="color:var(--clr-dim);flex:0 0 auto">→</span>';
          h += '<span style="color:var(--clr-cyan);overflow:hidden;text-overflow:ellipsis;white-space:nowrap">' + esc(item.executorId) + '</span>';
          h += '</div>';
          h += '<div style="font-size:8px;color:var(--clr-dim);margin:0 0 3px 42px;overflow:hidden;text-overflow:ellipsis;white-space:nowrap">' + esc(item.title || item.goalId);
          if (item.lastCommandIds && item.lastCommandIds.length) h += ' · cmd ' + esc(item.lastCommandIds.join(","));
          if (item.blockedReason) h += ' · ' + esc(item.blockedReason);
          h += '</div>';
        });
      }
    } else if (output.legacyOutput) {
      h += '<div style="font-size:9px;color:var(--clr-mid)">提案 <b>' + esc(output.legacyOutput.proposalCount || 0) + '</b> · 批准命令 <b>' + esc(output.legacyOutput.approvedCommandCount || 0) + '</b></div>';
    }

    var traces = output.decisionTrace || [];
    if (traces.length > 0) {
      var trace = traces[0] || {};
      h += '<div style="font-size:9px;font-weight:700;color:var(--clr-green);margin:5px 0 2px">决策过程</div>';
      h += '<div style="font-size:8px;color:var(--clr-mid);padding:2px 0">状态 <b>' + esc(trace.status || "—") + '</b> · trace <span style="color:var(--clr-dim)">' + esc(trace.traceId || "—") + '</span></div>';
      var steps = trace.steps || [];
      steps.forEach(function(step){
        h += '<div style="font-size:8px;color:var(--clr-mid);padding:1px 0">';
        h += '<b style="color:var(--clr-green)">' + esc(step.title || "") + '</b> · ' + esc(step.text || "");
        h += '</div>';
      });
      var plannerActions = trace.plannerActions || [];
      plannerActions.slice(0, 6).forEach(function(action){
        var binding = action.binding || {};
        h += '<div style="font-size:8px;color:var(--clr-dim);padding:1px 0 1px 8px">';
        h += esc(action.todoId || action.action || "planner_action");
        h += ' → ' + esc(action.executorId || "");
        if (binding.instanceId) h += ' · 实例 ' + esc(binding.instanceLabel || binding.instanceId);
        if (binding.actionKeyword) h += ' · action ' + esc(binding.actionKeyword);
        h += '</div>';
      });
    }

    var executors = output.runtimeExecutors ||
      (output.executors || []).filter(function(ex){ return ex.runtimeBinding; });
    h += '<div style="font-size:9px;font-weight:700;color:var(--clr-cyan);margin:5px 0 2px">可用执行器</div>';
    if (executors.length === 0) {
      h += '<div style="font-size:9px;color:var(--clr-red)">无 LaViC 实例动作执行器</div>';
    } else {
      executors.forEach(function(ex){
        h += '<div style="font-size:8px;color:var(--clr-mid);padding:1px 0">';
        h += '<b style="color:var(--clr-cyan)">' + esc(ex.executorId) + '</b>';
        h += ' · goal [' + esc((ex.handlesGoalTypes || []).join(",")) + ']';
        h += ' · todo [' + esc((ex.handlesTodoTypes || []).join(",")) + ']';
        h += ex.supportsExecuteTodo ? ' · executeTodo' : '';
        if (ex.runtimeBinding) {
          h += ' · 绑定 ' + esc(ex.runtimeBinding.instanceLabel || ex.runtimeBinding.instanceId || "");
          h += ' · action ' + esc(ex.runtimeBinding.actionKeyword || "");
          if (ex.runtimeBinding.actionKey) h += ' · key ' + esc(ex.runtimeBinding.actionKey);
          if (ex.runtimeBinding.source) h += ' · source ' + esc(ex.runtimeBinding.source);
          h += ex.runtimeBinding.poiCmd ? ' · PoiCmd' : '';
        }
        h += '</div>';
      });
    }

    var goalMappings = output.goalMappings || [];
    h += '<div style="font-size:9px;font-weight:700;color:var(--clr-amber);margin:5px 0 2px">Goal → Executor</div>';
    if (goalMappings.length === 0) {
      h += '<div style="font-size:9px;color:var(--clr-dim)">暂无 goal 映射</div>';
    } else {
      goalMappings.forEach(function(m){
        h += '<div style="font-size:8px;color:var(--clr-mid);padding:1px 0">';
        h += esc(m.goalId) + ' → <b style="color:' + (m.available ? 'var(--clr-green)' : 'var(--clr-red)') + '">' + esc(m.selectedExecutorId || "未匹配") + '</b>';
        if (m.candidateExecutorIds && m.candidateExecutorIds.length) h += ' · candidates [' + esc(m.candidateExecutorIds.join(",")) + ']';
        h += '</div>';
      });
    }

    var todoMappings = output.todoMappings || [];
    h += '<div style="font-size:9px;font-weight:700;color:var(--clr-purple);margin:5px 0 2px">TODO → Executor</div>';
    if (todoMappings.length === 0) {
      h += '<div style="font-size:9px;color:var(--clr-dim)">暂无 TODO 映射</div>';
    } else {
      todoMappings.slice(0, 8).forEach(function(m){
        h += '<div style="font-size:8px;color:var(--clr-mid);padding:1px 0">';
        h += esc(m.todoId) + ' <span style="color:' + todoStateColor(m.state) + '">' + esc(todoStateText(m.state)) + '</span> → ';
        h += '<b style="color:' + (m.executorAvailable ? 'var(--clr-green)' : 'var(--clr-red)') + '">' + esc(m.executorId) + '</b>';
        h += m.supportsExecuteTodo ? ' · direct' : '';
        if (m.runtimeBinding) h += ' · 实例 ' + esc(m.runtimeBinding.instanceLabel || m.runtimeBinding.instanceId || "");
        h += '</div>';
      });
    }
    h += '</div>';
    return h;
  }

  // ═══ RIGHT: Decision View ═══
  function buildBlackboard(data) {
    if (!data) return '<span class="empty-msg">Blackboard 暂无数据</span>';
    var plan = data.plan || {};
    var h = '';

    // ── 任务目标 ──
    h += '<div style="font-size:10px;font-weight:700;color:var(--clr-cyan);margin-bottom:4px">任务目标</div>';
    var goals = plan.goals || [];
    if (goals.length === 0) {
      h += '<div style="font-size:9px;color:var(--clr-dim)">暂无目标数据</div>';
    } else {
      goals.forEach(function(g){
        var stColor = g.state === 'active' ? 'var(--clr-green)' : g.state === 'satisfied' ? 'var(--clr-cyan)' : 'var(--clr-amber)';
        h += '<div style="margin-bottom:2px;display:flex;align-items:center;gap:4px">';
        h += '<span style="color:' + stColor + '">' + (g.state === 'active' ? '\u25CF ' : g.state === 'satisfied' ? '\u2713 ' : g.state === 'blocked' ? '\u2715 ' : '\u25CB ') + '</span>';
        h += '<span style="font-size:10px;font-weight:600">' + esc(String(g.id || g.type)) + '</span>';
        if (g.source === 'todo') h += '<span style="font-size:7px;color:var(--clr-purple);border:1px solid rgba(179,136,255,0.25);padding:0 3px;border-radius:3px">TODO</span>';
        if (g.todoState) h += '<span style="font-size:8px;color:' + todoStateColor(g.todoState) + '">' + esc(todoStateText(g.todoState)) + '</span>';
        h += '<span style="font-size:8px;color:var(--clr-dim);margin-left:auto">r' + esc(plan.revision) + '</span>';
        h += '</div>';
        if (g.executorId || g.title) {
          h += '<div style="font-size:8px;color:var(--clr-mid);margin:0 0 3px 14px;overflow:hidden;text-overflow:ellipsis;white-space:nowrap">';
          if (g.title) h += esc(String(g.title));
          if (g.executorId) h += ' · executor <b style="color:var(--clr-cyan)">' + esc(g.executorId) + '</b>';
          if (g.blockedReason) h += ' · <span style="color:var(--clr-amber)">' + esc(g.blockedReason) + '</span>';
          h += '</div>';
        }
        if (g.policy && Object.keys(g.policy).length > 0) {
          h += '<div style="font-size:8px;color:var(--clr-mid);margin-bottom:3px">' + esc(JSON.stringify(g.policy)).slice(0, 120) + '</div>';
        }
      });
    }

    // ── 慢决策状态 ──
    h += '<div style="font-size:10px;font-weight:700;color:var(--clr-amber);margin:6px 0 4px">慢决策</div>';
    h += buildSlowDecisionOutput(S.slowDecisionOutput);
    var patches = plan.recentPatches || [];
    if (patches.length > 0) {
      h += '<div style="font-size:9px;font-weight:700;color:var(--clr-green);margin:5px 0 2px">计划修订</div>';
      patches.forEach(function(p){
        h += '<div style="margin-bottom:2px;font-size:9px">';
        h += '<span style="color:var(--clr-green)">\u2713</span> ';
        h += esc(String(p.reason || "计划修订")).slice(0, 80);
        h += '<span style="color:var(--clr-dim);margin-left:4px">T' + esc(p.tickId) + '</span>';
        h += '</div>';
      });
    }

    // ── 统计摘要 ──
    h += '<div style="border-top:1px solid var(--border-subtle);margin-top:6px;padding-top:4px;font-size:8px;color:var(--clr-dim)">';
    h += '实体 ' + esc(data.entryCount) + ' · 版本 v' + esc(data.globalVersion);
    h += '</div>';

    return h;
  }

  function buildDecision(td) {
    if (!td) return '<div class="empty-msg">开局后选择一个 Tick 以查看决策过程</div>';

    var proposals = td.proposals || [];
    var reviewDecision = td.reviewDecision;
    var dispatchResult = td.dispatchResult;
    var h = '';
    h += buildSlowDecisionCard(S.session);
    h += buildLlmTraceCard(S.llmEntries || [], S.tickId);

    if (!proposals.length) {
      h += '<div class="disc-block"><div class="empty-msg">本 Tick 无 Agent 提案 — 等待世界状态变化</div></div>';
    } else {
      var agentOrder = []; var agentProps = {}; var seenAg = {};
      proposals.forEach(function(p){
        var aid = p.agentId;
        if (!seenAg[aid]) { seenAg[aid]=true; agentOrder.push(aid); agentProps[aid] = []; }
        agentProps[aid].push(p);
      });

      h += '<div class="disc-block">';
      agentOrder.forEach(function(aid, idx){
        var props = agentProps[aid];
        var kind = props[0].kind || 'custom';
        var role = props[0].role || '—';
        var icon = KI[kind] || KI.custom;

        h += '<div class="agent-disc" data-kind="' + esc(kind) + '">';

        h += '<div class="ad-header">';
        h += '<div class="ad-icon ki-' + esc(kind) + '">' + icon + '</div>';
        h += '<div class="ad-meta">';
        h += '<div class="ad-name">' + esc(aid) + '</div>';
        h += '<div class="ad-role">' + esc(role) + ' | ' + esc(kind) + '</div>';
        h += '</div></div>';

        var allConsumes = [];
        props.forEach(function(p){ (p.consumes||[]).forEach(function(c){ if(allConsumes.indexOf(c)<0) allConsumes.push(c); }); });
        if (allConsumes.length > 0) {
          h += '<div class="ad-direct">&larr; 接受上游: ';
          allConsumes.forEach(function(c, ci){ h += (ci>0?', ':'') + '<b>' + esc(c) + '</b>'; });
          h += '</div>';
        }

        props.forEach(function(p){
          if (p.rationale) {
            h += '<div class="ad-rationale">' + esc(p.rationale) + '</div>';
          }
          if (typeof p.confidence === 'number') {
            var cl = p.confidence >= 0.8 ? 'high' : p.confidence >= 0.5 ? 'med' : 'low';
            h += '<span class="ad-conf ' + cl + '">' + (p.confidence*100).toFixed(0) + '%</span>';
          }
          (p.commands||[]).forEach(function(cmd){
            var act = (cmd.payload||{}).action || cmd.name || '—';
            var params = (cmd.payload||{}).params || {};
            var tgt = params.targetId || '';
            h += '<span class="ad-cmd"><span class="cmd-act">' + esc(act) + '</span>' + (tgt?' <span class="cmd-tgt">&rarr;' + esc(tgt) + '</span>':'') + '</span>';
          });
          (p.artifacts||[]).forEach(function(art){
            h += '<span class="ad-art" title="' + esc(JSON.stringify(art)) + '">&rarr; ' + esc(art.type||'artifact') + (art.targetId?' ' + esc(art.targetId):'') + '</span>';
          });
        });

        h += '</div>'; // agent-disc

        if (idx < agentOrder.length - 1) {
          h += '<div class="flow-arrow">&#9660; 传给下游</div>';
        }
      });
      h += '</div>'; // disc-block
    }

    // Review
    if (reviewDecision) {
      var apprCount = (reviewDecision.approvedCommands||[]).length + (reviewDecision.approvedActions||[]).length;
      var rejCount = (reviewDecision.rejectedActions||[]).length;
      h += '<div class="flow-arrow">&#9660; 审核</div>';
      h += '<div class="review-block">';
      h += '<div class="rv-header">&#10003; 审核结果 (' + apprCount + ' ✓ | ' + rejCount + ' ✗)</div>';
      (reviewDecision.approvedCommands||[]).forEach(function(cmd){
        var act = (cmd.payload||{}).action || cmd.name || '—';
        h += '<div class="rv-item ok">&#10003; ' + esc(act) + '</div>';
      });
      (reviewDecision.approvedActions||[]).forEach(function(act){
        h += '<div class="rv-item ok">&#10003; ' + esc(act.type||act.commandId||'—') + '</div>';
      });
      (reviewDecision.rejectedActions||[]).forEach(function(rej){
        h += '<div class="rv-item ng">&#10007; ' + esc(rej.commandId||'—') + ' — ' + esc(rej.reason||'') + '</div>';
      });
      (reviewDecision.notes||[]).forEach(function(note){
        h += '<div class="rv-note">' + esc(note) + '</div>';
      });
      h += '</div>';
    }

    // Dispatch
    if (dispatchResult && dispatchResult.results && dispatchResult.results.length > 0) {
      var res = dispatchResult.results;
      var ok = res.filter(function(r){ return r.status==="accepted"||r.status==="APPLIED"; }).length;
      h += '<div class="flow-arrow">&#9660; 分发执行</div>';
      h += '<div class="dispatch-block">';
      h += '<div class="dp-header">&#9873; ' + ok + '/' + res.length + ' accepted</div>';
      res.forEach(function(r){
        var isOk = r.status==="accepted"||r.status==="APPLIED";
        h += '<div class="dp-item"><span class="' + (isOk?'ok':'ng') + '">' + (isOk?'&#10003;':'&#10007;') + '</span> ' + esc(r.commandId) + ' &rarr; ' + esc(r.status) + (r.handledBy?' by ' + esc(r.handledBy):'') + '</div>';
      });
      h += '</div>';
    }

    return h;
  }

  // ═══ Architecture View ═══
  function buildArchitecture() {
    var session = S.session;
    var arch = session && session.architecture ? session.architecture : null;
    var slow = session && session.slowDecision ? session.slowDecision : null;

    if (!arch) {
      return '<div class="empty-msg">架构数据不可用 — 请确认后端返回 architecture 字段</div>';
    }

    var strategy = arch.strategy || '—';
    var bbVersion = arch.blackboardVersion != null ? arch.blackboardVersion : 0;
    var msgCount = arch.messageCount != null ? arch.messageCount : 0;
    var poolSize = arch.agentPoolSize != null ? arch.agentPoolSize : 0;
    var poolActive = arch.agentPoolActive != null ? arch.agentPoolActive : 0;

    var h = '';

    // Strategy card
    h += '<div class="arch-section">';
    h += '<div class="arch-strategy-card">';
    h += '<span class="arch-strat-name">' + esc(strategy) + '</span>';
    h += '<span class="arch-strat-type">Active</span>';
    h += '</div>';
    h += '</div>';

    // Tick summary
    h += '<div class="arch-section">';
    h += '<div class="arch-tick-label bb" style="font-size:9px;font-weight:700;margin-bottom:6px;letter-spacing:0.5px;color:var(--clr-mid)">TICK SUMMARY</div>';
    h += '<div class="arch-ticks-grid">';
    h += '<div class="arch-tick-card">';
    h += '<div class="arch-tick-label bb">BLACKBOARD VERSION</div>';
    h += '<div class="arch-tick-val bb-val">v' + esc(bbVersion) + '</div>';
    h += '</div>';
    h += '<div class="arch-tick-card">';
    h += '<div class="arch-tick-label mb">PENDING MESSAGES</div>';
    h += '<div class="arch-tick-val mb-val">' + esc(msgCount) + '</div>';
    h += '</div>';
    h += '</div>';
    h += '</div>';

    // Agent pool
    h += '<div class="arch-section">';
    h += '<div class="arch-pipeline">';
    h += '<div class="arch-pipeline-title">AGENT POOL (' + esc(poolActive) + '/' + esc(poolSize) + ' active)</div>';
    h += '<div class="pipeline-row">';
    for (var i = 0; i < poolSize; i++) {
      var active = (arch.agentStates && arch.agentStates[i] && arch.agentStates[i].active) || i < poolActive;
      var label = (arch.agentStates && arch.agentStates[i] && arch.agentStates[i].name) || ('Agent ' + i);
      h += '<div class="pipeline-agent ' + (active ? 'active' : 'idle') + '">';
      h += '<span class="pl-dot"></span>' + esc(label);
      h += '</div>';
    }
    if (poolSize === 0) {
      h += '<span style="font-size:9px;color:var(--clr-dim)">无 Agent</span>';
    }
    h += '</div>';
    h += '</div>';
    h += '</div>';

    // Fast / Slow lane
    h += '<div class="arch-section">';
    h += '<div class="arch-pipeline-title" style="margin-bottom:6px">DECISION LANES</div>';
    h += '<div class="lane-group">';
    h += '<div class="lane-card">';
    h += '<div class="lane-title fast">FAST LANE</div>';
    h += '<span class="lane-status ' + (poolActive > 0 ? 'fast-active' : 'idle') + '">' + (poolActive > 0 ? 'ACTIVE' : 'IDLE') + '</span>';
    h += '</div>';
    h += '<div class="lane-card">';
    h += '<div class="lane-title slow">SLOW LANE (LLM)</div>';
    var slowStatus = slow ? slow.status : 'idle';
    var slowCls = slowStatus === 'running' ? 'slow-active' : slowStatus === 'completed' ? 'slow-active' : 'idle';
    h += '<span class="lane-status ' + slowCls + '">' + slowStatus.toUpperCase() + '</span>';
    h += '</div>';
    h += '</div>';
    h += '</div>';

    return h;
  }

  // Update architecture bar
  function updateArchitectureBar(session) {
    var arch = session && session.architecture ? session.architecture : null;
    if (!arch) {
      E("archStrategy").textContent = '—';
      E("archBbVersion").textContent = 'v0';
      E("archBbEntries").textContent = '0';
      E("archMsgCount").textContent = '0';
      E("archAgents").textContent = '0/0';
      return;
    }
    E("archStrategy").textContent = arch.strategy || '—';
    E("archBbVersion").textContent = 'v' + (arch.blackboardVersion != null ? arch.blackboardVersion : 0);
    E("archBbEntries").textContent = arch.blackboardEntryCount != null ? arch.blackboardEntryCount : (arch.messageCount != null ? Math.max(0, arch.messageCount - 1) : 0);
    E("archMsgCount").textContent = arch.messageCount != null ? arch.messageCount : 0;
    var poolSize = arch.agentPoolSize != null ? arch.agentPoolSize : 0;
    var poolActive = arch.agentPoolActive != null ? arch.agentPoolActive : 0;
    E("archAgents").textContent = poolActive + '/' + poolSize;
  }

  // Render architecture tab if it is visible
  function renderArchitectureIfActive() {
    var archTab = document.querySelector('.tab-panel#tab-architecture');
    if (archTab && archTab.classList.contains('active')) {
      E("architectureBody").innerHTML = buildArchitecture();
    }
  }

  // ═══ Tick Strip ═══
  var TICK_PAGE_SIZE = 40;
  var S_PAGE = 0;
  function buildTickStrip(ticks, selectedId) {
    var timeline = formatTickTimeline(ticks);
    if (!timeline.length) return '<span class="empty-msg" style="padding:0 8px;font-size:9px">暂无 Tick</span>';
    var sorted = timeline.slice().sort(function(a,b){ return a.tickId - b.tickId; });
    var total = sorted.length;
    var pages = Math.ceil(total / TICK_PAGE_SIZE);
    if (S_PAGE >= pages) S_PAGE = Math.max(0, pages - 1);

    var start = S_PAGE * TICK_PAGE_SIZE;
    var end = Math.min(start + TICK_PAGE_SIZE, total);
    var page = sorted.slice(start, end);

    // Update pagination UI
    var pi = E("pgInfo");
    if (pi) pi.textContent = (S_PAGE + 1) + '/' + pages;
    var pb = E("pgPrev");
    if (pb) pb.disabled = S_PAGE <= 0;
    var pn = E("pgNext");
    if (pn) pn.disabled = S_PAGE >= pages - 1;

    var h = '';
    page.forEach(function(t){
      var cur = t.tickId === selectedId;
      var cls = 'idle';
      if (t.approvedCommandCount > 0) cls = 'has-cmd';
      else if (t.proposalCount > 0) cls = 'has-prop';
      h += '<div class="tick-chip ' + cls + (cur?' current':'') + '" data-tick="' + t.tickId + '" title="T' + t.tickId + ': P' + (t.proposalCount||0) + ' C' + (t.dispatchCount||0) + '">' + t.tickId + '</div>';
    });
    return h;
  }

  // ═══ Main Refresh ═══
  async function refresh() {
    if (S.resetting) return;
    try {
      var bound = await g("/api/runtime/legacy-factions");
      S.legacyBound = !!bound.battleRunId;
      if (S.legacyBound) S.sig = bound.recordSig;
      if (!S.legacyBound && S.awaitingFreshBinding) {
        E("btnBindFaction").disabled = false;
        E("btnStart").disabled = true;
        E("btnStartDecision").disabled = true;
        return;
      }
      var sessionsData = S.legacyBound ? { sessions: (bound.factions || []).filter(function(f){ return !!f.scope; }).flatMap(function(f){
        return (f.sessions || []).map(function(s){ return Object.assign({}, s, { factionId: f.factionId, factionName: f.displayName }); });
      }) } : await g("/api/runtime/sessions");
      var sessions = sessionsData.sessions || [];
      var sel = E("selSession");
      var curVal = sel.value;
      sel.innerHTML = '<option value="">自动选择</option>';
      sessions.forEach(function(s){
        var value = S.legacyBound ? s.factionId : s.recordSig;
        var label = S.legacyBound ? (s.factionName || s.factionId) + ' · ' + s.recordSig : s.recordSig;
        sel.innerHTML += '<option value="' + esc(value) + '">' + esc(label) + ' [' + (s.workflow||'?') + '] T' + (s.tickId||0) + '</option>';
      });
      if (curVal && sessions.some(function(s){ return (S.legacyBound ? s.factionId : s.recordSig) === curVal; })) sel.value = curVal;

      if (S.legacyBound && !S.factionId) {
        var firstBound = (bound.factions || []).find(function(f){ return !!f.scope; });
        if (firstBound) S.factionId = firstBound.factionId;
      }
      if (S.legacyBound) {
        var factionSelect = E("selFaction");
        factionSelect.innerHTML = '<option value="">— 选择阵营 —</option>';
        (bound.factions || []).forEach(function(f){ factionSelect.innerHTML += '<option value="' + esc(f.factionId) + '">' + esc(f.displayName) + (f.scope ? ' [已绑定]' : '') + '</option>'; });
        var selectedFaction = (bound.factions || []).find(function(f){ return f.factionId === S.factionId; });
        E("btnBindFaction").disabled = !!(selectedFaction && selectedFaction.scope);
        E("btnStart").disabled = !selectedFaction || !selectedFaction.scope;
        E("btnStartDecision").disabled = !selectedFaction || !selectedFaction.scope || !selectedFaction.sessions.length;
        if (selectedFaction) {
          E("bdgFaction").textContent = '阵营: ' + selectedFaction.displayName + ' · 本方实例 ' + selectedFaction.instanceCount +
            (selectedFaction.workspaceVersion ? ' · WS ' + selectedFaction.workspaceVersion.slice(0, 8) : '');
          E("bdgFaction").className = "header-badge running";
          E("selFaction").value = S.factionId;
          sel.value = S.factionId;
        }
        if (!selectedFaction || !selectedFaction.sessions.length) {
          S.legacySessionAvailable = false;
          S.session = null; S.ticks = []; S.tickDetail = null; S.decisionFlow = null; S.modelUsage = null; S.blackboard = null;
          E("blackboardBody").innerHTML = '<span class="empty-msg">等待本方会话</span>';
          E("bdgStatus").innerHTML = '<span class="status-dot idle"></span>阵营已绑定 · 实时观测';
          E("txtFinalGoal").readOnly = true;
          E("btnSaveFinalGoal").disabled = true;
          await fetchWorldState();
          return;
        }
        S.legacySessionAvailable = true;
      }
      if (!S.legacyBound && !S.sig && sessions.length > 0) {
        var run = sessions.filter(function(s){ return s.status==="running"; });
        S.sig = run.length>0 ? run[0].recordSig : sessions[0].recordSig;
        sel.value = S.sig;
      }

      if (!S.sig) {
        E("bdgStatus").className = "header-badge idle";
        try {
          var st = await g("/api/runtime/status");
          var sc = st.scenarios || [];
          if (sc.length > 0) {
            S.sig = sc[0].recordSig;
            sel.innerHTML = '<option value="' + esc(S.sig) + '">' + esc(S.sig) + ' [未启动]</option>';
            sel.value = S.sig;
            E("bdgStatus").className = "header-badge idle";
            E("bdgStatus").innerHTML = '<span class="status-dot idle"></span>想定已加载';
          } else {
            E("bdgStatus").className = "header-badge idle";
            E("bdgStatus").innerHTML = '<span class="status-dot idle"></span>等待想定';
            return;
          }
        } catch(e) {
          E("bdgStatus").className = "header-badge idle";
          E("bdgStatus").innerHTML = '<span class="status-dot idle"></span>等待...';
          return;
        }
      }

      var sig = S.sig;
      var rs = encodeURIComponent(sig);
      var selectedFactionId = S.factionId;
      var base = S.legacyBound ? factionApi("") : "/api/runtime/sessions/" + rs;
      var debugSig = S.legacyBound ? JSON.stringify([sig, bound.battleRunId, S.factionId]) : sig;
      var [session, ticksData, llmData, slowDecisionData, executorData, decisionFlow, modelUsage] = await Promise.all([
        g(base + "/state"),
        g(base + "/ticks?limit=50"),
        g("/api/runtime/debug/llm?recordSig=" + encodeURIComponent(debugSig) + (S.legacyBound ? "&factionId=" + encodeURIComponent(S.factionId) : "") + "&limit=12").catch(function(){ return { entries: [] }; }),
        g(base + "/slow-decision").catch(function(){ return null; }),
        g(base + "/executors").catch(function(){ return null; }),
        S.legacyBound ? g(base + "/decision-flow?limit=20").catch(function(){ return null; }) : Promise.resolve(null),
        S.legacyBound ? g(base + "/model-usage").catch(function(){ return null; }) : Promise.resolve(null)
      ]);
      if (S.legacyBound && selectedFactionId !== S.factionId) return;
      S.session = session;
      var finalGoal = session.taskGoalRuntime && session.taskGoalRuntime.globalGoals && session.taskGoalRuntime.globalGoals[0];
      if (finalGoal && document.activeElement !== E("txtFinalGoal")) E("txtFinalGoal").value = finalGoal.source === "workspace" && /^Runtime mission /.test(finalGoal.objective || "") ? "" : finalGoal.objective || "";
      var decisionClosed = session.decisionPhase === "completed" || Boolean(finalGoal && finalGoal.executionReport);
      E("txtFinalGoal").readOnly = !S.legacyBound || session.decisionPhase === "deciding" || decisionClosed;
      E("btnSaveFinalGoal").disabled = !S.legacyBound || session.decisionPhase === "deciding" || decisionClosed;
      E("btnStartDecision").disabled = S.legacyBound && (!finalGoal || finalGoal.source !== "manual" || session.decisionPhase === "deciding" || decisionClosed);
      S.ticks = (ticksData.ticks||[]).sort(function(a,b){ return b.tickId - a.tickId; });
      S.llmEntries = llmData.entries || [];
      S.slowDecisionOutput = slowDecisionData;
      S.executorState = executorData;
      S.decisionFlow = decisionFlow;
      S.modelUsage = modelUsage;
      updateFinalReportModule();

      if ((!S.tickId && S.ticks.length > 0) || S.autoFollow) {
        S.tickId = S.ticks.length ? S.ticks[0].tickId : null;
      }
      if (!S.tickId) S.tickDetail = null;

      // Populate tick selector
      var tickSel = E("selTick");
      tickSel.innerHTML = '<option value="">最新 Tick</option>';
      var sortedTicks = S.ticks.slice().sort(function(a,b){ return b.tickId - a.tickId; });
      sortedTicks.forEach(function(t){
        tickSel.innerHTML += '<option value="' + t.tickId + '"' + (t.tickId===S.tickId?' selected':'') + '>#' + t.tickId + ' (P:' + (t.proposalCount||0) + ' C:' + (t.dispatchCount||0) + ')</option>';
      });

      // Fetch tick detail
      if (S.tickId) {
        try {
          S.tickDetail = await g(base + "/ticks/" + S.tickId);
        } catch(e) { S.tickDetail = null; }
      }

      // Render GAEA-285 command room
      var td = S.tickDetail;
      renderCommandRoom(td);
      if (shouldRenderLiveWorldState()) {
        fetchWorldState().catch(function(){});
      }
      var ph = td ? phaseOf(td) : P[0];
      E("decPhase").textContent = ph.label;

      E("tickStrip").innerHTML = buildTickStrip(S.ticks, S.tickId);

      // Blackboard fetch
      if (sig) {
        try {
          var bbData = await g(base + "/blackboard");
          S.blackboard = bbData;
          E("blackboardBody").innerHTML = buildBlackboard(bbData);
        } catch(e) {
          S.blackboard = null;
          E("blackboardBody").innerHTML = '<span class="empty-msg">Blackboard 不可用</span>';
        }
      }

      // Architecture
      updateArchitectureBar(session);
      renderArchitectureIfActive();

      // Header
      var st = session.status||"idle";
      var cpDown = session.cpReachable === false;
      var cls = "header-badge " + (st==="running"&&cpDown?"idle":st==="running"?"running":st==="stopped"?"stopped":"idle");
      var dotCls = st==="running"&&cpDown?"idle":st==="running"?"active":st==="stopped"?"stopped":"idle";
      var label = st==="running"?"运行中":st==="stopped"?"已停止":"就绪";
      if (st === "running" && session.decisionPhase !== "deciding") label = "观察中";
      if (st === "running" && S.legacyBound && session.decisionPhase !== "deciding")
        label = finalGoal && finalGoal.source === "manual" ? "观察中 · 点击开始决策" : "观察中 · 先保存最终目标";
      if (st === "running" && session.decisionPhase === "deciding") label = "决策中";
      if (st === "running" && session.decisionPhase === "completed") label = "决策完成";
      E("bdgStatus").className = cls;
      var recovery = session.controlPlaneRecovery || {};
      var recoveryLabel = '等待 CP 重连 · 状态已保留';
      if (cpDown && recovery.retryDelayMs) recoveryLabel += ' · ' + Math.round(recovery.retryDelayMs / 1000) + 's';
      E("bdgStatus").innerHTML = '<span class="status-dot ' + dotCls + '"></span>' + (cpDown?recoveryLabel:label);
      E("bdgStatus").title = cpDown && recovery.nextRetryAt ? '下次重试：' + recovery.nextRetryAt : '';
      E("bdgTick").innerHTML = 'Tick: ' + esc(session.tickId||'—');

      // Wire tick chips
      document.querySelectorAll(".tick-chip").forEach(function(chip){
        chip.onclick = function(){
          S.tickId = Number(this.getAttribute("data-tick"));
          E("selTick").value = String(S.tickId);
          refresh();
        };
      });

    } catch(e) {
      if (String(e.message || e) === "401") E("bdgStatus").textContent = "API 需要管理凭据 · 点击页头「凭据」";
    }
  }

  // Pagination buttons
  E("pgPrev").onclick = function(){
    if (S_PAGE > 0) { S_PAGE--; E("tickStrip").innerHTML = buildTickStrip(S.ticks, S.tickId); wireTickChips(); }
  };
  E("pgNext").onclick = function(){
    var pages = Math.ceil(S.ticks.length / TICK_PAGE_SIZE);
    if (S_PAGE < pages - 1) { S_PAGE++; E("tickStrip").innerHTML = buildTickStrip(S.ticks, S.tickId); wireTickChips(); }
  };
  function wireTickChips() {
    document.querySelectorAll(".tick-chip").forEach(function(chip){
      chip.onclick = function(){
        S.tickId = Number(this.getAttribute("data-tick"));
        E("selTick").value = String(S.tickId);
        refresh();
      };
    });
  }

  // ═══ Live World State ═══
  function shouldRenderLiveWorldState() {
    if (!S.sig || autoPlaying) return false;
    if (S.autoFollow) return true;
    return !S.session || S.session.status !== "running" || !S.tickId;
  }

  function liveWorldContactFingerprint(wsData) {
    function contactKey(value) {
      value = value || {};
      var position = positionOf(value);
      return [
        value.targetId || value.entityId || value.canonicalTargetId || value.trackId || value.id || "",
        value.lastUpdateTick != null ? value.lastUpdateTick : (value.lastSeenTick != null ? value.lastSeenTick : (value.tickId != null ? value.tickId : "")),
        value.targetRole || "",
        value.identityStatus || "",
        value.affiliation || "",
        value.discoveryStatus || "",
        value.engineStatus || "",
        value.effectState || value.effect || value.state || "",
        position ? position.lon : "",
        position ? position.lat : "",
        position ? position.hgt : "",
      ].join(":");
    }
    var terminalEvents = (wsData.recentEvents || []).filter(function(event){
      return isGloballyTerminalDiscoveredTargetRecord(Object.assign({}, eventPayload(event), event || {}));
    });
    return [
      (wsData.targets || []).map(contactKey).sort().join(","),
      (wsData.tracks || []).map(contactKey).sort().join(","),
      terminalEvents.map(contactKey).sort().join(","),
    ].join("|");
  }

  async function fetchWorldState() {
    if (!shouldRenderLiveWorldState()) return;
    if (S.worldPolling) return;
    S.worldPolling = true;
    try {
      var rs = encodeURIComponent(S.sig);
      var executorRequest = S.legacyBound && !S.legacySessionAvailable
        ? Promise.resolve(null)
        : g(activeApi("/api/runtime/sessions/" + rs + "/executors", "/executors")).catch(function(){ return null; });
      var results = await Promise.all([
        g(activeApi("/api/runtime/world-state?recordSig=" + rs, "/world-state")),
        executorRequest,
      ]);
      var wsData = results[0];
      var executorData = results[1];
      if (wsData.error) return;
      if (executorData && !executorData.error) {
        S.executorState = executorData;
      } else if (wsData.executorState) {
        S.executorState = wsData.executorState;
      }
      var wes = wsData.worldEventState || {};
      var renderKey = [
        S.sig,
        wsData.tickId || "",
        wsData.simTime || "",
        (wsData.platforms || []).length,
        (wsData.targets || []).length,
        (wsData.tracks || []).length,
        (wsData.recentEvents || []).length,
        wes.rawCount || 0,
        wes.displayCount || 0,
        S.executorState && S.executorState.catalogVersion || "",
        S.executorState && S.executorState.executors && S.executorState.executors.length || 0,
        liveWorldContactFingerprint(wsData),
      ].join("|");
      if (renderKey === S.lastWorldRenderKey && S.worldRenderSource === "live") return;
      S.lastWorldRenderKey = renderKey;
      var td = { tickId: null, snapshot: wsData };
      renderCommandRoom(td, "live");
      if (wsData.platforms && wsData.platforms.length > 0) {
        E("bdgSim").style.display = '';
        E("bdgSim").textContent = 'P:' + wsData.platforms.length + ' T:' + ((wsData.targets||[]).length + (wsData.tracks||[]).length);
        E("bdgSim").style.color = 'var(--clr-green)';
      }
    } catch(e) { /* silently ignore polling failures */ }
    finally { S.worldPolling = false; }
  }

  // ═══ Auto-Play ═══
  var autoPlaying = false;
  E("btnAutoPlay").onclick = function(){
    autoPlaying = !autoPlaying;
    if (autoPlaying) {
      E("btnAutoPlay").textContent = '\u23F8 停止';
      E("btnAutoPlay").classList.add('playing');
      var tickIdx = 0;
      function advance() {
        if (!autoPlaying) return;
        var sorted = S.ticks.slice().sort(function(a,b){ return a.tickId - b.tickId; });
        if (sorted.length === 0) { S.autoTimer = setTimeout(advance, 1000); return; }
        if (tickIdx >= sorted.length) tickIdx = 0;
        S.tickId = sorted[tickIdx].tickId;
        E("selTick").value = String(S.tickId);
        refresh().then(function(){
          tickIdx++;
          S.autoTimer = setTimeout(advance, 2000);
        });
      }
      advance();
    } else {
      E("btnAutoPlay").textContent = '\u25B6 自动';
      E("btnAutoPlay").classList.remove('playing');
      if (S.autoTimer) { clearTimeout(S.autoTimer); S.autoTimer = null; }
    }
  };

  // ═══ LLM Config ═══
  async function loadLLMConfig() {
    try {
      S.llmConfig = await g("/api/runtime/config");
      populateConfigForm(S.llmConfig);
    } catch(e) { /* ignore */ }
  }

  // ═══ Workspace Loader ═══
  async function discoverFactions() {
    var results = await Promise.all([g("/api/runtime/battles/setup/detect"), g("/api/runtime/battles/setup").catch(function(){ return {}; })]);
    var detection = results[0], setup = results[1];
    var groups = (detection.groups || []).filter(function(group){ return group.groupName !== 'static'; });
    var group = groups.find(function(item){ return item.groupName === S.sig; }) || (groups.length === 1 ? groups[0] : null);
    if (!group) throw new Error("未能唯一识别当前动态引擎组，请确认已加载的想定与引擎连接。");
    S.sig = group.groupName;
    var connection = { hubUrl: group.hubUrl, hubManagerUrl: group.hubManagerUrl,
      lavicBaseUrl: setup.connection && setup.connection.lavicBaseUrl || "http://127.0.0.1:7982" };
    if (group.wsUrl) connection.wsUrl = group.wsUrl;
    var response = await apiFetch("/api/runtime/battles/setup/inspect", {
      method: "POST", headers: {"Content-Type":"application/json"}, body: JSON.stringify(connection),
    });
    var report = await response.json();
    if (!response.ok) throw new Error(report.message || report.error || "引擎阵营读取失败");
    S.detectedConnection = connection;
    S.detectedFactions = (report.factions || []).filter(function(f){ return f.factionId && f.engineIffCodes && f.engineIffCodes.length; });
    var selector = E("selFaction");
    selector.innerHTML = '<option value="">— 选择阵营 —</option>';
    S.detectedFactions.forEach(function(f){ selector.innerHTML += '<option value="' + esc(f.factionId) + '">' + esc(f.displayName) + ' (' + f.instanceCount + ')</option>'; });
    if (S.detectedFactions.length === 1) selector.value = S.detectedFactions[0].factionId;
    if (!S.detectedFactions.length) throw new Error("没有可确认阵营；请检查实例 campSig、实时 iffcode 与 LaViC 实例关联。");
    return report;
  }

  async function bindFaction() {
    var factionId = E("selFaction").value;
    var workspacePath = S.workspacePath || E("selWorkspace").selectedOptions[0]?.getAttribute("data-path");
    if (!factionId || !workspacePath || !S.sig) { alert("请先加载 workspace 并选择阵营。"); return; }
    var button = E("btnBindFaction"); button.disabled = true;
    try {
      if (!S.detectedFactions.length && !S.legacyBound) await discoverFactions();
      var endpoint = S.legacyBound ? "/api/runtime/legacy-factions/add" : "/api/runtime/legacy-factions/bind";
      var body = S.legacyBound ? { factionId: factionId, workspacePath: workspacePath } : {
        recordSig: S.sig, workspacePath: workspacePath,
        connection: S.detectedConnection,
        factions: S.detectedFactions.map(function(f){ return { factionId: f.factionId, displayName: f.displayName, engineIffCodes: f.engineIffCodes }; }),
        factionWorkspaces: [{ factionId: factionId, workspacePath: workspacePath }],
      };
      var response = await apiFetch(endpoint, { method: "POST", headers: {"Content-Type":"application/json"}, body: JSON.stringify(body) });
      var result = await response.json();
      if (!response.ok || result.error) throw new Error(result.message || result.error || "阵营绑定失败");
      S.legacyBound = true; S.awaitingFreshBinding = false; S.factionId = factionId; S.tickId = null;
      loadWorkspaceList();
      refresh();
    } catch(e) { alert("阵营绑定失败: " + (e.message || e)); }
    finally { button.disabled = S.legacyBound && S.factionId === factionId; }
  }

  async function loadWorkspaceList() {
    try {
      var workspaces = await g("/api/runtime/workspaces");
      var sel = E("selWorkspace");
      var selectedPath = S.workspacePath;
      sel.innerHTML = '<option value="">— 选择 Agent workspace —</option>';
      (workspaces || []).forEach(function(ws){
        sel.innerHTML += '<option value="' + esc(ws.recordSig) + '" data-path="' + esc(ws.workspacePath) + '">' + esc(ws.name) + '</option>';
      });
      if (selectedPath) {
        var matching = Array.from(sel.options).find(function(option){ return option.getAttribute("data-path") === selectedPath; });
        if (matching) sel.value = matching.value;
      }
    } catch(e) { /* ignore */ }
  }

  async function resolveWorkspaceRecordSig(templateRecordSig) {
    try {
      var detected = await g("/api/runtime/control-plane/detect");
      if (
        detected &&
        detected.detected &&
        !detected.isStaticGroup &&
        detected.groupName
      ) {
        return detected.groupName;
      }
    } catch(e) { /* fall back to the workspace template id */ }
    return templateRecordSig;
  }

  E("selWorkspace").onchange = async function(){
    var opt = this.selectedOptions[0];
    if (!opt || !opt.value) return;
    var workspacePath = opt.getAttribute("data-path");
    S.workspacePath = workspacePath;
    this.disabled = true;
    try {
      if (!S.legacyBound) {
        S.sig = await resolveWorkspaceRecordSig("");
        S.tickId = null;
        await discoverFactions();
      }
      E("bdgStatus").className = "header-badge idle";
      E("bdgStatus").innerHTML = '<span class="status-dot idle"></span>已选择 workspace · 待绑定加载';
    } catch(e) {
      E("bdgFaction").textContent = "阵营: " + (e.message || e);
      alert("引擎想定检测失败: " + (e.message||e));
    } finally {
      this.disabled = false;
    }
  };

  function populateConfigForm(cfg) {
    if (!cfg) return;
    // Provider toggle
    var provider = cfg.provider || "mock";
    var btns = E("cfgProvider").querySelectorAll("button");
    btns.forEach(function(b){
      b.classList.toggle("active", b.getAttribute("data-val") === provider);
    });
    E("cfgPlanner").value = cfg.planner || "mock-planner";
    E("cfgReviewer").value = cfg.reviewer || "mock-reviewer";
    E("cfgBaseUrl").value = cfg.baseUrl || "https://api.openai.com/v1";
    E("cfgApiKey").value = "";
    E("cfgApiKey").dataset.masked = cfg.apiKeyMasked || "";
    E("cfgApiKey").placeholder = cfg.apiKeyConfigured
      ? "已配置，留空则不修改"
      : "输入 API Key...";
    E("cfgTemperature").value = cfg.temperature != null ? cfg.temperature : 0.2;
    updateLlmBadge(cfg);
    updateModeButtons(cfg);
  }
  function updateLlmBadge(cfg) {
    var bdg = E("bdgLlm");
    var isLive = cfg && cfg.provider === "openai-compatible";
    bdg.className = "llm-badge" + (isLive ? " live" : "");
    bdg.textContent = (cfg ? cfg.provider : "—") + " | " + (cfg ? (cfg.planner||"—") : "—");
  }
  function updateModeButtons(cfg) {
    var provider = cfg && cfg.provider ? cfg.provider : "mock";
    var nextLabel = provider === "openai-compatible" ? "切到 mock" : "切到 LLM";
    E("btnToggleMode").textContent = nextLabel;
    E("btnToggleSaveConfig").textContent = nextLabel + "并保存";
  }
  async function saveLLMConfig() {
    try {
      if (!S.llmConfig) {
        await loadLLMConfig();
      }
      var activeProvider = E("cfgProvider").querySelector(".active");
      if (!activeProvider) throw new Error("请选择 LLM Provider");
      var provider = activeProvider.getAttribute("data-val");
      var body = {
        provider: provider,
        planner: E("cfgPlanner").value.trim(),
        reviewer: E("cfgReviewer").value.trim(),
        baseUrl: E("cfgBaseUrl").value.trim(),
        temperature: Number(E("cfgTemperature").value),
      };
      var apiKey = E("cfgApiKey").value.trim();
      var maskedApiKey = E("cfgApiKey").dataset.masked || "";
      if (apiKey && apiKey !== maskedApiKey) body.apiKey = apiKey;
      var response = await apiFetch("/api/runtime/config", {
        method: "PUT",
        headers: {"Content-Type": "application/json"},
        body: JSON.stringify(body),
      });
      var result = await response.json();
      if (!response.ok || result.error) {
        throw new Error(result.error || ("HTTP " + response.status));
      }
      S.llmConfig = result;
      updateLlmBadge(result);
      populateConfigForm(result);
      E("bdgLlm").textContent = provider + " | " + (result.planner||body.planner);
      updateModeButtons(result);
      return result;
    } catch(e) {
      alert("保存配置失败: " + (e.message||e));
      throw e;
    }
  }
  async function switchLLMModeAndSave() {
    try {
      if (!S.llmConfig) {
        await loadLLMConfig();
      }
      var currentProvider = S.llmConfig && S.llmConfig.provider === "openai-compatible"
        ? "openai-compatible"
        : "mock";
      var nextProvider = currentProvider === "openai-compatible" ? "mock" : "openai-compatible";
      if (nextProvider === "openai-compatible" && !(S.llmConfig && S.llmConfig.apiKeyConfigured) && !E("cfgApiKey").value.trim()) {
        E("config-panel").classList.add("open");
        alert("切到 LLM 前需要先填写并保存 API Key。");
        return;
      }
      E("cfgProvider").querySelectorAll("button").forEach(function(b){
        b.classList.toggle("active", b.getAttribute("data-val") === nextProvider);
      });
      await saveLLMConfig();
    } catch(e) {
      // saveLLMConfig already shows the failure reason.
    }
  }
  E("btnSaveConfig").onclick = saveLLMConfig;
  E("btnToggleMode").onclick = switchLLMModeAndSave;
  E("btnToggleSaveConfig").onclick = switchLLMModeAndSave;
  E("btnResetConfig").onclick = function(){
    E("cfgPlanner").value = "mock-planner";
    E("cfgReviewer").value = "mock-reviewer";
    E("cfgBaseUrl").value = "https://api.openai.com/v1";
    E("cfgApiKey").value = "";
    E("cfgTemperature").value = "0.2";
    E("cfgProvider").querySelectorAll("button").forEach(function(b){
      b.classList.toggle("active", b.getAttribute("data-val") === "mock");
    });
  };
  E("btnPingLLM").onclick = async function(){
    var btn = this;
    var resultEl = E("pingResult");
    btn.disabled = true;
    resultEl.textContent = '测试中...';
    resultEl.style.color = 'var(--clr-amber)';
    try {
      var result = await apiFetch("/api/runtime/llm/test", { method: "POST" }).then(function(r){ return r.json(); });
      if (result.ok) {
        resultEl.textContent = '\u2713 成功: ' + result.latencyMs + 'ms (' + (result.model||'?') + ')';
        resultEl.style.color = 'var(--clr-green)';
      } else {
        resultEl.textContent = '\u2717 失败: ' + (result.error || '未知错误');
        resultEl.style.color = 'var(--clr-red)';
      }
    } catch(e) {
      resultEl.textContent = '\u2717 请求失败: ' + (e.message||e);
      resultEl.style.color = 'var(--clr-red)';
    } finally {
      btn.disabled = false;
    }
  };
  // Provider toggle
  E("cfgProvider").querySelectorAll("button").forEach(function(btn){
    btn.onclick = function(){
      E("cfgProvider").querySelectorAll("button").forEach(function(b){ b.classList.remove("active"); });
      this.classList.add("active");
    };
  });
  // Show/hide API key
  E("btnShowKey").onclick = function(){
    var inp = E("cfgApiKey");
    inp.type = inp.type === "password" ? "text" : "password";
  };

  // ═══ Session Start / Stop ═══
  async function startSession() {
    if (!S.sig) {
      alert("没有可用的想定会话。请先确保想定已加载。");
      return;
    }
    var btn = E("btnStart");
    btn.disabled = true;
    btn.textContent = "接入中...";
    try {
      if (!S.legacyBound || !S.factionId) { alert("请先选择 workspace 和阵营，并点击绑定阵营。"); return; }
      var response = await apiFetch(factionApi("/start"), {
        method: "POST",
        headers: {"Content-Type": "application/json"},
        body: JSON.stringify({ autoWorldTick: true, autoDecision: false, freshBattle: true }),
      });
      var result = await response.json();
      if (!response.ok || result.error || result.code) throw new Error(result.message || result.error || result.code || String(response.status));
      refresh();
    } catch(e) {
      alert("接入失败: " + (e.message||e));
    } finally {
      btn.disabled = false;
      btn.innerHTML = "&#9654; 接入想定";
    }
  }
  async function startDecision() {
    if (!S.sig) {
      alert("没有可用的想定会话。请先确保想定已加载。");
      return;
    }
    var btn = E("btnStartDecision");
    btn.disabled = true;
    btn.textContent = "决策中...";
    try {
      if (!S.legacyBound || !S.factionId) { alert("请先绑定阵营并接入想定。"); return; }
      var response = await apiFetch(factionApi("/start-decision"), {
        method: "POST",
        headers: {"Content-Type": "application/json"},
        body: JSON.stringify({ runOnce: true }),
      });
      var result = await response.json();
      if (!response.ok || result.error || result.code) throw new Error(result.message || result.error || result.code || String(response.status));
      refresh();
    } catch(e) {
      alert("开始决策失败: " + (e.message||e));
    } finally {
      btn.disabled = false;
      btn.innerHTML = "&#9654; 开始决策";
    }
  }
  async function saveFinalGoal() {
    if (!S.legacyBound || !S.factionId) { alert("请先绑定阵营并接入想定。"); return; }
    var objective = E("txtFinalGoal").value.trim();
    if (!objective) { alert("请输入本方最终目标。"); return; }
    var response = await apiFetch(factionApi("/final-goal"), { method: "POST", headers: {"Content-Type":"application/json"}, body: JSON.stringify({ objective: objective }) });
    var result = await response.json();
    if (!response.ok || result.error) { alert("保存目标失败: " + (result.message || result.error || response.status)); return; }
    refresh();
  }
  function clearRuntimeView() {
    if (S.autoTimer) { clearTimeout(S.autoTimer); S.autoTimer = null; }
    autoPlaying = false;
    S.legacyBound = false;
    S.legacySessionAvailable = false;
    S.awaitingFreshBinding = true;
    S.sig = "";
    S.factionId = "";
    S.detectedFactions = [];
    S.detectedConnection = null;
    S.decisionFlow = null;
    S.modelUsage = null;
    S.tickId = null;
    S.ticks = [];
    S.tickDetail = null;
    S.session = null;
    S.llmEntries = [];
    S.slowDecisionOutput = null;
    S.executorState = null;
    S.blackboard = null;
    S.autoFollow = true;
    S.lastWorldRenderKey = "";
    E("selSession").innerHTML = '<option value="">自动选择</option>';
    E("selTick").innerHTML = '<option value="">最新 Tick</option>';
    E("selFaction").innerHTML = '<option value="">— 选择阵营 —</option>';
    E("txtFinalGoal").value = "";
    E("txtFinalGoal").readOnly = true;
    E("btnSaveFinalGoal").disabled = true;
    E("btnBindFaction").disabled = false;
    E("btnStart").disabled = true;
    E("btnStartDecision").disabled = true;
    E("bdgFaction").className = "header-badge idle";
    E("bdgFaction").textContent = "阵营: 未绑定";
    E("bdgStatus").className = "header-badge idle";
    E("bdgStatus").innerHTML = '<span class="status-dot idle"></span>已重置 · 等待新想定';
    E("bdgTick").textContent = "Tick: —";
    E("simTime").textContent = "—";
    E("tickStrip").innerHTML = '<span class="empty-msg">等待新运行...</span>';
    E("blackboardBody").innerHTML = '<span class="empty-msg">等待本方会话</span>';
    renderCommandRoom(null);
    updateFinalReportModule();
  }
  async function resetRuntime() {
    var btn = E("btnReset");
    btn.disabled = true;
    btn.textContent = "重置中...";
    S.resetting = true;
    try {
      var response = await apiFetch("/api/runtime/legacy-factions/release", { method: "POST" });
      var result = await response.json();
      if (!response.ok || result.error || result.code) throw new Error(result.message || result.error || result.code || String(response.status));
      clearRuntimeView();
      await loadWorkspaceList();
      await loadCPStatus({ updateForm: true });
      try {
        S.sig = await resolveWorkspaceRecordSig("");
        if (S.sig) {
          await discoverFactions();
          E("bdgStatus").innerHTML = '<span class="status-dot idle"></span>已重置 · 请选择阵营并绑定';
        }
      } catch(e) {
        S.sig = "";
        S.detectedFactions = [];
        S.detectedConnection = null;
      }
    } catch(e) {
      alert("重置失败: " + (e.message || e));
    } finally {
      S.resetting = false;
      btn.disabled = false;
      btn.innerHTML = "&#8635; 重置";
    }
  }
  function toggleConfig() {
    S.configOpen = !S.configOpen;
    E("config-panel").classList.toggle("open", S.configOpen);
  }

  // ═══ Control Plane ═══
  function isCpFormActive() {
    var active = document.activeElement;
    return active === E("cfgLaViCUrl") ||
      active === E("cfgV1HmUrl") ||
      active === E("cfgV1WsUrl") ||
      active === E("cfgMode");
  }

  function syncCpForm(cp) {
    if (!cp || S.cpFormDirty || isCpFormActive()) return;
    if (cp.mode === "LaViC-v1") {
      E("cfgMode").value = "v1";
      E("rowV1HmUrl").style.display = '';
      E("rowV1WsUrl").style.display = '';
      if (cp.hubManagerUrl) E("cfgV1HmUrl").value = cp.hubManagerUrl;
      if (cp.wsUrl) E("cfgV1WsUrl").value = cp.wsUrl;
    } else if (cp.mode === "LaViC") {
      E("cfgMode").value = "v1";
      E("rowV1HmUrl").style.display = 'none';
      E("rowV1WsUrl").style.display = 'none';
    }
    if (cp.baseUrl) E("cfgLaViCUrl").value = cp.baseUrl;
  }

  async function loadCPStatus(options) {
    try {
      var cp = await g(S.legacyBound ? "/api/runtime/legacy-factions/connection" : "/api/runtime/control-plane");
      S.cp = cp;
      E("cpMode").textContent = cp.mode || '—';
      if (cp.mode === "LaViC-v1") {
        E("cpMode").style.color = "var(--clr-green)";
        E("cpUrl").textContent = (cp.baseUrl || '—') + (cp.hubManagerUrl ? ' | ' + cp.hubManagerUrl : '');
      } else if (cp.mode === "LaViC") {
        E("cpMode").style.color = "var(--clr-green)";
        E("cpUrl").textContent = cp.baseUrl || '—';
      } else {
        E("cpMode").style.color = "var(--clr-amber)";
        E("cpUrl").textContent = cp.baseUrl || '—';
      }
      if (!options || options.updateForm !== false) syncCpForm(cp);
      // CP header badge (3 states)
      var bdg = E("bdgCp");
      var sim = cp.simulation;
      var simRunning = sim && sim.running;
      var cpLabel = cp.mode === "LaViC-v1" ? "CP: LaViC v1" :
                    cp.mode === "fixture" ? "CP: 内置" :
                    cp.connected ? (simRunning ? "CP: LaViC 运行中" : "CP: LaViC 待命") :
                    "CP: 断连";
      if (cp.mode === "fixture") {
        bdg.className = "header-badge idle";
        bdg.innerHTML = '<span class="status-dot idle"></span>' + cpLabel;
        E("bdgSim").style.display = 'none';
      } else if (cp.connected) {
        if (simRunning) {
          bdg.className = "header-badge running";
          bdg.innerHTML = '<span class="status-dot active"></span>' + cpLabel;
          E("bdgSim").style.display = '';
          E("bdgSim").textContent = 'P:' + (sim.platformCount||0) + ' T:' + (sim.targetCount||0);
          E("bdgSim").style.color = "var(--clr-green)";
        } else {
          bdg.className = "header-badge idle";
          bdg.innerHTML = '<span class="status-dot idle"></span>' + cpLabel;
          E("bdgSim").style.display = 'none';
        }
      } else {
        bdg.className = "header-badge stopped";
        bdg.innerHTML = '<span class="status-dot stopped"></span>' + cpLabel;
        E("bdgSim").style.display = 'none';
      }
    } catch(e) {
      E("bdgCp").className = "header-badge stopped";
      E("bdgCp").innerHTML = '<span class="status-dot stopped"></span>CP: 不可达';
      E("bdgSim").style.display = 'none';
    }
  }
  async function runDiagnostic() {
    E("diagStatus").textContent = '诊断中...';
    E("diagStatus").style.color = 'var(--clr-amber)';
    E("diagDetail").style.display = 'none';
    try {
      var diag = await g("/api/runtime/control-plane/diagnostics");
      var chain = diag.chain;
      var lines = [];
      if (chain && chain.length > 0) {
        lines.push('═══ 链路逐跳诊断 ═══');
        for (var i = 0; i < chain.length; i++) {
          var h = chain[i];
          var mark = h.ok ? '✓' : '✗';
          var prefix = i === 0 ? '  ' : '  ↓\n  ';
          var colorTag = h.ok ? '' : ' [断点]';
          lines.push(prefix + mark + ' [' + h.label + ']' + colorTag + ' ' + (h.detail||''));
        }
        lines.push('');
        if (diag.allOk) {
          lines.push('═══ 结果 ═══');
          lines.push('✓ 全链路连通 — 决策引擎 → 中间层 → 仿真引擎 全部正常');
        } else {
          var broken = null;
          for (var j = 0; j < chain.length; j++) { if (!chain[j].ok) { broken = chain[j]; break; } }
          lines.push('═══ 结果 ═══');
          lines.push('✗ 链路中断');
          if (broken) lines.push('  断点: [' + broken.label + '] → ' + (broken.detail||''));
        }
      } else {
        if (diag.checks) {
          var c = diag.checks;
          lines.push('═══ 逐项检测 ═══');
          lines.push('[健康检查] ' + (c.healthCheck.ok ? '✓ 通过 (' + c.healthCheck.latencyMs + 'ms)' : '✗ 失败 ' + (c.healthCheck.error||'')));
          if (c.capabilities !== undefined) lines.push('[能力查询] ' + (c.capabilities ? '✓ 通过' : '⚠ 不可用'));
          if (c.snapshot) {
            lines.push('[快照获取] ' + (c.snapshot.ok ? '✓ 通过 (' + c.snapshot.latencyMs + 'ms)' : '✗ 失败 ' + (c.snapshot.error||'')));
          }
          lines.push('[后端状态] ' + (c.backend||'unknown'));
        }
        if (diag.simulation) {
          var s = diag.simulation;
          lines.push('');
          lines.push('═══ 仿真状态 ═══');
          lines.push('运行中: ' + (s.launched ? '是' : '否'));
          lines.push('平台: ' + (s.platformCount||0) + '  目标: ' + (s.targetCount||0) + '  航迹: ' + (s.trackCount||0));
          lines.push('仿真时间: ' + (s.simTime||0) + 's  后端: ' + (s.gaeactorHealth||'unknown'));
        }
        if (diag.diagnostic) {
          lines.push('');
          lines.push('═══ 结论 ═══');
          lines.push(diag.diagnostic);
          if (diag.recommendation) lines.push('→ ' + diag.recommendation);
        }
      }
      E("diagDetail").textContent = lines.join('\n');
      E("diagDetail").style.display = 'block';
      if (diag.allOk) {
        E("diagStatus").textContent = '✓ 全链路连通';
        E("diagStatus").style.color = 'var(--clr-green)';
      } else if (diag.connected || (chain && chain.length >= 3 && chain[1].ok)) {
        E("diagStatus").textContent = '中间层已连接，引擎未运行';
        E("diagStatus").style.color = 'var(--clr-amber)';
      } else {
        E("diagStatus").textContent = '连接失败';
        E("diagStatus").style.color = 'var(--clr-red)';
      }
    } catch(e) {
      E("diagDetail").textContent = '诊断异常: ' + (e.message||e);
      E("diagDetail").style.display = 'block';
      E("diagStatus").textContent = '诊断失败';
      E("diagStatus").style.color = 'var(--clr-red)';
    }
  }
  async function detectCP() {
    var btn = E("btnDetectCP");
    btn.disabled = true;
    E("diagStatus").textContent = '自动检测中...';
    E("diagStatus").style.color = 'var(--clr-amber)';
    try {
      var detected = await g("/api/runtime/control-plane/detect");
      if (!detected.detected) {
        E("diagStatus").textContent = detected.message || '未发现控制平面';
        E("diagStatus").style.color = 'var(--clr-red)';
        E("diagDetail").style.display = 'block';
        E("diagDetail").textContent = '未在本机进程中发现 gaeactor-hub-manager。请确认仿真已启动，或手动填写 Hub / Hub-Mgr URL。';
        return;
      }
      E("cfgMode").value = "v1";
      E("rowV1HmUrl").style.display = '';
      E("rowV1WsUrl").style.display = '';
      E("cfgLaViCUrl").value = detected.baseUrl || detected.hubUrl || "";
      E("cfgV1HmUrl").value = detected.hubManagerUrl || "";
      E("cfgV1WsUrl").value = detected.wsUrl || "";
      S.cpFormDirty = true;
      var staticHint = detected.isStaticGroup ? "静态组" : "动态组";
      E("diagStatus").textContent = '检测到 ' + staticHint + ' ' + (detected.groupName || '') + '，已填充连接信息';
      E("diagStatus").style.color = detected.isStaticGroup ? 'var(--clr-amber)' : 'var(--clr-green)';
      E("diagDetail").style.display = 'block';
      E("diagDetail").textContent = [
        '═══ 自动检测结果 ═══',
        '组名: ' + (detected.groupName || '—') + (detected.isStaticGroup ? ' (static)' : ''),
        'PID: ' + (detected.pid || '—'),
        'Hub: ' + (detected.baseUrl || detected.hubUrl || '—'),
        'Hub-Mgr: ' + (detected.hubManagerUrl || '—'),
        'WS: ' + (detected.wsUrl || '—'),
      ].join('\n');
      if (confirm("已自动检测到控制平面，是否立即切换连接？")) {
        await reconnectCP();
      }
    } catch(e) {
      E("diagStatus").textContent = '自动检测失败';
      E("diagStatus").style.color = 'var(--clr-red)';
      E("diagDetail").style.display = 'block';
      E("diagDetail").textContent = '自动检测异常: ' + (e.message || e);
    } finally {
      btn.disabled = false;
    }
  }
  async function reconnectCP() {
    try {
      var url = E("cfgLaViCUrl").value.trim();
      if (!url) { alert("请输入 LaViC 控制平面 URL"); return; }
      var mode = E("cfgMode").value;
      var body = { baseUrl: url, mode: mode };
      if (mode === "v1") {
        var hmUrl = E("cfgV1HmUrl").value.trim();
        if (!hmUrl) { alert("v1 模式需要 Hub-Manager URL，请在下方输入"); return; }
        body.hubManagerUrl = hmUrl;
        var wsUrl = E("cfgV1WsUrl").value.trim();
        if (wsUrl) body.wsUrl = wsUrl;
      }
      var result = await apiFetch("/api/runtime/control-plane", {
        method: "PUT",
        headers: {"Content-Type": "application/json"},
        body: JSON.stringify(body),
      }).then(function(r){ return r.json(); });
      if (result.error) { alert(result.error); return; }
      S.cpFormDirty = false;
      E("cpMode").textContent = result.mode || '—';
      E("cpMode").style.color = result.mode === "LaViC-v1" || result.mode === "LaViC" ? "var(--clr-green)" : "var(--clr-amber)";
      E("cpUrl").textContent = (result.baseUrl || url) + (result.hubManagerUrl ? ' | ' + result.hubManagerUrl : '');
      loadCPStatus({ updateForm: true });
      setTimeout(function(){ runDiagnostic(); }, 500);
    } catch(e) { alert("切换失败: " + (e.message||e)); }
  }
  // Side filter triggers re-render
  E("sideFilter") && (E("sideFilter").onchange = function(){ refresh(); });

  E("executorSearch").oninput = function(){
    S.executorSearch = this.value || "";
    renderCommandRoom(S.tickDetail);
  };
  E("executorFilter").onchange = function(){
    S.executorFilter = this.value || "all";
    renderCommandRoom(S.tickDetail);
  };
  E("decisionFilters").querySelectorAll(".filter-chip").forEach(function(btn){
    btn.onclick = function(){
      S.decisionFilter = this.getAttribute("data-filter") || "all";
      E("decisionFilters").querySelectorAll(".filter-chip").forEach(function(b){ b.classList.remove("active"); });
      this.classList.add("active");
      renderCommandRoom(S.tickDetail);
    };
  });
  E("detailClose").onclick = closeDetail;
  E("detailOverlay").onclick = function(ev){
    if (ev.target === E("detailOverlay")) closeDetail();
  };

  // V1 mode toggle
  E("cfgMode").onchange = function(){
    S.cpFormDirty = true;
    var show = this.value === "v1" ? '' : 'none';
    E("rowV1HmUrl").style.display = show;
    E("rowV1WsUrl").style.display = show;
  };
  ["cfgLaViCUrl", "cfgV1HmUrl", "cfgV1WsUrl"].forEach(function(id){
    E(id).addEventListener("input", function(){ S.cpFormDirty = true; });
  });
  E("btnReconnectCP").onclick = reconnectCP;
  E("btnDetectCP").onclick = detectCP;
  E("btnDiagnoseCP").onclick = runDiagnostic;

  // ── WS Probe ──
  function autofillWsUrl() {
    var wsInput = E("cfgWsTestUrl");
    if (!wsInput.value.trim() && typeof S !== "undefined" && S.cp && S.cp.wsUrl) {
      wsInput.value = S.cp.wsUrl;
    }
  }

  var wsProbeTimer = null;
  async function runWsProbe() {
    var url = E("cfgWsTestUrl").value.trim();
    if (!url) { alert("请输入 WS URL"); return; }
    var filter = E("wsProbeFilter").value.trim();
    var resultEl = E("wsProbeResult");
    resultEl.style.display = "block";
    if (!E("wsProbeLive").checked) resultEl.textContent = "正在连接 " + url + " ...";
    try {
      var qs = "wsUrl=" + encodeURIComponent(url) + "&maxMsgs=50&timeout=8000";
      if (filter) qs += "&filter=" + encodeURIComponent(filter);
      var resp = await apiFetch("/api/runtime/control-plane/ws-probe?" + qs);
      var data = await resp.json();
      resultEl.textContent = JSON.stringify(data, null, 2);
    } catch(e) {
      resultEl.textContent = "探针错误: " + (e.message || e);
    }
  }

  E("btnWsProbe").onclick = async function() {
    if (wsProbeTimer) { clearInterval(wsProbeTimer); wsProbeTimer = null; }
    E("wsProbeLive").checked = false;
    await runWsProbe();
  };

  E("wsProbeLive").onchange = function() {
    if (this.checked) {
      runWsProbe();
      wsProbeTimer = setInterval(runWsProbe, 2000);
    } else {
      if (wsProbeTimer) { clearInterval(wsProbeTimer); wsProbeTimer = null; }
    }
  };

  setTimeout(autofillWsUrl, 3000);
  setTimeout(autofillWsUrl, 8000);

  // ═══ Tab switching ═══
  (function(){
    var tabBtns = document.querySelectorAll(".tab-btn");
    tabBtns.forEach(function(btn){
      btn.onclick = function(){
        var tabName = this.getAttribute("data-tab");
        // Update active tab button
        tabBtns.forEach(function(b){ b.classList.remove("active"); });
        this.classList.add("active");
        // Show/hide panels
        document.querySelectorAll(".tab-panel").forEach(function(p){ p.classList.remove("active"); });
        var targetPanel = document.getElementById("tab-" + tabName);
        if (targetPanel) targetPanel.classList.add("active");
        // Render architecture on switch
        if (tabName === "architecture") {
          renderArchitectureIfActive();
        }
      };
    });
  })();

  // ═══ Events ═══
  E("btnRefresh").onclick = function(){ S.tickId = null; loadWorkspaceList(); refresh(); };
  E("btnFollow").onclick = function(){
    S.autoFollow = !S.autoFollow;
    if (S.autoFollow) {
      E("btnFollow").textContent = '\u293F 跟随';
      E("btnFollow").classList.remove('off');
      E("btnFollow").classList.add('on');
      refresh();
    } else {
      E("btnFollow").textContent = '\u293F 手动';
      E("btnFollow").classList.remove('on');
      E("btnFollow").classList.add('off');
    }
  };
  E("btnStart").onclick = startSession;
  E("btnBindFaction").onclick = bindFaction;
  E("selFaction").onchange = function(){
    if (S.legacyBound) {
      S.factionId = this.value;
      S.tickId = null; S.tickDetail = null; S.decisionFlow = null; S.modelUsage = null;
      refresh();
    }
  };
  E("btnStartDecision").onclick = startDecision;
  E("btnSaveFinalGoal").onclick = saveFinalGoal;
  E("btnReset").onclick = resetRuntime;
  E("btnFinalReport").onclick = openFinalReport;
  E("finalReportClose").onclick = function(){ E("finalReportDialog").close(); };
  E("finalReportDialog").onclick = function(event){ if (event.target === this) this.close(); };
  E("btnConfig").onclick = toggleConfig;
  E("btnOperatorToken").onclick = function(){
    var token = prompt("输入本机 runtime-agent API 管理凭据（仅保存在当前浏览器标签页）：", sessionStorage.getItem("runtimeAgentOperatorToken") || "");
    if (token === null) return;
    if (token.trim()) sessionStorage.setItem("runtimeAgentOperatorToken", token.trim());
    else sessionStorage.removeItem("runtimeAgentOperatorToken");
    loadWorkspaceList(); refresh(); loadCPStatus({ updateForm: false });
  };
  E("selSession").onchange = function(){ if (S.legacyBound) S.factionId = this.value; else S.sig = this.value; S.tickId = null; S.tickDetail = null; S.decisionFlow = null; S.modelUsage = null; S.lastWorldRenderKey = ""; refresh(); };
  E("selTick").onchange = function(){ S.tickId = this.value ? Number(this.value) : null; refresh(); };

  // Auto-refresh decision/session data every 2.5s.
  S.timer = setInterval(function(){
    if(!autoPlaying) {
      refresh();
    }
  }, 2500);
  S.worldTimer = setInterval(function(){
    fetchWorldState().catch(function(){});
  }, WORLD_REFRESH_MS);
  // CP status refresh keeps badges fresh but never overwrites manual form edits.
  S.cpTimer = setInterval(function(){ loadCPStatus({ updateForm: false }); }, 10000);

  loadWorkspaceList();
  loadLLMConfig();
  loadCPStatus({ updateForm: true });
  refresh();
  setTimeout(function(){ fetchWorldState().catch(function(){}); }, 300);
</script>

</body>
</html>`;
}
