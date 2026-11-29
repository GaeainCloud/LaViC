use axum::{
    Json, Router,
    extract::Query,
    http::StatusCode,
    response::{Html, IntoResponse},
    routing::{get, post},
};
use gaeactor_compat_java::build_router;
use gaeactor_core::SimulationEventRecord;
use gaeactor_runtime::SharedSimulationRuntime;
use serde::{Deserialize, Serialize};
use serde_json::Value;
use std::collections::BTreeMap;
use tower_http::trace::TraceLayer;

pub fn build_http_app(runtime: SharedSimulationRuntime) -> Router {
    let root_runtime = runtime.clone();
    let index_runtime = runtime.clone();
    let h3_page_runtime = runtime.clone();
    let overview_runtime = runtime.clone();
    let h3_runtime = runtime.clone();
    let events_runtime = runtime.clone();
    let restart_runtime = runtime.clone();

    build_router(runtime)
        .route("/", get(move || index(root_runtime.clone())))
        .route("/index.html", get(move || index(index_runtime.clone())))
        .route("/h3", get(move || h3_page(h3_page_runtime.clone())))
        .route(
            "/__ui/overview",
            get(move || overview(overview_runtime.clone())),
        )
        .route("/__ui/h3", get(move || h3_snapshot(h3_runtime.clone())))
        .route(
            "/__ui/events",
            get(move |query| events_page(query, events_runtime.clone())),
        )
        .route(
            "/__ui/restart",
            post(move || restart_simulation(restart_runtime.clone())),
        )
        .layer(TraceLayer::new_for_http())
}

async fn index(runtime: SharedSimulationRuntime) -> Html<String> {
    let overview = build_ui_overview(&runtime);

    Html(render_index_page(
        &overview.snapshot.status,
        overview.snapshot.simid.as_deref(),
        overview.snapshot.scene_id.as_deref(),
        overview.snapshot.runtime_agent_count,
        overview.snapshot.event_count,
        overview.snapshot.replay_frame_count,
        overview.movement.latest_cycle_count,
        overview.movement.moving_entities,
        overview.sensing.domain_count,
    ))
}

async fn overview(runtime: SharedSimulationRuntime) -> Json<UiOverview> {
    Json(build_ui_overview(&runtime))
}

async fn h3_page(runtime: SharedSimulationRuntime) -> Html<String> {
    let snapshot = runtime.runtime_snapshot();
    Html(render_h3_page(
        &snapshot.status,
        snapshot.simid.as_deref(),
        snapshot
            .scene_definition
            .as_ref()
            .map(|scene| scene.scene_id.as_str()),
    ))
}

async fn h3_snapshot(runtime: SharedSimulationRuntime) -> Json<UiH3Snapshot> {
    Json(build_ui_h3_snapshot(&runtime))
}

async fn events_page(
    Query(query): Query<UiEventPageQuery>,
    runtime: SharedSimulationRuntime,
) -> Json<UiEventPage> {
    Json(build_ui_event_page(
        &runtime,
        query.page.unwrap_or(1),
        query.page_size.unwrap_or(25),
    ))
}

async fn restart_simulation(runtime: SharedSimulationRuntime) -> impl IntoResponse {
    match runtime.restart_active_experiment() {
        Ok(()) => {
            let snapshot = runtime.runtime_snapshot();
            (
                StatusCode::OK,
                Json(UiRestartResponse {
                    ok: true,
                    message: "simulation restarted from cached scenario".to_string(),
                    simid: snapshot.simid,
                    status: snapshot.status,
                }),
            )
        }
        Err(error) => (
            StatusCode::CONFLICT,
            Json(UiRestartResponse {
                ok: false,
                message: error,
                simid: None,
                status: "error".to_string(),
            }),
        ),
    }
}

fn render_index_page(
    status: &str,
    simid: Option<&str>,
    scene_id: Option<&str>,
    runtime_agent_count: usize,
    event_count: usize,
    replay_frame_count: usize,
    latest_cycle_count: u64,
    moving_entities: usize,
    sensing_domain_count: usize,
) -> String {
    let simid = simid.filter(|value| !value.is_empty()).unwrap_or("-");
    let scene_id = scene_id.filter(|value| !value.is_empty()).unwrap_or("-");
    let template = r##"<!DOCTYPE html>
<html lang="zh-CN">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Gaeactor Engine V2</title>
  <style>
    :root {{
      color-scheme: light;
      --bg: #f4f1e8;
      --card: #fffdf8;
      --ink: #1f2a30;
      --muted: #5d6a70;
      --accent: #145c73;
      --line: #d9d0bf;
      --ok: #1d7a46;
    }}
    * {{ box-sizing: border-box; }}
    body {{
      margin: 0;
      font-family: "Segoe UI", "PingFang SC", "Microsoft YaHei", sans-serif;
      color: var(--ink);
      background:
        radial-gradient(circle at top left, rgba(20,92,115,0.14), transparent 36%),
        linear-gradient(180deg, #f7f4ec 0%, var(--bg) 100%);
    }}
    main {{
      max-width: 980px;
      margin: 0 auto;
      padding: 40px 20px 56px;
    }}
    .hero {{
      background: linear-gradient(135deg, rgba(20,92,115,0.96), rgba(32,104,76,0.92));
      color: white;
      border-radius: 22px;
      padding: 28px 28px 24px;
      box-shadow: 0 18px 48px rgba(31,42,48,0.14);
    }}
    .hero h1 {{
      margin: 0 0 10px;
      font-size: clamp(28px, 4vw, 44px);
      line-height: 1.05;
    }}
    .hero p {{
      margin: 0;
      font-size: 15px;
      opacity: 0.92;
    }}
    .status-chip {{
      display: inline-flex;
      align-items: center;
      gap: 8px;
      margin-top: 18px;
      padding: 9px 14px;
      border-radius: 999px;
      background: rgba(255,255,255,0.14);
      font-weight: 700;
      letter-spacing: 0.02em;
    }}
    .status-dot {{
      width: 10px;
      height: 10px;
      border-radius: 50%;
      background: #8ef0b0;
      box-shadow: 0 0 0 4px rgba(142,240,176,0.16);
    }}
    .hero-actions {{
      display: flex;
      flex-wrap: wrap;
      align-items: center;
      gap: 12px;
      margin-top: 16px;
    }}
    .grid {{
      display: grid;
      grid-template-columns: repeat(auto-fit, minmax(220px, 1fr));
      gap: 16px;
      margin-top: 20px;
    }}
    .layout {{
      display: grid;
      grid-template-columns: minmax(0, 1.4fr) minmax(320px, 0.9fr);
      gap: 18px;
      margin-top: 22px;
    }}
    .card {{
      background: var(--card);
      border: 1px solid var(--line);
      border-radius: 18px;
      padding: 18px;
      box-shadow: 0 10px 24px rgba(31,42,48,0.06);
    }}
    .label {{
      font-size: 12px;
      color: var(--muted);
      text-transform: uppercase;
      letter-spacing: 0.08em;
    }}
    .value {{
      margin-top: 8px;
      font-size: 24px;
      font-weight: 700;
    }}
    .mono {{
      font-family: Consolas, "SFMono-Regular", monospace;
      font-size: 14px;
      word-break: break-all;
    }}
    .value-sm {{
      margin-top: 8px;
      font-size: 18px;
      font-weight: 700;
    }}
    h2 {{
      margin: 28px 0 14px;
      font-size: 20px;
    }}
    h3 {{
      margin: 0 0 10px;
      font-size: 16px;
    }}
    ul {{
      list-style: none;
      padding: 0;
      margin: 0;
      display: grid;
      gap: 10px;
    }}
    a {{
      color: var(--accent);
      text-decoration: none;
      font-weight: 600;
    }}
    a:hover {{ text-decoration: underline; }}
    code {{
      font-family: Consolas, "SFMono-Regular", monospace;
      background: rgba(20,92,115,0.08);
      padding: 2px 6px;
      border-radius: 6px;
    }}
    .diagnosis {{
      display: grid;
      gap: 8px;
    }}
    .diagnosis-title {{
      font-size: 18px;
      font-weight: 800;
    }}
    .diagnosis-body {{
      color: var(--muted);
      line-height: 1.5;
    }}
    .tone-ok {{ color: var(--ok); }}
    .tone-steady {{ color: #8b5e1a; }}
    .tone-warn {{ color: #9f2f2f; }}
    .meta {{
      font-size: 12px;
      color: var(--muted);
    }}
    .hero .meta {{
      color: rgba(255,255,255,0.82);
    }}
    .map-shell {{
      background:
        linear-gradient(180deg, rgba(20,92,115,0.06), rgba(20,92,115,0.02)),
        repeating-linear-gradient(
          90deg,
          transparent 0,
          transparent 79px,
          rgba(20,92,115,0.06) 80px
        ),
        repeating-linear-gradient(
          180deg,
          transparent 0,
          transparent 59px,
          rgba(20,92,115,0.06) 60px
        );
      border-radius: 16px;
      border: 1px solid rgba(20,92,115,0.1);
      overflow: hidden;
      min-height: 360px;
    }}
    svg {{
      display: block;
      width: 100%;
      height: 360px;
    }}
    .table-wrap {{
      overflow: auto;
      border: 1px solid var(--line);
      border-radius: 14px;
      background: rgba(255,255,255,0.72);
    }}
    table {{
      width: 100%;
      border-collapse: collapse;
      font-size: 13px;
    }}
    th, td {{
      padding: 10px 12px;
      border-bottom: 1px solid rgba(217,208,191,0.72);
      text-align: left;
      white-space: nowrap;
    }}
    th {{
      position: sticky;
      top: 0;
      background: #fcfaf4;
      z-index: 1;
      font-size: 12px;
      text-transform: uppercase;
      letter-spacing: 0.05em;
      color: var(--muted);
    }}
    tr:last-child td {{
      border-bottom: none;
    }}
    .entity-chip {{
      display: inline-flex;
      align-items: center;
      gap: 8px;
      font-weight: 700;
    }}
    .entity-dot {{
      width: 9px;
      height: 9px;
      border-radius: 50%;
      display: inline-block;
      flex: none;
    }}
    .pill {{
      display: inline-flex;
      align-items: center;
      gap: 6px;
      border-radius: 999px;
      padding: 4px 10px;
      font-size: 12px;
      font-weight: 700;
      background: rgba(20,92,115,0.09);
      color: var(--accent);
    }}
    .pill.steady {{
      background: rgba(139,94,26,0.12);
      color: #8b5e1a;
    }}
    .pill.warn {{
      background: rgba(159,47,47,0.12);
      color: #9f2f2f;
    }}
    .toolbar {{
      display: flex;
      flex-wrap: wrap;
      align-items: center;
      justify-content: space-between;
      gap: 12px;
      margin-bottom: 12px;
    }}
    .button-row {{
      display: flex;
      flex-wrap: wrap;
      align-items: center;
      gap: 8px;
    }}
    .action-button {{
      display: inline-flex;
      align-items: center;
      justify-content: center;
      appearance: none;
      border: 1px solid rgba(20,92,115,0.18);
      border-radius: 999px;
      background: rgba(255,255,255,0.92);
      color: var(--accent);
      padding: 9px 14px;
      font-size: 13px;
      font-weight: 700;
      cursor: pointer;
      text-decoration: none;
      transition: transform 0.14s ease, box-shadow 0.14s ease, opacity 0.14s ease;
    }}
    .action-button:hover:enabled {{
      transform: translateY(-1px);
      box-shadow: 0 8px 18px rgba(20,92,115,0.12);
    }}
    .action-button:disabled {{
      cursor: wait;
      opacity: 0.6;
      transform: none;
      box-shadow: none;
    }}
    .action-button.primary {{
      background: rgba(20,92,115,0.14);
      border-color: rgba(20,92,115,0.28);
    }}
    .hero .action-button.primary {{
      background: #fff;
      border-color: rgba(255,255,255,0.92);
      color: var(--accent);
      box-shadow: 0 10px 24px rgba(0,0,0,0.18);
    }}
    .action-button.compact {{
      padding: 8px 12px;
      min-width: 86px;
    }}
    .action-panel {{
      display: grid;
      gap: 14px;
    }}
    .action-grid {{
      display: grid;
      grid-template-columns: repeat(auto-fit, minmax(180px, 1fr));
      gap: 12px;
      align-items: end;
    }}
    .field {{
      display: grid;
      gap: 6px;
    }}
    .field label {{
      font-size: 12px;
      color: var(--muted);
      text-transform: uppercase;
      letter-spacing: 0.05em;
    }}
    .field select,
    .field input {{
      width: 100%;
      border: 1px solid var(--line);
      border-radius: 8px;
      padding: 9px 10px;
      background: #fff;
      color: var(--ink);
      font: inherit;
    }}
    .action-param-grid {{
      display: grid;
      grid-template-columns: repeat(auto-fit, minmax(150px, 1fr));
      gap: 10px;
    }}
    .section-title-row {{
      display: flex;
      align-items: center;
      justify-content: space-between;
      gap: 12px;
      margin: 28px 0 14px;
    }}
    .section-title-row h2 {{
      margin: 0;
    }}
    .toolbar-label {{
      display: inline-flex;
      align-items: center;
      gap: 8px;
      font-size: 13px;
      color: var(--muted);
    }}
    .toolbar-label select {{
      appearance: none;
      border: 1px solid var(--line);
      border-radius: 999px;
      padding: 7px 12px;
      background: #fff;
      color: var(--ink);
      font: inherit;
    }}
    .footer-links {{
      display: flex;
      flex-wrap: wrap;
      gap: 10px 14px;
      margin-top: 10px;
    }}
    @media (max-width: 920px) {{
      .layout {{
        grid-template-columns: 1fr;
      }}
      main {{
        padding: 24px 14px 40px;
      }}
      .hero {{
        padding: 22px 18px 18px;
      }}
      svg {{
        height: 300px;
      }}
      .section-title-row {{
        align-items: flex-start;
      }}
    }}
  </style>
</head>
<body>
  <main>
    <section class="hero">
      <h1>Gaeactor Engine V2</h1>
      <p>Rust runtime service for LaViC Java compatibility, dynamics execution, replay, and runtime inspection.</p>
      <div class="status-chip" id="hero-status">
        <span class="status-dot"></span>
        <span>__STATUS__</span>
      </div>
      <div class="hero-actions">
        <button class="action-button primary" id="restart-button" type="button" data-restart-button>重启想定</button>
        <div class="meta" id="restart-status">使用运行态里缓存的想定重新开始。</div>
      </div>
    </section>

    <section class="grid">
      <article class="card">
        <div class="label">Simulation Id</div>
        <div class="value mono" id="simid">__SIMID__</div>
      </article>
      <article class="card">
        <div class="label">Scene</div>
        <div class="value mono" id="scene-id">__SCENE_ID__</div>
      </article>
      <article class="card">
        <div class="label">Runtime Agents</div>
        <div class="value" id="runtime-agents">__RUNTIME_AGENT_COUNT__</div>
      </article>
      <article class="card">
        <div class="label">Events / Replay Frames</div>
        <div class="value" id="event-summary">__EVENT_COUNT__ / __REPLAY_FRAME_COUNT__</div>
      </article>
      <article class="card">
        <div class="label">Latest Cycle</div>
        <div class="value" id="latest-cycle">__LATEST_CYCLE_COUNT__</div>
      </article>
      <article class="card">
        <div class="label">Active Movers</div>
        <div class="value" id="moving-entities">__MOVING_ENTITIES__</div>
      </article>
      <article class="card">
        <div class="label">Sensing Domains</div>
        <div class="value" id="sensing-domain-count">__SENSING_DOMAIN_COUNT__</div>
      </article>
    </section>

    <section class="layout">
      <section class="card">
        <h3>运行判断</h3>
        <div class="diagnosis">
          <div class="diagnosis-title tone-ok" id="diagnosis-title">正在建立观测基线</div>
          <div class="diagnosis-body" id="diagnosis-body">页面会连续轮询运行态数据。拿到两次样本后，会自动判断当前是“正常推进”还是“已经稳态”。</div>
          <div class="meta" id="diagnosis-meta">数据源：<code>/__ui/overview</code></div>
        </div>
      </section>

      <section class="card">
        <h3>运行摘要</h3>
        <div class="grid" style="margin-top: 0;">
          <div>
            <div class="label">Tick Tail</div>
            <div class="value-sm" id="movement-events">-</div>
          </div>
          <div>
            <div class="label">Movement Failed Tail</div>
            <div class="value-sm" id="movement-failed">-</div>
          </div>
          <div>
            <div class="label">Stationary Entities</div>
            <div class="value-sm" id="stationary-entities">-</div>
          </div>
          <div>
            <div class="label">Last Update</div>
            <div class="value-sm mono" id="last-update">-</div>
          </div>
          <div>
            <div class="label">Max Sensor Radius</div>
            <div class="value-sm mono" id="max-sensor-radius">-</div>
          </div>
        </div>
      </section>
    </section>

    <section class="card" style="margin-top: 22px;">
      <div class="section-title-row">
        <h2>态势俯视图</h2>
        <button class="action-button primary compact" type="button" data-restart-button>重启想定</button>
      </div>
      <div class="map-shell">
        <svg id="situation-map" viewBox="0 0 960 360" preserveAspectRatio="none" aria-label="2D situation map"></svg>
      </div>
      <div class="meta" id="map-note" style="margin-top: 10px;">以经纬坐标做纯俯视态势图，轨迹来自想定航线和最近机动事件。</div>
    </section>

    <section class="card" style="margin-top: 18px;">
      <h2>实体态势表</h2>
      <div class="table-wrap">
        <table>
          <thead>
            <tr>
              <th>Entity</th>
              <th>Status</th>
              <th>Lon</th>
              <th>Lat</th>
              <th>Hgt</th>
              <th>Speed</th>
              <th>Heading</th>
              <th>Cycle</th>
              <th>Sensing</th>
            </tr>
          </thead>
          <tbody id="entity-table-body">
            <tr><td colspan="9" class="meta">正在加载实体态势…</td></tr>
          </tbody>
        </table>
      </div>
    </section>

    <section class="card" style="margin-top: 18px;">
      <div class="section-title-row">
        <h2>Actions</h2>
        <button class="action-button primary compact" id="action-run" type="button">Run</button>
      </div>
      <div class="action-panel">
        <div class="action-grid">
          <div class="field">
            <label for="action-agent">Entity</label>
            <select id="action-agent"></select>
          </div>
          <div class="field">
            <label for="action-type">Action</label>
            <select id="action-type"></select>
          </div>
        </div>
        <div class="action-param-grid" id="action-params"></div>
        <div class="meta mono" id="action-status">-</div>
      </div>
    </section>

    <section class="card" style="margin-top: 18px;">
      <h2>Quick Links</h2>
      <div class="footer-links">
        <a href="/healthz">/healthz</a>
        <a href="/getGroupStatus">/getGroupStatus</a>
        <a href="/getRuntimeSnapshot">/getRuntimeSnapshot</a>
        <a href="/getRecentEvents?limit=20">/getRecentEvents?limit=20</a>
        <a href="/getReplaySnapshot?limit=20">/getReplaySnapshot?limit=20</a>
      </div>
    </section>

    <section class="card" style="margin-top: 18px;">
      <h2>Live Events</h2>
      <div class="toolbar">
        <div class="button-row">
          <button class="action-button" id="event-latest" type="button">Latest</button>
          <button class="action-button" id="event-newer" type="button">Newer</button>
          <button class="action-button" id="event-older" type="button">Older</button>
          <label class="toolbar-label" for="event-page-size">
            Page Size
            <select id="event-page-size">
              <option value="25">25</option>
              <option value="50">50</option>
              <option value="100">100</option>
            </select>
          </label>
        </div>
        <div class="meta mono" id="event-page-label">Page 1 / 1</div>
      </div>
      <div class="meta" id="event-page-meta" style="margin-bottom: 10px;">
        Showing the latest tracked add/update/remove events.
      </div>
      <div class="table-wrap">
        <table>
          <thead>
            <tr>
              <th>Time</th>
              <th>Category</th>
              <th>Type</th>
              <th>Source</th>
              <th>Target</th>
              <th>Source Position</th>
              <th>Target Position</th>
              <th>Cycle</th>
            </tr>
          </thead>
          <tbody id="event-table-body">
            <tr><td colspan="8" class="meta">Loading live events...</td></tr>
          </tbody>
        </table>
      </div>
    </section>
  </main>
  <script>
    const palette = ['#145c73', '#bf5f2f', '#1f7a4c', '#995d18', '#3367c2', '#b33f62', '#6d4fe1', '#438c8c'];
    const situationRefreshMs = 100;
    const eventRefreshMs = 500;
    let previousOverview = null;
    let overviewRefreshInFlight = false;
    let eventRefreshInFlight = false;
    const eventPager = {
      page: 1,
      pageSize: 25,
      totalPages: 1,
      totalEvents: 0,
    };
    const actionState = {
      entities: [],
      selectedAgentId: '',
      selectedActionKeyword: '',
      renderedParamKey: '',
    };

    const formatNumber = (value, digits = 4) => {
      if (value === null || value === undefined || Number.isNaN(value)) return '-';
      return Number(value).toFixed(digits);
    };

    const formatSpeed = (value) => {
      if (value === null || value === undefined || Number.isNaN(value)) return '-';
      return Number(value).toFixed(3);
    };

    const formatHeading = (value) => {
      if (value === null || value === undefined || Number.isNaN(value)) return '-';
      return `${Number(value).toFixed(1)}°`;
    };

    const formatTimestamp = (value) => {
      if (!value) return '-';
      return new Date(value).toLocaleTimeString('zh-CN', { hour12: false });
    };

    const formatRadiusKm = (value) => {
      if (value === null || value === undefined || Number.isNaN(value)) return '-';
      return `${(Number(value) / 1000).toFixed(1)} km`;
    };

    const formatEventPosition = (position) => {
      if (!position) return '-';
      const hgt = position.hgt === null || position.hgt === undefined
        ? ''
        : ` / ${formatNumber(position.hgt, 1)}`;
      return `${formatNumber(position.lon)}, ${formatNumber(position.lat)}${hgt}`;
    };

    function sensingOutline(domain) {
      const center = domain.center;
      const radiusLat = Math.max(domain.radiusM, 1) / 111000;
      const latScale = Math.max(Math.cos((center.lat * Math.PI) / 180), 0.15);
      const radiusLon = radiusLat / latScale;
      const sweep = Math.min(Math.max(domain.sweepDeg || 360, 1), 360);
      const isCircle = sweep >= 359.5;
      const start = isCircle ? 0 : domain.azimuthDeg - sweep / 2;
      const end = isCircle ? 360 : domain.azimuthDeg + sweep / 2;
      const steps = Math.max(16, Math.ceil(sweep / 10));
      const points = [];

      if (!isCircle) {
        points.push({ lon: center.lon, lat: center.lat });
      }

      for (let i = 0; i <= steps; i += 1) {
        const bearing = start + ((end - start) * i) / steps;
        const rad = (bearing * Math.PI) / 180;
        points.push({
          lon: center.lon + radiusLon * Math.sin(rad),
          lat: center.lat + radiusLat * Math.cos(rad),
        });
      }

      if (!isCircle) {
        points.push({ lon: center.lon, lat: center.lat });
      }

      return { isCircle, points };
    }

    function diagnose(overview) {
      const status = overview.snapshot.status;
      const moving = overview.movement.movingEntities;
      const failed = overview.movement.movementFailedEventsInTail;
      const cycle = overview.movement.latestCycleCount;
      const events = overview.snapshot.eventCount;

      if (failed > 0) {
        previousOverview = { cycle, events };
        return {
          tone: 'warn',
          title: '最近窗口出现 movement_failed，需要排查',
          body: `最近尾部窗口里检测到 ${failed} 条 movement_failed 事件。优先检查插件注册、动作分发或输入数据。`,
        };
      }

      if (!previousOverview) {
        previousOverview = { cycle, events };
        return {
          tone: status === 'running' ? 'ok' : 'warn',
          title: status === 'running' ? '运行中，正在建立观测基线' : `当前状态：${status}`,
          body: status === 'running'
            ? '页面需要至少两个轮询样本，才能判断周期是否持续推进。'
            : '当前不在 running 状态，先检查启动和控制指令。',
        };
      }

      const deltaCycle = cycle - previousOverview.cycle;
      const deltaEvents = events - previousOverview.events;
      previousOverview = { cycle, events };

      if (status !== 'running') {
        return {
          tone: 'warn',
          title: `当前状态不是 running，而是 ${status}`,
          body: '这通常意味着仿真被暂停、停止，或尚未进入实验推进阶段。',
        };
      }

      if (deltaCycle > 0 && moving > 0) {
        return {
          tone: 'ok',
          title: '仿真正常推进，且态势仍在演化',
          body: `最近观测窗口内 cycle +${deltaCycle}，当前仍有 ${moving} 个实体速度非零。`,
        };
      }

      if (deltaCycle > 0 && moving === 0) {
        return {
          tone: 'steady',
          title: '引擎正常推进，但当前场景已进入稳态',
          body: `最近观测窗口内 cycle +${deltaCycle}，不过当前实体速度都为 0，说明仿真还在跑，但态势已基本稳定。`,
        };
      }

      if (deltaCycle === 0 && deltaEvents > 0) {
        return {
          tone: 'warn',
          title: '事件仍在刷新，但周期没有继续推进',
          body: '这通常说明页面观察窗口太短，或者当前存在等待态、暂停态，需要再观察一轮。',
        };
      }

      return {
        tone: 'warn',
        title: '当前窗口内没有观察到新的推进',
        body: '如果长时间维持这个状态，请检查 running speed、process ctrl 或者是否已经停在稳态终点。',
      };
    }

    function renderMap(entities) {
      const svg = document.getElementById('situation-map');
      const note = document.getElementById('map-note');
      const width = 960;
      const height = 360;
      const valid = entities.filter((entity) => entity.lon !== null && entity.lat !== null);

      if (!valid.length) {
        svg.innerHTML = '<text x="50%" y="50%" text-anchor="middle" fill="#5d6a70" font-size="16">当前没有可绘制的实体经纬数据</text>';
        note.textContent = '当前没有可用经纬点位。';
        return;
      }

      const allPoints = [];
      for (const entity of valid) {
        allPoints.push({ lon: entity.lon, lat: entity.lat });
        for (const point of entity.trail) {
          allPoints.push(point);
        }
        for (const domain of entity.sensingDomains) {
          for (const point of sensingOutline(domain).points) {
            allPoints.push(point);
          }
        }
      }

      let minLon = Math.min(...allPoints.map((point) => point.lon));
      let maxLon = Math.max(...allPoints.map((point) => point.lon));
      let minLat = Math.min(...allPoints.map((point) => point.lat));
      let maxLat = Math.max(...allPoints.map((point) => point.lat));

      const lonSpan = Math.max(maxLon - minLon, 0.01);
      const latSpan = Math.max(maxLat - minLat, 0.01);
      minLon -= lonSpan * 0.08;
      maxLon += lonSpan * 0.08;
      minLat -= latSpan * 0.08;
      maxLat += latSpan * 0.08;

      const project = (lon, lat) => {
        const x = ((lon - minLon) / (maxLon - minLon)) * width;
        const y = height - ((lat - minLat) / (maxLat - minLat)) * height;
        return [x, y];
      };

      const grid = [];
      for (let i = 1; i < 6; i += 1) {
        const x = (width / 6) * i;
        const y = (height / 6) * i;
        grid.push(`<line x1="${x}" y1="0" x2="${x}" y2="${height}" stroke="rgba(20,92,115,0.10)" />`);
        grid.push(`<line x1="0" y1="${y}" x2="${width}" y2="${y}" stroke="rgba(20,92,115,0.10)" />`);
      }

      const layers = [];
      valid.forEach((entity, index) => {
        const color = palette[index % palette.length];
        for (const domain of entity.sensingDomains) {
          const outline = sensingOutline(domain);
          const polygon = outline.points
            .map((point) => project(point.lon, point.lat).join(','))
            .join(' ');
          const dash = domain.passive ? '7 5' : 'none';
          const opacity = domain.passive ? 0.07 : 0.12;
          layers.push(`<polygon points="${polygon}" fill="${color}" fill-opacity="${opacity}" stroke="${color}" stroke-width="1.4" stroke-dasharray="${dash}" stroke-opacity="0.55" />`);
        }

        const trail = entity.trail
          .map((point) => project(point.lon, point.lat).join(','))
          .join(' ');

        if (entity.trail.length > 1) {
          layers.push(`<polyline points="${trail}" fill="none" stroke="${color}" stroke-width="2.4" stroke-linecap="round" stroke-linejoin="round" opacity="0.68" />`);
        }

        const [x, y] = project(entity.lon, entity.lat);
        if (entity.launching && entity.trail.length > 1) {
          const [launchX, launchY] = project(entity.trail[0].lon, entity.trail[0].lat);
          layers.push(`<circle cx="${launchX}" cy="${launchY}" r="8" fill="none" stroke="${color}" stroke-width="2.4" opacity="0.9" />`);
          layers.push(`<circle cx="${launchX}" cy="${launchY}" r="3" fill="${color}" opacity="0.92" />`);
          layers.push(`<line x1="${launchX - 11}" y1="${launchY}" x2="${launchX - 5}" y2="${launchY}" stroke="${color}" stroke-width="1.4" opacity="0.75" />`);
          layers.push(`<line x1="${launchX + 5}" y1="${launchY}" x2="${launchX + 11}" y2="${launchY}" stroke="${color}" stroke-width="1.4" opacity="0.75" />`);
          layers.push(`<line x1="${launchX}" y1="${launchY - 11}" x2="${launchX}" y2="${launchY - 5}" stroke="${color}" stroke-width="1.4" opacity="0.75" />`);
          layers.push(`<line x1="${launchX}" y1="${launchY + 5}" x2="${launchX}" y2="${launchY + 11}" stroke="${color}" stroke-width="1.4" opacity="0.75" />`);
        }
        const heading = Number.isFinite(entity.headingDeg) ? entity.headingDeg : 0;
        const rotate = -heading;
        layers.push(`<g transform="translate(${x} ${y}) rotate(${rotate})">
          <path d="M 12 0 L -7 -6 L -3 0 L -7 6 Z" fill="${color}" stroke="white" stroke-width="1.8" stroke-linejoin="round" />
          <circle cx="0" cy="0" r="2.4" fill="white" opacity="0.86" />
        </g>`);
        layers.push(`<text x="${x + 10}" y="${y - 10}" fill="${color}" font-size="12" font-weight="700">${entity.label}</text>`);
      });

      svg.innerHTML = `
        <rect x="0" y="0" width="${width}" height="${height}" fill="transparent"></rect>
        ${grid.join('')}
        ${layers.join('')}
      `;
      const sensingDomains = valid.reduce((count, entity) => count + entity.sensingDomains.length, 0);
      note.textContent = `俯视态势边界：lon ${minLon.toFixed(3)} ~ ${maxLon.toFixed(3)}，lat ${minLat.toFixed(3)} ~ ${maxLat.toFixed(3)}。感知域叠加 ${sensingDomains} 个，航迹按经纬度平面绘制。`;
    }

    function renderTable(entities) {
      const tbody = document.getElementById('entity-table-body');
      if (!entities.length) {
        tbody.innerHTML = '<tr><td colspan="9" class="meta">当前没有运行态实体。</td></tr>';
        return;
      }

      tbody.innerHTML = entities.map((entity, index) => {
        const color = palette[index % palette.length];
        const statusClass = entity.mounted ? 'pill steady' : (entity.moving ? 'pill' : (entity.launching ? 'pill warn' : 'pill steady'));
        const statusText = entity.mounted ? `mounted:${entity.mountedToAgentId || '-'}` : (entity.moving ? 'moving' : (entity.launching ? 'launched' : 'steady'));
        const maxRadius = entity.sensingDomains.reduce(
          (max, domain) => Math.max(max, domain.radiusM || 0),
          0,
        );
        const sensingText = entity.sensingDomains.length
          ? `${entity.sensingDomains.length} / ${formatRadiusKm(maxRadius)}`
          : '-';
        return `
          <tr>
            <td>
              <span class="entity-chip">
                <span class="entity-dot" style="background:${color}"></span>
                <span>${entity.label}</span>
              </span>
            </td>
            <td><span class="${statusClass}">${statusText}</span></td>
            <td class="mono">${formatNumber(entity.lon)}</td>
            <td class="mono">${formatNumber(entity.lat)}</td>
            <td class="mono">${formatNumber(entity.hgt, 1)}</td>
            <td class="mono">${formatSpeed(entity.speedMps)}</td>
            <td class="mono">${formatHeading(entity.headingDeg)}</td>
            <td class="mono">${entity.cycleCount ?? '-'}</td>
            <td class="mono">${sensingText}</td>
          </tr>
        `;
      }).join('');
    }

    function actionEntities(entities) {
      return entities.filter((entity) => Array.isArray(entity.actions) && entity.actions.length > 0);
    }

    function selectedActionEntity() {
      return actionState.entities.find((entity) => entity.entityId === actionState.selectedAgentId)
        || actionState.entities[0]
        || null;
    }

    function selectedAction(entity) {
      if (!entity) return null;
      return entity.actions.find((action) => action.actionKeyword === actionState.selectedActionKeyword)
        || entity.actions[0]
        || null;
    }

    function renderActionParams(action) {
      const params = document.getElementById('action-params');
      if (!action || !action.parameters.length) {
        params.innerHTML = '<div class="meta">No parameters.</div>';
        return;
      }

      params.innerHTML = action.parameters.map((param) => `
        <div class="field">
          <label for="action-param-${param.keyword}">${param.label || param.keyword}</label>
          <input id="action-param-${param.keyword}" data-action-param="${param.keyword}" value="${param.defaultValue || ''}" inputmode="decimal">
        </div>
      `).join('');
    }

    function renderActions(entities) {
      const agentSelect = document.getElementById('action-agent');
      const actionSelect = document.getElementById('action-type');
      const runButton = document.getElementById('action-run');
      const status = document.getElementById('action-status');
      actionState.entities = actionEntities(entities);

      if (!actionState.entities.length) {
        agentSelect.innerHTML = '<option value="">No actions</option>';
        actionSelect.innerHTML = '<option value="">-</option>';
        renderActionParams(null);
        runButton.disabled = true;
        status.textContent = 'No runtime action catalog entries.';
        return;
      }

      if (!actionState.entities.some((entity) => entity.entityId === actionState.selectedAgentId)) {
        actionState.selectedAgentId = actionState.entities[0].entityId;
      }

      agentSelect.innerHTML = actionState.entities.map((entity) => `
        <option value="${entity.entityId}" ${entity.entityId === actionState.selectedAgentId ? 'selected' : ''}>${entity.label} (${entity.entityId})</option>
      `).join('');

      const entity = selectedActionEntity();
      if (!entity.actions.some((action) => action.actionKeyword === actionState.selectedActionKeyword)) {
        actionState.selectedActionKeyword = entity.actions[0].actionKeyword;
      }

      actionSelect.innerHTML = entity.actions.map((action) => `
        <option value="${action.actionKeyword}" ${action.actionKeyword === actionState.selectedActionKeyword ? 'selected' : ''}>${action.label}</option>
      `).join('');

      const action = selectedAction(entity);
      const paramKey = action
        ? `${entity.entityId}::${action.actionKeyword}::${action.parameters.map((param) => param.keyword).join(',')}`
        : '';
      if (actionState.renderedParamKey !== paramKey) {
        renderActionParams(action);
        actionState.renderedParamKey = paramKey;
      }
      runButton.disabled = false;
    }

    async function runSelectedAction() {
      const entity = selectedActionEntity();
      const action = selectedAction(entity);
      const status = document.getElementById('action-status');
      const runButton = document.getElementById('action-run');
      if (!entity || !action) return;

      const axnVars = {};
      document.querySelectorAll('[data-action-param]').forEach((input) => {
        const raw = input.value.trim();
        const numeric = Number(raw);
        axnVars[input.dataset.actionParam] = raw !== '' && Number.isFinite(numeric) ? numeric : raw;
      });

      runButton.disabled = true;
      status.textContent = `running ${action.actionKeyword} on ${entity.entityId}`;
      try {
        const response = await fetch('/PoiCmd', {
          method: 'POST',
          headers: { 'content-type': 'application/json' },
          body: JSON.stringify({
            agentId: entity.entityId,
            parameters: [{
              axnKeyword: action.actionKeyword,
              axnVars: [JSON.stringify(axnVars)],
            }],
          }),
        });
        const payload = await response.json();
        if (!response.ok) {
          throw new Error(payload?.msg || payload?.message || `HTTP ${response.status}`);
        }
        status.textContent = `applied ${action.actionKeyword} on ${entity.entityId}`;
        eventPager.page = 1;
        await Promise.all([refreshOverview(), refreshEvents()]);
      } catch (error) {
        status.textContent = `action failed: ${error}`;
      } finally {
        runButton.disabled = false;
      }
    }

    function renderEvents(events) {
      const tbody = document.getElementById('event-table-body');
      if (!events.length) {
        tbody.innerHTML = '<tr><td colspan="8" class="meta">No add/update/remove events in the current window.</td></tr>';
        return;
      }

      tbody.innerHTML = events.map((event) => {
        const pillClass = event.category === 'add'
          ? 'pill'
          : (event.category === 'remove' ? 'pill warn' : 'pill steady');
        return `
          <tr>
            <td class="mono">${event.clock}</td>
            <td><span class="${pillClass}">${event.category}</span></td>
            <td class="mono">${event.eventType}</td>
            <td class="mono">${event.sourceId || '-'}</td>
            <td class="mono">${event.targetId || '-'}</td>
            <td class="mono">${formatEventPosition(event.sourcePosition)}</td>
            <td class="mono">${formatEventPosition(event.targetPosition)}</td>
            <td class="mono">${event.cycleCount ?? '-'}</td>
          </tr>
        `;
      }).join('');
    }

    function applyEventPage(pageData) {
      eventPager.page = pageData.page;
      eventPager.pageSize = pageData.pageSize;
      eventPager.totalPages = pageData.totalPages;
      eventPager.totalEvents = pageData.totalEvents;

      document.getElementById('event-page-size').value = String(pageData.pageSize);
      document.getElementById('event-page-label').textContent = `Page ${pageData.page} / ${pageData.totalPages}`;

      const rangeStart = pageData.totalEvents === 0
        ? 0
        : ((pageData.page - 1) * pageData.pageSize) + 1;
      const rangeEnd = pageData.totalEvents === 0
        ? 0
        : (rangeStart + pageData.events.length - 1);
      document.getElementById('event-page-meta').textContent =
        `Tracked events ${rangeStart}-${rangeEnd} of ${pageData.totalEvents}. Newest events stay on page 1.`;

      document.getElementById('event-latest').disabled = pageData.totalEvents === 0 || pageData.page === 1;
      document.getElementById('event-newer').disabled = pageData.totalEvents === 0 || pageData.page === 1;
      document.getElementById('event-older').disabled = pageData.totalEvents === 0 || pageData.page >= pageData.totalPages;

      renderEvents(pageData.events);
    }

    function applyOverview(overview) {
      document.getElementById('hero-status').lastElementChild.textContent = overview.snapshot.status;
      document.getElementById('simid').textContent = overview.snapshot.simid || '-';
      document.getElementById('scene-id').textContent = overview.snapshot.sceneId || '-';
      document.getElementById('runtime-agents').textContent = overview.snapshot.runtimeAgentCount;
      document.getElementById('event-summary').textContent = `${overview.snapshot.eventCount} / ${overview.snapshot.replayFrameCount}`;
      document.getElementById('latest-cycle').textContent = overview.movement.latestCycleCount;
      document.getElementById('moving-entities').textContent = overview.movement.movingEntities;
      document.getElementById('movement-events').textContent = overview.movement.movementEventsInTail;
      document.getElementById('movement-failed').textContent = overview.movement.movementFailedEventsInTail;
      document.getElementById('stationary-entities').textContent = overview.movement.stationaryEntities;
      document.getElementById('last-update').textContent = formatTimestamp(overview.movement.lastEventTimestampMs);
      document.getElementById('sensing-domain-count').textContent = overview.sensing.domainCount;
      document.getElementById('max-sensor-radius').textContent = formatRadiusKm(overview.sensing.maxRadiusM);

      const diagnosis = diagnose(overview);
      const title = document.getElementById('diagnosis-title');
      const body = document.getElementById('diagnosis-body');
      title.textContent = diagnosis.title;
      body.textContent = diagnosis.body;
      title.className = `diagnosis-title tone-${diagnosis.tone}`;

      renderMap(overview.entities);
      renderTable(overview.entities);
      renderActions(overview.entities);
    }

    async function refreshEvents() {
      if (eventRefreshInFlight) {
        return;
      }
      eventRefreshInFlight = true;
      try {
        const response = await fetch(`/__ui/events?page=${eventPager.page}&pageSize=${eventPager.pageSize}`, {
          cache: 'no-store',
        });
        if (!response.ok) {
          throw new Error(`HTTP ${response.status}`);
        }
        const pageData = await response.json();
        applyEventPage(pageData);
      } catch (error) {
        const tbody = document.getElementById('event-table-body');
        tbody.innerHTML = `<tr><td colspan="8" class="meta">Failed to load events: ${error}</td></tr>`;
      } finally {
        eventRefreshInFlight = false;
      }
    }

    async function restartSimulation() {
      const buttons = Array.from(document.querySelectorAll('[data-restart-button]'));
      const status = document.getElementById('restart-status');
      buttons.forEach((button) => {
        button.disabled = true;
        button.textContent = '重启中';
      });
      status.textContent = '正在重启缓存想定...';

      try {
        const response = await fetch('/__ui/restart', {
          method: 'POST',
          cache: 'no-store',
        });
        const payload = await response.json();
        if (!response.ok || !payload.ok) {
          throw new Error(payload.message || `HTTP ${response.status}`);
        }
        previousOverview = null;
        eventPager.page = 1;
        status.textContent = `已重启 ${payload.simid || 'simulation'}，事件窗口已重置。`;
        await Promise.all([refreshOverview(), refreshEvents()]);
      } catch (error) {
        status.textContent = `重启失败：${error}`;
      } finally {
        buttons.forEach((button) => {
          button.disabled = false;
          button.textContent = '重启想定';
        });
      }
    }

    async function refreshOverview() {
      if (overviewRefreshInFlight) {
        return;
      }
      overviewRefreshInFlight = true;
      try {
        const response = await fetch('/__ui/overview', { cache: 'no-store' });
        if (!response.ok) {
          throw new Error(`HTTP ${response.status}`);
        }
        const overview = await response.json();
        applyOverview(overview);
      } catch (error) {
        const title = document.getElementById('diagnosis-title');
        const body = document.getElementById('diagnosis-body');
        title.textContent = '态势数据拉取失败';
        title.className = 'diagnosis-title tone-warn';
        body.textContent = `页面仍然可访问，但最近一次刷新失败：${error}`;
      } finally {
        overviewRefreshInFlight = false;
      }
    }

    document.getElementById('event-latest').addEventListener('click', async () => {
      eventPager.page = 1;
      await refreshEvents();
    });
    document.getElementById('event-newer').addEventListener('click', async () => {
      eventPager.page = Math.max(1, eventPager.page - 1);
      await refreshEvents();
    });
    document.getElementById('event-older').addEventListener('click', async () => {
      eventPager.page = Math.min(eventPager.totalPages, eventPager.page + 1);
      await refreshEvents();
    });
    document.getElementById('event-page-size').addEventListener('change', async (event) => {
      eventPager.pageSize = Number(event.target.value) || 25;
      eventPager.page = 1;
      await refreshEvents();
    });
    document.getElementById('action-agent').addEventListener('change', (event) => {
      actionState.selectedAgentId = event.target.value;
      actionState.selectedActionKeyword = '';
      actionState.renderedParamKey = '';
      renderActions(actionState.entities);
    });
    document.getElementById('action-type').addEventListener('change', (event) => {
      actionState.selectedActionKeyword = event.target.value;
      actionState.renderedParamKey = '';
      renderActions(actionState.entities);
    });
    document.getElementById('action-run').addEventListener('click', runSelectedAction);
    document.querySelectorAll('[data-restart-button]').forEach((button) => {
      button.addEventListener('click', restartSimulation);
    });

    refreshOverview();
    refreshEvents();
    window.setInterval(refreshOverview, situationRefreshMs);
    window.setInterval(refreshEvents, eventRefreshMs);
  </script>
</body>
</html>"##;

    template
        .replace("{{", "{")
        .replace("}}", "}")
        .replace("__STATUS__", status)
        .replace("__SIMID__", simid)
        .replace("__SCENE_ID__", scene_id)
        .replace("__RUNTIME_AGENT_COUNT__", &runtime_agent_count.to_string())
        .replace("__EVENT_COUNT__", &event_count.to_string())
        .replace("__REPLAY_FRAME_COUNT__", &replay_frame_count.to_string())
        .replace("__LATEST_CYCLE_COUNT__", &latest_cycle_count.to_string())
        .replace("__MOVING_ENTITIES__", &moving_entities.to_string())
        .replace(
            "__SENSING_DOMAIN_COUNT__",
            &sensing_domain_count.to_string(),
        )
}

fn render_h3_page(status: &str, simid: Option<&str>, scene_id: Option<&str>) -> String {
    let simid = simid.filter(|value| !value.is_empty()).unwrap_or("-");
    let scene_id = scene_id.filter(|value| !value.is_empty()).unwrap_or("-");
    let template = r##"<!DOCTYPE html>
<html lang="zh-CN">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>H3 Grid Interaction - Gaeactor Engine V2</title>
  <style>
    :root {
      color-scheme: light;
      --bg: #f6f7f4;
      --panel: #ffffff;
      --ink: #1e272c;
      --muted: #647178;
      --line: #d8dfdc;
      --cell: #d8e9e4;
      --cell-active: #f0b84b;
      --entity: #1f6fb2;
      --sensor: #c3483e;
      --observe: #2d8a58;
    }
    * { box-sizing: border-box; }
    body {
      margin: 0;
      font-family: "Segoe UI", "PingFang SC", "Microsoft YaHei", sans-serif;
      color: var(--ink);
      background: var(--bg);
    }
    header {
      display: flex;
      align-items: center;
      justify-content: space-between;
      gap: 16px;
      padding: 18px 22px;
      border-bottom: 1px solid var(--line);
      background: rgba(255,255,255,0.94);
      position: sticky;
      top: 0;
      z-index: 4;
    }
    h1 {
      margin: 0;
      font-size: 22px;
      line-height: 1.1;
      letter-spacing: 0;
    }
    .meta, .stat-label, .empty {
      color: var(--muted);
      font-size: 12px;
    }
    .toolbar {
      display: flex;
      align-items: center;
      flex-wrap: wrap;
      gap: 8px;
    }
    .button, .toggle {
      border: 1px solid var(--line);
      border-radius: 8px;
      background: var(--panel);
      color: var(--ink);
      min-height: 34px;
      padding: 7px 10px;
      font-size: 13px;
      font-weight: 650;
      cursor: pointer;
      text-decoration: none;
    }
    .toggle.active {
      border-color: #7eb09f;
      background: #e6f3ef;
    }
    main {
      display: grid;
      grid-template-columns: minmax(0, 1fr) 360px;
      min-height: calc(100vh - 72px);
    }
    .map-wrap {
      position: relative;
      min-width: 0;
      border-right: 1px solid var(--line);
      background:
        linear-gradient(90deg, rgba(30,39,44,0.05) 1px, transparent 1px),
        linear-gradient(180deg, rgba(30,39,44,0.05) 1px, transparent 1px);
      background-size: 42px 42px;
    }
    svg {
      width: 100%;
      height: calc(100vh - 72px);
      min-height: 520px;
      display: block;
    }
    .cell {
      fill: var(--cell);
      stroke: rgba(30,39,44,0.36);
      stroke-width: 1.2;
      vector-effect: non-scaling-stroke;
      cursor: pointer;
      transition: fill 0.12s ease, opacity 0.12s ease;
    }
    .cell:hover, .cell.selected {
      fill: var(--cell-active);
      opacity: 0.92;
    }
    .cell.covered {
      fill: #f5ded6;
      stroke: rgba(195,72,62,0.5);
    }
    .cell.observed {
      fill: #cfead6;
      stroke: rgba(45,138,88,0.58);
    }
    .entity-dot, .sensor-dot {
      stroke: #fff;
      stroke-width: 2;
      vector-effect: non-scaling-stroke;
      pointer-events: none;
    }
    .entity-dot { fill: var(--entity); }
    .sensor-dot { fill: var(--sensor); }
    .observe-line {
      stroke: var(--observe);
      stroke-width: 1.5;
      stroke-dasharray: 6 5;
      vector-effect: non-scaling-stroke;
      pointer-events: none;
    }
    aside {
      min-width: 0;
      background: var(--panel);
      overflow: auto;
      height: calc(100vh - 72px);
    }
    .panel {
      padding: 16px;
      border-bottom: 1px solid var(--line);
    }
    .stats {
      display: grid;
      grid-template-columns: 1fr 1fr;
      gap: 10px;
    }
    .stat {
      border: 1px solid var(--line);
      border-radius: 8px;
      padding: 10px;
      background: #fbfcfa;
    }
    .stat-value {
      font-size: 24px;
      font-weight: 760;
      line-height: 1;
      margin-top: 4px;
    }
    h2 {
      margin: 0 0 10px;
      font-size: 15px;
      letter-spacing: 0;
    }
    .mono {
      font-family: "Cascadia Mono", "Consolas", monospace;
      font-size: 12px;
      overflow-wrap: anywhere;
    }
    .list {
      display: grid;
      gap: 8px;
    }
    .row {
      display: flex;
      justify-content: space-between;
      gap: 12px;
      border: 1px solid var(--line);
      border-radius: 8px;
      padding: 8px 9px;
      background: #fbfcfa;
    }
    .badge {
      display: inline-flex;
      align-items: center;
      min-height: 22px;
      padding: 3px 7px;
      border-radius: 999px;
      font-size: 12px;
      font-weight: 700;
      background: #eef2ef;
      color: var(--muted);
    }
    @media (max-width: 900px) {
      header { align-items: flex-start; flex-direction: column; }
      main { grid-template-columns: 1fr; }
      svg { height: 62vh; min-height: 420px; }
      aside { height: auto; border-top: 1px solid var(--line); }
    }
  </style>
</head>
<body>
  <header>
    <div>
      <h1>H3 Grid Interaction</h1>
      <div class="meta"><span id="status">__STATUS__</span> · <span class="mono" id="simid">__SIMID__</span> · <span class="mono" id="scene-id">__SCENE_ID__</span></div>
    </div>
    <div class="toolbar">
      <a class="button" href="/">Overview</a>
      <button class="toggle active" type="button" data-layer="entities">Entities</button>
      <button class="toggle active" type="button" data-layer="sensors">Sensors</button>
      <button class="toggle active" type="button" data-layer="observations">Observations</button>
      <span class="badge" id="refresh-rate">10 Hz</span>
    </div>
  </header>
  <main>
    <section class="map-wrap">
      <svg id="h3-map" viewBox="0 0 1200 720" role="img" aria-label="H3 grid interaction map"></svg>
    </section>
    <aside>
      <section class="panel">
        <div class="stats">
          <div class="stat"><div class="stat-label">Cells</div><div class="stat-value" id="cell-count">0</div></div>
          <div class="stat"><div class="stat-label">Entities</div><div class="stat-value" id="entity-count">0</div></div>
          <div class="stat"><div class="stat-label">Sensors</div><div class="stat-value" id="sensor-count">0</div></div>
          <div class="stat"><div class="stat-label">Observations</div><div class="stat-value" id="observation-count">0</div></div>
        </div>
      </section>
      <section class="panel">
        <h2>Selected Cell</h2>
        <div id="cell-detail" class="empty">No cell selected.</div>
      </section>
      <section class="panel">
        <h2>Current Observations</h2>
        <div id="observation-list" class="list empty">No observations.</div>
      </section>
      <section class="panel">
        <h2>Live Events</h2>
        <div id="event-list" class="list empty">No grid events.</div>
      </section>
    </aside>
  </main>
  <script>
    const refreshMs = 100;
    const map = document.getElementById('h3-map');
    const layers = { entities: true, sensors: true, observations: true };
    let selectedCellId = null;
    let lastSnapshot = null;

    const esc = (value) => String(value ?? '').replace(/[&<>"']/g, (char) => ({
      '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;'
    }[char]));

    function number(value, digits = 3) {
      return Number.isFinite(value) ? value.toFixed(digits) : '-';
    }

    function boundsFor(snapshot) {
      const points = [];
      snapshot.cells.forEach((cell) => cell.boundary.forEach((point) => points.push(point)));
      snapshot.entities.forEach((entity) => points.push({ lon: entity.lng, lat: entity.lat }));
      snapshot.sensors.forEach((sensor) => points.push({ lon: sensor.centerLng, lat: sensor.centerLat }));
      if (!points.length) {
        return { minLon: 119, maxLon: 122, minLat: 22, maxLat: 25 };
      }
      let minLon = Math.min(...points.map((point) => point.lon));
      let maxLon = Math.max(...points.map((point) => point.lon));
      let minLat = Math.min(...points.map((point) => point.lat));
      let maxLat = Math.max(...points.map((point) => point.lat));
      const lonPad = Math.max((maxLon - minLon) * 0.12, 0.03);
      const latPad = Math.max((maxLat - minLat) * 0.12, 0.03);
      return { minLon: minLon - lonPad, maxLon: maxLon + lonPad, minLat: minLat - latPad, maxLat: maxLat + latPad };
    }

    function projector(bounds) {
      const width = 1200;
      const height = 720;
      return (lon, lat) => ({
        x: ((lon - bounds.minLon) / Math.max(bounds.maxLon - bounds.minLon, 1e-9)) * width,
        y: height - ((lat - bounds.minLat) / Math.max(bounds.maxLat - bounds.minLat, 1e-9)) * height,
      });
    }

    function renderMap(snapshot) {
      const project = projector(boundsFor(snapshot));
      const cells = snapshot.cells.map((cell) => {
        const points = cell.boundary.map((point) => {
          const pos = project(point.lon, point.lat);
          return `${pos.x.toFixed(1)},${pos.y.toFixed(1)}`;
        }).join(' ');
        const classes = ['cell'];
        if (layers.sensors && cell.sensors.length > 0) classes.push('covered');
        if (cell.observationCount > 0) classes.push('observed');
        if (String(cell.cellId) === String(selectedCellId)) classes.push('selected');
        const title = [
          cell.cellHex,
          cell.sensors.length ? `sensors: ${cell.sensors.join(', ')}` : '',
          cell.entities.length ? `entities: ${cell.entities.join(', ')}` : '',
        ].filter(Boolean).join('\\n');
        return `<polygon class="${classes.join(' ')}" points="${points}" data-cell-id="${esc(cell.cellId)}"><title>${esc(title)}</title></polygon>`;
      }).join('');

      const sensors = layers.sensors ? snapshot.sensors.map((sensor) => {
        const pos = project(sensor.centerLng, sensor.centerLat);
        return `<circle class="sensor-dot" cx="${pos.x.toFixed(1)}" cy="${pos.y.toFixed(1)}" r="6"><title>${esc(sensor.sensorId)}</title></circle>`;
      }).join('') : '';

      const entityById = new Map(snapshot.entities.map((entity) => [entity.entityId, entity]));
      const sensorById = new Map(snapshot.sensors.map((sensor) => [sensor.sensorId, sensor]));
      const observations = layers.observations ? snapshot.observations.map((observation) => {
        const entity = entityById.get(observation.entityId);
        const sensor = sensorById.get(observation.sensorId);
        if (!entity || !sensor) return '';
        const from = project(sensor.centerLng, sensor.centerLat);
        const to = project(entity.lng, entity.lat);
        return `<line class="observe-line" x1="${from.x.toFixed(1)}" y1="${from.y.toFixed(1)}" x2="${to.x.toFixed(1)}" y2="${to.y.toFixed(1)}"></line>`;
      }).join('') : '';

      const entities = layers.entities ? snapshot.entities.map((entity) => {
        const pos = project(entity.lng, entity.lat);
        return `<circle class="entity-dot" cx="${pos.x.toFixed(1)}" cy="${pos.y.toFixed(1)}" r="5"><title>${esc(entity.entityId)}</title></circle>`;
      }).join('') : '';

      map.innerHTML = `${cells}${observations}${sensors}${entities}`;
      map.querySelectorAll('[data-cell-id]').forEach((node) => {
        node.addEventListener('click', () => {
          selectedCellId = node.getAttribute('data-cell-id');
          renderMap(lastSnapshot);
          renderCellDetail(lastSnapshot);
        });
      });
    }

    function renderCellDetail(snapshot) {
      const target = document.getElementById('cell-detail');
      const cell = snapshot.cells.find((candidate) => String(candidate.cellId) === String(selectedCellId));
      if (!cell) {
        target.className = 'empty';
        target.textContent = 'No cell selected.';
        return;
      }
      target.className = '';
      target.innerHTML = `
        <div class="list">
          <div class="row"><span>H3</span><span class="mono">${esc(cell.cellHex)}</span></div>
          <div class="row"><span>Center</span><span class="mono">${number(cell.centerLng)}, ${number(cell.centerLat)}</span></div>
          <div class="row"><span>Entities</span><span>${cell.entities.length}</span></div>
          <div class="row"><span>Sensors</span><span>${cell.sensors.length}</span></div>
          <div class="row"><span>Observations</span><span>${cell.observationCount}</span></div>
          <div class="row"><span>Entity Ids</span><span class="mono">${esc(cell.entities.join(', ') || '-')}</span></div>
          <div class="row"><span>Sensor Ids</span><span class="mono">${esc(cell.sensors.join(', ') || '-')}</span></div>
        </div>`;
    }

    function renderObservations(snapshot) {
      const target = document.getElementById('observation-list');
      if (!snapshot.observations.length) {
        target.className = 'list empty';
        target.textContent = 'No observations.';
        return;
      }
      target.className = 'list';
      target.innerHTML = snapshot.observations.slice(0, 18).map((observation) => `
        <div class="row">
          <span class="mono">${esc(observation.sensorId)}</span>
          <span class="mono">${esc(observation.entityId)} · ${number(observation.rangeKm, 2)} km</span>
        </div>`).join('');
    }

    function renderEvents(snapshot) {
      const target = document.getElementById('event-list');
      if (!snapshot.recentEvents.length) {
        target.className = 'list empty';
        target.textContent = 'No grid events.';
        return;
      }
      target.className = 'list';
      target.innerHTML = snapshot.recentEvents.slice(0, 20).map((event) => `
        <div class="row">
          <span>${esc(event.eventType)}</span>
          <span class="mono">${esc([event.entityId, event.sensorId].filter(Boolean).join(' / ') || '-')}</span>
        </div>`).join('');
    }

    function applySnapshot(snapshot) {
      lastSnapshot = snapshot;
      document.getElementById('status').textContent = snapshot.status;
      document.getElementById('simid').textContent = snapshot.simid || '-';
      document.getElementById('scene-id').textContent = snapshot.sceneId || '-';
      document.getElementById('cell-count').textContent = snapshot.cellCount;
      document.getElementById('entity-count').textContent = snapshot.entityCount;
      document.getElementById('sensor-count').textContent = snapshot.sensorCount;
      document.getElementById('observation-count').textContent = snapshot.observationCount;
      renderMap(snapshot);
      renderCellDetail(snapshot);
      renderObservations(snapshot);
      renderEvents(snapshot);
    }

    async function refresh() {
      const response = await fetch('/__ui/h3', { cache: 'no-store' });
      if (!response.ok) throw new Error(`H3 snapshot failed: ${response.status}`);
      applySnapshot(await response.json());
    }

    document.querySelectorAll('[data-layer]').forEach((button) => {
      button.addEventListener('click', () => {
        const layer = button.getAttribute('data-layer');
        layers[layer] = !layers[layer];
        button.classList.toggle('active', layers[layer]);
        if (lastSnapshot) renderMap(lastSnapshot);
      });
    });

    refresh().catch(console.error);
    window.setInterval(() => refresh().catch(console.error), refreshMs);
  </script>
</body>
</html>"##;

    template
        .replace("__STATUS__", status)
        .replace("__SIMID__", simid)
        .replace("__SCENE_ID__", scene_id)
}

#[derive(Debug, Clone, Serialize)]
#[serde(rename_all = "camelCase")]
struct UiOverview {
    snapshot: UiSnapshot,
    movement: UiMovementSummary,
    sensing: UiSensingSummary,
    entities: Vec<UiEntity>,
}

#[derive(Debug, Clone, Deserialize)]
#[serde(rename_all = "camelCase")]
struct UiEventPageQuery {
    page: Option<usize>,
    page_size: Option<usize>,
}

#[derive(Debug, Clone, Serialize)]
#[serde(rename_all = "camelCase")]
struct UiEventPage {
    page: usize,
    page_size: usize,
    total_pages: usize,
    total_events: usize,
    events: Vec<UiEvent>,
}

#[derive(Debug, Clone, Serialize)]
#[serde(rename_all = "camelCase")]
struct UiRestartResponse {
    ok: bool,
    message: String,
    simid: Option<String>,
    status: String,
}

#[derive(Debug, Clone, Serialize)]
#[serde(rename_all = "camelCase")]
struct UiH3Snapshot {
    status: String,
    simid: Option<String>,
    scene_id: Option<String>,
    resolution: u8,
    edge_length_km: f64,
    cell_count: usize,
    entity_count: usize,
    sensor_count: usize,
    observation_count: usize,
    cells: Vec<UiH3Cell>,
    entities: Vec<UiH3Entity>,
    sensors: Vec<UiH3Sensor>,
    observations: Vec<UiH3Observation>,
    recent_events: Vec<UiH3Event>,
}

#[derive(Debug, Clone, Serialize)]
#[serde(rename_all = "camelCase")]
struct UiH3Cell {
    cell_id: u64,
    cell_hex: String,
    center_lng: f64,
    center_lat: f64,
    boundary: Vec<UiPoint>,
    entities: Vec<String>,
    sensors: Vec<String>,
    observation_count: usize,
}

#[derive(Debug, Clone, Serialize)]
#[serde(rename_all = "camelCase")]
struct UiH3Entity {
    entity_id: String,
    cell_id: u64,
    lng: f64,
    lat: f64,
}

#[derive(Debug, Clone, Serialize)]
#[serde(rename_all = "camelCase")]
struct UiH3Sensor {
    sensor_id: String,
    owner_entity_id: String,
    center_lng: f64,
    center_lat: f64,
    radius_km: f64,
    usage: u8,
    frequency_hz: f64,
    bandwidth_hz: f64,
    tx_power_watts: f64,
    min_received_power_watts: f64,
    propagator_model: u32,
    full_scan: bool,
    indexed_cell_count: usize,
}

#[derive(Debug, Clone, Serialize)]
#[serde(rename_all = "camelCase")]
struct UiH3Observation {
    entity_id: String,
    sensor_id: String,
    entity_cell_id: Option<u64>,
    sensor_cell_id: Option<u64>,
    entity_lng: f64,
    entity_lat: f64,
    sensor_lng: f64,
    sensor_lat: f64,
    range_km: f64,
    bearing_deg: f64,
}

#[derive(Debug, Clone, Serialize)]
#[serde(rename_all = "camelCase")]
struct UiH3Event {
    event_type: String,
    timestamp_ms: u64,
    entity_id: Option<String>,
    sensor_id: Option<String>,
}

#[derive(Debug, Clone, Serialize)]
#[serde(rename_all = "camelCase")]
struct UiSnapshot {
    status: String,
    simid: Option<String>,
    scene_id: Option<String>,
    agent_count: usize,
    runtime_agent_count: usize,
    event_count: usize,
    replay_frame_count: usize,
}

#[derive(Debug, Clone, Serialize)]
#[serde(rename_all = "camelCase")]
struct UiMovementSummary {
    latest_cycle_count: u64,
    moving_entities: usize,
    stationary_entities: usize,
    movement_events_in_tail: usize,
    movement_failed_events_in_tail: usize,
    last_event_timestamp_ms: Option<u64>,
}

#[derive(Debug, Clone, Serialize)]
#[serde(rename_all = "camelCase")]
struct UiSensingSummary {
    domain_count: usize,
    carrier_count: usize,
    max_radius_m: f64,
}

#[derive(Debug, Clone, Serialize)]
#[serde(rename_all = "camelCase")]
struct UiEntity {
    entity_id: String,
    entity_kind: String,
    label: String,
    lon: Option<f64>,
    lat: Option<f64>,
    hgt: Option<f64>,
    speed_mps: Option<f64>,
    heading_deg: Option<f64>,
    cycle_count: Option<u64>,
    moving: bool,
    launching: bool,
    mounted: bool,
    mounted_to_agent_id: Option<String>,
    actions: Vec<UiAction>,
    sensing_domains: Vec<UiSensingDomain>,
    trail: Vec<UiPoint>,
}

#[derive(Debug, Clone, Serialize)]
#[serde(rename_all = "camelCase")]
struct UiAction {
    action_keyword: String,
    label: String,
    parameters: Vec<UiActionParameter>,
}

#[derive(Debug, Clone, Serialize)]
#[serde(rename_all = "camelCase")]
struct UiActionParameter {
    keyword: String,
    label: String,
    default_value: String,
    value_type: String,
}

#[derive(Debug, Clone, Serialize)]
#[serde(rename_all = "camelCase")]
struct UiPoint {
    lon: f64,
    lat: f64,
}

#[derive(Debug, Clone, Serialize)]
#[serde(rename_all = "camelCase")]
struct UiSensingDomain {
    field_id: String,
    field_label: String,
    modsig: String,
    radius_m: f64,
    azimuth_deg: f64,
    sweep_deg: f64,
    pitch_deg: f64,
    passive: bool,
    center: UiPoint,
}

#[derive(Debug, Clone, Serialize)]
#[serde(rename_all = "camelCase")]
struct UiEvent {
    category: String,
    event_id: String,
    event_type: String,
    timestamp_ms: u64,
    clock: String,
    cycle_count: Option<u64>,
    source_id: Option<String>,
    target_id: Option<String>,
    source_position: Option<UiEventPosition>,
    target_position: Option<UiEventPosition>,
}

#[derive(Debug, Clone, Serialize)]
#[serde(rename_all = "camelCase")]
struct UiEventPosition {
    lon: f64,
    lat: f64,
    hgt: Option<f64>,
}

fn build_ui_h3_snapshot(runtime: &SharedSimulationRuntime) -> UiH3Snapshot {
    let snapshot = runtime.runtime_snapshot();
    let spatial = runtime.spatial_index_snapshot();
    let cells = spatial
        .cells
        .into_iter()
        .map(|cell| UiH3Cell {
            cell_id: cell.cell_id,
            cell_hex: cell.cell_hex,
            center_lng: cell.center_lng,
            center_lat: cell.center_lat,
            boundary: cell
                .boundary
                .into_iter()
                .map(|point| UiPoint {
                    lon: point.lng,
                    lat: point.lat,
                })
                .collect(),
            entities: cell.entities,
            sensors: cell.sensors,
            observation_count: cell.observation_count,
        })
        .collect::<Vec<_>>();
    let entities = spatial
        .entities
        .into_iter()
        .map(|entity| UiH3Entity {
            entity_id: entity.entity_id,
            cell_id: entity.cell_id,
            lng: entity.lng,
            lat: entity.lat,
        })
        .collect::<Vec<_>>();
    let sensors = spatial
        .sensors
        .into_iter()
        .map(|sensor| UiH3Sensor {
            sensor_id: sensor.sensor_id,
            owner_entity_id: sensor.owner_entity_id,
            center_lng: sensor.center_lng,
            center_lat: sensor.center_lat,
            radius_km: sensor.radius_km,
            usage: sensor.usage,
            frequency_hz: sensor.frequency_hz,
            bandwidth_hz: sensor.bandwidth_hz,
            tx_power_watts: sensor.tx_power_watts,
            min_received_power_watts: sensor.min_received_power_watts,
            propagator_model: sensor.propagator_model,
            full_scan: sensor.full_scan,
            indexed_cell_count: sensor.indexed_cell_count,
        })
        .collect::<Vec<_>>();
    let observations = spatial
        .observations
        .into_iter()
        .map(|observation| UiH3Observation {
            entity_id: observation.entity_id,
            sensor_id: observation.sensor_id,
            entity_cell_id: observation.entity_cell_id,
            sensor_cell_id: observation.sensor_cell_id,
            entity_lng: observation.observation.entity_lng,
            entity_lat: observation.observation.entity_lat,
            sensor_lng: observation.observation.sensor_lng,
            sensor_lat: observation.observation.sensor_lat,
            range_km: observation.observation.range_km,
            bearing_deg: observation.observation.bearing_deg,
        })
        .collect::<Vec<_>>();
    let recent_events = runtime
        .recent_events(160)
        .events
        .into_iter()
        .filter(|event| is_h3_event_type(&event.event_type))
        .take(40)
        .map(|event| UiH3Event {
            event_type: event.event_type,
            timestamp_ms: event.timestamp_ms,
            entity_id: extract_string(
                &event.payload,
                &["entityId", "agentId", "sourceId", "targetId"],
            ),
            sensor_id: extract_string(&event.payload, &["sensorId", "fieldId", "relayAgentId"]),
        })
        .collect::<Vec<_>>();

    UiH3Snapshot {
        status: snapshot.status,
        simid: snapshot.simid,
        scene_id: snapshot.scene_definition.map(|scene| scene.scene_id),
        resolution: spatial.resolution,
        edge_length_km: spatial.edge_length_km,
        cell_count: cells.len(),
        entity_count: entities.len(),
        sensor_count: sensors.len(),
        observation_count: observations.len(),
        cells,
        entities,
        sensors,
        observations,
        recent_events,
    }
}

fn is_h3_event_type(event_type: &str) -> bool {
    event_type.starts_with("sensor.")
        || event_type.starts_with("link.")
        || event_type.contains("communication")
        || event_type.contains("transmission")
}

fn build_ui_overview(runtime: &SharedSimulationRuntime) -> UiOverview {
    let snapshot = runtime.runtime_snapshot();
    let entities = runtime.runtime_entities();
    let design_entities = runtime.design_entities();
    let recent_events = runtime.recent_events(240).events;
    let design_by_id = design_entities
        .iter()
        .map(|entity| (entity.entity_id.clone(), entity.payload.clone()))
        .collect::<BTreeMap<_, _>>();
    let design_by_kind = design_entities
        .into_iter()
        .map(|entity| (entity.entity_kind, entity.payload))
        .collect::<BTreeMap<_, _>>();
    let merged_payloads = entities
        .iter()
        .map(|entity| {
            (
                entity.entity_id.clone(),
                merge_payloads(
                    design_by_id
                        .get(&entity.entity_id)
                        .or_else(|| design_by_id.get(&entity.entity_kind))
                        .or_else(|| design_by_kind.get(&entity.entity_kind)),
                    &entity.payload,
                ),
            )
        })
        .collect::<BTreeMap<_, _>>();
    let mut trails: BTreeMap<String, Vec<UiPoint>> = BTreeMap::new();
    let mut movement_events_in_tail = 0usize;
    let mut movement_failed_events_in_tail = 0usize;
    let mut latest_cycle_count = 0u64;
    let mut last_event_timestamp_ms = None;
    let mut sensing_domain_count = 0usize;
    let mut sensing_carrier_count = 0usize;
    let mut max_sensor_radius_m = 0.0f64;

    for event in &recent_events {
        last_event_timestamp_ms = Some(event.timestamp_ms);
        match event.event_type.as_str() {
            "agent.movement" => {
                movement_events_in_tail += 1;
                if let Some(cycle_count) = extract_u64(&event.payload, &["cycleCount"]) {
                    latest_cycle_count = latest_cycle_count.max(cycle_count);
                }
                if let (Some(agent_id), Some(position)) = (
                    extract_string(&event.payload, &["agentId"]),
                    extract_vec3(&event.payload, "positionMeters"),
                ) {
                    trails.entry(agent_id).or_default().push(UiPoint {
                        lon: position[0],
                        lat: position[1],
                    });
                }
            }
            "agent.movement_failed" => {
                movement_failed_events_in_tail += 1;
            }
            _ => {}
        }
    }

    let mut moving_entities = 0usize;
    let mut ui_entities = entities
        .into_iter()
        .map(|entity| {
            let merged_payload = merged_payloads
                .get(&entity.entity_id)
                .cloned()
                .unwrap_or_else(|| entity.payload.clone());
            let label = entity_label(&merged_payload, &entity.entity_kind);
            let position = extract_position(&merged_payload);
            let heading_deg = extract_heading_deg(&merged_payload);
            let speed_mps = extract_f64(&merged_payload, &["scalar_speed_mps", "speed", "speed0"])
                .or_else(|| {
                    extract_vec3(&merged_payload, "velocity_mps").map(|velocity| {
                        (velocity[0].powi(2) + velocity[1].powi(2) + velocity[2].powi(2)).sqrt()
                    })
                });
            let cycle_count = extract_u64(&merged_payload, &["runtimeCycleCount", "cycleCount"]);
            latest_cycle_count = latest_cycle_count.max(cycle_count.unwrap_or_default());
            let mounted = extract_bool(&merged_payload, &["mounted"]).unwrap_or(false);
            let mounted_to_agent_id = extract_string(&merged_payload, &["mountedToAgentId"]);
            let moving = !mounted && speed_mps.is_some_and(|speed| speed.abs() > 1e-6);
            let sensing_domains = extract_sensing_domains(&merged_payload, position, heading_deg);
            let launching = is_launching_entity(&merged_payload);
            let actions = extract_actions(&merged_payload);
            let route_trail = route_trail_from_payload(&merged_payload);
            let event_trail = trails.remove(&entity.entity_id).unwrap_or_default();
            if moving {
                moving_entities += 1;
            }
            if !sensing_domains.is_empty() {
                sensing_carrier_count += 1;
                sensing_domain_count += sensing_domains.len();
                max_sensor_radius_m = sensing_domains
                    .iter()
                    .fold(max_sensor_radius_m, |max, domain| max.max(domain.radius_m));
            }

            UiEntity {
                sensing_domains,
                trail: if mounted {
                    Vec::new()
                } else {
                    merge_trails(route_trail, event_trail)
                },
                entity_id: entity.entity_id,
                entity_kind: entity.entity_kind,
                label,
                lon: position.map(|point| point[0]),
                lat: position.map(|point| point[1]),
                hgt: position.map(|point| point[2]),
                speed_mps,
                heading_deg,
                cycle_count,
                moving,
                launching,
                mounted,
                mounted_to_agent_id,
                actions,
            }
        })
        .collect::<Vec<_>>();

    ui_entities.sort_by(|left, right| left.label.cmp(&right.label));

    UiOverview {
        snapshot: UiSnapshot {
            status: snapshot.status,
            simid: snapshot.simid,
            scene_id: snapshot.scene_definition.map(|scene| scene.scene_id),
            agent_count: snapshot.agent_count,
            runtime_agent_count: snapshot.runtime_agent_count,
            event_count: snapshot.event_count,
            replay_frame_count: snapshot.replay_frame_count,
        },
        movement: UiMovementSummary {
            latest_cycle_count,
            moving_entities,
            stationary_entities: ui_entities.len().saturating_sub(moving_entities),
            movement_events_in_tail,
            movement_failed_events_in_tail,
            last_event_timestamp_ms,
        },
        sensing: UiSensingSummary {
            domain_count: sensing_domain_count,
            carrier_count: sensing_carrier_count,
            max_radius_m: max_sensor_radius_m,
        },
        entities: ui_entities,
    }
}

fn build_ui_event_page(
    runtime: &SharedSimulationRuntime,
    page: usize,
    page_size: usize,
) -> UiEventPage {
    let page_size = normalize_ui_event_page_size(page_size);
    let overview = build_ui_overview(runtime);
    let positions = build_event_positions(&overview.entities);
    let (total_events, effective_page, tracked_events) =
        runtime.tracked_events_page(page, page_size);
    let events = tracked_events
        .iter()
        .filter_map(|event| map_ui_event(event, &positions))
        .collect::<Vec<_>>();

    UiEventPage {
        page: effective_page,
        page_size,
        total_pages: total_events.div_ceil(page_size).max(1),
        total_events,
        events,
    }
}

fn entity_label(payload: &Value, entity_kind: &str) -> String {
    extract_string(
        payload,
        &[
            "agentKeyword",
            "instanceName",
            "agentNameI18n",
            "agentName",
            "agentKey",
            "agentType",
        ],
    )
    .filter(|value| !value.is_empty())
    .unwrap_or_else(|| entity_kind.to_string())
}

fn extract_position(payload: &Value) -> Option<[f64; 3]> {
    let position = extract_vec3(payload, "position_meters");
    let lon = extract_f64(payload, &["rtLon", "lon", "lng", "longitude"])
        .or_else(|| position.map(|point| point[0]));
    let lat = extract_f64(payload, &["rtLat", "lat", "latitude"])
        .or_else(|| position.map(|point| point[1]));
    let hgt = extract_f64(payload, &["rtHgt", "hgt", "height", "altitude"])
        .or_else(|| position.map(|point| point[2]));

    match (lon, lat, hgt) {
        (Some(lon), Some(lat), Some(hgt)) => Some([lon, lat, hgt]),
        _ => None,
    }
}

fn extract_heading_deg(payload: &Value) -> Option<f64> {
    extract_vec3(payload, "attitude_deg")
        .map(|attitude| attitude[2])
        .or_else(|| extract_vec3(payload, "attitudeDeg").map(|attitude| attitude[2]))
        .or_else(|| extract_f64(payload, &["headingDeg", "heading", "azimuth", "yawDeg"]))
}

fn extract_string(value: &Value, keys: &[&str]) -> Option<String> {
    keys.iter().find_map(|key| {
        value.get(*key).and_then(|item| match item {
            Value::String(text) => Some(text.clone()),
            Value::Number(number) => Some(number.to_string()),
            Value::Bool(flag) => Some(flag.to_string()),
            _ => None,
        })
    })
}

fn extract_bool(value: &Value, keys: &[&str]) -> Option<bool> {
    keys.iter().find_map(|key| {
        value.get(*key).and_then(|item| match item {
            Value::Bool(flag) => Some(*flag),
            Value::String(text) => text.parse::<bool>().ok(),
            _ => None,
        })
    })
}

fn extract_f64(value: &Value, keys: &[&str]) -> Option<f64> {
    keys.iter().find_map(|key| {
        value.get(*key).and_then(|item| match item {
            Value::Number(number) => number.as_f64(),
            Value::String(text) => text.parse::<f64>().ok(),
            _ => None,
        })
    })
}

fn extract_u64(value: &Value, keys: &[&str]) -> Option<u64> {
    keys.iter().find_map(|key| {
        value.get(*key).and_then(|item| match item {
            Value::Number(number) => number.as_u64(),
            Value::String(text) => text.parse::<u64>().ok(),
            _ => None,
        })
    })
}

fn extract_vec3(value: &Value, key: &str) -> Option<[f64; 3]> {
    let items = value.get(key)?.as_array()?;
    if items.len() < 3 {
        return None;
    }

    Some([
        items[0].as_f64().unwrap_or_default(),
        items[1].as_f64().unwrap_or_default(),
        items[2].as_f64().unwrap_or_default(),
    ])
}

fn extract_position_object(value: &Value, key: &str) -> Option<UiEventPosition> {
    let position = value.get(key)?;
    let lon = extract_f64(position, &["lon", "lng", "longitude"])?;
    let lat = extract_f64(position, &["lat", "latitude"])?;
    let hgt = extract_f64(position, &["hgt", "height", "altitude"]);
    Some(UiEventPosition { lon, lat, hgt })
}

fn normalize_ui_event_page_size(page_size: usize) -> usize {
    match page_size {
        0 => 25,
        value => value.min(100),
    }
}

fn route_trail_from_payload(payload: &Value) -> Vec<UiPoint> {
    let mut trail = Vec::new();
    let Some(route_groups) = payload.get("waypoints").and_then(Value::as_array) else {
        return trail;
    };

    for route_group in route_groups {
        let Some(waypoints) = route_group.get("wps").and_then(Value::as_array) else {
            continue;
        };

        for waypoint in waypoints {
            let Some(core) = waypoint.get("wpsCore").and_then(Value::as_array) else {
                continue;
            };
            if core.len() < 2 {
                continue;
            }
            let (Some(lon), Some(lat)) = (value_as_f64(&core[0]), value_as_f64(&core[1])) else {
                continue;
            };
            push_unique_point(&mut trail, UiPoint { lon, lat });
        }
    }

    trail
}

fn merge_trails(route_trail: Vec<UiPoint>, event_trail: Vec<UiPoint>) -> Vec<UiPoint> {
    let mut trail = Vec::new();
    for point in route_trail.into_iter().chain(event_trail) {
        push_unique_point(&mut trail, point);
    }
    trail
}

fn push_unique_point(trail: &mut Vec<UiPoint>, point: UiPoint) {
    const EPSILON: f64 = 1e-9;
    if trail.last().is_some_and(|last| {
        (last.lon - point.lon).abs() < EPSILON && (last.lat - point.lat).abs() < EPSILON
    }) {
        return;
    }
    trail.push(point);
}

fn is_launching_entity(payload: &Value) -> bool {
    if extract_bool(payload, &["releasedFromParent", "launched"]).unwrap_or(false) {
        return true;
    }
    payload
        .get("waypoints")
        .and_then(Value::as_array)
        .is_some_and(|routes| {
            routes.iter().any(|route| {
                extract_string(route, &["wpsKeyword", "waypointKeyword"])
                    .is_some_and(|keyword| keyword == "LaunchingWpk")
            })
        })
}

fn extract_actions(payload: &Value) -> Vec<UiAction> {
    let Some(actions) = payload.get("axns").and_then(Value::as_array) else {
        return Vec::new();
    };

    let mut ui_actions = actions
        .iter()
        .filter(|action| {
            action
                .get("axnActivated")
                .and_then(Value::as_bool)
                .unwrap_or(true)
        })
        .filter_map(|action| {
            let action_keyword =
                extract_string(action, &["axnKeyword", "keyword", "actionTypeOODA"])?;
            if action_keyword.is_empty() {
                return None;
            }
            let label = extract_string(
                action,
                &["axnNameI18n", "axnName", "displayName", "actionName"],
            )
            .filter(|value| !value.is_empty())
            .unwrap_or_else(|| action_keyword.clone());
            let parameters = action
                .get("vardefs")
                .and_then(Value::as_array)
                .into_iter()
                .flatten()
                .filter_map(extract_action_parameter)
                .collect::<Vec<_>>();

            Some(UiAction {
                action_keyword,
                label,
                parameters,
            })
        })
        .collect::<Vec<_>>();

    ui_actions.sort_by(|left, right| {
        left.label
            .cmp(&right.label)
            .then_with(|| left.action_keyword.cmp(&right.action_keyword))
    });
    ui_actions
}

fn extract_action_parameter(value: &Value) -> Option<UiActionParameter> {
    let keyword = extract_string(value, &["varKeyword", "varSig", "varName", "keyword"])?;
    if keyword.is_empty() {
        return None;
    }
    let label = extract_string(value, &["varNameI18n", "varName", "label"])
        .filter(|value| !value.is_empty())
        .unwrap_or_else(|| keyword.clone());
    let default_value = value
        .get("varDefault")
        .and_then(Value::as_array)
        .and_then(|items| items.first())
        .and_then(value_to_input_string)
        .or_else(|| value.get("defaultValue").and_then(value_to_input_string))
        .unwrap_or_default();
    let value_type = extract_string(value, &["varType", "type"]).unwrap_or_default();

    Some(UiActionParameter {
        keyword,
        label,
        default_value,
        value_type,
    })
}

fn value_to_input_string(value: &Value) -> Option<String> {
    match value {
        Value::String(text) => Some(text.clone()),
        Value::Number(number) => Some(number.to_string()),
        Value::Bool(flag) => Some(flag.to_string()),
        _ => None,
    }
}

fn value_as_f64(value: &Value) -> Option<f64> {
    match value {
        Value::Number(number) => number.as_f64(),
        Value::String(text) => text.parse::<f64>().ok(),
        _ => None,
    }
}

fn normalize_degrees(value: f64) -> f64 {
    value.rem_euclid(360.0)
}

fn merge_payloads(design_payload: Option<&Value>, runtime_payload: &Value) -> Value {
    let Some(design_payload) = design_payload else {
        return runtime_payload.clone();
    };

    match (design_payload, runtime_payload) {
        (Value::Object(design), Value::Object(runtime)) => {
            let mut merged = design.clone();
            for (key, value) in runtime {
                merged.insert(key.clone(), value.clone());
            }
            Value::Object(merged)
        }
        _ => runtime_payload.clone(),
    }
}

fn build_event_positions(entities: &[UiEntity]) -> BTreeMap<String, UiEventPosition> {
    let mut positions = BTreeMap::new();

    for entity in entities {
        if let (Some(lon), Some(lat)) = (entity.lon, entity.lat) {
            positions.insert(
                entity.entity_id.clone(),
                UiEventPosition {
                    lon,
                    lat,
                    hgt: entity.hgt,
                },
            );
        }

        for domain in &entity.sensing_domains {
            positions.insert(
                domain.field_id.clone(),
                UiEventPosition {
                    lon: domain.center.lon,
                    lat: domain.center.lat,
                    hgt: entity.hgt,
                },
            );
        }
    }

    positions
}

fn map_ui_event(
    event: &SimulationEventRecord,
    positions: &BTreeMap<String, UiEventPosition>,
) -> Option<UiEvent> {
    let payload = &event.payload;
    let event_type = event.event_type.clone();

    let (category, source_id, target_id) = if event_type == "agent.movement" {
        (
            "update".to_string(),
            extract_string(payload, &["agentId", "entityId"]),
            None,
        )
    } else if event_type == "agent.launch" {
        (
            "add".to_string(),
            extract_string(payload, &["agentId", "launcherId", "entityId"]),
            None,
        )
    } else if event_type == "sensor.add" || event_type.ends_with(".add") {
        (
            "add".to_string(),
            extract_string(payload, &["entityId", "agentId", "sourceId"]),
            extract_string(payload, &["sensorId", "targetId"]),
        )
    } else if event_type == "sensor.remove" || event_type.ends_with(".remove") {
        (
            "remove".to_string(),
            extract_string(payload, &["entityId", "agentId", "sourceId"]),
            extract_string(payload, &["sensorId", "targetId"]),
        )
    } else if event_type == "communication.target_position_transmitted" {
        (
            "update".to_string(),
            extract_string(payload, &["sourceAgentId", "observerAgentId", "agentId"]),
            extract_string(
                payload,
                &["targetAgentId", "effectorAgentId", "observedAgentId"],
            ),
        )
    } else if event_type == "communication.link_suppressed" {
        (
            "remove".to_string(),
            extract_string(payload, &["sourceAgentId", "agentId"]),
            extract_string(payload, &["targetAgentId", "relayAgentId"]),
        )
    } else if event_type == "engagement.created" {
        (
            "add".to_string(),
            extract_string(payload, &["controllerAgentId", "sourceAgentId"]),
            extract_string(payload, &["effectorAgentId", "targetAgentId"]),
        )
    } else if event_type == "engagement.intercept_succeeded" {
        (
            "add".to_string(),
            extract_string(payload, &["effectorAgentId", "sourceAgentId"]),
            extract_string(payload, &["targetAgentId"]),
        )
    } else if event_type == "engagement.intercept_failed" {
        (
            "remove".to_string(),
            extract_string(payload, &["effectorAgentId", "sourceAgentId"]),
            extract_string(payload, &["targetAgentId"]),
        )
    } else if event_type.starts_with("action.") || event_type == "target.assignment.updated" {
        (
            "update".to_string(),
            extract_string(payload, &["agentId", "sourceAgentId"]),
            extract_string(payload, &["targetAgentId", "observedAgentId"]),
        )
    } else if event_type.contains("update") {
        (
            "update".to_string(),
            extract_string(payload, &["agentId", "entityId", "sourceId"]),
            extract_string(payload, &["targetId", "sensorId"]),
        )
    } else {
        return None;
    };

    let source_position = extract_position_object(payload, "sourcePosition")
        .or_else(|| {
            extract_vec3(payload, "positionMeters").map(|point| UiEventPosition {
                lon: point[0],
                lat: point[1],
                hgt: Some(point[2]),
            })
        })
        .or_else(|| source_id.as_ref().and_then(|id| positions.get(id).cloned()));

    let target_position = extract_position_object(payload, "targetPosition")
        .or_else(|| target_id.as_ref().and_then(|id| positions.get(id).cloned()));

    Some(UiEvent {
        category,
        event_id: event.event_id.clone(),
        event_type,
        timestamp_ms: event.timestamp_ms,
        clock: format_event_clock(event.timestamp_ms),
        cycle_count: extract_u64(payload, &["cycleCount"]),
        source_id,
        target_id,
        source_position,
        target_position,
    })
}

fn format_event_clock(timestamp_ms: u64) -> String {
    let seconds = (timestamp_ms / 1000) % 86_400;
    let millis = timestamp_ms % 1000;
    let hours = seconds / 3600;
    let minutes = (seconds % 3600) / 60;
    let secs = seconds % 60;
    format!("{hours:02}:{minutes:02}:{secs:02}.{millis:03}")
}

fn extract_sensing_domains(
    payload: &Value,
    position: Option<[f64; 3]>,
    heading_deg: Option<f64>,
) -> Vec<UiSensingDomain> {
    let Some([lon, lat, _]) = position else {
        return Vec::new();
    };

    let mut domains = Vec::new();

    if let Some(items) = payload.get("sensingMedias").and_then(Value::as_array) {
        for item in items {
            if let Some(domain) =
                build_sensing_domain(item, None, None, false, lon, lat, heading_deg)
            {
                domains.push(domain);
            }
        }
    }

    if let Some(fields) = payload.get("fldmds").and_then(Value::as_array) {
        for field in fields {
            let field_label = extract_string(
                field,
                &["fldmdNameI18n", "fldmdName", "fldmdkwd", "fldmdkey"],
            );
            let field_id = extract_string(field, &["fldmdkey", "fldid", "fieldId"]);
            let passive = field
                .get("passive")
                .and_then(Value::as_bool)
                .unwrap_or_default();

            if let Some(items) = field.get("smds").and_then(Value::as_array) {
                for item in items {
                    if let Some(domain) = build_sensing_domain(
                        item,
                        field_label.as_deref(),
                        field_id.as_deref(),
                        passive,
                        lon,
                        lat,
                        heading_deg,
                    ) {
                        domains.push(domain);
                    }
                }
            }
        }
    }

    domains.sort_by(|left, right| {
        left.field_label
            .cmp(&right.field_label)
            .then_with(|| left.modsig.cmp(&right.modsig))
    });
    domains
}

fn build_sensing_domain(
    value: &Value,
    field_label: Option<&str>,
    field_id: Option<&str>,
    passive: bool,
    center_lon: f64,
    center_lat: f64,
    heading_deg: Option<f64>,
) -> Option<UiSensingDomain> {
    let radius_m = extract_f64(value, &["radius_m", "radius", "sensorRadiusM"])?;
    if radius_m <= 0.0 {
        return None;
    }

    let field_id = field_id
        .map(ToOwned::to_owned)
        .or_else(|| extract_string(value, &["fldid", "fieldId", "sensingMediaId", "id"]))
        .unwrap_or_else(|| "sensor-field".to_string());
    let field_label = field_label
        .map(ToOwned::to_owned)
        .or_else(|| {
            extract_string(
                value,
                &[
                    "fieldKey",
                    "sensingMediaFieldKey",
                    "sensingMediaId",
                    "fldid",
                ],
            )
        })
        .unwrap_or_else(|| field_id.clone());

    Some(UiSensingDomain {
        field_id,
        field_label,
        modsig: extract_string(value, &["modsig", "sensingMediaModsig"]).unwrap_or_default(),
        radius_m,
        azimuth_deg: normalize_degrees(
            extract_f64(value, &["azimuth", "sensorAzimuth"]).unwrap_or_default()
                + heading_deg.unwrap_or_default(),
        ),
        sweep_deg: extract_f64(value, &["dazm", "sweep", "sweepDeg"]).unwrap_or(360.0),
        pitch_deg: extract_f64(value, &["pitch", "sensorPitch"]).unwrap_or_default(),
        passive,
        center: UiPoint {
            lon: center_lon,
            lat: center_lat,
        },
    })
}

#[cfg(test)]
mod tests {
    use super::{
        SharedSimulationRuntime, UiEntity, UiPoint, UiSensingDomain, build_event_positions,
        build_ui_h3_snapshot, build_ui_overview, extract_sensing_domains, is_launching_entity,
        map_ui_event, render_h3_page, render_index_page, route_trail_from_payload,
    };
    use gaeactor_core::SimulationEventRecord;
    use serde_json::json;

    #[test]
    fn index_page_renders_runtime_summary() {
        let html = render_index_page(
            "running",
            Some("sim-1"),
            Some("scene-1"),
            6,
            42,
            24,
            18,
            2,
            5,
        );

        assert!(html.contains("Gaeactor Engine V2"));
        assert!(html.contains("running"));
        assert!(html.contains("sim-1"));
        assert!(html.contains("/__ui/overview"));
        assert!(html.contains("Sensing Domains"));
    }

    #[test]
    fn overview_for_empty_runtime_is_safe() {
        let overview = build_ui_overview(&SharedSimulationRuntime::new());

        assert_eq!(overview.snapshot.status, "ready");
        assert_eq!(overview.snapshot.runtime_agent_count, 0);
        assert_eq!(overview.movement.latest_cycle_count, 0);
        assert_eq!(overview.movement.movement_events_in_tail, 0);
        assert_eq!(overview.sensing.domain_count, 0);
        assert!(overview.entities.is_empty());
    }

    #[test]
    fn h3_page_renders_grid_endpoint() {
        let html = render_h3_page("running", Some("sim-1"), Some("scene-1"));

        assert!(html.contains("H3 Grid Interaction"));
        assert!(html.contains("/__ui/h3"));
        assert!(html.contains("10 Hz"));
        assert!(html.contains("cell.covered"));
        assert!(!html.contains("sensor-range"));
        assert!(html.contains("sim-1"));
    }

    #[test]
    fn h3_snapshot_for_empty_runtime_is_safe() {
        let snapshot = build_ui_h3_snapshot(&SharedSimulationRuntime::new());

        assert_eq!(snapshot.status, "ready");
        assert_eq!(snapshot.resolution, 5);
        assert_eq!(snapshot.cell_count, 0);
        assert_eq!(snapshot.entity_count, 0);
        assert_eq!(snapshot.sensor_count, 0);
        assert_eq!(snapshot.observation_count, 0);
    }

    #[test]
    fn sensing_domains_are_extracted_from_field_modules() {
        let payload = json!({
            "fldmds": [{
                "fldmdName": "Radar",
                "passive": true,
                "smds": [{
                    "fldid": "field-1",
                    "modsig": "200",
                    "radius": 80000.0,
                    "azimuth": 30.0,
                    "dazm": 120.0,
                    "pitch": 5.0
                }]
            }]
        });

        let domains = extract_sensing_domains(&payload, Some([120.0, 23.0, 1000.0]), Some(45.0));

        assert_eq!(domains.len(), 1);
        assert_eq!(domains[0].field_label, "Radar");
        assert_eq!(domains[0].radius_m, 80000.0);
        assert_eq!(domains[0].azimuth_deg, 75.0);
        assert_eq!(domains[0].sweep_deg, 120.0);
        assert!(domains[0].passive);
    }

    #[test]
    fn launching_route_trail_is_kept_from_waypoints() {
        let payload = json!({
            "waypoints": [{
                "wpsKeyword": "LaunchingWpk",
                "wps": [
                    { "wpsCore": [119.0, 24.0, 0, 1, 0] },
                    { "wpsCore": [120.0, 23.0, 50000, 1, 10] }
                ]
            }],
            "axns": [{ "axnKeyword": "Launch" }]
        });

        let trail = route_trail_from_payload(&payload);

        assert_eq!(trail.len(), 2);
        assert_eq!(trail[0].lon, 119.0);
        assert_eq!(trail[1].lat, 23.0);
        assert!(is_launching_entity(&payload));
    }

    #[test]
    fn movement_event_is_normalized_for_ui() {
        let entities = vec![UiEntity {
            entity_id: "agent-1".to_string(),
            entity_kind: "uav".to_string(),
            label: "Agent".to_string(),
            lon: Some(120.0),
            lat: Some(23.0),
            hgt: Some(1000.0),
            speed_mps: Some(12.0),
            heading_deg: Some(30.0),
            cycle_count: Some(7),
            moving: true,
            launching: false,
            mounted: false,
            mounted_to_agent_id: None,
            actions: vec![],
            sensing_domains: vec![UiSensingDomain {
                field_id: "sensor-1".to_string(),
                field_label: "Radar".to_string(),
                modsig: "mod-1".to_string(),
                radius_m: 80000.0,
                azimuth_deg: 0.0,
                sweep_deg: 360.0,
                pitch_deg: 0.0,
                passive: true,
                center: UiPoint {
                    lon: 120.0,
                    lat: 23.0,
                },
            }],
            trail: vec![],
        }];
        let positions = build_event_positions(&entities);
        let event = SimulationEventRecord {
            event_id: "evt-1".to_string(),
            event_type: "sensor.add".to_string(),
            simid: Some("sim-1".to_string()),
            payload: json!({
                "entityId": "agent-1",
                "sensorId": "sensor-1",
                "cycleCount": 7
            }),
            timestamp_ms: 123_456,
        };

        let ui_event = map_ui_event(&event, &positions).expect("event should map");

        assert_eq!(ui_event.category, "add");
        assert_eq!(ui_event.source_id.as_deref(), Some("agent-1"));
        assert_eq!(ui_event.target_id.as_deref(), Some("sensor-1"));
        assert_eq!(
            ui_event.source_position.as_ref().map(|pos| pos.lon),
            Some(120.0)
        );
        assert_eq!(
            ui_event.target_position.as_ref().map(|pos| pos.lat),
            Some(23.0)
        );
    }
}
