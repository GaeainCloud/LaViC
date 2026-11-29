export function renderDecisionTracePage() {
  return String.raw`<!doctype html>
<html lang="zh-CN">
<head>
<meta charset="utf-8" />
<meta name="viewport" content="width=device-width, initial-scale=1" />
<title>Runtime Agent — Multi-Agent Decision Trace</title>
<style>
  :root {
    --bg: #0d1117;
    --panel: #161b22;
    --border: #30363d;
    --text: #e6edf3;
    --text2: #8b949e;
    --primary: #58a6ff;
    --ok: #3fb950;
    --warn: #d29922;
    --err: #f85149;
    --accent: #a371f7;
    --info: #79c0ff;
    --hover: #21262d;
    --radius: 8px;
    --font: -apple-system, "Segoe UI", "PingFang SC", "Microsoft YaHei", sans-serif;
    --mono: "Cascadia Code", "Fira Code", "JetBrains Mono", Consolas, monospace;
  }
  * { box-sizing: border-box; margin: 0; padding: 0; }
  body {
    background: var(--bg);
    color: var(--text);
    font: 13px/1.5 var(--font);
    min-height: 100vh;
  }
  /* ── Header ── */
  #header {
    position: sticky; top: 0; z-index: 100;
    background: #0d1117f2; backdrop-filter: blur(12px);
    border-bottom: 1px solid var(--border);
    padding: 10px 20px;
    display: flex; align-items: center; gap: 12px; flex-wrap: wrap;
  }
  #header h1 {
    font-size: 15px; font-weight: 700; white-space: nowrap;
    background: linear-gradient(135deg, var(--primary), var(--accent));
    -webkit-background-clip: text; -webkit-text-fill-color: transparent;
    background-clip: text;
  }
  #header .sp { flex: 1; }
  #header select, #header input, #header button {
    height: 32px; border: 1px solid var(--border); border-radius: 6px;
    background: var(--panel); color: var(--text); font: inherit; padding: 0 10px;
  }
  #header button { background: #238636; border-color: #238636; color: #fff; cursor: pointer; font-weight: 600; }
  #header button:hover { background: #2ea043; }
  #header .badge {
    display: inline-flex; align-items: center; gap: 5px;
    border-radius: 999px; padding: 3px 10px; font-size: 11px; font-weight: 650;
    white-space: nowrap;
  }
  .badge-run { background: #1b3823; color: var(--ok); }
  .badge-idle { background: #2a2210; color: var(--warn); }
  .badge-err  { background: #381a1a; color: var(--err); }
  /* ── Layout ── */
  #main {
    display: grid; grid-template-columns: 380px minmax(0, 1fr);
    gap: 12px; padding: 12px 20px 24px; max-width: 1440px; margin: 0 auto;
  }
  /* ── Left Panel ── */
  #left { display: flex; flex-direction: column; gap: 10px; min-width: 0; }
  .card {
    background: var(--panel); border: 1px solid var(--border);
    border-radius: var(--radius); overflow: hidden;
  }
  .card-hd {
    display: flex; justify-content: space-between; align-items: center;
    padding: 10px 12px; border-bottom: 1px solid var(--border);
    font-size: 12px; font-weight: 650;
  }
  .card-bd { padding: 10px 12px; }

  /* Agent Pipeline */
  #pipeline { display: flex; flex-direction: column; gap: 0; }
  .pipe-node {
    display: flex; align-items: center; gap: 10px; padding: 10px 12px;
    border-left: 3px solid transparent; transition: background .15s;
    cursor: default;
  }
  .pipe-node:hover { background: var(--hover); }
  .pipe-node .icon {
    width: 36px; height: 36px; border-radius: 50%;
    display: flex; align-items: center; justify-content: center;
    font-size: 16px; font-weight: 700; flex-shrink: 0;
  }
  .pipe-node .kind-state  .icon { background: #1a3a5c; color: var(--info); }
  .pipe-node .kind-tactic .icon { background: #2a1a4a; color: var(--accent); }
  .pipe-node .kind-dispatcher .icon { background: #3a1a3a; color: #ff79c6; }
  .pipe-node .kind-coordinator .icon { background: #1a3a2a; color: var(--ok); }
  .pipe-node .kind-reviewer .icon { background: #3a2a1a; color: var(--warn); }
  .pipe-line { height: 24px; margin-left: 30px; border-left: 2px dashed var(--border); position: relative; }
  .pipe-line .flow-label {
    position: absolute; left: 10px; top: 2px; font-size: 10px; color: var(--text2);
  }
  .pipe-arrow { color: var(--text2); font-size: 10px; margin-left: 26px; line-height: 1; }

  /* Tick list */
  #tickList { display: flex; flex-direction: column; gap: 4px; max-height: 340px; overflow-y: auto; }
  .tick-item {
    padding: 8px 10px; border-radius: 6px; cursor: pointer; display: flex;
    align-items: center; gap: 10px; border: 1px solid transparent; transition: .15s;
  }
  .tick-item:hover { background: var(--hover); }
  .tick-item.active { border-color: var(--primary); background: #13233a; }
  .tick-num { font-weight: 700; min-width: 48px; }
  .tick-bars { display: flex; gap: 3px; }
  .tick-bar {
    width: 4px; height: 24px; border-radius: 2px; opacity: .6;
  }
  .tick-bar.proposal { background: var(--accent); }
  .tick-bar.approved { background: var(--ok); }
  .tick-bar.rejected { background: var(--err); }
  .tick-phase { font-size: 11px; color: var(--text2); margin-left: auto; text-transform: uppercase; }

  /* ── Right Panel ── */
  #right { display: flex; flex-direction: column; gap: 10px; min-width: 0; }

  /* Mission Timeline */
  #missionTimeline { display: flex; gap: 0; align-items: stretch; border-radius: 6px; overflow: hidden; }
  .mt-phase {
    flex: 1; text-align: center; padding: 8px 6px; font-size: 11px; font-weight: 650;
    transition: .3s; opacity: .35;
  }
  .mt-phase.active { opacity: 1; }
  .mt-phase.done { opacity: .6; }
  .mt-searching { background: #1a2a3a; color: var(--info); }
  .mt-transit { background: #2a1a2a; color: #ff79c6; }
  .mt-detected { background: #2a1a1a; color: var(--warn); }
  .mt-assigned { background: #1a2a1a; color: var(--ok); }
  .mt-striking { background: #2a1010; color: var(--err); }
  .mt-struck { background: #1a1a2a; color: var(--text2); }

  /* Execution Feedback */
  .ex-row {
    display: flex; align-items: center; gap: 8px; padding: 6px 0;
    border-bottom: 1px solid #ffffff08;
  }
  .ex-status {
    width: 18px; height: 18px; border-radius: 50%; display: flex;
    align-items: center; justify-content: center; font-size: 11px; flex-shrink: 0;
  }
  .ex-accepted { background: #1b3823; color: var(--ok); }
  .ex-rejected { background: #381a1a; color: var(--err); }
  .ex-pending  { background: #2a2210; color: var(--warn); }
  .ex-proposed { background: #1a2a3a; color: var(--info); }
  .ex-action { font-weight: 650; min-width: 80px; }

  /* Decision Cards */
  #decisionCards { display: flex; flex-direction: column; gap: 8px; }
  .dc-card {
    background: var(--panel); border: 1px solid var(--border);
    border-radius: var(--radius); overflow: hidden;
  }
  .dc-hd {
    display: flex; justify-content: space-between; align-items: center;
    padding: 8px 12px; background: #ffffff05; font-size: 12px; border-bottom: 1px solid var(--border);
  }
  .dc-bd { padding: 8px 12px; }
  .dc-rationale { color: var(--text2); font-size: 12px; margin-bottom: 6px; font-style: italic; }
  .cmd-chip {
    display: inline-flex; align-items: center; gap: 4px;
    border-radius: 5px; padding: 3px 8px; font-size: 11px; font-weight: 600;
    background: #21262d; margin: 2px 3px;
  }
  .cmd-chip .action-tag { color: var(--primary); }
  .artifact-chip {
    display: inline-flex; align-items: center; gap: 4px;
    border-radius: 5px; padding: 3px 8px; font-size: 11px;
    background: #1a2a3a; margin: 2px 3px;
  }

  /* LLM I/O */
  .llm-block {
    border: 1px solid var(--border); border-radius: 6px; margin-bottom: 8px; overflow: hidden;
  }
  .llm-hd {
    display: flex; justify-content: space-between; align-items: center;
    padding: 8px 12px; cursor: pointer; user-select: none;
    background: #ffffff03; font-size: 12px; font-weight: 650;
  }
  .llm-hd:hover { background: var(--hover); }
  .llm-bd { display: none; padding: 8px 12px; border-top: 1px solid var(--border); }
  .llm-bd.open { display: block; }
  .llm-label { font-size: 10px; color: var(--text2); text-transform: uppercase; margin: 8px 0 4px; }
  pre {
    margin: 0; border-radius: 6px; background: #0d1117; color: #e6edf3;
    padding: 10px; overflow: auto; line-height: 1.45; font: 11px var(--mono);
    max-height: 320px; white-space: pre-wrap; word-break: break-all;
  }

  /* Review */
  .review-row { display: flex; align-items: center; gap: 6px; padding: 3px 0; }
  .rv-approve { color: var(--ok); }
  .rv-reject { color: var(--err); text-decoration: line-through; }

  /* Tags */
  .tag {
    display: inline-flex; align-items: center; gap: 3px;
    border-radius: 4px; padding: 1px 6px; font-size: 10px; font-weight: 650;
  }
  .tag-ok { background: #1b3823; color: var(--ok); }
  .tag-err { background: #381a1a; color: var(--err); }
  .tag-warn { background: #2a2210; color: var(--warn); }
  .tag-info { background: #1a2a3a; color: var(--info); }

  .empty-msg {
    padding: 20px; text-align: center; color: var(--text2); font-size: 12px;
    border: 1px dashed var(--border); border-radius: var(--radius);
  }

  /* Summary bars */
  #summaryBar {
    display: grid; grid-template-columns: repeat(6, 1fr); gap: 8px;
  }
  .sm-metric {
    background: var(--panel); border: 1px solid var(--border);
    border-radius: var(--radius); padding: 10px; text-align: center;
  }
  .sm-value { font-size: 22px; font-weight: 700; }
  .sm-label { font-size: 10px; color: var(--text2); margin-top: 2px; }

  @media (max-width: 1024px) {
    #main { grid-template-columns: 1fr; }
    #summaryBar { grid-template-columns: repeat(3, 1fr); }
  }
</style>
</head>
<body>
<div id="header">
  <h1>LaViC Agent Decision Trace</h1>
  <select id="selSession"><option value="">自动选择</option></select>
  <input id="inpSig" placeholder="recordSig" size="24" />
  <select id="selRefresh">
    <option value="1000" selected>1秒</option>
    <option value="2000">2秒</option>
    <option value="5000">5秒</option>
    <option value="0">手动刷新</option>
  </select>
  <button id="btnRefresh">刷新</button>
  <span class="sp"></span>
  <span class="badge badge-idle" id="bdgStatus">idle</span>
  <span class="badge badge-idle" id="bdgModel">mock</span>
</div>

<div id="main">
  <!-- LEFT PANEL -->
  <div id="left">
    <div class="card">
      <div class="card-hd"><span>Agent 流水线</span><span id="pipelinePhase" class="tag tag-info">—</span></div>
      <div class="card-bd" id="pipeline"></div>
    </div>

    <div class="card">
      <div class="card-hd"><span>任务时间线</span></div>
      <div class="card-bd" id="missionTimeline"></div>
    </div>

    <div class="card">
      <div class="card-hd"><span>命令执行</span><span class="tag tag-ok" id="exSummary">—</span></div>
      <div class="card-bd" id="execFeedback"></div>
    </div>

    <div class="card">
      <div class="card-hd"><span>Tick 列表</span><span class="tag tag-info" id="tickCount">0</span></div>
      <div class="card-bd" id="tickList"></div>
    </div>
  </div>

  <!-- RIGHT PANEL -->
  <div id="right">
    <div id="summaryBar"></div>

    <div class="card">
      <div class="card-hd"><span>决策详情</span><span id="tickLabel" class="tag tag-info">无</span></div>
      <div class="card-bd" id="decisionCards"></div>
    </div>

    <div class="card">
      <div class="card-hd"><span>审批决策</span></div>
      <div class="card-bd" id="reviewPanel"></div>
    </div>

    <div class="card">
      <div class="card-hd"><span>LLM I/O 调试</span></div>
      <div class="card-bd" id="llmPanel"></div>
    </div>

    <div class="card">
      <div class="card-hd"><span>原始数据</span><span class="tag tag-info" id="rawToggle" style="cursor:pointer">展开</span></div>
      <div class="card-bd" id="rawPanel" style="display:none"></div>
    </div>
  </div>
</div>

<script>
const E = (id) => document.getElementById(id);
const state = { sig: "", tickId: null, timer: null, ticks: [], tick: null, llm: [], events: [], llmExpanded: new Set() };

function e(s) { return String(s ?? "").replaceAll("&","&amp;").replaceAll("<","&lt;").replaceAll(">","&gt;"); }
function j(v) { return JSON.stringify(v, null, 2); }
async function g(url) { const r = await fetch(url); if (!r.ok) throw Error(await r.text()); return r.json(); }

// ── Pipeline ──
function buildPipeline(tick) {
  const agents = [];
  const proposals = tick?.proposals || [];
  if (proposals.length) {
    for (const p of proposals) {
      agents.push({ id: p.agentId, kind: p.kind || "tactic", role: p.role || p.agentId, outputs: (p.commands||[]).length + (p.artifacts||[]).length });
    }
  } else if (state.ticks.length) {
    // fallback: try to infer from most recent tick
    const last = state.ticks.at(-1);
    // no deep info, just blank
  }
  if (!agents.length) return '<div class="empty-msg">暂无 Agent 数据，请先执行 Tick。</div>';

  const kindIcon = { state: "👁", tactic: "🎯", coordinator: "🔗", dispatcher: "📡", reviewer: "🛡" };
  let html = "";
  for (let i = 0; i < agents.length; i++) {
    const a = agents[i];
    html += '<div class="pipe-node kind-' + e(a.kind) + '">';
    html += '<div class="icon">' + (kindIcon[a.kind] || "●") + "</div>";
    html += "<div><strong>" + e(a.id) + '</strong><br><span style="font-size:11px;color:var(--text2)">' + e(a.kind) + " · " + e(a.role) + "</span></div>";
    html += '<span style="margin-left:auto;font-size:11px;color:var(--text2)">' + e(a.outputs) + " 输出</span>";
    html += "</div>";
    if (i < agents.length - 1) {
      const flows = proposals[i]?.artifacts?.map(x => x.type).join(" → ") || "proposal";
      html += '<div class="pipe-line"><span class="flow-label">' + e(flows) + "</span></div>";
    }
  }
  // downstream
  if (agents.length) {
    html += '<div class="pipe-line"><span class="flow-label">分发</span></div>';
    html += '<div class="pipe-node kind-reviewer"><div class="icon" style="background:#1a3a1a;color:var(--ok)">✓</div><div><strong>控制平面</strong><br><span style="font-size:11px;color:var(--text2)">执行引擎</span></div></div>';
  }
  return html;
}

// ── Mission Timeline ──
function buildMissionTimeline(tick) {
  const phases = ["searching","transit","detected","assigned","striking","struck"];
  const ms = tick?.missionState || {};

  // Try to determine phase from tick data
  let curPhase = tick?.phase || ms?.missionPhase || "";
  if (!curPhase) {
    const cmds = (tick?.proposals || []).flatMap(p => p.commands || []);
    const hasStrike = cmds.some(c => (c.payload||{}).action === "wTWpSCUl");
    const hasAssign = cmds.some(c => (c.payload||{}).action === "ASSIGN_HANDLE_AGENTS");
    const hasFlight = cmds.some(c => ["Heading","Height","Speed","flying"].includes((c.payload||{}).action));
    const hasDetection = (tick?.proposals || []).some(p => (p.artifacts||[]).some(a => a.type === "strike_target_detection"));
    if (hasStrike) curPhase = "striking";
    else if (hasAssign) curPhase = "assigned";
    else if (hasDetection) curPhase = "detected";
    else if (hasFlight) curPhase = "transit";
    else curPhase = "searching";
  }

  const labels = { searching: "搜索", transit: "飞抵", detected: "发现", assigned: "装订", striking: "打击", struck: "完成" };
  let html = "";
  const idx = phases.indexOf(curPhase);
  for (let i = 0; i < phases.length; i++) {
    const p = phases[i];
    let cls = "mt-phase mt-" + p;
    if (i === idx) cls += " active";
    else if (i < idx) cls += " done";
    html += '<div class="' + cls + '">' + labels[p] + "<br>" + p + "</div>";
  }
  return html;
}

// ── Execution Feedback ──
function buildExecFeedback(tick) {
  const dr = tick?.dispatchResult?.results || [];
  const proposals = tick?.proposals || [];
  const cmdMap = {};
  for (const p of proposals) {
    for (const c of (p.commands || [])) {
      cmdMap[c.commandId || c.id || ""] = c;
    }
  }
  const results = [];
  for (const r of dr) {
    const cid = r.commandId || r.id || "";
    const cmd = cmdMap[cid] || {};
    const payload = cmd.payload || {};
    results.push({
      id: cid,
      status: r.status || r.result || "unknown",
      action: payload.action || r.action || "—",
      agentId: payload.agent_id || r.agentId || "—",
      targetId: ((payload.params || {}).targetId) || r.targetId || "",
    });
  }
  // Also include proposal commands that have no dispatch results yet
  for (const p of proposals) {
    for (const c of (p.commands || [])) {
      const cid = c.commandId || c.id || "";
      if (!results.some(r => r.id === cid)) {
        const payload = c.payload || {};
        results.push({
          id: cid,
          status: "proposed",
          action: payload.action || "—",
          agentId: payload.agent_id || "—",
          targetId: ((payload.params || {}).targetId) || "",
        });
      }
    }
  }
  if (!results.length) return '<div class="empty-msg">暂无已分发的命令。</div>';

  const statusIcon = { accepted: "✓", rejected: "✗", proposed: "…", pending: "○" };
  const statusClass = { accepted: "ex-accepted", rejected: "ex-rejected", proposed: "ex-proposed", pending: "ex-pending" };

  let html = "";
  for (const r of results) {
    const s = r.status || "unknown";
    html += '<div class="ex-row">';
    html += '<div class="ex-status ' + (statusClass[s] || "ex-pending") + '">' + (statusIcon[s] || "?") + "</div>";
    html += '<span class="ex-action">' + e(r.action) + "</span>";
    html += '<span style="color:var(--text2);font-size:11px">智能体:' + e(String(r.agentId).slice(0,12)) + "</span>";
    if (r.targetId) html += '<span style="color:var(--text2);font-size:11px">→' + e(String(r.targetId).slice(0,16)) + "</span>";
    html += '<span style="margin-left:auto" class="tag tag-' + (s==="accepted"?"ok":s==="rejected"?"err":s==="proposed"?"info":"warn") + '">' + e(s) + "</span>";
    html += "</div>";
  }
  return html;
}

// ── Summary Bar ──
function buildSummary(session, tick) {
  const proposals = tick?.proposals || [];
  const cmdCount = proposals.flatMap(p => p.commands || []).length;
  const artifactCount = proposals.flatMap(p => p.artifacts || []).length;
  const review = tick?.reviewDecision || {};
  const approved = (review.approvedCommands || []).length + (review.approvedActions || []).length;
  const rejected = (review.rejectedActions || []).length;
  const dr = tick?.dispatchResult?.results || [];
  const accepted = dr.filter(r => r.status === "accepted" || r.result === "accepted").length;

  const items = [
    { v: session?.tickId || "—", l: "Tick", c: "var(--info)" },
    { v: proposals.length, l: "提案", c: "var(--accent)" },
    { v: cmdCount, l: "命令", c: "var(--primary)" },
    { v: approved, l: "批准", c: "var(--ok)" },
    { v: rejected, l: "拒绝", c: "var(--err)" },
    { v: accepted, l: "已执行", c: "var(--ok)" },
  ];
  return items.map(i => '<div class="sm-metric"><div class="sm-value" style="color:' + i.c + '">' + e(i.v) + '</div><div class="sm-label">' + i.l + "</div></div>").join("");
}

// ── Decision Cards ──
function buildDecisionCards(tick) {
  const proposals = tick?.proposals || [];
  if (!proposals.length) return '<div class="empty-msg">当前 Tick 无提案。</div>';

  let html = "";
  for (const p of proposals) {
    const confidence = p.confidence && typeof p.confidence === "number" ? (p.confidence * 100).toFixed(0) + "%" : "—";
    const confColor = p.confidence > 0.8 ? "var(--ok)" : p.confidence > 0.5 ? "var(--warn)" : "var(--err)";

    html += '<div class="dc-card">';
    html += '<div class="dc-hd">';
    html += '<strong>' + e(p.agentId) + '</strong>';
    html += '<span style="font-size:11px;color:var(--text2)">' + e(p.kind || p.type || "proposal") + "</span>";
    html += '<span style="color:' + confColor + ';font-weight:700">' + confidence + "</span>";
    html += "</div>";

    html += '<div class="dc-bd">';
    if (p.rationale) html += '<div class="dc-rationale">' + e(p.rationale) + "</div>";

    // Commands
    const cmds = p.commands || [];
    if (cmds.length) {
      html += '<div style="margin-bottom:4px;font-size:11px;color:var(--text2)">命令:</div>';
      for (const c of cmds) {
        const payload = c.payload || {};
        const action = payload.action || "—";
        const agentId = payload.agent_id || "—";
        const params = payload.params || {};
        const targetId = params.targetId || "";
        html += '<span class="cmd-chip">';
        html += '<span class="action-tag">' + e(action) + "</span>";
        html += "<span>" + e(String(agentId).slice(0,10)) + "</span>";
        if (targetId) html += '<span style="color:var(--warn)">→' + e(String(targetId).slice(0,12)) + "</span>";
        html += "</span>";
      }
    }

    // Artifacts
    const arts = p.artifacts || [];
    if (arts.length) {
      html += '<div style="margin:6px 0 4px;font-size:11px;color:var(--text2)">产物:</div>';
      for (const a of arts) {
        html += '<span class="artifact-chip">' + e(a.type || "artifact") + " → " + e(a.targetId || a.aircraftId || a.fireSourceId || "—") + "</span>";
      }
    }

    // Actions
    const actions = p.actions || [];
    if (actions.length) {
      html += '<div style="margin:6px 0 4px;font-size:11px;color:var(--text2)">动作:</div>';
      for (const a of actions) {
        html += '<span class="cmd-chip"><span class="action-tag">' + e(a.action || a.type || "—") + "</span></span>";
      }
    }
    html += "</div></div>";
  }
  return html;
}

// ── Review Panel ──
function buildReviewPanel(tick) {
  const review = tick?.reviewDecision || {};
  const approved = review.approvedCommands || review.approvedActions || [];
  const rejected = review.rejectedActions || [];
  if (!approved.length && !rejected.length) return '<div class="empty-msg">暂无审批决策。</div>';

  let html = "";
  for (const a of approved) {
    const payload = a.payload || {};
    const action = payload.action || a.action || "—";
    html += '<div class="review-row"><span class="rv-approve">✓</span><span>批准 ' + e(action) + "</span>";
    if (a.commandId) html += '<span style="font-size:10px;color:var(--text2)">' + e(String(a.commandId).slice(0,20)) + "</span>";
    html += "</div>";
  }
  for (const r of rejected) {
    const action = (r.payload || {}).action || r.action || r.commandId || "—";
    html += '<div class="review-row"><span class="rv-reject">✗</span><span>拒绝 ' + e(action) + "</span>";
    if (r.reason) html += '<span style="font-size:10px;color:var(--text2)">: ' + e(r.reason) + "</span>";
    html += "</div>";
  }
  // notes
  const notes = review.notes || [];
  if (notes.length) {
    html += '<div style="margin-top:6px;font-size:11px;color:var(--text2)">';
    html += notes.map(n => "📝 " + e(n)).join("<br>");
    html += "</div>";
  }
  return html;
}

// ── LLM Panel ──
function buildLlmPanel(llmEntries, tickId, expandedSet) {
  const exact = (tickId != null)
    ? llmEntries.filter(e => e.tickId === tickId)
    : [];
  const relevant = exact.length ? exact : llmEntries.slice(-10);
  if (!relevant.length) return '<div class="empty-msg">暂无 LLM 调试日志，请确认 provider 为 openai-compatible，或设置 RUNTIME_AGENT_LLM_DEBUG_FILE。</div>';

  let html = "";
  if (tickId != null && !exact.length) {
    html += '<div class="empty-msg" style="margin-bottom:8px">当前 Tick #' + e(tickId) + ' 没有慢决策 LLM 调用；下面显示最近一次 LLM 请求/响应。</div>';
  }
  let idx = 0;
  for (const entry of relevant) {
    const payload = entry.payload || {};
    const id = "llm_" + (entry.roundId || "idx" + idx) + "_" + (entry.stage || idx);
    const isOpen = expandedSet.has(id);
    const agentLabel = e(entry.agentId || "?") + " · " + e(entry.stage || "?") + " · tick " + e(entry.tickId);
    html += '<div class="llm-block">';
    html += '<div class="llm-hd" data-llm-id="' + id + '">';
    html += "<span>" + agentLabel + "</span>";
    html += '<span class="tag tag-info">' + e(entry.model || entry.kind || "—") + "</span>";
    html += "</div>";
    html += '<div class="llm-bd' + (isOpen ? ' open' : '') + '">';
    if (entry.stage === "request") {
      if (payload.systemSections) {
        html += '<div class="llm-label">系统提示词</div>';
        html += "<pre>" + e(payload.systemSections.map(s => "[" + s.title + "]\n" + s.content).join("\n\n").slice(0, 8000)) + "</pre>";
        html += '<div class="llm-label">用户输入</div>';
        html += "<pre>" + e(j(payload.userPayload).slice(0, 12000)) + "</pre>";
      } else {
        html += "<pre>" + e(j(payload).slice(0, 12000)) + "</pre>";
      }
    } else {
      html += "<pre>" + e(j(payload).slice(0, 12000)) + "</pre>";
    }
    html += "</div></div>";
    idx++;
  }
  return html;
}

// ── Tick List ──
function buildTickList(ticks) {
  if (!ticks.length) return '<div class="empty-msg">暂无 Tick 记录。</div>';
  let html = "";
  for (const t of ticks) {
    const active = t.tickId === state.tickId ? " active" : "";
    const cmdCount = (t.proposals || []).flatMap(p => p.commands || []).length;
    const approved = t.approvedActionCount + t.approvedCommandCount;
    html += '<div class="tick-item' + active + '" data-tick="' + e(t.tickId) + '">';
    html += '<span class="tick-num">#' + e(t.tickId) + "</span>";
    html += '<span class="tick-bars">';
    html += (t.proposalCount > 0 ? '<span class="tick-bar proposal"></span>' : "");
    html += (approved > 0 ? '<span class="tick-bar approved"></span>' : "");
    html += "</span>";
    html += '<span style="font-size:11px;color:var(--text2)">' + e(cmdCount) + " 命令</span>";
    html += '<span class="tick-phase">' + e(t.phase || "") + "</span>";
    html += "</div>";
  }
  return html;
}

// ── Main Refresh ──
async function refresh() {
  try {
    const sessionsData = await g("/api/runtime/sessions");
    const sessions = sessionsData.sessions || [];
    E("selSession").innerHTML = '<option value="">自动选择</option>' +
      sessions.map(s => '<option value="' + e(s.recordSig) + '">' + e(s.recordSig + " · tick " + s.tickId) + "</option>").join("");

    if (!state.sig && sessions[0]) state.sig = sessions[0].recordSig;
    if (state.sig) {
      E("selSession").value = state.sig;
      E("inpSig").value = state.sig;
    }
    if (!state.sig) {
      E("bdgStatus").textContent = "无会话"; E("bdgStatus").className = "badge badge-idle";
      return;
    }

    const rs = encodeURIComponent(state.sig);
    const [session, ticksData, llmData] = await Promise.all([
      g("/api/runtime/sessions/" + rs + "/state"),
      g("/api/runtime/sessions/" + rs + "/ticks?limit=16"),
      g("/api/runtime/debug/llm?recordSig=" + rs + "&limit=80"),
    ]);

    state.ticks = ticksData.ticks || [];
    state.llm = llmData.entries || [];
    state.session = session;
    E("bdgStatus").textContent = session.status || "运行中";
    E("bdgStatus").className = session.status === "running" ? "badge badge-run" : "badge badge-idle";
    E("bdgModel").textContent = session.decisionMode || (state.llm.length ? "llm" : "mock");

    // Auto-select latest tick
    if (!state.tickId && state.ticks.length) state.tickId = state.ticks.at(-1).tickId;

    // Fetch selected tick detail
    if (state.tickId != null) {
      state.tick = await g("/api/runtime/sessions/" + rs + "/ticks/" + state.tickId);
    }

    // Render all panels
    E("pipeline").innerHTML = buildPipeline(state.tick);
    E("missionTimeline").innerHTML = buildMissionTimeline(state.tick);
    E("execFeedback").innerHTML = buildExecFeedback(state.tick);

    const ac = state.tick?.dispatchResult?.results?.filter(r => r.status === "accepted")?.length || 0;
    E("exSummary").textContent = state.tick ? ac + " 已接受" : "—";

    E("tickCount").textContent = state.ticks.length;
    E("tickList").innerHTML = buildTickList(state.ticks);
    E("tickList").querySelectorAll("[data-tick]").forEach(el => {
      el.onclick = () => { state.tickId = Number(el.dataset.tick); refresh(); };
    });

    E("summaryBar").innerHTML = buildSummary(session, state.tick);
    E("tickLabel").textContent = state.tick ? "Tick #" + state.tick.tickId : "无";
    E("decisionCards").innerHTML = buildDecisionCards(state.tick);
    E("reviewPanel").innerHTML = buildReviewPanel(state.tick);
    E("llmPanel").innerHTML = buildLlmPanel(state.llm, state.tickId, state.llmExpanded);
    E("llmPanel").querySelectorAll(".llm-hd").forEach(el => {
      el.onclick = () => {
        const bd = el.nextElementSibling;
        const id = el.getAttribute("data-llm-id");
        if (bd.classList.toggle("open")) {
          state.llmExpanded.add(id);
        } else {
          state.llmExpanded.delete(id);
        }
      };
    });
    E("rawPanel").innerHTML = state.tick ? ("<pre>" + e(j(state.tick)) + "</pre>") : '<div class="empty-msg">未选择 Tick。</div>';

    // Phase label
    const ms = state.tick?.missionState || {};
    E("pipelinePhase").textContent = ms.missionPhase || session.phase || "—";

  } catch (err) {
    E("bdgStatus").textContent = "错误"; E("bdgStatus").className = "badge badge-err";
    console.error(err);
  }
}

// ── Init ──
E("btnRefresh").onclick = () => { state.sig = E("inpSig").value.trim() || E("selSession").value; state.tickId = null; refresh(); };
E("selSession").onchange = () => { state.sig = E("selSession").value; state.tickId = null; E("inpSig").value = state.sig; refresh(); };
E("selRefresh").onchange = () => {
  if (state.timer) clearInterval(state.timer);
  const ms = Number(E("selRefresh").value);
  state.timer = ms > 0 ? setInterval(refresh, ms) : null;
};
E("inpSig").onkeydown = e => { if (e.key === "Enter") E("btnRefresh").click(); };
E("rawToggle").onclick = () => {
  const panel = E("rawPanel");
  panel.style.display = panel.style.display === "none" ? "block" : "none";
  E("rawToggle").textContent = panel.style.display === "none" ? "展开" : "收起";
};

// Auto-refresh
const ms = Number(E("selRefresh").value);
if (ms > 0) state.timer = setInterval(refresh, ms);
refresh();
</script>
</body>
</html>`;
}
