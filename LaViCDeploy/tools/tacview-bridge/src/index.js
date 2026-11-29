#!/usr/bin/env node

import fs from 'node:fs';
import http from 'node:http';
import https from 'node:https';
import net from 'node:net';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import protobuf from 'protobufjs';
import WebSocket from 'ws';
import { cleanupAcmiRecordings } from './acmi-retention.js';
import {
  createControlCapability,
  extractAuthorizationToken,
  isOriginAllowed,
  parseAllowedOrigins,
  secureTokenEqual
} from './control-auth.js';
import {
  buildSnapshotMetadataIds,
  collectUniqueSnapshotAliases,
  combineMetadataSources
} from './metadata-source.js';
import {
  buildTacviewNativeNameFields,
  selectTacviewCallSign,
  shouldEmitTacviewCallSign
} from './tacview-object-name.js';
import { selectScenarioInstanceMetadata } from './scenario-instance-profile.js';
import {
  addSensingDomainOwnerAliases,
  buildSensingDomainControlFields,
  buildSensingDomainPositionMap,
  buildSensingDomainUpdateFields,
  buildSensingDomainVisualIdentity,
  claimSensingDomainPropertyRefresh,
  findSensingDomainOwnerPosition,
  selectSensingDomainOwnerId,
  shouldEmitSensingDomainProperties,
  shouldIncludeInitialDomainVisibility,
  shouldRefreshSensingDomainProperties
} from './sensing-domain-visibility.js';

const __filename = fileURLToPath(import.meta.url);
const __dirname = path.dirname(__filename);
const TOOL_ROOT = path.resolve(__dirname, '..');
const REPO_ROOT = path.resolve(TOOL_ROOT, '..', '..', '..');
const DEFAULT_PROTO = path.join(REPO_ROOT, 'LaViCServiceRemix', 'lavic_core', 'src', 'main', 'resources', 'proto', 'AgentPositionInfo.proto');
const DEFAULT_CUSTOM_PROTO = path.join(TOOL_ROOT, 'proto', 'CustomTransInfo.proto');
const POSITION_DATATYPE = 0x0d;
const DOMAIN_POSITION_DATATYPE = 0x07;
const DOMAIN_INFO_DATATYPE = 0x21;
const CUSTOM_INFO_DATATYPE = 0x22;
const CUSTOM_PARAM_MESSAGE_CODE = 65535;
const TACVIEW_LABEL_LINE_BREAK = '\n';
const HIDDEN_NATIVE_LABEL_TEXT = '\u200b';
const DEFAULT_SELECTED_TARGET_REFRESH_MS = 10000;
const DEFAULT_INTEL_TARGET_FETCH_SPACING_MS = 1500;
const DEFAULT_INTEL_TARGET_INITIAL_DELAY_MS = 3000;
const DEFAULT_INTEL_TARGET_PANEL_LIMIT = 3;
const DEFAULT_INTEL_TARGET_REQUEST_TIMEOUT_MS = 2000;
const DEFAULT_PANEL_FULL_REFRESH_MS = 1000;
const DEFAULT_PANEL_LIGHT_REFRESH_MS = 5000;
const DEFAULT_PANEL_LIVE_REFRESH_MS = 500;
const DEFAULT_LABEL_REFRESH_MS = 1000;
const DEFAULT_OBJECT_PROPERTY_REFRESH_MS = 10000;
const DEFAULT_CLIENT_SNAPSHOT_HISTORY_SECONDS = 0;
const DEFAULT_TACVIEW_CLIENT_MAX_BUFFER_BYTES = 1024 * 1024;
const DEFAULT_SMOOTHING_DURATION_FACTOR = 1.5;
const DEFAULT_SMOOTHING_EXTRAPOLATE_MS = 800;
const DISPLAY_NAME_WARMUP_MS = 2000;
const GROUND_DISPLAY_ALTITUDE_OFFSET_METERS = 2;
const SENSING_DOMAIN_VISUAL_ALTITUDE_OFFSET_METERS = 4;
const SENSING_DOMAIN_VISUAL_MAX_RANGE_METERS = 200000;
const SENSING_DOMAIN_VISUAL_MIN_RANGE_METERS = 2;
const SENSING_DOMAIN_VISUAL_MIN_WIDTH_METERS = 8;
const SENSING_DOMAIN_VISUAL_MAX_WIDTH_METERS = 60;
const SENSING_DOMAIN_VISUAL_CIRCLE_SEGMENTS = 24;
const SENSING_DOMAIN_VISUAL_ARC_MAX_SEGMENTS = 12;
const SENSING_DOMAIN_VISUAL_MAX_RECORDS = 256;
const SENSING_DOMAIN_VISUAL_STALE_MS = 60000;
const SENSING_DOMAIN_MOTION_REFRESH_MS = 0;
const SENSING_DOMAIN_PROPERTY_REFRESH_MS = 10000;
const DEFAULT_ROLL_SIGN = 1;
const DEFAULT_PITCH_SIGN = 1;
const DEFAULT_YAW_SIGN = 1;
const ATTACHED_WEAPON_HARDPOINTS = [
  { forward: -0.8, right: -0.6, up: -0.15 },
  { forward: -0.8, right: 0.6, up: -0.15 },
  { forward: -0.2, right: -1.0, up: -0.15 },
  { forward: -0.2, right: 1.0, up: -0.15 },
  { forward: 0.4, right: -0.8, up: -0.15 },
  { forward: 0.4, right: 0.8, up: -0.15 },
  { forward: -1.2, right: -0.25, up: -0.15 },
  { forward: -1.2, right: 0.25, up: -0.15 }
];

const sleep = (ms) => new Promise((resolve) => setTimeout(resolve, ms));

function getEnvValue(...names) {
  for (const name of names) {
    const value = process.env[name];
    if (value !== undefined && value !== null && String(value).trim() !== '') {
      return value;
    }
  }
  return undefined;
}

function getEnvBoolean(fallback, ...names) {
  const value = getEnvValue(...names);
  if (value === undefined) return fallback;
  return !['false', '0', 'off', 'no'].includes(String(value).trim().toLowerCase());
}

function parseArgs(argv) {
  const args = {
    lavic: getEnvValue('LAVIC_BASE_URL', 'LAVIC_URL') || 'http://127.0.0.1:7980',
    listen: getEnvValue('TACVIEW_LISTEN_ADDRESS', 'TACVIEW_LISTEN') || '127.0.0.1:42674',
    control: getEnvValue('TACVIEW_BRIDGE_CONTROL', 'LAVIC_TACVIEW_CONTROL') || '127.0.0.1:42673',
    proto: getEnvValue('LAVIC_TACVIEW_PROTO', 'PROTO_PATH') || DEFAULT_PROTO,
    outputDir: getEnvValue('ACMI_OUTPUT_DIR', 'TACVIEW_OUTPUT_DIR') || path.join(TOOL_ROOT, 'records'),
    title: getEnvValue('TACVIEW_TITLE') || '',
    frameRateHz: getEnvValue('TACVIEW_FRAME_RATE_HZ') || 20,
    trailHistorySeconds: getEnvValue('TACVIEW_TRAIL_HISTORY_SECONDS') || 300,
    tacticalTrails: getEnvBoolean(false, 'TACVIEW_TACTICAL_TRAILS'),
    tacticalTrailIntervalSeconds: getEnvValue('TACVIEW_TACTICAL_TRAIL_INTERVAL_SECONDS') || 0.5,
    tacticalTrailWidthMeters: getEnvValue('TACVIEW_TACTICAL_TRAIL_WIDTH_METERS') || 300,
    tacticalTrailHeightMeters: getEnvValue('TACVIEW_TACTICAL_TRAIL_HEIGHT_METERS') || 120,
    tacticalTrailMaxSegments: getEnvValue('TACVIEW_TACTICAL_TRAIL_MAX_SEGMENTS') || 300,
    type: getEnvValue('TACVIEW_DEFAULT_TYPE') || 'Air+FixedWing',
    colors: getEnvValue('TACVIEW_COLORS') || 'Blue,Red',
    simulationSig: getEnvValue('LAVIC_SIMULATION_SIG') || '',
    metadata: getEnvValue('LAVIC_TACVIEW_METADATA') || '',
    metadataFetchEnabled: getEnvBoolean(true, 'LAVIC_TACVIEW_METADATA_FETCH_ENABLED'),
    sideMap: getEnvValue('LAVIC_TACVIEW_SIDE_MAP') || '',
    nameMap: getEnvValue('LAVIC_TACVIEW_NAME_MAP') || '',
    typeMap: getEnvValue('LAVIC_TACVIEW_TYPE_MAP') || '',
    showSideInName: getEnvBoolean(true, 'TACVIEW_SHOW_SIDE_IN_NAME'),
    campSig: getEnvValue('LAVIC_CAMP_SIG') || '',
    hostName: getEnvValue('TACVIEW_HOST_NAME') || 'LaViC Tacview Bridge',
    smoothMotion: getEnvBoolean(true, 'TACVIEW_SMOOTH_MOTION'),
    smoothingFactor: getEnvValue('TACVIEW_SMOOTHING_FACTOR') || 0.45,
    smoothingDurationFactor: getEnvValue('TACVIEW_SMOOTHING_DURATION_FACTOR') || DEFAULT_SMOOTHING_DURATION_FACTOR,
    smoothingExtrapolateMs: getEnvValue('TACVIEW_SMOOTHING_EXTRAPOLATE_MS') || DEFAULT_SMOOTHING_EXTRAPOLATE_MS,
    attachedWeaponSpacingMeters: getEnvValue('TACVIEW_ATTACHED_WEAPON_SPACING_METERS') || 1.5,
    rollSign: getEnvValue('TACVIEW_ROLL_SIGN') || DEFAULT_ROLL_SIGN,
    pitchSign: getEnvValue('TACVIEW_PITCH_SIGN') || DEFAULT_PITCH_SIGN,
    yawSign: getEnvValue('TACVIEW_YAW_SIGN') || DEFAULT_YAW_SIGN,
    yawOffset: getEnvValue('TACVIEW_YAW_OFFSET') || 0,
    attitudeRules: getEnvValue('TACVIEW_ATTITUDE_RULES') || '',
    debugAttitude: getEnvValue('TACVIEW_DEBUG_ATTITUDE') || '',
    debugAttitudeSamples: getEnvValue('TACVIEW_DEBUG_ATTITUDE_SAMPLES') || 5,
    controlEnabled: getEnvBoolean(true, 'TACVIEW_CONTROL_ENABLED'),
    controlPublicUrl: getEnvValue('TACVIEW_BRIDGE_PUBLIC_URL', 'TACVIEW_BRIDGE_CONTROL_URL') || '',
    selectedTargetRefreshMs: getEnvValue('TACVIEW_SELECTED_TARGET_REFRESH_MS') || DEFAULT_SELECTED_TARGET_REFRESH_MS,
    intelTargetsEnabled: getEnvBoolean(true, 'TACVIEW_INTEL_TARGETS_ENABLED'),
    intelTargetFetchSpacingMs: getEnvValue('TACVIEW_INTEL_TARGET_FETCH_SPACING_MS') || DEFAULT_INTEL_TARGET_FETCH_SPACING_MS,
    intelTargetInitialDelayMs: getEnvValue('TACVIEW_INTEL_TARGET_INITIAL_DELAY_MS') || DEFAULT_INTEL_TARGET_INITIAL_DELAY_MS,
    intelTargetPanelLimit: getEnvValue('TACVIEW_INTEL_TARGET_PANEL_LIMIT') || DEFAULT_INTEL_TARGET_PANEL_LIMIT,
    intelTargetRequestTimeoutMs: getEnvValue('TACVIEW_INTEL_TARGET_REQUEST_TIMEOUT_MS') || DEFAULT_INTEL_TARGET_REQUEST_TIMEOUT_MS,
    panelFullRefreshMs: getEnvValue('TACVIEW_PANEL_FULL_REFRESH_MS') || DEFAULT_PANEL_FULL_REFRESH_MS,
    panelLightRefreshMs: getEnvValue('TACVIEW_PANEL_LIGHT_REFRESH_MS') || DEFAULT_PANEL_LIGHT_REFRESH_MS,
    panelLiveRefreshMs: getEnvValue('TACVIEW_PANEL_LIVE_REFRESH_MS') || DEFAULT_PANEL_LIVE_REFRESH_MS,
    labelRefreshMs: getEnvValue('TACVIEW_LABEL_REFRESH_MS') || DEFAULT_LABEL_REFRESH_MS,
    objectPropertyRefreshMs: getEnvValue('TACVIEW_OBJECT_PROPERTY_REFRESH_MS') || DEFAULT_OBJECT_PROPERTY_REFRESH_MS,
    clientSnapshotHistorySeconds: getEnvValue('TACVIEW_CLIENT_SNAPSHOT_HISTORY_SECONDS', 'TACVIEW_SNAPSHOT_HISTORY_SECONDS') || DEFAULT_CLIENT_SNAPSHOT_HISTORY_SECONDS,
    tacviewClientMaxBufferBytes: getEnvValue('TACVIEW_CLIENT_MAX_BUFFER_BYTES') || DEFAULT_TACVIEW_CLIENT_MAX_BUFFER_BYTES,
    acmiFileEnabled: getEnvBoolean(false, 'TACVIEW_ACMI_FILE_ENABLED'),
    acmiRetentionDays: getEnvValue('TACVIEW_ACMI_RETENTION_DAYS') || 14,
    acmiMaxTotalGb: getEnvValue('TACVIEW_ACMI_MAX_TOTAL_GB') || 10,
    acmiCleanupIntervalMinutes: getEnvValue('TACVIEW_ACMI_CLEANUP_INTERVAL_MINUTES') || 60,
    acmiCleanupDryRun: getEnvBoolean(false, 'TACVIEW_ACMI_CLEANUP_DRY_RUN'),
    recordSig: getEnvValue('LAVIC_RECORD_SIG'),
    token: getEnvValue('LAVIC_TOKEN', 'LAVIC_ADMIN_TOKEN'),
    ws: getEnvValue('LAVIC_WS_URL')
  };

  for (let i = 0; i < argv.length; i += 1) {
    const item = argv[i];
    if (!item.startsWith('--')) continue;
    const [rawKey, inlineValue] = item.slice(2).split('=', 2);
    const key = rawKey.trim();
    const value = inlineValue ?? argv[i + 1];
    const consumesNext = inlineValue === undefined && argv[i + 1] && !argv[i + 1].startsWith('--');

    if (key === 'help' || key === 'h') {
      args.help = true;
    } else if (key === 'no-control') {
      args.controlEnabled = false;
    } else if (key === 'no-acmi-file') {
      args.acmiFileEnabled = false;
    } else if (key === 'no-metadata-fetch') {
      args.metadataFetchEnabled = false;
    } else if (key === 'no-tacticalTrails') {
      args.tacticalTrails = false;
    } else if (key === 'no-side-name') {
      args.showSideInName = false;
    } else if (key === 'no-smoothMotion') {
      args.smoothMotion = false;
    } else if (key === 'tacticalTrails') {
      args.tacticalTrails = true;
    } else if (key === 'smoothMotion') {
      args.smoothMotion = true;
    } else if (key in args || ['recordSig', 'token', 'ws', 'tacviewPort'].includes(key)) {
      args[key] = value;
      if (consumesNext) i += 1;
    }
  }

  if (typeof args.frameRateHz === 'string') {
    args.frameRateHz = Number(args.frameRateHz) || 20;
  }
  if (typeof args.trailHistorySeconds === 'string') {
    args.trailHistorySeconds = Number(args.trailHistorySeconds) || 300;
  }
  const numericFallbacks = {
    tacticalTrailIntervalSeconds: 1,
    tacticalTrailWidthMeters: 1200,
    tacticalTrailHeightMeters: 120,
    tacticalTrailMaxSegments: 120,
    smoothingFactor: 0.45,
    smoothingDurationFactor: DEFAULT_SMOOTHING_DURATION_FACTOR,
    smoothingExtrapolateMs: DEFAULT_SMOOTHING_EXTRAPOLATE_MS,
    attachedWeaponSpacingMeters: 1.5,
    rollSign: DEFAULT_ROLL_SIGN,
    pitchSign: DEFAULT_PITCH_SIGN,
    yawSign: DEFAULT_YAW_SIGN,
    yawOffset: 0,
    debugAttitudeSamples: 5,
    intelTargetFetchSpacingMs: DEFAULT_INTEL_TARGET_FETCH_SPACING_MS,
    intelTargetInitialDelayMs: DEFAULT_INTEL_TARGET_INITIAL_DELAY_MS,
    intelTargetPanelLimit: DEFAULT_INTEL_TARGET_PANEL_LIMIT,
    intelTargetRequestTimeoutMs: DEFAULT_INTEL_TARGET_REQUEST_TIMEOUT_MS,
    panelLiveRefreshMs: DEFAULT_PANEL_LIVE_REFRESH_MS,
    tacviewClientMaxBufferBytes: DEFAULT_TACVIEW_CLIENT_MAX_BUFFER_BYTES
  };
  for (const [key, fallback] of Object.entries(numericFallbacks)) {
    if (typeof args[key] === 'string') {
      args[key] = Number(args[key]) || fallback;
    }
  }

  return args;
}

function printHelp() {
  console.log(`
LaViC Tacview Bridge

Usage:
  npm start -- --lavic http://127.0.0.1:7980 --recordSig sr_xxx --token <token>
  npm start -- --ws ws://127.0.0.1:7980/api/v1/lavic-core/connect/sr_xxx --token <token>

Options:
  --lavic <url>          LaViC base URL, default http://127.0.0.1:7980
  --recordSig <id>      Running record id, used to build /api/v1/lavic-core/connect/{id}
  --ws <url>            Full LaViC WebSocket URL
  --token <token>       Login token for LaViC gateway
  --listen <host:port>  Tacview TCP listen address, default 127.0.0.1:42674
  --control <host:port> Local HTTP control API, default 127.0.0.1:42673
  --proto <path>        AgentPositionInfo.proto path
  --outputDir <path>    ACMI output folder, default ./records
  --trailHistorySeconds <n>
                         Replay recent telemetry to newly connected Tacview clients, default 300
  --tacticalTrails      Emit experimental synthetic colored trail segments, disabled by default
  --no-tacticalTrails   Disable synthetic trail segments
  --tacticalTrailWidthMeters <n>
                         Synthetic trail width, default 300
  --smoothMotion         Smooth Tacview output motion, enabled by default
  --no-smoothMotion      Disable output motion smoothing
  --smoothingFactor <n>  Smoothing factor 0..1, default 0.45
  --smoothingDurationFactor <n>
                         Extend smoothing duration to absorb low-rate/jittery telemetry, default 1.5
  --smoothingExtrapolateMs <n>
                         Continue short predicted motion through brief telemetry gaps, default 800
  --attachedWeaponSpacingMeters <n>
                         Compact hardpoint spacing for attached weapons, default 1.5
  --rollSign <1|-1>      Roll direction conversion for Tacview, default 1
  --pitchSign <1|-1>     Pitch direction conversion for Tacview, default 1
  --yawSign <1|-1>       Heading/yaw direction conversion for Tacview, default 1
  --yawOffset <degrees>  Heading/yaw offset after sign conversion, default 0
  --attitudeRules <list> Per-object attitude conversion, for example PX4=radian:1:1:1:0
  --debugAttitude <list> Log raw/out attitude samples for matching objects, for example PX4,CCA_ISR
  --colors <list>       Comma-separated fallback colors assigned by object, default Blue,Red
  --simulationSig <id>  Scenario id used as metadata fallback when record metadata is unavailable
  --metadata <path|url>  Optional Gaeactor/LaViC metadata JSON for red/blue names and colors
  --no-metadata-fetch   Disable auto-fetch from /getDoeInstData?recordSig=...
  --sideMap <list>      Override side by object id, for example u1=Red,u2=Blue
  --nameMap <list>      Override Tacview display names, for example u1=F-14B,u2=Type 052D
  --typeMap <list>      Override Tacview types, for example u1=Air+FixedWing,u2=Sea+Watercraft
  --campSig <id>        Current viewer camp id; enables scenario instance-tree metadata fallback
  --no-side-name        Do not append [Red]/[Blue] to Tacview object names
  --no-control          Disable local HTTP control API
  --no-acmi-file        Disable .acmi file recording
`);
}

function splitHostPort(value, fallbackHost, fallbackPort) {
  if (!value) return { host: fallbackHost, port: fallbackPort };
  const text = String(value).trim();
  const idx = text.lastIndexOf(':');
  if (idx < 0) return { host: text || fallbackHost, port: fallbackPort };
  return {
    host: text.slice(0, idx) || fallbackHost,
    port: Number(text.slice(idx + 1)) || fallbackPort
  };
}

function normalizeControlPublicUrl(value, controlListen) {
  const text = sanitizeAcmiValue(value);
  if (!text) return '';
  try {
    const url = new URL(text);
    const { port } = splitHostPort(controlListen, '127.0.0.1', 42673);
    const expectedPort = Number(port);
    const isDefaultPort =
      (url.protocol === 'http:' && expectedPort === 80) ||
      (url.protocol === 'https:' && expectedPort === 443);
    if (!url.port && !isDefaultPort && Number.isFinite(expectedPort)) {
      url.port = String(expectedPort);
    }
    url.pathname = url.pathname.replace(/\/$/, '');
    return url.toString().replace(/\/$/, '');
  } catch {
    return text;
  }
}

function toWsUrl(baseUrl, recordSig) {
  const url = new URL(baseUrl);
  url.protocol = url.protocol === 'https:' ? 'wss:' : 'ws:';
  url.pathname = `/api/v1/lavic-core/connect/${encodeURIComponent(recordSig)}`;
  url.search = '';
  return url.toString();
}

function withTokenQuery(wsUrl, token) {
  if (!token) return wsUrl;
  const url = new URL(wsUrl);
  if (!url.searchParams.has('token')) {
    url.searchParams.set('token', token);
  }
  return url.toString();
}

function getField(obj, ...names) {
  for (const name of names) {
    if (obj && obj[name] !== undefined && obj[name] !== null) {
      return obj[name];
    }
  }
  return undefined;
}

function normalizeLonLat(value) {
  const n = Number(value);
  if (!Number.isFinite(n)) return null;
  return Math.abs(n) > 360 ? n / 10000000 : n;
}

function normalizeAltitude(value, options = {}) {
  const n = Number(value);
  if (!Number.isFinite(n)) return null;
  if (options.unit === 'millimeter') return n / 1000;
  if (options.unit === 'meter') return n;
  // LaViC/Gaeactor data has appeared in both meters and millimeters.
  // Tacview expects meters, so keep plausible meter values unchanged and
  // only scale very large raw values down.
  return Math.abs(n) > 100000 ? n / 1000 : n;
}

function toFiniteNumber(value) {
  const n = Number(value);
  return Number.isFinite(n) ? n : null;
}

function fmt(value, digits = 6) {
  if (value === undefined || value === null || !Number.isFinite(Number(value))) return '';
  const text = Number(value).toFixed(digits);
  return text.replace(/\.?0+$/, '');
}

function sanitizeAcmiValue(value) {
  return String(value ?? '')
    .replaceAll(',', ' ')
    .replaceAll('\n', ' ')
    .replaceAll('\r', ' ')
    .trim();
}

function escapeAcmiTextValue(value) {
  return String(value ?? '')
    .replaceAll('\\', '\\\\')
    .replaceAll(',', '\\,')
    .replaceAll('|', '\\|')
    .replace(/\r\n|\r|\n/g, '\\n')
    .trim();
}

function escapeAcmiMultilineTextValue(value) {
  return String(value ?? '')
    .replaceAll('\\', '\\\\')
    .replaceAll(',', '\\,')
    .replaceAll('|', '\\|')
    .replace(/\r\n|\r|\n/g, () => '\\' + '\n')
    .trim();
}

function sanitizeAcmiLabelValue(value) {
  return sanitizeAcmiValue(value)
    .replaceAll('\\', '/');
}

function parseColorPalette(value) {
  const colors = String(value ?? '')
    .split(',')
    .map((color) => sanitizeAcmiValue(color))
    .filter(Boolean);
  return colors.length > 0 ? colors : ['Blue'];
}

function parseKeyValueList(value) {
  const result = new Map();
  String(value ?? '')
    .split(',')
    .map((item) => item.trim())
    .filter(Boolean)
    .forEach((item) => {
      const idx = item.indexOf('=');
      if (idx <= 0) return;
      const key = item.slice(0, idx).trim();
      const parsedValue = item.slice(idx + 1).trim();
      if (key && parsedValue) result.set(key, parsedValue);
    });
  return result;
}

function parseMatcherList(value) {
  return String(value ?? '')
    .split(',')
    .map((item) => item.trim().toLowerCase())
    .filter(Boolean);
}

function parseAttitudeRules(value) {
  const rules = [];
  for (const [matcher, rawRule] of parseKeyValueList(value).entries()) {
    const parts = rawRule.split(':').map((item) => item.trim()).filter((item) => item !== '');
    const unit = ['radian', 'radians', 'rad'].includes(String(parts[0] || '').toLowerCase()) ? 'radian' : 'degree';
    rules.push({
      matcher: matcher.toLowerCase(),
      unit,
      rollSign: axisSign(parts[1], DEFAULT_ROLL_SIGN),
      pitchSign: axisSign(parts[2], DEFAULT_PITCH_SIGN),
      yawSign: axisSign(parts[3], DEFAULT_YAW_SIGN),
      yawOffset: Number.isFinite(Number(parts[4])) ? Number(parts[4]) : 0
    });
  }
  return rules;
}

function normalizeSide(value) {
  const text = String(value ?? '').trim();
  if (!text) return null;
  const lower = text.toLowerCase();
  if (
    lower.includes('red') ||
    lower.includes('enemy') ||
    lower.includes('hostile') ||
    lower.includes('opfor') ||
    lower === 'r' ||
    text.includes('\u7ea2') ||
    text.includes('\u654c')
  ) {
    return 'Red';
  }
  if (
    lower.includes('blue') ||
    lower.includes('friend') ||
    lower.includes('friendly') ||
    lower.includes('ally') ||
    lower.includes('allies') ||
    lower === 'b' ||
    text.includes('\u84dd') ||
    text.includes('\u6211') ||
    text.includes('\u53cb')
  ) {
    return 'Blue';
  }
  return null;
}

function colorForSide(side) {
  if (side === 'Red') return 'Red';
  if (side === 'Blue') return 'Blue';
  return null;
}

function coalitionForSide(side) {
  if (side === 'Blue') return 'Allies';
  if (side === 'Red') return 'Enemies';
  return null;
}

function inferSideFromColor(value) {
  const text = String(value ?? '').trim().toLowerCase();
  if (!text) return null;
  if (text.includes('red')) return 'Red';
  if (text.includes('blue')) return 'Blue';

  const hex = text.match(/#?([0-9a-f]{6})\b/);
  if (hex) {
    const valueInt = Number.parseInt(hex[1], 16);
    const r = (valueInt >> 16) & 0xff;
    const g = (valueInt >> 8) & 0xff;
    const b = valueInt & 0xff;
    if (r > b * 1.25 && r > g * 1.1) return 'Red';
    if (b > r * 1.25 && b > g * 0.8) return 'Blue';
  }

  const rgb = text.match(/rgba?\((\d+),\s*(\d+),\s*(\d+)/);
  if (rgb) {
    const r = Number(rgb[1]);
    const g = Number(rgb[2]);
    const b = Number(rgb[3]);
    if (r > b * 1.25 && r > g * 1.1) return 'Red';
    if (b > r * 1.25 && b > g * 0.8) return 'Blue';
  }

  return null;
}

function inferSideFromObject(value) {
  if (!value || typeof value !== 'object') return null;
  const candidates = [
    value.side,
    value.campSide,
    value.coalition,
    value.force,
    value.team,
    value.agentCampName,
    value.campName,
    value.agentCamp,
    value.campSig,
    value.iffcode,
    value.iffCode,
    value.name,
    value.agentName,
    value.instanceName
  ];
  for (const candidate of candidates) {
    const side = normalizeSide(candidate);
    if (side) return side;
  }
  return inferSideFromColor(value.campColor || value.color || value.Color);
}

function simplifyInstanceName(value) {
  const text = sanitizeAcmiValue(value);
  if (!text) return '';

  const candidates = [text];
  const parenthesized = text.matchAll(/\(([^()]+)\)/g);
  for (const match of parenthesized) {
    if (match[1]) candidates.push(match[1]);
  }

  for (const candidate of candidates) {
    let name = candidate
      .replace(/\u526f\u672c/g, '')
      .replace(/[\uFF08(]\s*\d+\s*[\uFF09)]/g, '')
      .replace(/_\d{6,}_\u5b9e\u4f8b.*$/i, '')
      .replace(/\u5b9e\u4f8b.*$/i, '')
      .replace(/[_\s-]+$/g, '')
      .trim();

    if (!/[A-Za-z0-9]/.test(name)) continue;
    name = applyTacviewNameAlias(name);
    if (name) return name;
  }

  return text;
}

function applyTacviewNameAlias(value) {
  const text = sanitizeAcmiValue(value);
  const normalized = text.replace(/\s+/g, '_').replace(/-+/g, '_');
  const lower = normalized.toLowerCase();

  if (/^m113a?3?(?:\b|_)/i.test(normalized) || /armored_personnel_carrier|apc/i.test(normalized)) return 'M113';
  if (/^cm_?32(?:\b|_)/i.test(normalized)) return 'CM-32';
  if (/^m1151(?:\b|_)/i.test(normalized) || /humvee|hmmwv/i.test(normalized)) return 'M1151';
  if (/^m142(?:\b|_)/i.test(normalized) || /himars/i.test(normalized)) return 'M142 HIMARS';
  if (/^cm_?11(?:\b|_)/i.test(normalized)) return 'CM-11';
  if (/^kd_?88\b/i.test(normalized)) return 'KD-88';
  if (/^gb_?1000\b/i.test(normalized)) return 'GB-1000';
  if (/^lt_?2\b/i.test(normalized) || /laser_guided_bomb/i.test(normalized)) return 'LT-2';
  if (/missile|rocket/i.test(normalized)) return 'Missile';
  if (/bomb|munition/i.test(normalized)) return 'Bomb';
  if (/^j_?16(?:\b|_)/i.test(normalized)) return 'J-16';
  if (/^j_?20(?:\b|_)/i.test(normalized)) return 'J-20';
  if (/^j_?10(?:\b|_)/i.test(normalized)) return 'J-10';
  if (/^m60a3/i.test(normalized)) return 'M60A3';
  if (/main_battle_tank|battle_tank|tank/i.test(normalized)) return 'M60A3';
  if (/px4|ctbr|fixed_?wing.*test/i.test(normalized)) return 'MQ-9 Reaper';
  if (/uav|drone/i.test(normalized)) return 'MQ-9 Reaper';
  if (/military_house|defense_house|advance_defense_house|house|building/i.test(normalized)) return 'Building';

  return text.replace(/_/g, ' ').replace(/\s+/g, ' ').trim();
}

const CUSTOM_TRANS_ONEOF_KEYS = new Set([
  'datacontent',
  'dataContent',
  'arraycontent',
  'arrayContent',
  'resultinfo',
  'resultInfo',
  'detection_target_list',
  'detectionTargetList'
]);

function ownValue(value, key) {
  return Object.prototype.hasOwnProperty.call(Object(value), key) ? value[key] : undefined;
}

function stringifyCustomParamValue(value) {
  if (value === undefined || value === null) return '';
  if (typeof value === 'string') return value;
  if (typeof value === 'number' || typeof value === 'boolean' || typeof value === 'bigint') return String(value);
  try {
    return JSON.stringify(value);
  } catch {
    return String(value);
  }
}

function customParamContent(item = {}) {
  const directValue =
    ownValue(item, 'datacontent') ??
    ownValue(item, 'dataContent') ??
    ownValue(item, 'content') ??
    ownValue(item, 'resultinfo') ??
    ownValue(item, 'resultInfo');
  if (directValue !== undefined && directValue !== null) return directValue;

  const oneofSelector = item.value;
  if (
    oneofSelector !== undefined &&
    oneofSelector !== null &&
    !(typeof oneofSelector === 'string' && CUSTOM_TRANS_ONEOF_KEYS.has(oneofSelector))
  ) {
    return oneofSelector;
  }

  return (
    ownValue(item, 'arraycontent') ??
    ownValue(item, 'arrayContent') ??
    ownValue(item, 'detection_target_list') ??
    ownValue(item, 'detectionTargetList')
  );
}

function normalizeTacviewCustomParams(value) {
  const source = Array.isArray(value)
    ? value
    : Array.isArray(value?.elements)
      ? value.elements
      : Array.isArray(value?.customParams)
        ? value.customParams
        : [];

  return source
    .map((item) => {
      const name = sanitizeAcmiValue(item?.name || item?.dataname || item?.label || 'custom');
      const rawValue = stringifyCustomParamValue(customParamContent(item));
      if (!name || rawValue.trim() === '') return null;
      return {
        name,
        value: sanitizeAcmiValue(rawValue)
      };
    })
    .filter(Boolean);
}

function encodeCustomParamsForTacview(params = []) {
  return params
    .map((param) => {
      const name = String(param?.name ?? '').trim();
      const value = String(param?.value ?? '').trim();
      if (!name || !value) return '';
      return `${encodeURIComponent(name)}=${encodeURIComponent(value)}`;
    })
    .filter(Boolean)
    .join('&');
}

const WAVE_USAGE_NAMES = {
  1: 'ECHOSENSE',
  2: 'INTFERNCE',
  3: 'SUPRESSOR',
  4: 'LASERBURN',
  5: 'VIBRATION',
  6: 'MCRWVBURN',
  7: 'SHOCKWAVE',
  8: 'DETECTION',
  9: 'EXPLOSION',
  253: 'SPACEOVLP',
  254: '__COMM___',
  255: '_INFRARED'
};

const EM_WAVE_PROPERTY_NAMES = {
  0: 'Non-EM',
  16: 'Gamma ray',
  32: 'X-ray',
  48: 'Ultraviolet',
  64: 'Visible light',
  96: 'Infrared',
  112: 'Microwave',
  128: 'Industrial radio'
};

const SOUND_WAVE_PROPERTY_NAMES = {
  0: 'Non-sound',
  16: 'Infrasound',
  32: 'Audible sound',
  48: 'Ultrasound'
};

const WAVE_SCALE_NAMES = {
  0: 'Hz',
  1: 'kHz',
  2: 'MHz',
  3: 'GHz',
  4: 'THz',
  5: 'PHz'
};

const WAVE_SEND_RECEIVE_NAMES = {
  0: 'Undefined',
  1: 'Transmit/receive',
  2: 'Transmit only',
  3: 'Receive only',
  254: 'Secondary echo',
  255: 'Primary echo'
};

function enumLabel(value, labels) {
  const n = Number(value);
  if (!Number.isFinite(n)) return sanitizeAcmiValue(value);
  return labels[n] ? `${labels[n]} (${n})` : String(n);
}

function formatDegreesWithHemisphere(value, positiveLabel, negativeLabel) {
  const n = Number(value);
  if (!Number.isFinite(n)) return '';
  return `${n >= 0 ? positiveLabel : negativeLabel} ${fmt(Math.abs(n), 7)}`;
}

function formatPanelNumber(value, digits = 2, suffix = '') {
  const n = Number(value);
  if (!Number.isFinite(n)) return '';
  return `${fmt(n, digits)}${suffix}`;
}

function truncateLabelText(value, maxLength = 28) {
  const text = sanitizeAcmiValue(value);
  if (text.length <= maxLength) return text;
  return `${text.slice(0, Math.max(1, maxLength - 3))}...`;
}

function compactInstanceLabel(value, maxLength = 26) {
  const text = sanitizeAcmiValue(value)
    .replace(/_?\u526f\u672c[�?]\d+[�?]/g, '')
    .replace(/_?\u5b9e\u4f8b[A-Za-z0-9]+$/i, '')
    .replace(/_\d{6,}.*$/g, '')
    .replace(/_{2,}/g, '_')
    .replace(/^_+|_+$/g, '');
  return truncateLabelText(text || value, maxLength);
}

function formatCompactHemisphere(value, positiveLabel, negativeLabel) {
  const n = Number(value);
  if (!Number.isFinite(n)) return '';
  return `${n >= 0 ? positiveLabel : negativeLabel}${fmt(Math.abs(n), 7)}`;
}

function addPanelRow(rows, name, value) {
  const text = sanitizeAcmiValue(value);
  if (!name || !text) return;
  rows.push({ name, value: text });
}

function addPanelSpacer(rows) {
  rows.push({ name: '__blank', value: '1' });
}

function addPanelSection(rows, title = '') {
  const text = sanitizeAcmiValue(title);
  if (text) {
    rows.push({ name: '__section', value: text });
  } else {
    addPanelSpacer(rows);
  }
}

function normalizeDomainInfo(decoded = {}) {
  const sensorId = sanitizeAcmiValue(getField(decoded, 'mSensorid', 'm_sensorid', 'mSensorId'));
  const fieldId = sanitizeAcmiValue(getField(decoded, 'mFieldid', 'm_fieldid', 'mFieldId'));
  const sensingMediaId = sanitizeAcmiValue(getField(decoded, 'mSensingmediaid', 'm_sensingmediaid', 'mSensingMediaId'));
  const ids = [sensorId, fieldId, sensingMediaId].filter(Boolean);
  if (ids.length === 0) return null;
  return {
    ids,
    sensorId,
    fieldId,
    sensingMediaId,
    radius: getField(decoded, 'radius'),
    lon: normalizeLonLat(getField(decoded, 'lon')),
    lat: normalizeLonLat(getField(decoded, 'lat')),
    directionPitch: getField(decoded, 'directionPitch', 'direction_pitch'),
    directionAzimuth: getField(decoded, 'directionAzimuth', 'direction_azimuth'),
    usageType: getField(decoded, 'usageType', 'usage_type'),
    dpch: getField(decoded, 'dpch'),
    dazm: getField(decoded, 'dazm'),
    pch: getField(decoded, 'pch'),
    azm: getField(decoded, 'azm'),
    valid: getField(decoded, 'bvalid')
  };
}

function normalizeDomainPolygonPoint(point = {}) {
  const lon = normalizeLonLat(getField(point, 'PARAMLongitude', 'PARAM_longitude', 'paramLongitude'));
  const lat = normalizeLonLat(getField(point, 'PARAMLatitude', 'PARAM_latitude', 'paramLatitude'));
  if (!Number.isFinite(lon) || !Number.isFinite(lat)) return null;
  return {
    lon,
    lat,
    alt: normalizeAltitude(getField(point, 'PARAMAmsl', 'PARAM_amsl', 'paramAmsl')) ?? 0,
    terrainElevation: normalizeAltitude(getField(point, 'PARAMTerrainElevation', 'PARAM_terrain_elevation', 'paramTerrainElevation'))
  };
}

function normalizeDomainPosition(decoded = {}) {
  const sensor = getField(decoded, 'sensorinfo', 'sensorInfo') || {};
  const polygonList = getField(decoded, 'polygonlist', 'polygonList') || [];
  const sourceId = sanitizeAcmiValue(getField(decoded, 'uildsrc', 'uildSrc'));
  const targetId = sanitizeAcmiValue(getField(decoded, 'uilddst', 'uildDst'));
  const sensingMediaId = sanitizeAcmiValue(getField(
    sensor,
    'PARAMSourceSensingmediaid',
    'PARAM_source_sensingmediaid',
    'paramSourceSensingmediaid'
  ));
  const ids = [sourceId, targetId, sensingMediaId].filter(Boolean);
  if (ids.length === 0) return null;
  return {
    ids,
    sourceId,
    targetId,
    sensingMediaId,
    emWaveProperties: getField(sensor, 'PARAMElecmagWaveProperties', 'PARAM_elecmag_wave_properties'),
    soundWaveProperties: getField(sensor, 'PARAMSoundWaveProperties', 'PARAM_sound_wave_properties'),
    freqMean: getField(sensor, 'PARAMWaveFreqMeanSgnfcnt', 'PARAM_wave_freq_mean_sgnfcnt'),
    freqStd: getField(sensor, 'PARAMWaveFreqStdDvtnSgnfcnt', 'PARAM_wave_freq_std_dvtn_sgnfcnt'),
    freqDistribution: getField(sensor, 'PARAMWaveFreqDistbtn', 'PARAM_wave_freq_distbtn'),
    frequencyScale: getField(sensor, 'PARAMWaveFrequencyScale', 'PARAM_wave_frequency_scale'),
    usageType: getField(sensor, 'PARAMWaveUsage', 'PARAM_wave_usage'),
    sendReceive: getField(sensor, 'PARAMWaveSndRcv', 'PARAM_wave_snd_rcv'),
    silentTimeGap: getField(sensor, 'PARAMWaveSilentTimeGap', 'PARAM_wave_silent_time_gap'),
    fieldMediaId: getField(sensor, 'PARAMWaveFieldMediaId', 'PARAM_wave_field_media_id'),
    modsigId: getField(sensor, 'PARAMWaveModsigId', 'PARAM_wave_modsig_id'),
    powerWatts: getField(sensor, 'PARAMWavePowerInWatts', 'PARAM_wave_power_in_watts'),
    propagationModel: getField(sensor, 'PARAMWavePropagationModel', 'PARAM_wave_propagation_model'),
    directionPitch: getField(sensor, 'PARAMWaveDirectionPitch', 'PARAM_wave_direction_pitch'),
    directionAzimuth: getField(sensor, 'PARAMWaveDirectionAzimuth', 'PARAM_wave_direction_azimuth'),
    gainGraph: getField(sensor, 'PARAMWaveGaingraph', 'PARAM_wave_gaingraph'),
    radius: getField(sensor, 'PARAMWaveDirectionRadius', 'PARAM_wave_direction_radius'),
    polygon: Array.isArray(polygonList)
      ? polygonList.map((point) => normalizeDomainPolygonPoint(point)).filter(Boolean)
      : []
  };
}

function buildDomainPanelRows(domainPosition = null, domainInfo = null) {
  const rows = [];
  const usageType = domainPosition?.usageType ?? domainInfo?.usageType;
  addPanelRow(rows, 'Sensing Usage', usageType !== undefined ? enumLabel(usageType, WAVE_USAGE_NAMES) : '');
  addPanelRow(rows, 'EM Wave Property', enumLabel(domainPosition?.emWaveProperties, EM_WAVE_PROPERTY_NAMES));
  addPanelRow(rows, 'Sound Wave Property', enumLabel(domainPosition?.soundWaveProperties, SOUND_WAVE_PROPERTY_NAMES));
  addPanelRow(rows, 'Frequency Mean', formatPanelNumber(domainPosition?.freqMean, 2));
  addPanelRow(rows, 'Frequency Std', formatPanelNumber(domainPosition?.freqStd, 2));
  addPanelRow(rows, 'Frequency Distribution', domainPosition?.freqDistribution);
  addPanelRow(rows, 'Wave Scale', enumLabel(domainPosition?.frequencyScale, WAVE_SCALE_NAMES));
  addPanelRow(rows, 'Send Receive', enumLabel(domainPosition?.sendReceive, WAVE_SEND_RECEIVE_NAMES));
  addPanelRow(rows, 'Silent Gap', formatPanelNumber(domainPosition?.silentTimeGap, 2));
  addPanelRow(rows, 'Power', formatPanelNumber(domainPosition?.powerWatts, 3, ' W'));
  addPanelRow(rows, 'Propagation Model', domainPosition?.propagationModel);
  addPanelRow(rows, 'Wave Range', formatPanelNumber(domainPosition?.radius ?? domainInfo?.radius, 2, ' m'));
  addPanelRow(rows, 'Wave Azimuth', formatPanelNumber(domainPosition?.directionAzimuth ?? domainInfo?.directionAzimuth, 2, ' deg'));
  addPanelRow(rows, 'Wave Pitch', formatPanelNumber(domainPosition?.directionPitch ?? domainInfo?.directionPitch, 2, ' deg'));
  addPanelRow(rows, 'Azimuth Range', formatPanelNumber(domainInfo?.dazm, 2, ' deg'));
  addPanelRow(rows, 'Pitch Range', formatPanelNumber(domainInfo?.dpch, 2, ' deg'));
  addPanelRow(rows, 'Azimuth Center', formatPanelNumber(domainInfo?.azm, 2, ' deg'));
  addPanelRow(rows, 'Pitch Center', formatPanelNumber(domainInfo?.pch, 2, ' deg'));
  return rows;
}

function buildIntelTargetPanelRows(targets = [], options = {}) {
  const pageSize = Math.max(1, Math.min(10, Number(options.pageSize) || 3));
  const total = Array.isArray(targets) ? targets.length : 0;
  const maxPage = Math.max(1, Math.ceil(total / pageSize));
  const page = Math.max(1, Math.min(maxPage, Number(options.page) || 1));
  const firstIndex = total > 0 ? (page - 1) * pageSize : 0;
  const pageTargets = total > 0 ? targets.slice(firstIndex, firstIndex + pageSize) : [];
  const rows = [];

  addPanelSection(rows, 'Intelligence Targets');
  addPanelRow(rows, 'Target Count', total);
  addPanelRow(rows, '__targetPageSize', pageSize);
  if (total > 0) {
    addPanelRow(rows, 'Target Page', `${page}/${maxPage}`);
  }

  pageTargets.forEach((target, index) => {
    const targetNumber = firstIndex + index + 1;
    addPanelSection(rows, `Target ${targetNumber}`);
    addPanelRow(rows, `Target ${targetNumber}`, `${targetNumber}/${total}`);
    addPanelRow(rows, 'agentId', target.agentId);
    addPanelRow(rows, 'Name', target.name);
    addPanelRow(rows, 'Longitude', formatDegreesWithHemisphere(target.lon, 'E', 'W'));
    addPanelRow(rows, 'Latitude', formatDegreesWithHemisphere(target.lat, 'N', 'S'));
    addPanelRow(rows, 'Altitude', formatPanelNumber(target.alt, 2, ' m'));
    addPanelRow(rows, 'Distance', formatPanelNumber(target.distance, 2, ' m'));
    addPanelRow(rows, 'Direction', formatPanelNumber(target.direction, 2, ' deg'));
    addPanelRow(rows, 'Speed', formatPanelNumber(target.speed, 2, ' m/s'));
    addPanelRow(rows, 'IFF', target.iff);
  });

  return { rows, page, pageSize, total, maxPage };
}

function intelTargetsSignature(targets = []) {
  if (!Array.isArray(targets) || targets.length === 0) return '0';
  return targets
    .map((target) => [
      target.agentId,
      target.name,
      formatPanelNumber(target.lon, 7),
      formatPanelNumber(target.lat, 7),
      formatPanelNumber(target.alt, 2),
      formatPanelNumber(target.distance, 2),
      formatPanelNumber(target.direction, 2),
      formatPanelNumber(target.speed, 2),
      target.iff
    ].map((value) => sanitizeAcmiValue(value)).join(':'))
    .join('|');
}

function domainRecordKeyFromInfo(domainInfo = {}) {
  return sanitizeAcmiValue(domainInfo.sensorId || domainInfo.fieldId || domainInfo.sensingMediaId || domainInfo.ids?.[0] || '');
}

function domainRecordKeyFromPosition(domainPosition = {}) {
  return sanitizeAcmiValue(
    domainPosition.sourceId ||
    domainPosition.sensingMediaId ||
    domainPosition.ids?.[0] ||
    ''
  );
}

function metadataName(value) {
  if (!value || typeof value !== 'object') return '';
  return simplifyInstanceName(
    value.instanceName ||
    value.agentName ||
    value.agentNameI18n ||
    value.name ||
    value.agentKeyword ||
    value.agentId ||
    value.agentInstId ||
    value.agentKey ||
    ''
  );
}

function metadataLabel(value) {
  if (!value || typeof value !== 'object') return '';
  return sanitizeAcmiValue(
    value.agentName ||
    value.agentNameI18n ||
    value.instanceName ||
    value.name ||
    value.agentKeyword ||
    value.agentId ||
    value.agentInstId ||
    value.agentKey ||
    ''
  );
}

function normalizeTacviewType(value) {
  const text = sanitizeAcmiValue(value);
  if (!text) return '';
  const lower = text.toLowerCase();
  if (lower.includes('+')) return text;
  if (
    lower.includes('building') ||
    lower.includes('static') ||
    lower.includes('house') ||
    lower.includes('bunker') ||
    lower.includes('defense') ||
    text.includes('\u5efa\u7b51')
  ) {
    return 'Ground+Static+Building';
  }
  if (
    lower.includes('ground') ||
    lower.includes('vehicle') ||
    lower.includes('tank') ||
    lower.includes('battle_tank') ||
    lower.includes('armored_personnel_carrier') ||
    lower.includes('personnel_carrier') ||
    lower.includes('apc') ||
    lower.includes('humvee') ||
    lower.includes('hmmwv') ||
    lower.includes('himars') ||
    lower.includes('rocket_launcher') ||
    lower.includes('launcher') ||
    /^m113a?3?(?:\b|_)/.test(lower) ||
    /^m1151(?:\b|_)/.test(lower) ||
    /^m142(?:\b|_)/.test(lower) ||
    /^cm[-_\s]?32(?:\b|_)/.test(lower) ||
    /^cm[-_\s]?11(?:\b|_)/.test(lower) ||
    text.includes('\u8f66') ||
    text.includes('\u5766\u514b')
  ) {
    return 'Ground+Vehicle';
  }
  if (
    lower.includes('missile') ||
    (lower.includes('rocket') && !lower.includes('rocket_launcher')) ||
    /^kd[-_\s]?\d+/.test(lower) ||
    text.includes('\u5bfc\u5f39') ||
    text.includes('\u706b\u7bad')
  ) {
    return 'Weapon+Missile';
  }
  if (
    lower.includes('bomb') ||
    lower.includes('munition') ||
    lower.includes('guided_bomb') ||
    /^gb[-_\s]?\d+/.test(lower) ||
    /^lt[-_\s]?\d+/.test(lower) ||
    text.includes('\u70b8\u5f39') ||
    text.includes('\u822a\u5f39')
  ) {
    return 'Weapon+Bomb';
  }
  if (
    lower.includes('fixed') ||
    lower.includes('airplane') ||
    lower.includes('aircraft') ||
    lower.includes('fighter') ||
    lower.includes('plane') ||
    lower.includes('uav') ||
    lower.includes('drone') ||
    text.includes('\u98de\u673a') ||
    text.includes('\u6218\u673a') ||
    text.includes('\u822a\u7a7a\u5668')
  ) {
    return 'Air+FixedWing';
  }
  if (
    lower.includes('rotor') ||
    lower.includes('helicopter') ||
    lower.includes('helo') ||
    text.includes('\u76f4\u5347\u673a')
  ) {
    return 'Air+Rotorcraft';
  }
  if (
    lower.includes('ship') ||
    lower.includes('vessel') ||
    lower.includes('sea') ||
    lower.includes('watercraft') ||
    text.includes('\u8230') ||
    text.includes('\u8239')
  ) {
    return 'Sea+Watercraft';
  }
  return '';
}

function metadataType(value) {
  if (!value || typeof value !== 'object') return '';
  return normalizeTacviewType(
    value.tacviewType ||
    value.acmiType ||
    value.objectType ||
    value.agentType ||
    value.businessType ||
    value.agentName ||
    value.instanceName ||
    ''
  );
}

function tacviewShapeAlias(name, type = '') {
  const text = sanitizeAcmiValue(name);
  const normalized = text.replace(/\s+/g, '_').replace(/-+/g, '_');
  const lower = normalized.toLowerCase();
  const objectType = String(type || '');

  if (objectType.includes('Air+FixedWing')) {
    if (/px4|ctbr|fixed_?wing.*test/i.test(normalized)) return 'FixedWing.MQ-9.obj';
    if (/^j_?16(?:\b|_)/i.test(normalized)) return 'FixedWing.Su-30.obj';
    if (/^su_?30(?:\b|_)/i.test(normalized)) return 'FixedWing.Su-30.obj';
    if (/^mq_?9(?:\b|_)/i.test(normalized) || /reaper/i.test(normalized)) return 'FixedWing.MQ-9.obj';
    if (/^j_?10(?:\b|_)/i.test(normalized)) return 'FixedWing.J-10.obj';
    if (/^j_?20(?:\b|_)/i.test(normalized)) return 'FixedWing.J-20.obj';
    if (/^su_?27(?:\b|_)/i.test(normalized)) return 'FixedWing.Su-27.obj';
    if (/^su_?34(?:\b|_)/i.test(normalized)) return 'FixedWing.Su-34.obj';
  }

  if (objectType.includes('Ground+Vehicle')) {
    if (/^m113(?:\b|_)/i.test(normalized)) return 'Vehicle.APC.M113.obj';
    if (/^m1151(?:\b|_)/i.test(normalized)) return 'Vehicle.Car.Humvee.obj';
    if (/^m60a?3?(?:\b|_)/i.test(normalized)) return 'Vehicle.Tank.T-62A.obj';
    if (/^cm_?32(?:\b|_)/i.test(normalized)) return 'Vehicle.APC.BTR-80.obj';
    if (/^cm_?11(?:\b|_)/i.test(normalized)) return 'Vehicle.Tank.T-62A.obj';
    if (/himars|^m142(?:\b|_)/i.test(normalized)) return 'Vehicle.Truck.BM-21.obj';
  }

  if (objectType.includes('Weapon+Missile')) {
    if (/^kd_?88(?:\b|_)/i.test(normalized) || /missile/i.test(lower)) return 'Missile.AGM-65.obj';
  }

  if (objectType.includes('Weapon+Bomb')) {
    return 'Bomb.GBU-12.obj';
  }

  return '';
}

function metadataShape(value) {
  if (!value || typeof value !== 'object') return '';
  return sanitizeAcmiValue(value.tacviewShape || value.acmiShape || value.shape || value.Shape || '');
}

function metadataWeakIds(value) {
  if (!value || typeof value !== 'object') return [];
  const keys = ['agentKeyword', 'instanceName', 'agentName'];
  const ids = [];
  for (const key of keys) {
    const candidate = value[key];
    if (candidate !== undefined && candidate !== null && String(candidate).trim()) {
      ids.push(String(candidate).trim());
    }
  }
  return [...new Set(ids)];
}

function metadataStrongIds(value) {
  if (!value || typeof value !== 'object') return [];
  const keys = [
    'agentId',
    'agentInstId',
    'agentKey',
    'agentEntityId',
    'entitySignature',
    'uildsrc',
    'uildSrc',
    'sourceId',
    'hexId',
    'PARAM_pos_hexidx',
    'PARAMPosHexidx',
    'paramPosHexidx',
    'key',
    'id'
  ];
  const ids = [];
  for (const key of keys) {
    const candidate = value[key];
    if (candidate !== undefined && candidate !== null && String(candidate).trim()) {
      ids.push(String(candidate).trim());
    }
  }
  return [...new Set(ids)];
}

function metadataIds(value, uniqueStrongIds = new Set(), uniqueWeakIds = new Set()) {
  const ids = [];
  for (const id of metadataStrongIds(value)) {
    if (uniqueStrongIds.has(id)) ids.push(id);
  }
  for (const id of metadataWeakIds(value)) {
    if (uniqueWeakIds.has(id)) ids.push(id);
  }
  return [...new Set(ids)];
}

function collectUniqueIds(objects, getIds) {
  const counts = new Map();
  for (const object of objects) {
    for (const id of getIds(object)) {
      counts.set(id, (counts.get(id) ?? 0) + 1);
    }
  }
  return new Set([...counts.entries()].filter(([, count]) => count === 1).map(([id]) => id));
}

function collectUniqueWeakIds(objects) {
  return collectUniqueIds(objects, metadataWeakIds);
}

function campIds(value) {
  if (!value || typeof value !== 'object') return [];
  const keys = ['campSig', 'campId', 'campKey', 'agentCamp', 'iffcode', 'iffCode'];
  return keys
    .map((key) => value[key])
    .filter((candidate) => candidate !== undefined && candidate !== null && String(candidate).trim())
    .map((candidate) => String(candidate).trim());
}

function campRef(value) {
  if (!value || typeof value !== 'object') return '';
  return String(value.agentCamp || value.campSig || value.campId || value.campKey || value.iffcode || value.iffCode || '').trim();
}

function collectCampIndex(objects) {
  const index = new Map();
  for (const item of objects) {
    const side = inferSideFromObject(item);
    const color = colorForSide(side) || sanitizeAcmiValue(item.campColor || item.color?.color || item.color || item.Color);
    if (!side && !color) continue;
    for (const id of campIds(item)) {
      index.set(id, {
        side,
        color,
        coalition: coalitionForSide(side)
      });
    }
  }
  return index;
}

function hasEntityShape(value) {
  if (!value || typeof value !== 'object' || Array.isArray(value)) return false;
  return ['agentId', 'agentInstId', 'agentKey', 'agentEntityId', 'instanceName', 'agentName', 'agentCamp', 'agentCampName', 'iffcode', 'campSig', 'campName', 'campColor'].some((key) => key in value);
}

function collectEntityObjects(value, out = [], seen = new Set()) {
  if (!value || typeof value !== 'object' || seen.has(value)) return out;
  seen.add(value);

  if (Array.isArray(value)) {
    for (const item of value) collectEntityObjects(item, out, seen);
    return out;
  }

  if (hasEntityShape(value)) {
    out.push(value);
  }

  for (const child of Object.values(value)) {
    collectEntityObjects(child, out, seen);
  }
  return out;
}

function mergeMetadata(base, extra) {
  return {
    ids: [...new Set([...(base.ids ?? []), ...(extra.ids ?? [])])],
    name: base.name || extra.name || '',
    label: base.label || extra.label || '',
    displayName: base.displayName || extra.displayName || '',
    type: base.type || extra.type || '',
    shape: base.shape || extra.shape || '',
    side: base.side || extra.side || null,
    color: base.color || extra.color || null,
    coalition: base.coalition || extra.coalition || null,
    matched: base.matched || extra.matched || false
  };
}

class EntityMetadataIndex {
  constructor() {
    this.byId = new Map();
  }

  static fromMetadata(metadata, sideMap, nameMap, typeMap) {
    return EntityMetadataIndex.fromSources(metadata ? [metadata] : [], sideMap, nameMap, typeMap);
  }

  static fromSources(sources, sideMap, nameMap, typeMap) {
    const index = new EntityMetadataIndex();
    for (const source of sources) {
      if (!source) continue;
      const sourceIndex = new EntityMetadataIndex();
      const candidates = collectEntityObjects(source);
      const camps = collectCampIndex(candidates);
      const uniqueStrongIds = collectUniqueIds(candidates, metadataStrongIds);
      const uniqueWeakIds = collectUniqueWeakIds(candidates);
      for (const candidate of candidates) {
        sourceIndex.add(EntityMetadataIndex.fromObject(candidate, camps, uniqueStrongIds, uniqueWeakIds));
      }
      for (const metadata of new Set(sourceIndex.byId.values())) {
        index.add(metadata);
      }
    }

    const overrides = parseKeyValueList(sideMap);
    for (const [id, sideText] of overrides.entries()) {
      const side = normalizeSide(sideText);
      if (side) index.add({ ids: [id], side, color: colorForSide(side), coalition: coalitionForSide(side) });
    }
    const nameOverrides = parseKeyValueList(nameMap);
    for (const [id, name] of nameOverrides.entries()) {
      index.add({ ids: [id], name: simplifyInstanceName(name), label: sanitizeAcmiValue(name) });
    }
    const typeOverrides = parseKeyValueList(typeMap);
    for (const [id, type] of typeOverrides.entries()) {
      index.add({ ids: [id], type: normalizeTacviewType(type) });
    }
    return index;
  }

  static fromObject(value, camps = new Map(), uniqueStrongIds = new Set(), uniqueWeakIds = new Set()) {
    const camp = camps.get(campRef(value)) ?? {};
    const side = inferSideFromObject(value) || camp.side;
    const rawColor = value.campColor || value.color?.color || (typeof value.color === 'string' ? value.color : typeof value.Color === 'string' ? value.Color : '');
    const selectedMetadata = selectScenarioInstanceMetadata(value, {
      name: metadataName(value),
      label: metadataLabel(value),
      type: metadataType(value),
      shape: metadataShape(value)
    });
    return {
      ids: metadataIds(value, uniqueStrongIds, uniqueWeakIds),
      ...selectedMetadata,
      side,
      color: colorForSide(side) || sanitizeAcmiValue(rawColor) || camp.color,
      coalition: coalitionForSide(side) || camp.coalition
    };
  }

  add(metadata) {
    const ids = metadata.ids ?? [];
    if (ids.length === 0) return;
    let merged = { ...metadata, matched: true };
    for (const id of ids) {
      merged = mergeMetadata(merged, this.byId.get(id) ?? {});
    }
    for (const id of merged.ids) {
      this.byId.set(id, merged);
    }
  }

  lookupById(id) {
    const key = String(id ?? '').trim();
    return key ? (this.byId.get(key) ?? {}) : {};
  }

  lookup(position) {
    const ids = [
      position.key,
      position.sourceId,
      position.hexId,
      position.targetId
    ].filter((value) => value !== undefined && value !== null && String(value).trim());

    for (const id of ids) {
      const metadata = this.byId.get(String(id).trim());
      if (metadata) return metadata;
    }

    const side = normalizeSide(position.sourceId) || normalizeSide(position.key);
    if (side) {
      return { side, color: colorForSide(side), coalition: coalitionForSide(side) };
    }
    return {};
  }
}

function calculateTrackSegment(previous, current) {
  const midLat = (previous.lat + current.lat) / 2;
  const metersPerDegreeLat = 111320;
  const metersPerDegreeLon = Math.max(1, metersPerDegreeLat * Math.cos((midLat * Math.PI) / 180));
  const east = (current.lon - previous.lon) * metersPerDegreeLon;
  const north = (current.lat - previous.lat) * metersPerDegreeLat;
  const length = Math.hypot(east, north);
  if (!Number.isFinite(length) || length <= 0) return null;

  const yaw = (Math.atan2(east, north) * 180) / Math.PI;
  return {
    lon: (previous.lon + current.lon) / 2,
    lat: midLat,
    alt: ((previous.alt ?? 0) + (current.alt ?? 0)) / 2,
    length,
    yaw
  };
}

function horizontalDistanceMeters(previous, current) {
  if (!previous || !current) return Infinity;
  const lat1 = Number(previous.lat);
  const lat2 = Number(current.lat);
  const lon1 = Number(previous.lon);
  const lon2 = Number(current.lon);
  if (![lat1, lat2, lon1, lon2].every(Number.isFinite)) return Infinity;
  const midLat = (lat1 + lat2) / 2;
  const metersPerDegreeLat = 111320;
  const metersPerDegreeLon = Math.max(1, metersPerDegreeLat * Math.cos((midLat * Math.PI) / 180));
  return Math.hypot((lon2 - lon1) * metersPerDegreeLon, (lat2 - lat1) * metersPerDegreeLat);
}

function normalizeAttachedFlag(value) {
  const n = Number(value);
  if (Number.isFinite(n)) return n !== 0;
  const text = String(value ?? '').trim().toLowerCase();
  return ['true', 'yes', 'attached'].includes(text);
}

function positionIds(position) {
  return [position?.key, position?.sourceId, position?.targetId, position?.hexId]
    .filter((value) => value !== undefined && value !== null && String(value).trim())
    .map((value) => String(value).trim());
}

function findPositionById(id, maps, fallbackPositions = []) {
  const key = String(id ?? '').trim();
  if (!key) return null;
  for (const map of maps) {
    const position = map.get(key);
    if (position) return position;
  }
  for (const position of fallbackPositions) {
    if (positionIds(position).includes(key)) return position;
  }
  return null;
}

function buildPositionIdMap(positions) {
  const map = new Map();
  for (const position of positions) {
    for (const id of positionIds(position)) {
      map.set(id, position);
    }
  }
  return map;
}

function pickFirstValue(obj, names) {
  for (const name of names) {
    const value = getField(obj, name);
    if (value !== undefined && value !== null && String(value).trim() !== '') {
      return value;
    }
  }
  return undefined;
}

function normalizeScenarioSnapshotObject(value, uniqueAliases = new Set()) {
  if (!value || typeof value !== 'object') return null;

  const key = String(pickFirstValue(value, ['id', 'agentId', 'agentInstId', 'agentKey', 'sourceId', 'key']) ?? '').trim();
  if (!key) return null;

  const lon = normalizeLonLat(pickFirstValue(value, ['lon', 'lng', 'longitude', 'PARAMLongitude', 'PARAM_longitude']));
  const lat = normalizeLonLat(pickFirstValue(value, ['lat', 'latitude', 'PARAMLatitude', 'PARAM_latitude']));
  const rawAlt = pickFirstValue(value, ['alt', 'altitude', 'height', 'amsl', 'PARAMAmsl', 'PARAM_amsl']);
  const rawTerrainElevation = value.terrainElevation;
  const alt = normalizeAltitude(rawAlt) ?? 0;
  const hasPosition = lon !== null && lat !== null;
  const side = inferSideFromObject(value);
  const color = colorForSide(side) || sanitizeAcmiValue(value.campColor || value.color || value.Color);
  const typeSource = value.tacviewType || value.acmiType || value.objectType || value.modelName || value.agentName || value.instanceName || value.agentType || '';
  const type = normalizeTacviewType(typeSource);
  const nameSource = value.modelName || value.instanceName || value.agentName || value.name || key;

  const metadata = {
    ids: buildSnapshotMetadataIds(value, key, uniqueAliases),
    name: simplifyInstanceName(nameSource),
    label: sanitizeAcmiValue(value.agentName || value.instanceName || value.name || key),
    type,
    shape: sanitizeAcmiValue(value.tacviewShape || value.acmiShape || value.shape || '') || tacviewShapeAlias(nameSource, type),
    side,
    color,
    coalition: coalitionForSide(side)
  };

  const position = hasPosition
    ? {
        key,
        sourceId: String(value.sourceId || value.agentId || key),
        targetId: String(value.targetId || ''),
        hexId: String(value.hexId || ''),
        lon,
        lat,
        alt,
        rawAlt: toFiniteNumber(rawAlt),
        terrainElevation: normalizeAltitude(rawTerrainElevation),
        rawTerrainElevation: toFiniteNumber(rawTerrainElevation),
        roll: Number(value.roll ?? value.PARAMRoll ?? 0),
        pitch: Number(value.pitch ?? value.PARAMPitch ?? 0),
        yaw: Number(value.yaw ?? value.heading ?? value.PARAMYaw ?? 0),
        speed: Number(value.speed ?? 0),
        attached: !!value.attachedTo,
        attachedAgentId: String(value.attachedTo || ''),
        attachedTo: String(value.attachedTo || ''),
        isStatic: value.isStatic !== false
      }
    : null;

  return { metadata, position };
}

function offsetPositionMeters(position, forwardMeters, rightMeters, upMeters) {
  const yawRad = ((Number(position.yaw) || 0) * Math.PI) / 180;
  const east = Math.sin(yawRad) * forwardMeters + Math.cos(yawRad) * rightMeters;
  const north = Math.cos(yawRad) * forwardMeters - Math.sin(yawRad) * rightMeters;
  const metersPerDegreeLat = 111320;
  const metersPerDegreeLon = Math.max(1, metersPerDegreeLat * Math.cos((position.lat * Math.PI) / 180));
  return {
    ...position,
    lon: position.lon + east / metersPerDegreeLon,
    lat: position.lat + north / metersPerDegreeLat,
    alt: Math.max(0, (position.alt ?? 0) + upMeters)
  };
}

function interpolateNumber(from, to, alpha) {
  const a = Number(from);
  const b = Number(to);
  if (!Number.isFinite(a)) return b;
  if (!Number.isFinite(b)) return a;
  return a + (b - a) * alpha;
}

function clamp(value, min, max) {
  return Math.min(max, Math.max(min, value));
}

function normalizeAngle360(value) {
  const angle = Number(value);
  if (!Number.isFinite(angle)) return 0;
  return ((angle % 360) + 360) % 360;
}

function getObjectSearchText(position = {}, metadata = {}) {
  return [
    position.key,
    position.sourceId,
    position.hexId,
    metadata.name,
    metadata.label
  ].map((item) => String(item || '').toLowerCase()).join(' ');
}

function isPx4LikeObject(position = {}, metadata = {}) {
  const text = getObjectSearchText(position, metadata);
  return /px4|ctbr/.test(text);
}

function isJ16LikeObject(position = {}, metadata = {}) {
  const text = getObjectSearchText(position, metadata);
  return /(?:^|\s|_|-)j_?16(?:\s|_|-|$)/.test(text) || /(?:^|\s|_|-)su[-_\s]?30(?:\s|_|-|$)/.test(text);
}

function toTacviewDegrees(value, assumeRadians = false) {
  const angle = Number(value);
  if (!Number.isFinite(angle)) return 0;
  return assumeRadians ? angle * 180 / Math.PI : angle;
}

function axisSign(value, fallback = 1) {
  const sign = Number(value);
  return sign < 0 ? -1 : fallback < 0 ? -1 : 1;
}

function interpolateAngle(from, to, alpha) {
  const a = Number(from);
  const b = Number(to);
  if (!Number.isFinite(a)) return b;
  if (!Number.isFinite(b)) return a;
  const delta = angleDeltaDegrees(a, b);
  return a + delta * alpha;
}

function angleDeltaDegrees(from, to) {
  const a = Number(from);
  const b = Number(to);
  if (!Number.isFinite(a) || !Number.isFinite(b)) return 0;
  return ((b - a + 540) % 360) - 180;
}

class PositionParser {
  constructor(protoPath, customProtoPath = DEFAULT_CUSTOM_PROTO) {
    this.protoPath = protoPath;
    this.customProtoPath = customProtoPath;
    this.messageType = null;
    this.domainInfoType = null;
    this.domainPositionType = null;
    this.customMessageType = null;
  }

  async init() {
    const root = await protobuf.load(this.protoPath);
    this.messageType = root.lookupType('msg.AgentPositionInfo.msg_transentityhexidxpostdata_array');
    this.domainInfoType = root.lookupType('msg.AgentPositionInfo.msg_transdata_smd');
    this.domainPositionType = root.lookupType('msg.AgentPositionInfo.msg_transentityhexidxdata');
    if (this.customProtoPath && fs.existsSync(this.customProtoPath)) {
      const customRoot = await protobuf.load(this.customProtoPath);
      this.customMessageType = customRoot.lookupType('msg.CustomTransInfo.msg_Agent_Trans_Array');
    } else {
      console.warn(`[proto] custom info proto not found: ${this.customProtoPath}`);
    }
  }

  getPayload(data, expectedDatatype) {
    const buffer = Buffer.isBuffer(data) ? data : Buffer.from(data);
    if (buffer.length < 16) return null;
    const datatype = buffer.readInt32LE(8);
    if (datatype !== expectedDatatype) return null;

    const declaredLength = buffer.readUInt32LE(12);
    const payloadLength = Math.min(declaredLength, buffer.length - 16);
    if (payloadLength <= 0) return null;

    return buffer.subarray(16, 16 + payloadLength);
  }

  parseFrame(data) {
    const payload = this.getPayload(data, POSITION_DATATYPE);
    if (!payload) return [];
    const decoded = this.messageType.decode(payload);
    const list = decoded.transentityhexidxpostdata ?? [];
    return list.map((message) => this.toPosition(message)).filter(Boolean);
  }

  parseCustomInfoFrame(data) {
    const payload = this.getPayload(data, CUSTOM_INFO_DATATYPE);
    if (!payload || !this.customMessageType) return null;
    const decoded = this.customMessageType.decode(payload);
    const messageCode = Number(decoded.messagecode ?? decoded.messageCode ?? 0);
    if (messageCode !== CUSTOM_PARAM_MESSAGE_CODE) return null;
    const params = normalizeTacviewCustomParams(decoded);
    if (params.length === 0) return null;
    const agentId = sanitizeAcmiValue(decoded.agentid || decoded.agentId || '');
    if (!agentId) return null;
    return { agentId, params };
  }

  parseDomainInfoFrame(data) {
    const payload = this.getPayload(data, DOMAIN_INFO_DATATYPE);
    if (!payload || !this.domainInfoType) return null;
    return normalizeDomainInfo(this.domainInfoType.decode(payload));
  }

  parseDomainPositionFrame(data) {
    const payload = this.getPayload(data, DOMAIN_POSITION_DATATYPE);
    if (!payload || !this.domainPositionType) return null;
    return normalizeDomainPosition(this.domainPositionType.decode(payload));
  }

  toPosition(message) {
    const entity = getField(message, 'entityinfo', 'entityInfo');
    if (!entity) return null;

    const hexId = String(getField(entity, 'PARAMPosHexidx', 'PARAM_pos_hexidx', 'paramPosHexidx') ?? '').trim();
    const key = String(getField(message, 'uildsrc', 'uildSrc', 'uilddst', 'uildDst') ?? hexId).trim();
    if (!key) return null;

    const lon = normalizeLonLat(getField(entity, 'PARAMLongitude', 'PARAM_longitude', 'paramLongitude'));
    const lat = normalizeLonLat(getField(entity, 'PARAMLatitude', 'PARAM_latitude', 'paramLatitude'));
    if (lon === null || lat === null) return null;

    const rawAlt = getField(entity, 'PARAMAmsl', 'PARAM_amsl', 'paramAmsl');
    const rawTerrainElevation = getField(
      entity,
      'PARAMTerrainElevation',
      'PARAM_terrain_elevation',
      'paramTerrainElevation'
    );

    return {
      key,
      sourceId: String(getField(message, 'uildsrc', 'uildSrc') ?? key),
      targetId: String(getField(message, 'uilddst', 'uildDst') ?? ''),
      hexId,
      lon,
      lat,
      alt: normalizeAltitude(rawAlt) ?? 0,
      rawAlt: toFiniteNumber(rawAlt),
      terrainElevation: normalizeAltitude(rawTerrainElevation),
      rawTerrainElevation: toFiniteNumber(rawTerrainElevation),
      roll: Number(getField(entity, 'PARAMRoll', 'PARAM_roll', 'paramRoll') ?? 0),
      pitch: Number(getField(entity, 'PARAMPitch', 'PARAM_pitch', 'paramPitch') ?? 0),
      yaw: Number(getField(entity, 'PARAMYaw', 'PARAM_yaw', 'paramYaw') ?? 0),
      speed: Number(getField(entity, 'PARAMSpeed', 'PARAM_speed', 'paramSpeed') ?? 0) / 1000,
      attached: normalizeAttachedFlag(getField(entity, 'PARAMAttached', 'PARAM_attached', 'paramAttached')),
      attachedAgentId: String(getField(
        entity,
        'PARAMAttachedAgentid',
        'PARAMAttachedAgentId',
        'PARAM_attached_agentid',
        'PARAM_attached_agentId',
        'paramAttachedAgentid',
        'paramAttachedAgentId'
      ) ?? '').trim(),
      simTimestamp: String(getField(entity, 'PARAMSimTimestamp', 'PARAM_sim_timestamp', 'paramSimTimestamp') ?? ''),
      timestamp: String(getField(entity, 'PARAMTimestamp', 'PARAM_timestamp', 'paramTimestamp') ?? '')
    };
  }
}

class TacviewSession {
  constructor(config, parser) {
    this.config = config;
    this.parser = parser;
    this.recordSig = config.recordSig;
    this.title = config.title || config.scenarioName || config.recordSig || 'LaViC Scenario';
    this.type = config.type || 'Air+FixedWing';
    this.hostName = config.hostName || 'LaViC Tacview Bridge';
    this.frameIntervalMs = Math.max(10, Math.floor(1000 / (Number(config.frameRateHz) || 20)));
    this.smoothMotion = config.smoothMotion !== false && config.smoothMotion !== 'false';
    this.smoothingFactor = Math.min(1, Math.max(0.05, Number(config.smoothingFactor) || 0.45));
    this.smoothingDurationFactor = Math.min(3, Math.max(1, Number(config.smoothingDurationFactor) || DEFAULT_SMOOTHING_DURATION_FACTOR));
    const smoothingExtrapolateMs = Number(config.smoothingExtrapolateMs);
    this.smoothingExtrapolateMs = Math.max(
      0,
      Math.min(2000, Number.isFinite(smoothingExtrapolateMs) ? smoothingExtrapolateMs : DEFAULT_SMOOTHING_EXTRAPOLATE_MS)
    );
    this.attachedWeaponSpacingMeters = Math.max(0, Number(config.attachedWeaponSpacingMeters) || 1.5);
    this.rollSign = axisSign(config.rollSign, DEFAULT_ROLL_SIGN);
    this.pitchSign = axisSign(config.pitchSign, DEFAULT_PITCH_SIGN);
    this.yawSign = axisSign(config.yawSign, DEFAULT_YAW_SIGN);
    this.yawOffset = Number.isFinite(Number(config.yawOffset)) ? Number(config.yawOffset) : 0;
    this.attitudeRules = parseAttitudeRules(config.attitudeRules);
    this.debugAttitudeMatchers = parseMatcherList(config.debugAttitude);
    this.debugAttitudeSamples = Math.max(0, Number(config.debugAttitudeSamples) || 0);
    this.debugAttitudeCounts = new Map();
    this.selectedTargetRefreshMs = Math.max(1000, Number(config.selectedTargetRefreshMs) || DEFAULT_SELECTED_TARGET_REFRESH_MS);
    this.intelTargetsEnabled = config.intelTargetsEnabled !== false && config.intelTargetsEnabled !== 'false';
    this.intelTargetFetchSpacingMs = Math.max(250, Number(config.intelTargetFetchSpacingMs) || DEFAULT_INTEL_TARGET_FETCH_SPACING_MS);
    this.intelTargetInitialDelayMs = Math.max(0, Number(config.intelTargetInitialDelayMs) || DEFAULT_INTEL_TARGET_INITIAL_DELAY_MS);
    this.intelTargetPanelLimit = Math.max(1, Math.min(10, Number(config.intelTargetPanelLimit) || DEFAULT_INTEL_TARGET_PANEL_LIMIT));
    this.intelTargetRequestTimeoutMs = Math.max(500, Number(config.intelTargetRequestTimeoutMs) || DEFAULT_INTEL_TARGET_REQUEST_TIMEOUT_MS);
    this.panelFullRefreshMs = Math.max(250, Number(config.panelFullRefreshMs) || DEFAULT_PANEL_FULL_REFRESH_MS);
    this.panelLightRefreshMs = Math.max(1000, Number(config.panelLightRefreshMs) || DEFAULT_PANEL_LIGHT_REFRESH_MS);
    this.panelLiveRefreshMs = Math.max(250, Number(config.panelLiveRefreshMs) || DEFAULT_PANEL_LIVE_REFRESH_MS);
    this.labelRefreshMs = Math.max(250, Number(config.labelRefreshMs) || DEFAULT_LABEL_REFRESH_MS);
    this.objectPropertyRefreshMs = Math.max(1000, Number(config.objectPropertyRefreshMs) || DEFAULT_OBJECT_PROPERTY_REFRESH_MS);
    this.clientSnapshotHistoryMs = Math.max(0, Number(config.clientSnapshotHistorySeconds) || DEFAULT_CLIENT_SNAPSHOT_HISTORY_SECONDS) * 1000;
    this.tacviewClientMaxBufferBytes = Math.max(0, Number(config.tacviewClientMaxBufferBytes) || DEFAULT_TACVIEW_CLIENT_MAX_BUFFER_BYTES);
    this.controlPublicUrl = sanitizeAcmiValue(config.controlPublicUrl || '');
    this.controlCapability = createControlCapability();
    this.selectedAgentId = '';
    this.selectedTargetsTimer = null;
    this.intelTargetsTimer = null;
    this.nextIntelTargetAgentIndex = 0;
    this.selectedTargetsByAgent = new Map();
    this.selectedDomainAllowlistByAgent = new Map();
    this.selectedTargetFetchInFlight = new Set();
    this.selectedDomainFetchInFlight = new Set();
    this.runtimeAgentDetailCache = new Map();
    this.runtimeAgentDetailFetches = new Map();
    this.runtimeAgentDetailCacheTtlMs = 60000;
    this.trailHistoryMs = this.clientSnapshotHistoryMs;
    this.colorPalette = parseColorPalette(config.colors);
    this.tacticalTrails = config.tacticalTrails === true || config.tacticalTrails === 'true';
    this.tacticalTrailIntervalSeconds = Math.max(0.1, Number(config.tacticalTrailIntervalSeconds) || 1);
    this.tacticalTrailWidthMeters = Math.max(1, Number(config.tacticalTrailWidthMeters) || 1200);
    this.tacticalTrailHeightMeters = Math.max(1, Number(config.tacticalTrailHeightMeters) || 120);
    this.tacticalTrailMaxSegments = Math.max(1, Number(config.tacticalTrailMaxSegments) || 120);
    this.metadataIndex = EntityMetadataIndex.fromMetadata(null, config.sideMap, config.nameMap, config.typeMap);
    this.startedAt = Date.now();
    this.lastFlushAt = 0;
    this.nextObjectId = 1001;
    this.nextTrailObjectId = 1000001;
    this.nextDomainVisualObjectId = 2000001;
    this.objectIds = new Map();
    this.objectFirstSeenAt = new Map();
    this.objectColors = new Map();
    this.lastPositions = new Map();
    this.displayPositions = new Map();
    this.displayTransitions = new Map();
    this.panelLiveDataSamples = new Map();
    this.panelDataSamples = new Map();
    this.objectPropertySamples = new Map();
    this.objectLabelSamples = new Map();
    this.objectCustomParamSamples = new Map();
    this.pendingPositionFlush = false;
    this.suppressedAttachedObjectKeys = new Set();
    this.sourceIntervals = new Map();
    this.lastSourceTimes = new Map();
    this.attachmentSlots = new Map();
    this.altitudeUnits = new Map();
    this.attitudeUnits = new Map();
    this.unitDetectionLogs = new Set();
    this.customParamsByAgent = new Map();
    this.domainInfoByAgent = new Map();
    this.domainPositionByAgent = new Map();
    this.domainRecordsByKey = new Map();
    this.domainKeysByAgent = new Map();
    this.domainVisualObjectIds = new Map();
    this.domainVisualInitialized = new Set();
    this.domainVisualPropertySignatures = new Map();
    this.domainVisualPropertyEmittedAt = new Map();
    this.domainVisualLastSeenAt = new Map();
    this.lastSensingDomainVisualFlushAt = 0;
    this.lastTrailPositions = new Map();
    this.trailSegments = new Map();
    this.historyPackets = [];
    this.snapshotObjects = 0;
    this.snapshotPositions = 0;
    this.metadataAliases = 0;
    this.metadataSource = '';
    this.metadataMatchedKeys = new Set();
    this.metadataUnmatchedKeys = new Set();
    this.metadataUnmatchedSamples = new Map();
    this.clients = new Set();
    this.ws = null;
    this.tcpServer = null;
    this.fileStream = null;
    this.outputFile = null;
    this.outputTempFile = null;
    this.flushTimer = null;
    this.stats = {
      websocketConnected: false,
      tacviewClients: 0,
      framesIn: 0,
      dataTypes: {},
      positionPackets: 0,
      customInfoPackets: 0,
      domainInfoPackets: 0,
      domainPositionPackets: 0,
      selectedTargetQueries: 0,
      selectedTargetErrors: 0,
      intelTargetCandidates: 0,
      selectedDomainQueries: 0,
      selectedDomainErrors: 0,
      attachedPositions: 0,
      attachedUnresolvedPositions: 0,
      positionsOut: 0,
      packetsOut: 0,
      clientPacketsDropped: 0,
      clientBackpressureEvents: 0,
      clientMaxBufferedBytes: 0,
      lastPacketBytes: 0,
      lastError: null,
      lastFrameAt: null
    };
  }

  async start() {
    await this.loadMetadata();
    this.applyScenarioSnapshot(this.config.scenarioSnapshot);
    await this.openOutputFile();
    await this.startTacviewServer();
    this.connectWebSocket();
    this.startFlushTimer();
    this.startIntelTargetsTimer();
  }

  async loadMetadata() {
    const metadataSources = [];
    if (this.config.metadata) {
      const explicitMetadata = await readMetadataSource(this.config.metadata, this.config.token);
      if (explicitMetadata) {
        metadataSources.push(explicitMetadata);
        this.metadataSource = 'explicit';
      }
    } else if (this.config.metadataFetchEnabled !== false && this.config.lavicBaseUrl && this.recordSig) {
      try {
        const recordMetadata = await readMetadataSource(buildDoeInstDataUrl(this.config.lavicBaseUrl, this.recordSig), this.config.token);
        if (recordMetadata) {
          metadataSources.push(recordMetadata);
          this.metadataSource = 'record';
        }
      } catch (error) {
        console.warn(`[metadata] unavailable for ${this.recordSig}: ${error.message}`);
      }
    }
    if (metadataSources.length === 0 && this.config.metadataFetchEnabled !== false && this.config.lavicBaseUrl && this.config.simulationSig) {
      let simulationMetadata = null;
      let instanceTreeMetadata = null;
      const loadedSourceNames = [];
      try {
        simulationMetadata = await loadSimulationMetadata(this.config.lavicBaseUrl, this.config.simulationSig, this.config.token);
        loadedSourceNames.push('simulation');
      } catch (error) {
        console.warn(`[metadata] simulation fallback unavailable for ${this.config.simulationSig}: ${error.message}`);
      }
      if (this.config.campSig) {
        try {
          instanceTreeMetadata = await loadInstanceTreeMetadata(this.config.lavicBaseUrl, this.config.simulationSig, this.config.campSig, this.config.token);
          loadedSourceNames.push('instance-tree');
        } catch (error) {
          console.warn(`[metadata] instance tree unavailable for ${this.config.simulationSig}: ${error.message}`);
        }
      }
      metadataSources.push(...combineMetadataSources(simulationMetadata, instanceTreeMetadata));
      this.metadataSource = loadedSourceNames.join('+');
    }
    this.metadataIndex = EntityMetadataIndex.fromSources(metadataSources, this.config.sideMap, this.config.nameMap, this.config.typeMap);
    this.metadataAliases = this.metadataIndex.byId.size;
    if (this.metadataAliases > 0) {
      console.log(`[metadata] loaded ${this.metadataAliases} entity aliases for ${this.recordSig} via ${this.metadataSource || 'manual maps'}`);
    } else {
      console.warn(`[metadata] no entity aliases loaded for ${this.recordSig}; colors and names will use fallbacks`);
    }
  }

  applyScenarioSnapshot(snapshot) {
    const objects = Array.isArray(snapshot) ? snapshot : Array.isArray(snapshot?.objects) ? snapshot.objects : [];
    if (objects.length === 0) return { objects: 0, positions: 0 };

    let positions = 0;
    const uniqueAliases = collectUniqueSnapshotAliases(objects);
    for (const object of objects) {
      const normalized = normalizeScenarioSnapshotObject(object, uniqueAliases);
      if (!normalized) continue;
      this.metadataIndex.add(normalized.metadata);
      if (normalized.position) {
        this.lastPositions.set(normalized.position.key, normalized.position);
        if (!this.displayPositions.has(normalized.position.key)) {
          this.displayPositions.set(normalized.position.key, { ...normalized.position });
        }
        positions += 1;
      }
    }

    this.snapshotObjects = objects.length;
    this.snapshotPositions = positions;
    this.metadataAliases = this.metadataIndex.byId.size;
    console.log(`[snapshot] loaded ${objects.length} objects and ${positions} positions for ${this.recordSig}`);
    return { objects: objects.length, positions };
  }

  async stop() {
    if (this.flushTimer) {
      clearInterval(this.flushTimer);
      this.flushTimer = null;
    }
    if (this.selectedTargetsTimer) {
      clearInterval(this.selectedTargetsTimer);
      this.selectedTargetsTimer = null;
    }
    if (this.intelTargetsTimer) {
      clearInterval(this.intelTargetsTimer);
      this.intelTargetsTimer = null;
    }

    if (this.ws) {
      this.ws.removeAllListeners();
      try {
        this.ws.close();
      } catch {
        // ignore
      }
      this.ws = null;
    }

    for (const client of this.clients) {
      try {
        client.destroy();
      } catch {
        // ignore
      }
    }
    this.clients.clear();

    if (this.tcpServer) {
      await new Promise((resolve) => this.tcpServer.close(resolve));
      this.tcpServer = null;
    }

    if (this.fileStream) {
      await new Promise((resolve, reject) => {
        const stream = this.fileStream;
        const onError = (error) => reject(error);
        stream.once('error', onError);
        stream.end(() => {
          stream.off('error', onError);
          resolve();
        });
      });
      this.fileStream = null;
      await fs.promises.rename(this.outputTempFile, this.outputFile);
      this.outputTempFile = null;
    }
  }

  async openOutputFile() {
    if (!this.config.acmiFileEnabled) return;
    fs.mkdirSync(this.config.outputDir, { recursive: true });
    const filename = `${this.recordSig || 'lavic'}_${new Date().toISOString().replace(/[:.]/g, '-')}.acmi`;
    this.outputFile = path.join(this.config.outputDir, filename);
    this.outputTempFile = `${this.outputFile}.part`;
    this.fileStream = fs.createWriteStream(this.outputTempFile, { encoding: 'utf8' });
    this.writeAcmiHeader(this.fileStream);
  }

  async startTacviewServer() {
    const { host, port } = splitHostPort(this.config.listen, '127.0.0.1', 42674);
    this.listenHost = host;
    this.listenPort = port;
    this.tcpServer = net.createServer((socket) => this.handleTacviewClient(socket));
    await new Promise((resolve, reject) => {
      this.tcpServer.once('error', reject);
      this.tcpServer.listen(port, host, () => {
        this.tcpServer.off('error', reject);
        resolve();
      });
    });
    console.log(`[tacview] listening on ${host}:${port} for record ${this.recordSig}`);
  }

  handleTacviewClient(socket) {
    socket.setNoDelay(true);
    this.clients.add(socket);
    this.stats.tacviewClients = this.clients.size;
    console.log(`[tacview] client connected for ${this.recordSig}`);

    socket.write(`XtraLib.Stream.0\nTacview.RealTimeTelemetry.0\n${this.hostName}\n\0`);

    let headerSent = false;
    const sendHeader = () => {
      if (headerSent || socket.destroyed) return;
      headerSent = true;
      this.writeAcmiHeader(socket);
      this.writeSnapshot(socket);
    };

    const timer = setTimeout(sendHeader, 750);
    socket.on('data', (chunk) => {
      if (chunk.includes(0)) {
        clearTimeout(timer);
        sendHeader();
      }
    });
    socket.on('close', () => {
      clearTimeout(timer);
      this.clients.delete(socket);
      this.stats.tacviewClients = this.clients.size;
      console.log(`[tacview] client disconnected for ${this.recordSig}`);
    });
    socket.on('error', (error) => {
      this.stats.lastError = error.message;
    });
  }

  connectWebSocket() {
    const wsUrl = withTokenQuery(this.config.wsUrl || toWsUrl(this.config.lavicBaseUrl, this.recordSig), this.config.token);
    const headers = this.config.token ? { Authorization: `admin-Token=${this.config.token}` } : {};
    const protocols = this.config.useWebSocketProtocols && this.config.token ? ['admin-token', this.config.token] : undefined;

    this.ws = new WebSocket(wsUrl, protocols, { headers });
    this.ws.binaryType = 'nodebuffer';

    this.ws.on('open', () => {
      this.stats.websocketConnected = true;
      console.log(`[lavic] websocket connected: ${redactToken(wsUrl)}`);
    });
    this.ws.on('message', (data) => this.handleWebSocketMessage(data));
    this.ws.on('close', async (code, reason) => {
      this.stats.websocketConnected = false;
      console.log(`[lavic] websocket closed: code=${code} reason=${reason}`);
      const reasonText = String(reason ?? '').toLowerCase();
      if (code === 1008 || reasonText.includes('record not running')) {
        this.stats.lastError = 'record not running';
        this.stopping = true;
        return;
      }
      if (!this.stopping && this.config.reconnect !== false) {
        await sleep(1500);
        this.connectWebSocket();
      }
    });
    this.ws.on('error', (error) => {
      this.stats.lastError = error.message;
      console.error(`[lavic] websocket error: ${error.message}`);
    });
  }

  handleWebSocketMessage(data) {
    this.stats.framesIn += 1;
    this.stats.lastFrameAt = new Date().toISOString();
    this.recordDataType(data);

    try {
      const customInfo = this.parser.parseCustomInfoFrame(data);
      if (customInfo) {
        this.updateCustomInfo(customInfo);
        return;
      }
      const domainInfo = this.parser.parseDomainInfoFrame(data);
      if (domainInfo) {
        this.updateDomainInfo(domainInfo);
        return;
      }
      const domainPosition = this.parser.parseDomainPositionFrame(data);
      if (domainPosition) {
        this.updateDomainPosition(domainPosition);
        return;
      }
    } catch (error) {
      this.stats.lastError = error.message;
      console.error(`[parse] auxiliary frame failed: ${error.message}`);
      return;
    }

    let positions;
    try {
      positions = this.parser.parseFrame(data);
    } catch (error) {
      this.stats.lastError = error.message;
      console.error(`[parse] failed: ${error.message}`);
      return;
    }

    if (positions.length === 0) return;
    this.stats.positionPackets += 1;
    const normalizedPositions = positions.map((position) => this.normalizeRuntimePosition(position));
    const adjustedPositions = this.applyAttachedPositions(normalizedPositions);
    for (const position of adjustedPositions) {
      this.prepareDisplayTransition(position);
      this.lastPositions.set(position.key, position);
    }
    this.pendingPositionFlush = true;
  }

  updateCustomInfo(customInfo) {
    this.customParamsByAgent.set(customInfo.agentId, customInfo.params);
    this.stats.customInfoPackets += 1;
  }

  updateDomainInfo(domainInfo) {
    const domainKey = domainRecordKeyFromInfo(domainInfo);
    if (domainKey) {
      this.upsertDomainRecord(domainKey, { info: domainInfo }, domainInfo.ids);
      const mediaKey = sanitizeAcmiValue(domainInfo.sensingMediaId);
      if (mediaKey && mediaKey !== domainKey) {
        this.mergeDomainRecords(mediaKey, domainKey);
      }
    }
    for (const id of domainInfo.ids) {
      this.domainInfoByAgent.set(id, domainInfo);
    }
    this.pendingPositionFlush = true;
    this.stats.domainInfoPackets += 1;
  }

  updateDomainPosition(domainPosition) {
    const domainKey = domainRecordKeyFromPosition(domainPosition);
    if (domainKey) {
      this.upsertDomainRecord(domainKey, { position: domainPosition }, domainPosition.ids);
      // Frontend keeps polygonPosition by uildsrc but associates it with the
      // selected entity through uilddst. Do the same here; uildsrc is the
      // sensing-domain object id and must not make the domain appear on an
      // unrelated entity panel.
      this.addDomainKeyForAgent(domainPosition.targetId, domainKey);
    }
    for (const id of domainPosition.ids) {
      this.domainPositionByAgent.set(id, domainPosition);
    }
    this.pendingPositionFlush = true;
    this.stats.domainPositionPackets += 1;
  }

  upsertDomainRecord(domainKey, patch = {}, ids = []) {
    const key = sanitizeAcmiValue(domainKey);
    if (!key) return;

    const record = this.domainRecordsByKey.get(key) || {
      key,
      ids: new Set(),
      position: null,
      info: null,
      updatedAt: 0
    };

    if (patch.position) record.position = patch.position;
    if (patch.info) record.info = patch.info;
    record.updatedAt = Date.now();

    for (const id of ids || []) {
      const text = sanitizeAcmiValue(id);
      if (!text) continue;
      record.ids.add(text);
    }

    this.domainRecordsByKey.set(key, record);
  }

  addDomainKeyForAgent(agentId, domainKey) {
    if (!agentId || !domainKey) return;
    const keys = this.domainKeysByAgent.get(agentId) || new Set();
    keys.add(domainKey);
    this.domainKeysByAgent.set(agentId, keys);
  }

  mergeDomainRecords(fromKey, toKey) {
    if (!fromKey || !toKey || fromKey === toKey) return;
    const fromRecord = this.domainRecordsByKey.get(fromKey);
    if (!fromRecord) return;

    const toRecord = this.domainRecordsByKey.get(toKey) || {
      key: toKey,
      ids: new Set(),
      position: null,
      info: null,
      updatedAt: 0
    };

    if (!toRecord.position && fromRecord.position) toRecord.position = fromRecord.position;
    if (!toRecord.info && fromRecord.info) toRecord.info = fromRecord.info;
    toRecord.updatedAt = Math.max(toRecord.updatedAt || 0, fromRecord.updatedAt || 0);
    for (const id of fromRecord.ids || []) toRecord.ids.add(id);
    this.domainRecordsByKey.set(toKey, toRecord);
    this.domainRecordsByKey.delete(fromKey);

    for (const keys of this.domainKeysByAgent.values()) {
      if (keys.delete(fromKey)) keys.add(toKey);
    }
  }

  setSelectedAgent(agentId) {
    const selectedAgentId = sanitizeAcmiValue(agentId || '');
    const previousAgentId = this.selectedAgentId;
    this.selectedAgentId = selectedAgentId;

    if (selectedAgentId !== previousAgentId) {
      this.invalidatePanelDataForAgent(previousAgentId);
      this.invalidatePanelDataForAgent(selectedAgentId);
    }

    if (!selectedAgentId) {
      if (this.selectedTargetsTimer) {
        clearInterval(this.selectedTargetsTimer);
        this.selectedTargetsTimer = null;
      }
      return {
        recordSig: this.recordSig,
        selectedAgentId: '',
        refreshMs: this.selectedTargetRefreshMs,
        active: false
      };
    }

    if (
      selectedAgentId !== previousAgentId ||
      !this.selectedDomainAllowlistByAgent.has(selectedAgentId)
    ) {
      this.refreshSelectedPanelData(true);
    }

    return {
      recordSig: this.recordSig,
      selectedAgentId,
      refreshMs: this.selectedTargetRefreshMs,
      active: true
    };
  }

  refreshSelectedPanelData(force = false) {
    const agentId = this.selectedAgentId;
    if (!agentId) return;
    this.refreshDomainAllowlistForAgent(agentId, force).catch((error) => {
      this.stats.selectedDomainErrors += 1;
      this.stats.lastError = error.message;
      console.warn(`[domains] refresh failed for ${agentId}: ${error.message}`);
    });
  }

  async refreshSelectedTargets(force = false) {
    return this.refreshTargetsForAgent(this.selectedAgentId, force);
  }

  async refreshTargetsForAgent(agentId, force = false) {
    agentId = sanitizeAcmiValue(agentId);
    if (!agentId) return null;
    const cached = this.selectedTargetsByAgent.get(agentId);
    if (!force && cached && Date.now() - cached.fetchedAt < this.selectedTargetRefreshMs - 100) {
      return cached;
    }
    if (this.selectedTargetFetchInFlight.has(agentId)) return cached || null;
    if (!this.config.lavicBaseUrl || !this.recordSig) return null;

    this.selectedTargetFetchInFlight.add(agentId);
    const attemptedAt = Date.now();
    try {
      const url = buildApiUrl(this.config.lavicBaseUrl, 'lavic-core', 'SensingAgentQueryRunning');
      const response = await postJson(url, this.config.token, {
        agentsId: [agentId],
        recordSig: this.recordSig
      }, this.intelTargetRequestTimeoutMs);
      const targets = await this.normalizeSelectedTargets(response);
      const signature = intelTargetsSignature(targets);
      const previousSignature = cached?.signature || '';
      const next = { targets, fetchedAt: Date.now(), lastAttemptAt: attemptedAt, signature, error: '' };
      this.selectedTargetsByAgent.set(agentId, next);
      this.stats.selectedTargetQueries += 1;
      if (signature !== previousSignature || cached?.error) {
        this.invalidatePanelDataForAgent(agentId);
        this.flushPositionForAgent(agentId);
      }
      return next;
    } catch (error) {
      const previous = this.selectedTargetsByAgent.get(agentId) || { targets: [], fetchedAt: 0 };
      this.selectedTargetsByAgent.set(agentId, { ...previous, lastAttemptAt: attemptedAt, error: error.message });
      throw error;
    } finally {
      this.selectedTargetFetchInFlight.delete(agentId);
    }
  }

  async refreshSelectedDomainAllowlist(force = false) {
    return this.refreshDomainAllowlistForAgent(this.selectedAgentId, force);
  }

  async refreshDomainAllowlistForAgent(agentId, force = false) {
    agentId = sanitizeAcmiValue(agentId);
    if (!agentId) return null;
    const cached = this.selectedDomainAllowlistByAgent.get(agentId);
    const lastAttemptAt = cached?.lastAttemptAt || cached?.fetchedAt || 0;
    if (!force && cached && Date.now() - lastAttemptAt < this.selectedTargetRefreshMs - 100) {
      return cached;
    }
    if (this.selectedDomainFetchInFlight.has(agentId)) return cached || null;
    if (!this.config.lavicBaseUrl || !this.recordSig) return null;

    this.selectedDomainFetchInFlight.add(agentId);
    const attemptedAt = Date.now();
    try {
      const url = buildApiUrl(this.config.lavicBaseUrl, 'lavic-core', 'AgentQueryRunning');
      const response = await postJson(url, this.config.token, {
        agentsId: [agentId],
        recordSig: this.recordSig
      }, this.intelTargetRequestTimeoutMs);
      const allowlist = this.normalizeSelectedDomainAllowlist(response);
      const signature = [...allowlist].sort().join('|');
      const next = { allowlist, fetchedAt: Date.now(), lastAttemptAt: attemptedAt, signature, error: '' };
      this.selectedDomainAllowlistByAgent.set(agentId, next);
      this.stats.selectedDomainQueries += 1;
      if (signature !== cached?.signature || cached?.error) {
        this.invalidatePanelDataForAgent(agentId);
        this.flushPositionForAgent(agentId);
      }
      return next;
    } catch (error) {
      const previous = this.selectedDomainAllowlistByAgent.get(agentId) || { allowlist: null, fetchedAt: 0 };
      this.selectedDomainAllowlistByAgent.set(agentId, { ...previous, lastAttemptAt: attemptedAt, error: error.message });
      throw error;
    } finally {
      this.selectedDomainFetchInFlight.delete(agentId);
    }
  }

  normalizeSelectedDomainAllowlist(response) {
    const root = unwrapResponsePayload(response);
    const agentsStatus = Array.isArray(root?.agentsStatus) ? root.agentsStatus : [];
    const medias = Array.isArray(agentsStatus[0]?.agentsSeningMediasStatus)
      ? agentsStatus[0].agentsSeningMediasStatus
      : [];
    const allowlist = new Set();
    for (const media of medias) {
      for (const key of ['sensingMediaId', 'sensingMediaModsig', 'sensingMediaFieldKey', 'sensingmediaId', 'sensingmediamodsig']) {
        const value = sanitizeAcmiValue(media?.[key]);
        if (value) allowlist.add(value);
      }
    }
    return allowlist;
  }

  async normalizeSelectedTargets(response) {
    const root = unwrapResponsePayload(response);
    const sensingInfos = arrayFromMaybeJson(root?.sensingInfos);
    const targets = [];

    for (const sensingInfo of sensingInfos) {
      const modsigaids = arrayFromMaybeJson(sensingInfo?.modsigaids);
      for (const modsigaid of modsigaids) {
        const aidinfos = arrayFromMaybeJson(modsigaid?.aidinfos);
        for (const item of aidinfos) {
          const targetId = sanitizeAcmiValue(getField(item, 'agnt_aid'));
          if (!targetId) continue;
          const relatedId = sanitizeAcmiValue(getField(item, 'agnt_bid'));
          const [targetResult, relatedResult] = await Promise.allSettled([
            this.getRuntimeAgentDetail(targetId),
            this.getRuntimeAgentDetail(relatedId)
          ]);
          const targetDetail = targetResult.status === 'fulfilled' ? targetResult.value : null;
          const relatedDetail = relatedResult.status === 'fulfilled' ? relatedResult.value : null;
          if (targetDetail?.agentCamp === relatedDetail?.agentCamp) continue;

          const targetPosition = this.findPositionForAgent(targetId);
          const lon = Number(getField(item, 'alon'));
          const lat = Number(getField(item, 'alat'));
          const alt = Number(getField(item, 'ahgt'));
          const distance = Number(getField(item, 'distab'));
          const speed = Number(getField(item, 'speed', 'aspd', 'aspeed', 'a_speed'));
          targets.push({
            agentId: targetId,
            name: this.getRuntimeTargetName(targetDetail, targetId),
            lon: Number.isFinite(lon) ? lon : targetPosition?.lon,
            lat: Number.isFinite(lat) ? lat : targetPosition?.lat,
            alt: Number.isFinite(alt) ? alt : targetPosition?.alt,
            distance: Number.isFinite(distance) ? distance : null,
            speed: Number.isFinite(speed) ? speed : targetPosition?.speed,
            direction: this.getRuntimeTargetDirection(item),
            iff: sanitizeAcmiValue(getField(item, 'modsig') || ''),
            agentCamp: sanitizeAcmiValue(targetDetail?.agentCamp || ''),
            baseAgentCamp: sanitizeAcmiValue(relatedDetail?.agentCamp || '')
          });
        }
      }
    }

    return targets;
  }

  async getRuntimeAgentDetail(agentId) {
    const id = sanitizeAcmiValue(agentId);
    if (!id || !this.config.lavicBaseUrl) return null;
    const cached = this.runtimeAgentDetailCache.get(id);
    if (cached && Date.now() - cached.fetchedAt < this.runtimeAgentDetailCacheTtlMs) {
      return cached.data;
    }
    const inFlight = this.runtimeAgentDetailFetches.get(id);
    if (inFlight) return inFlight;

    const request = (async () => {
      try {
        const url = buildApiUrl(this.config.lavicBaseUrl, 'lavic-core', 'getAgentByAgentId', { agentId: id });
        const response = await readMetadataSource(url, this.config.token);
        const data = response?.code === 200 ? (response.data ?? null) : null;
        this.runtimeAgentDetailCache.set(id, { data, fetchedAt: Date.now() });
        return data;
      } catch (error) {
        console.warn(`[targets] getAgentByAgentId failed for ${id}: ${error.message}`);
        return null;
      } finally {
        this.runtimeAgentDetailFetches.delete(id);
      }
    })();
    this.runtimeAgentDetailFetches.set(id, request);
    return request;
  }

  getRuntimeTargetName(agentData, fallbackId) {
    return sanitizeAcmiValue(agentData?.agentName || agentData?.name || fallbackId || 'Unknown Target');
  }

  getRuntimeTargetDirection(targetInfo = {}) {
    const lat1 = Number(getField(targetInfo, 'alat'));
    const lon1 = Number(getField(targetInfo, 'alon'));
    const lat2 = Number(getField(targetInfo, 'blat'));
    const lon2 = Number(getField(targetInfo, 'blon'));
    if (![lat1, lon1, lat2, lon2].every(Number.isFinite)) return null;
    const deg2rad = Math.PI / 180;
    const dlon = (lon2 - lon1) * deg2rad;
    const y = Math.sin(dlon) * Math.cos(lat2 * deg2rad);
    const x = Math.cos(lat1 * deg2rad) * Math.sin(lat2 * deg2rad) - Math.sin(lat1 * deg2rad) * Math.cos(lat2 * deg2rad) * Math.cos(dlon);
    return Math.atan2(y, x) * 180 / Math.PI;
  }

  findPositionForAgent(agentId) {
    const id = sanitizeAcmiValue(agentId);
    if (!id) return null;
    for (const position of this.lastPositions.values()) {
      const metadata = this.getPositionMetadata(position);
      if (this.getObjectAgentIds(position, metadata).includes(id)) return position;
    }
    return null;
  }

  flushPositionForAgent(agentId) {
    const position = this.findPositionForAgent(agentId);
    if (position) {
      const displayPosition = this.getDisplayPosition(position);
      this.flushPositions([displayPosition], [], {
        forceProperties: true,
        forceLabel: true,
        forcePanelLiveData: true,
        forcePanelData: true,
        forceCustomParams: true
      });
    }
  }

  getSelectedTargets(position = {}, metadata = {}) {
    if (!this.selectedAgentId) return null;
    const ids = this.getObjectAgentIds(position, metadata);
    if (!ids.includes(this.selectedAgentId)) return null;
    return this.selectedTargetsByAgent.get(this.selectedAgentId) || null;
  }

  getObjectIntelTargetRows(position = {}, metadata = {}) {
    const agentId = this.getObjectAgentId(position, metadata);
    const cached = this.selectedTargetsByAgent.get(agentId);
    const targets = cached?.targets || [];
    if (!Array.isArray(targets) || targets.length === 0) return [];
    return buildIntelTargetPanelRows(targets, {
      page: 1,
      pageSize: this.intelTargetPanelLimit
    }).rows;
  }

  async getIntelTargetsPanel(agentId, options = {}) {
    const id = sanitizeAcmiValue(agentId);
    if (!id) {
      return {
        recordSig: this.recordSig,
        agentId: '',
        encoded: '',
        page: 1,
        pageSize: Math.max(1, Number(options.pageSize) || 3),
        total: 0,
        maxPage: 1
      };
    }

    const cached = await this.refreshTargetsForAgent(id, options.force === true || options.force === 'true');
    const targets = cached?.targets || [];
    const panel = buildIntelTargetPanelRows(targets, options);
    return {
      recordSig: this.recordSig,
      agentId: id,
      encoded: encodeCustomParamsForTacview(panel.rows),
      page: panel.page,
      pageSize: panel.pageSize,
      total: panel.total,
      maxPage: panel.maxPage,
      fetchedAt: cached?.fetchedAt || 0,
      error: cached?.error || ''
    };
  }

  startIntelTargetsTimer() {
    if (!this.intelTargetsEnabled) return;
    if (this.intelTargetsTimer) clearInterval(this.intelTargetsTimer);
    this.intelTargetsTimer = setInterval(() => {
      this.pumpIntelTargetRefresh().catch((error) => {
        this.stats.selectedTargetErrors += 1;
        this.stats.lastError = error.message;
        console.warn(`[targets] background refresh failed: ${error.message}`);
      });
    }, this.intelTargetFetchSpacingMs);
    if (this.intelTargetsTimer.unref) this.intelTargetsTimer.unref();
  }

  async pumpIntelTargetRefresh() {
    if (this.stopping || !this.config.lavicBaseUrl || !this.recordSig) return;
    if (Date.now() - this.startedAt < this.intelTargetInitialDelayMs) return;
    if (this.selectedTargetFetchInFlight.size > 0) return;

    const agentIds = this.getIntelTargetCandidateAgentIds();
    this.stats.intelTargetCandidates = agentIds.length;
    if (agentIds.length === 0) return;

    for (let offset = 0; offset < agentIds.length; offset += 1) {
      const index = (this.nextIntelTargetAgentIndex + offset) % agentIds.length;
      const agentId = agentIds[index];
      if (!this.isIntelTargetRefreshDue(agentId)) continue;
      this.nextIntelTargetAgentIndex = (index + 1) % agentIds.length;
      const results = await Promise.allSettled([
        this.refreshDomainAllowlistForAgent(agentId, false),
        this.refreshTargetsForAgent(agentId, false)
      ]);
      results.forEach((result, resultIndex) => {
        if (result.status === 'rejected') {
          this.stats.lastError = result.reason?.message || String(result.reason);
          if (resultIndex === 0) this.stats.selectedDomainErrors += 1;
          if (resultIndex === 1) this.stats.selectedTargetErrors += 1;
        }
      });
      return;
    }
  }

  getIntelTargetCandidateAgentIds() {
    const ids = [];
    const seen = new Set();

    for (const position of this.lastPositions.values()) {
      if (this.isAttachedPosition(position)) continue;
      const metadata = this.getPositionMetadata(position);
      const objectIds = this.getObjectAgentIds(position, metadata);
      const hasSensingDomain = objectIds.some((id) => (
        this.domainKeysByAgent.has(id) ||
        this.domainRecordsByKey.has(id) ||
        this.selectedTargetsByAgent.has(id)
      ));
      if (!hasSensingDomain) continue;

      const primaryId = this.getObjectAgentId(position, metadata) || objectIds[0];
      const agentId = sanitizeAcmiValue(primaryId);
      if (!agentId || seen.has(agentId)) continue;
      seen.add(agentId);
      ids.push(agentId);
    }

    for (const agentId of this.selectedTargetsByAgent.keys()) {
      if (!seen.has(agentId) && this.findPositionForAgent(agentId)) {
        seen.add(agentId);
        ids.push(agentId);
      }
    }

    return ids;
  }

  isIntelTargetRefreshDue(agentId) {
    const cached = this.selectedTargetsByAgent.get(agentId);
    if (!cached) return true;
    const lastAttemptAt = cached.lastAttemptAt || cached.fetchedAt || 0;
    return Date.now() - lastAttemptAt >= this.selectedTargetRefreshMs;
  }

  startFlushTimer() {
    if (this.flushTimer) clearInterval(this.flushTimer);
    this.flushTimer = setInterval(() => this.flushLatestPositions(), this.frameIntervalMs);
  }

  flushLatestPositions(options = {}) {
    if (this.lastPositions.size === 0) return;
    const hasActiveTransitions = this.displayTransitions.size > 0;
    if (!options.force && !this.pendingPositionFlush && !hasActiveTransitions) return;

    const sourcePositions = [...this.lastPositions.values()];
    const displayPositions = [];
    const removedObjectIds = [];

    for (const position of sourcePositions) {
      if (this.isAttachedPosition(position)) {
        this.suppressAttachedObject(position, removedObjectIds);
        continue;
      }
      this.suppressedAttachedObjectKeys.delete(position.key);
      const displayPosition = this.getDisplayPosition(position);
      displayPositions.push(displayPosition);
    }

    this.pendingPositionFlush = false;
    this.flushPositions(displayPositions, removedObjectIds, options.acmiOptions || {});
  }

  isAttachedPosition(position = {}) {
    return Boolean(position.attached || position.attachedTo);
  }

  normalizeRuntimePosition(position = {}) {
    const metadata = this.getPositionMetadata(position);
    const altitudeUnit = this.getAltitudeUnit(position, metadata);
    const rawAlt = position.rawAlt ?? position.alt;
    const rawTerrainElevation = position.rawTerrainElevation ?? position.terrainElevation;
    const alt = normalizeAltitude(rawAlt, { unit: altitudeUnit }) ?? 0;
    const terrainElevation = normalizeAltitude(rawTerrainElevation, { unit: altitudeUnit });
    return {
      ...position,
      alt,
      terrainElevation
    };
  }

  getAltitudeUnit(position = {}, metadata = {}) {
    const key = sanitizeAcmiValue(position.key || position.sourceId || '');
    const cached = key ? this.altitudeUnits.get(key) : '';
    if (cached) return cached;

    const rawAlt = Number(position.rawAlt ?? position.alt);
    if (!Number.isFinite(rawAlt)) return 'meter';

    const absAlt = Math.abs(rawAlt);
    let unit = '';
    if (absAlt >= 100000) {
      unit = 'millimeter';
    } else if (absAlt >= 10000) {
      const scaledAlt = absAlt / 1000;
      const objectType = String(metadata.type || metadata.tacviewType || metadata.acmiType || '');
      const looksLikeLowAltitudeTest =
        scaledAlt <= 1000 &&
        (
          isPx4LikeObject(position, metadata) ||
          isJ16LikeObject(position, metadata) ||
          objectType.includes('Air+FixedWing') ||
          /fixed[-_\s]?wing|dynamics|test|fighter|uav|drone/.test(getObjectSearchText(position, metadata))
        );
      unit = looksLikeLowAltitudeTest ? 'millimeter' : 'meter';
    } else {
      unit = 'meter';
    }

    if (key && (unit === 'millimeter' || absAlt >= 10000)) {
      this.altitudeUnits.set(key, unit);
      this.logUnitDetectionOnce(`alt:${key}:${unit}`, `[units] altitude key=${key} unit=${unit} rawAlt=${fmt(rawAlt, 3)} name=${sanitizeAcmiValue(metadata.name || metadata.label || '')}`);
    }
    return unit;
  }

  logUnitDetectionOnce(key, message) {
    if (!key || this.unitDetectionLogs.has(key)) return;
    this.unitDetectionLogs.add(key);
    console.log(message);
  }

  suppressAttachedObject(position, removedObjectIds = []) {
    if (!position?.key || this.suppressedAttachedObjectKeys.has(position.key)) return;
    this.suppressedAttachedObjectKeys.add(position.key);
    this.displayPositions.delete(position.key);
    this.displayTransitions.delete(position.key);
    this.panelLiveDataSamples.delete(position.key);
    this.panelDataSamples.delete(position.key);
    this.objectPropertySamples.delete(position.key);
    this.objectLabelSamples.delete(position.key);
    this.objectCustomParamSamples.delete(position.key);
    this.lastTrailPositions.delete(position.key);

    if (this.objectIds.has(position.key)) {
      removedObjectIds.push(this.getObjectId(position.key));
    }

    const trackSegments = this.trailSegments.get(position.key) || [];
    for (const segment of trackSegments) {
      if (segment?.id) removedObjectIds.push(segment.id);
    }
    this.trailSegments.delete(position.key);
  }

  getAttachedCarrierPosition(position, sourceMap) {
    if (!position) return null;
    const carrierId = position.attachedTo || (position.attached ? position.attachedAgentId : '');
    if (!carrierId) return null;
    const carrier = sourceMap.get(carrierId);
    if (!carrier || carrier.key === position.key) return null;
    return carrier;
  }

  applyAttachedPositions(positions) {
    const batchMap = buildPositionIdMap(positions);
    const previousMap = buildPositionIdMap(this.lastPositions.values());
    return positions.map((position) => {
      if (!position.attached || !position.attachedAgentId) return position;
      const carrier = findPositionById(position.attachedAgentId, [batchMap, previousMap], this.lastPositions.values());
      if (!carrier || carrier.key === position.key) {
        this.stats.attachedUnresolvedPositions += 1;
        return position;
      }

      this.stats.attachedPositions += 1;
      const slot = this.getAttachmentSlot(carrier.key, position.key);
      return {
        ...position,
        lon: carrier.lon,
        lat: carrier.lat,
        alt: carrier.alt,
        roll: carrier.roll,
        pitch: carrier.pitch,
        yaw: carrier.yaw,
        speed: carrier.speed,
        attachedTo: carrier.key,
        inheritedSideFromKey: carrier.key,
        attachmentSlot: slot
      };
    });
  }

  getAttachmentSlot(carrierKey, weaponKey) {
    const key = `${carrierKey}:${weaponKey}`;
    if (this.attachmentSlots.has(key)) return this.attachmentSlots.get(key);
    const slot = [...this.attachmentSlots.keys()].filter((item) => item.startsWith(`${carrierKey}:`)).length;
    this.attachmentSlots.set(key, slot);
    return slot;
  }

  getAttachedDisplayPosition(position, carrierDisplay) {
    const spacing = this.attachedWeaponSpacingMeters;
    const slot = Number(position.attachmentSlot) || 0;
    const hardpoint = ATTACHED_WEAPON_HARDPOINTS[((slot % ATTACHED_WEAPON_HARDPOINTS.length) + ATTACHED_WEAPON_HARDPOINTS.length) % ATTACHED_WEAPON_HARDPOINTS.length];
    const attachedPosition = spacing > 0
      ? offsetPositionMeters(carrierDisplay, hardpoint.forward * spacing, hardpoint.right * spacing, hardpoint.up * spacing)
      : { ...carrierDisplay };
    const displayPosition = {
      ...position,
      lon: attachedPosition.lon,
      lat: attachedPosition.lat,
      alt: attachedPosition.alt,
      roll: carrierDisplay.roll,
      pitch: carrierDisplay.pitch,
      yaw: carrierDisplay.yaw,
      speed: carrierDisplay.speed,
      attachedTo: carrierDisplay.key
    };
    this.displayPositions.set(position.key, displayPosition);
    return displayPosition;
  }

  buildDisplayVelocity(previous, next, durationMs) {
    if (!previous || !next || !Number.isFinite(durationMs) || durationMs <= 0 || durationMs > 2000) return null;
    return {
      lon: (Number(next.lon) - Number(previous.lon)) / durationMs,
      lat: (Number(next.lat) - Number(previous.lat)) / durationMs,
      alt: (Number(next.alt) - Number(previous.alt)) / durationMs,
      roll: angleDeltaDegrees(previous.roll, next.roll) / durationMs,
      pitch: angleDeltaDegrees(previous.pitch, next.pitch) / durationMs,
      yaw: angleDeltaDegrees(previous.yaw, next.yaw) / durationMs,
      speed: (Number(next.speed) - Number(previous.speed)) / durationMs
    };
  }

  extrapolateDisplayPosition(position, velocity, elapsedMs) {
    if (!velocity || !Number.isFinite(elapsedMs) || elapsedMs <= 0) return position;
    const applyLinear = (value, rate) => {
      const base = Number(value);
      const delta = Number(rate);
      if (!Number.isFinite(base) || !Number.isFinite(delta)) return value;
      return base + delta * elapsedMs;
    };
    return {
      ...position,
      lon: applyLinear(position.lon, velocity.lon),
      lat: applyLinear(position.lat, velocity.lat),
      alt: position.alt,
      roll: position.roll,
      pitch: position.pitch,
      yaw: position.yaw,
      speed: Math.max(0, applyLinear(position.speed, velocity.speed))
    };
  }

  shouldKeepTransitionForRepeatedSource(position, previousSource, metadata = {}) {
    if (!previousSource || !isJ16LikeObject(position, metadata)) return false;
    if (!this.displayTransitions.has(position.key)) return false;
    const horizontalMeters = horizontalDistanceMeters(previousSource, position);
    const previousAlt = Number(previousSource.alt);
    const nextAlt = Number(position.alt);
    const altitudeDelta = Number.isFinite(previousAlt) && Number.isFinite(nextAlt)
      ? Math.abs(nextAlt - previousAlt)
      : 0;
    return horizontalMeters < 0.05 && altitudeDelta < 0.1;
  }

  prepareDisplayTransition(position) {
    if (!this.smoothMotion || position.attachedTo) return;
    const now = Date.now();
    const previousSampleAt = this.lastSourceTimes.get(position.key);
    const previousInterval = this.sourceIntervals.get(position.key);
    const previousSource = this.lastPositions.get(position.key);
    const metadata = this.getPositionMetadata(position);
    if (this.shouldKeepTransitionForRepeatedSource(position, previousSource, metadata)) {
      return;
    }
    let intervalMs = previousInterval || this.frameIntervalMs * 4;
    let observedMs = 0;

    if (previousSampleAt) {
      const observed = clamp(now - previousSampleAt, this.frameIntervalMs, 2000);
      observedMs = observed;
      intervalMs = previousInterval
        ? previousInterval * (1 - this.smoothingFactor) + observed * this.smoothingFactor
        : observed;
      this.sourceIntervals.set(position.key, intervalMs);
    }
    this.lastSourceTimes.set(position.key, now);

    const previousDisplay = this.displayPositions.get(position.key) || this.lastPositions.get(position.key) || position;
    const durationMs = clamp(intervalMs * this.smoothingDurationFactor, this.frameIntervalMs * 2, 1800);
    this.displayTransitions.set(position.key, {
      from: { ...previousDisplay },
      to: { ...position },
      startAt: now,
      durationMs,
      velocity: this.buildDisplayVelocity(previousSource, position, observedMs)
    });
  }

  getDisplayPosition(position) {
    if (!this.smoothMotion) return position;
    const transition = this.displayTransitions.get(position.key);
    if (!transition) {
      this.displayPositions.set(position.key, { ...position });
      return position;
    }

    const elapsedMs = Date.now() - transition.startAt;
    const rawAlpha = clamp(elapsedMs / transition.durationMs, 0, 1);
    const alpha = rawAlpha * rawAlpha * (3 - 2 * rawAlpha);
    let smoothed = {
      ...position,
      lon: interpolateNumber(transition.from.lon, transition.to.lon, alpha),
      lat: interpolateNumber(transition.from.lat, transition.to.lat, alpha),
      alt: interpolateNumber(transition.from.alt, transition.to.alt, alpha),
      roll: interpolateAngle(transition.from.roll, transition.to.roll, alpha),
      pitch: interpolateAngle(transition.from.pitch, transition.to.pitch, alpha),
      yaw: interpolateAngle(transition.from.yaw, transition.to.yaw, alpha),
      speed: interpolateNumber(transition.from.speed, transition.to.speed, alpha)
    };
    if (rawAlpha >= 1 && transition.velocity && elapsedMs <= transition.durationMs + this.smoothingExtrapolateMs) {
      smoothed = this.extrapolateDisplayPosition(smoothed, transition.velocity, elapsedMs - transition.durationMs);
    }
    this.displayPositions.set(position.key, smoothed);
    if (rawAlpha >= 1 && elapsedMs > transition.durationMs + this.smoothingExtrapolateMs) {
      this.displayTransitions.delete(position.key);
    }
    return smoothed;
  }

  recordDataType(data) {
    const buffer = Buffer.isBuffer(data) ? data : Buffer.from(data);
    if (buffer.length < 16) return;
    const datatype = buffer.readInt32LE(8);
    const key = `0x${datatype.toString(16)}`;
    this.stats.dataTypes[key] = (this.stats.dataTypes[key] ?? 0) + 1;
  }

  flushPositions(positions, removedObjectIds = [], acmiOptions = {}) {
    const elapsed = (Date.now() - this.startedAt) / 1000;
    const lines = [`#${fmt(elapsed, 2)}\n`];
    for (const objectId of new Set(removedObjectIds)) {
      lines.push(`-${objectId}\n`);
    }
    for (const position of positions) {
      lines.push(this.positionToAcmiLine(position, acmiOptions));
      lines.push(...this.positionToTacticalTrailLines(position, elapsed));
    }
    lines.push(...this.buildSensingDomainVisualLines(positions));
    const packet = lines.join('');
    this.rememberHistoryPacket(elapsed, packet);
    this.broadcast(packet, { mustWrite: removedObjectIds.length > 0 });
    this.stats.positionsOut += positions.length;
  }

  rememberHistoryPacket(elapsed, packet) {
    if (this.trailHistoryMs <= 0) return;
    const cutoff = elapsed - this.trailHistoryMs / 1000;
    this.historyPackets.push({ elapsed, packet });
    while (this.historyPackets.length > 0 && this.historyPackets[0].elapsed < cutoff) {
      this.historyPackets.shift();
    }
  }

  shouldEmitObjectProperties(positionKey, signature, options = {}) {
    if (options.forceProperties) return true;
    const key = sanitizeAcmiValue(positionKey);
    if (!key || !signature) return false;
    const now = Date.now();
    const previous = this.objectPropertySamples.get(key);
    const shouldEmit =
      !previous ||
      previous.signature !== signature ||
      now - previous.emittedAt >= this.objectPropertyRefreshMs;

    if (shouldEmit) {
      this.objectPropertySamples.set(key, { signature, emittedAt: now });
    }

    return shouldEmit;
  }

  shouldEmitObjectLabel(positionKey, label, options = {}) {
    if (options.forceLabel) return Boolean(label);
    const key = sanitizeAcmiValue(positionKey);
    if (!key || !label) return false;
    const now = Date.now();
    const previous = this.objectLabelSamples.get(key);
    const shouldEmit =
      !previous ||
      now - previous.emittedAt >= this.labelRefreshMs;

    if (shouldEmit) {
      this.objectLabelSamples.set(key, { label, emittedAt: now });
    }

    return shouldEmit;
  }

  shouldEmitCustomParams(positionKey, encodedCustomParams, options = {}) {
    if (options.forceCustomParams) return Boolean(encodedCustomParams);
    const key = sanitizeAcmiValue(positionKey);
    if (!key || !encodedCustomParams) return false;
    const now = Date.now();
    const previous = this.objectCustomParamSamples.get(key);
    const shouldEmit =
      !previous ||
      previous.encodedCustomParams !== encodedCustomParams ||
      now - previous.emittedAt >= this.panelLightRefreshMs;

    if (shouldEmit) {
      this.objectCustomParamSamples.set(key, {
        encodedCustomParams,
        emittedAt: now
      });
    }

    return shouldEmit;
  }

  positionToAcmiLine(position, options = {}) {
    const id = this.getObjectId(position.key);
    const metadata = this.getPositionMetadata(position);
    this.trackMetadataCoverage(position, metadata);
    const modelName = this.getObjectName(position, metadata);
    const objectType = this.getObjectType(position, metadata);
    const displayAltitude = this.getObjectDisplayAltitude(position, objectType);
    const suppressNativeLabel = this.shouldSuppressNativeLabel(position, objectType);
    const defaultCallSign = suppressNativeLabel ? '' : this.getObjectCallSign(position, metadata);
    const displayName = this.getDisplayName(
      position.key,
      modelName,
      defaultCallSign,
      position,
      metadata,
      objectType
    );
    const callSign = selectTacviewCallSign(defaultCallSign, displayName);
    const attitude = this.getTacviewAttitude(position, metadata);
    const floatingLabel = suppressNativeLabel ? '' : this.getObjectFloatingLabel(position, metadata, displayAltitude);
    this.maybeLogAttitude(position, metadata, attitude);
    const transform = [
      fmt(position.lon, 7),
      fmt(position.lat, 7),
      fmt(displayAltitude, 2),
      fmt(attitude.roll, 2),
      fmt(attitude.pitch, 2),
      fmt(attitude.yaw, 2)
    ].join('|');

    const fields = [`${id},T=${transform}`];
    const shape = this.getObjectShape(position, metadata, modelName, objectType);
    const color = this.getObjectColor(position.key, metadata);
    const agl = this.getObjectAgl(position, objectType);
    const radius = this.getObjectRadius(position, metadata);
    const staticFields = [
      `Type=${objectType}`,
      ...buildTacviewNativeNameFields(displayName, suppressNativeLabel, HIDDEN_NATIVE_LABEL_TEXT)
    ];
    if (shape) staticFields.push(`Shape=${shape}`);
    if (suppressNativeLabel) {
      staticFields.push(`CallSign=${HIDDEN_NATIVE_LABEL_TEXT}`);
      staticFields.push(`Label=${HIDDEN_NATIVE_LABEL_TEXT}`);
    }
    if (shouldEmitTacviewCallSign(callSign, displayName, floatingLabel)) {
      staticFields.push(`CallSign=${callSign}`);
    }
    staticFields.push(`Color=${color}`);
    staticFields.push('Visible=1');
    staticFields.push(`Importance=${suppressNativeLabel ? '0' : '1'}`);
    if (agl !== null) staticFields.push(`AGL=${fmt(agl, 2)}`);
    if (radius) staticFields.push(`Radius=${fmt(radius, 1)}`);
    if (metadata.coalition) staticFields.push(`Coalition=${metadata.coalition}`);
    if (this.shouldEmitObjectProperties(position.key, staticFields.join(','), options)) {
      fields.push(...staticFields);
    }
    // Tacview appends built-in IAS values to object labels. The LaViC label and
    // side panel already show speed, so keep the native floating label clean.
    // if (Number.isFinite(position.speed)) {
    //   fields.push(`IAS=${fmt(position.speed, 2)}`);
    // }
    const customParams = this.getObjectCustomParams(position, metadata);
    const encodedCustomParams = encodeCustomParamsForTacview(customParams);
    if (this.shouldEmitCustomParams(position.key, encodedCustomParams, options)) {
      fields.push(`LaViCCustomParams=${encodedCustomParams}`);
    }
    if (this.shouldBuildPanelLiveData(position.key, options)) {
      const livePanelRows = this.getObjectPanelRows(position, metadata, attitude, displayAltitude, customParams, {
        includeDetails: false,
        includeIntelTargets: false
      });
      const encodedLivePanelRows = encodeCustomParamsForTacview(livePanelRows);
      if (this.shouldEmitPanelLiveData(position.key, encodedLivePanelRows, options)) {
        fields.push(`LaViCPanelLiveData=${encodedLivePanelRows}`);
      }
    }
    // The Tacview Lua add-on is intentionally read-only so it cannot block the
    // UI thread with HTTP/process calls during initial connection or selection.
    // Details are therefore carried in normal ACMI updates at the light refresh
    // cadence instead of switching an object into a selected/full mode.
    const isFullPanel = false;
    if (this.shouldBuildPanelData(position.key, isFullPanel, options)) {
      const includePanelDetails = options.panelIncludeDetails !== false;
      const panelRows = this.getObjectPanelRows(position, metadata, attitude, displayAltitude, customParams, {
        includeDetails: includePanelDetails
      });
      const encodedPanelRows = encodeCustomParamsForTacview(panelRows);
      if (options.forcePanelData || this.shouldEmitPanelData(position.key, encodedPanelRows, isFullPanel)) {
        fields.push(`LaViCPanelData=${encodedPanelRows}`);
      }
    }
    // Keep Label last: multiline values escape real line feeds with a trailing
    // backslash, so adding fields after Label would make the ACMI harder to
    // parse if Tacview accepts this multiline form.
    if (this.shouldEmitObjectLabel(position.key, floatingLabel, options)) {
      fields.push(`Label=${escapeAcmiMultilineTextValue(floatingLabel)}`);
    }
    return `${fields.join(',')}\n`;
  }

  positionToTacticalTrailLines(position, elapsed) {
    if (!this.tacticalTrails) return [];

    const previous = this.lastTrailPositions.get(position.key);
    if (!previous) {
      this.lastTrailPositions.set(position.key, { ...position, elapsed });
      return [];
    }

    if (elapsed - previous.elapsed < this.tacticalTrailIntervalSeconds) return [];

    const segment = calculateTrackSegment(previous, position);
    this.lastTrailPositions.set(position.key, { ...position, elapsed });
    if (!segment || segment.length < 1) return [];

    const id = this.nextTrailObjectId;
    this.nextTrailObjectId += 1;
    const color = this.getObjectColor(position.key, this.getPositionMetadata(position));
    const trackSegments = this.trailSegments.get(position.key) ?? [];
    trackSegments.push({ id, elapsed });
    this.trailSegments.set(position.key, trackSegments);

    const transform = [
      fmt(segment.lon, 7),
      fmt(segment.lat, 7),
      fmt(segment.alt, 2),
      '0',
      '0',
      fmt(segment.yaw, 2)
    ].join('|');

    const fields = [
      `${id},T=${transform}`,
      'Type=Misc+Static',
      'Name=LaViC Track',
      `Color=${color}`,
      `Length=${fmt(segment.length, 1)}`,
      `Width=${fmt(this.tacticalTrailWidthMeters, 1)}`,
      `Height=${fmt(this.tacticalTrailHeightMeters, 1)}`,
      'Visible=0.85'
    ];
    const lines = [`${fields.join(',')}\n`];

    while (trackSegments.length > this.tacticalTrailMaxSegments) {
      const removed = trackSegments.shift();
      lines.push(`-${removed.id}\n`);
    }

    return lines;
  }

  buildSensingDomainVisualLines(positions = [], options = {}) {
    const now = Date.now();
    if (!options.force) {
      const refreshMs = options.refreshMs === undefined
        ? SENSING_DOMAIN_MOTION_REFRESH_MS
        : Number(options.refreshMs);
      if (refreshMs > 0 && now - this.lastSensingDomainVisualFlushAt < refreshMs) {
        return [];
      }
      this.lastSensingDomainVisualFlushAt = now;
    }

    const activeKeys = new Set();
    const lines = [];
    const visualRecords = this.getSensingDomainVisualRecords();
    const domainOwnerPositionById = this.buildSensingDomainOwnerPositionMap([
      ...this.lastPositions.values(),
      ...positions
    ]);
    const visualOptions = {
      ...options,
      domainOwnerPositionById,
      domainPropertyRefreshBudget: { remaining: 1 }
    };

    for (const record of visualRecords) {
      if (!record || (!record.position && !record.info)) continue;
      const position = this.findPositionForDomainRecord(record, positions, domainOwnerPositionById);
      if (!position) continue;
      const metadata = this.getPositionMetadata(position);
      const objectType = this.getObjectType(position, metadata);
      const displayAltitude = this.getObjectDisplayAltitude(position, objectType);
      const visualLines = this.sensingDomainRecordToAcmiLines(
        position,
        metadata,
        record,
        displayAltitude,
        activeKeys,
        visualOptions
      );
      lines.push(...visualLines);
    }

    for (const key of activeKeys) {
      this.domainVisualLastSeenAt.set(key, now);
    }

    if (options.removeStale !== false) {
      for (const [key, id] of [...this.domainVisualObjectIds.entries()]) {
        if (activeKeys.has(key)) continue;
        const lastSeenAt = this.domainVisualLastSeenAt.get(key);
        if (!lastSeenAt || now - lastSeenAt < SENSING_DOMAIN_VISUAL_STALE_MS) continue;
        lines.push(`-${id}\n`);
        this.domainVisualObjectIds.delete(key);
        this.domainVisualInitialized.delete(key);
        this.domainVisualPropertySignatures.delete(key);
        this.domainVisualPropertyEmittedAt.delete(key);
        this.domainVisualLastSeenAt.delete(key);
      }
    }

    return lines;
  }

  buildSensingDomainOwnerPositionMap(positions = []) {
    const source = [...positions];
    const positionById = buildSensingDomainPositionMap(source);
    return addSensingDomainOwnerAliases(positionById, source, (position) => {
      const metadata = this.getPositionMetadata(position);
      return this.getObjectAgentId(position, metadata);
    });
  }

  getSensingDomainVisualRecords() {
    const recordsByVisualKey = new Map();
    for (const record of this.domainRecordsByKey.values()) {
      if (!record?.info) continue;
      const visualKey = this.getSensingDomainRecordVisualIdentity(record);
      const previous = recordsByVisualKey.get(visualKey);
      recordsByVisualKey.set(visualKey, this.mergeSensingDomainVisualRecord(previous, record, visualKey));
    }
    return [...recordsByVisualKey.values()]
      .sort((a, b) => this.getSensingDomainVisualSortKey(a).localeCompare(this.getSensingDomainVisualSortKey(b)))
      .slice(0, SENSING_DOMAIN_VISUAL_MAX_RECORDS)
      .map((record) => ({
        ...record,
        visualSlotKey: this.getSensingDomainRecordVisualIdentity(record)
      }));
  }

  mergeSensingDomainVisualRecord(previous, next, visualKey) {
    if (!previous) {
      return {
        ...next,
        key: visualKey,
        ids: new Set(next.ids || [])
      };
    }

    const previousPositionScore = this.getSensingDomainPositionScore(previous.position);
    const nextPositionScore = this.getSensingDomainPositionScore(next.position);
    const useNextPosition =
      !previous.position ||
      (next.position && (
        nextPositionScore > previousPositionScore ||
        ((next.updatedAt || 0) > (previous.updatedAt || 0) && nextPositionScore === previousPositionScore)
      ));
    const useNextInfo =
      !previous.info ||
      (next.info && (next.updatedAt || 0) >= (previous.updatedAt || 0));

    return {
      key: visualKey,
      ids: new Set([
        ...(previous.ids ? [...previous.ids] : []),
        ...(next.ids ? [...next.ids] : [])
      ]),
      position: useNextPosition ? next.position : previous.position,
      info: useNextInfo ? next.info : previous.info,
      updatedAt: Math.max(previous.updatedAt || 0, next.updatedAt || 0)
    };
  }

  getSensingDomainPositionScore(position = null) {
    if (!position) return 0;
    const polygonPoints = Array.isArray(position.polygon) ? position.polygon.length : 0;
    return polygonPoints > 0 ? 10 + polygonPoints : 1;
  }

  getSensingDomainRecordVisualIdentity(record = {}) {
    return buildSensingDomainVisualIdentity(record);
  }

  getSensingDomainVisualSortKey(record = {}) {
    const identity = this.getSensingDomainRecordVisualIdentity(record);
    const lon = Number(record.info?.lon ?? record.position?.lon);
    const lat = Number(record.info?.lat ?? record.position?.lat);
    const range = Number(record.info?.radius ?? record.position?.radius);
    return [
      identity,
      Number.isFinite(lon) ? fmt(lon, 4) : '',
      Number.isFinite(lat) ? fmt(lat, 4) : '',
      Number.isFinite(range) ? fmt(range, 0) : ''
    ].join(':');
  }

  findPositionForDomainRecord(record = {}, positions = [], directPositionById = null) {
    const candidates = this.getDomainRecordAgentCandidates(record);
    if (candidates.length === 0) return null;

    const exactPositions = directPositionById instanceof Map
      ? directPositionById
      : this.buildSensingDomainOwnerPositionMap([...this.lastPositions.values(), ...positions]);
    const exactPosition = findSensingDomainOwnerPosition(exactPositions, candidates);
    if (exactPosition) return exactPosition;

    for (const position of positions) {
      const metadata = this.getPositionMetadata(position);
      const ids = this.getObjectAgentIds(position, metadata);
      if (candidates.some((id) => ids.includes(id))) return position;
    }

    for (const id of candidates) {
      const position = this.findPositionForAgent(id);
      if (position) return this.getDisplayPosition(position);
    }

    return this.findNearestPositionForDomainRecord(record, positions);
  }

  findNearestPositionForDomainRecord(record = {}, positions = []) {
    const lon = Number(record.info?.lon);
    const lat = Number(record.info?.lat);
    if (!Number.isFinite(lon) || !Number.isFinite(lat)) return null;

    const center = { lon, lat };
    const source = positions.length > 0 ? positions : [...this.lastPositions.values()];
    let bestPosition = null;
    let bestDistance = Infinity;
    for (const position of source) {
      if (this.isAttachedPosition(position)) continue;
      const distance = horizontalDistanceMeters(center, position);
      if (distance < bestDistance) {
        bestDistance = distance;
        bestPosition = position;
      }
    }

    const range = Number(record.info?.radius ?? record.position?.radius);
    const maxDistance = Number.isFinite(range)
      ? Math.max(1000, Math.min(SENSING_DOMAIN_VISUAL_MAX_RANGE_METERS, range * 2))
      : SENSING_DOMAIN_VISUAL_MAX_RANGE_METERS;
    if (bestPosition && bestDistance <= maxDistance) {
      return bestPosition;
    }

    return {
      key: `domain:${sanitizeAcmiValue(record.key || record.info?.sensorId || 'unknown')}`,
      sourceId: sanitizeAcmiValue(record.info?.sensorId || record.info?.fieldId || record.key || 'domain'),
      targetId: '',
      hexId: '',
      lon,
      lat,
      alt: 0,
      roll: 0,
      pitch: 0,
      yaw: Number(record.info?.directionAzimuth) || 0,
      speed: 0,
      isStatic: true
    };
  }

  getDomainRecordAgentCandidates(record = {}) {
    return [
      record.position?.sourceId,
      record.position?.targetId,
      record.position?.sensingMediaId,
      record.info?.sensorId,
      record.info?.fieldId,
      record.info?.sensingMediaId,
      ...(record.ids ? [...record.ids] : [])
    ].map((value) => sanitizeAcmiValue(value)).filter(Boolean);
  }

  getSensingDomainOwner(record = {}, fallbackPosition = {}, fallbackMetadata = {}, options = {}) {
    const candidates = this.getDomainRecordAgentCandidates(record);
    const positionById = options.domainOwnerPositionById instanceof Map
      ? options.domainOwnerPositionById
      : this.buildSensingDomainOwnerPositionMap(this.lastPositions.values());
    const ownerAgentId = sanitizeAcmiValue(selectSensingDomainOwnerId(
      candidates,
      (id) => positionById.has(id),
      (id) => {
        const metadata = this.metadataIndex.lookupById(id);
        return Boolean(metadata.matched || metadata.name || metadata.label);
      }
    )) || sanitizeAcmiValue(this.getObjectAgentId(fallbackPosition, fallbackMetadata));

    const ownerPosition = positionById.get(ownerAgentId);
    const fallbackMatchesOwner = positionIds(fallbackPosition).includes(ownerAgentId);
    const ownerMetadata = ownerPosition
      ? this.getPositionMetadata(ownerPosition)
      : this.metadataIndex.lookupById(ownerAgentId);
    const ownerName = sanitizeAcmiValue(
      ownerMetadata.label ||
      ownerMetadata.name ||
      (fallbackMatchesOwner ? (fallbackMetadata.label || fallbackMetadata.name) : '') ||
      ownerAgentId
    );

    return { ownerAgentId, ownerName };
  }

  sensingDomainRecordToAcmiLines(position, metadata, record, displayAltitude, activeKeys, options = {}) {
    const polygon = this.getSensingDomainPolygon(record, displayAltitude);
    const color = this.getSensingDomainColor(record);
    const sensingDomainOwner = this.getSensingDomainOwner(record, position, metadata, options);
    const followOwnerPosition = options.domainOwnerPositionById instanceof Map &&
      options.domainOwnerPositionById.has(sensingDomainOwner.ownerAgentId);
    const origin = this.getSensingDomainOrigin(
      position,
      metadata,
      record,
      displayAltitude,
      followOwnerPosition
    );
    const range = this.getSensingDomainRange(record, origin, polygon);
    const nativeLine = this.sensingDomainNativeRangeToAcmiLine(
      position,
      metadata,
      record,
      origin,
      range,
      color,
      activeKeys,
      { ...options, sensingDomainOwner }
    );
    return nativeLine ? [nativeLine] : [];
  }

  getSensingDomainPolygon(record = {}, displayAltitude = 0) {
    const rawPolygon = Array.isArray(record.position?.polygon) ? record.position.polygon : [];
    const fallbackAlt = Number.isFinite(Number(displayAltitude))
      ? Number(displayAltitude) + SENSING_DOMAIN_VISUAL_ALTITUDE_OFFSET_METERS
      : SENSING_DOMAIN_VISUAL_ALTITUDE_OFFSET_METERS;

    return rawPolygon
      .map((point) => {
        const lon = Number(point?.lon);
        const lat = Number(point?.lat);
        if (!Number.isFinite(lon) || !Number.isFinite(lat)) return null;
        const alt = Number(point?.alt);
        const rawPointAlt = Number.isFinite(alt) && Math.abs(alt) > 0.001
          ? alt + SENSING_DOMAIN_VISUAL_ALTITUDE_OFFSET_METERS
          : fallbackAlt;
        const pointAlt = Math.max(rawPointAlt, fallbackAlt);
        return { lon, lat, alt: pointAlt };
      })
      .filter(Boolean);
  }

  sensingDomainPolygonToAcmiLines(position, record, polygon, color, lineWidth, activeKeys) {
    const points = [...polygon];
    const first = points[0];
    const last = points[points.length - 1];
    if (horizontalDistanceMeters(first, last) > 1) {
      points.push(first);
    }

    const lines = [];
    const domainKey = this.getSensingDomainVisualKey(position, record);
    for (let index = 0; index < points.length - 1; index += 1) {
      const key = `${domainKey}:poly:${index}`;
      const line = this.sensingDomainSegmentToAcmiLine(key, points[index], points[index + 1], color, lineWidth);
      if (!line) continue;
      activeKeys.add(key);
      lines.push(line);
    }
    return lines;
  }

  sensingDomainFallbackToAcmiLines(position, metadata, record, displayAltitude, color, activeKeys) {
    const origin = this.getSensingDomainOrigin(position, metadata, record, displayAltitude);
    const range = this.getSensingDomainRange(record, origin);
    if (!range) return [];

    const aperture = this.getSensingDomainAzimuthAperture(record);
    const centerAzimuth = this.getSensingDomainAzimuth(position, record);
    const lineWidth = this.getSensingDomainLineWidth(range);
    const domainKey = this.getSensingDomainVisualKey(position, record);
    const lines = [];

    if (aperture >= 359.5) {
      const segments = SENSING_DOMAIN_VISUAL_CIRCLE_SEGMENTS;
      let previous = this.pointAtBearing(origin, centerAzimuth, range);
      for (let index = 1; index <= segments; index += 1) {
        const bearing = centerAzimuth + (360 * index) / segments;
        const current = this.pointAtBearing(origin, bearing, range);
        const key = `${domainKey}:circle:${index - 1}`;
        const line = this.sensingDomainSegmentToAcmiLine(key, previous, current, color, lineWidth);
        if (line) {
          activeKeys.add(key);
          lines.push(line);
        }
        previous = current;
      }
      return lines;
    }

    const leftAzimuth = centerAzimuth - aperture / 2;
    const rightAzimuth = centerAzimuth + aperture / 2;
    const centerPoint = this.pointAtBearing(origin, centerAzimuth, range);
    const leftPoint = this.pointAtBearing(origin, leftAzimuth, range);
    const rightPoint = this.pointAtBearing(origin, rightAzimuth, range);
    const raySegments = [
      ['left', origin, leftPoint],
      ['center', origin, centerPoint],
      ['right', origin, rightPoint]
    ];
    for (const [segmentName, from, to] of raySegments) {
      const key = `${domainKey}:ray:${segmentName}`;
      const line = this.sensingDomainSegmentToAcmiLine(key, from, to, color, lineWidth);
      if (!line) continue;
      activeKeys.add(key);
      lines.push(line);
    }

    const arcSegments = Math.max(2, Math.min(
      SENSING_DOMAIN_VISUAL_ARC_MAX_SEGMENTS,
      Math.ceil(aperture / 20)
    ));
    let previous = leftPoint;
    for (let index = 1; index <= arcSegments; index += 1) {
      const bearing = leftAzimuth + (aperture * index) / arcSegments;
      const current = this.pointAtBearing(origin, bearing, range);
      const key = `${domainKey}:arc:${index - 1}`;
      const line = this.sensingDomainSegmentToAcmiLine(key, previous, current, color, lineWidth);
      if (line) {
        activeKeys.add(key);
        lines.push(line);
      }
      previous = current;
    }

    return lines;
  }

  sensingDomainNativeRangeToAcmiLine(position, metadata, record, origin, range, color, activeKeys, options = {}) {
    if (!range) return '';
    const domainKey = this.getSensingDomainVisualKey(position, record);
    const key = `${domainKey}:native`;
    const id = this.getDomainVisualObjectId(key);
    activeKeys.add(key);

    const centerAzimuth = this.getSensingDomainAzimuth(position, record);
    const horizontalBeamwidth = this.getSensingDomainAzimuthAperture(record);
    const verticalBeamwidth = this.getSensingDomainElevationAperture(record);
    const transform = [
      fmt(origin.lon, 7),
      fmt(origin.lat, 7),
      fmt(origin.alt, 2),
      '0',
      '0',
      '0'
    ].join('|');

    const { ownerAgentId, ownerName } = options.sensingDomainOwner ||
      this.getSensingDomainOwner(record, position, metadata, options);
    const sensorId = sanitizeAcmiValue(
      record.info?.sensorId || record.position?.sensingMediaId || record.info?.sensingMediaId
    );
    const usage = enumLabel(record.position?.usageType ?? record.info?.usageType, WAVE_USAGE_NAMES);
    const domainLabel = sanitizeAcmiValue([
      usage,
      sensorId ? `Sensor ${sensorId}` : '',
      `${fmt(range, 1)} m`
    ].filter(Boolean).join(' / '));
    const includeInitialVisibility = shouldIncludeInitialDomainVisibility(
      this.domainVisualInitialized,
      key,
      options.forceInitialVisibility
    );

    const staticFields = [
      'Type=Ground+Static',
      `Name=${HIDDEN_NATIVE_LABEL_TEXT}`,
      `Label=${HIDDEN_NATIVE_LABEL_TEXT}`,
      `Color=${color}`,
      'Radius=1',
      'Importance=0',
      'RadarMode=1',
      `RadarRange=${fmt(range, 1)}`,
      'RadarElevation=0',
      `RadarHorizontalBeamwidth=${fmt(horizontalBeamwidth, 2)}`,
      `RadarVerticalBeamwidth=${fmt(verticalBeamwidth, 2)}`,
      'RadarRangeGateMin=0',
      `RadarRangeGateMax=${fmt(range, 1)}`,
      `RadarRangeGateHorizontalBeamwidth=${fmt(horizontalBeamwidth, 2)}`,
      `RadarRangeGateVerticalBeamwidth=${fmt(verticalBeamwidth, 2)}`,
      'EngagementMode=1',
      `EngagementRange=${fmt(range, 1)}`,
      'VerticalEngagementRange=10'
    ];
    const controlMetadata = {
      key: sanitizeAcmiValue(domainKey),
      ownerAgentId,
      ownerName,
      sensorId,
      label: domainLabel
    };
    const signatureFields = [
      ...staticFields,
      ...buildSensingDomainControlFields(controlMetadata, false)
    ];
    const propertySignature = signatureFields.join(',');
    const propertiesChanged = shouldEmitSensingDomainProperties(
      this.domainVisualPropertySignatures.get(key),
      propertySignature,
      options.force
    );
    const propertiesNeedRefresh = shouldRefreshSensingDomainProperties(
      this.domainVisualPropertyEmittedAt.get(key),
      Date.now(),
      SENSING_DOMAIN_PROPERTY_REFRESH_MS
    );
    const includeStatic = propertiesChanged || claimSensingDomainPropertyRefresh(
      propertiesNeedRefresh,
      options.domainPropertyRefreshBudget
    );
    if (includeStatic) {
      staticFields.push(...buildSensingDomainControlFields(controlMetadata, includeInitialVisibility));
      this.domainVisualPropertySignatures.set(key, propertySignature);
      this.domainVisualPropertyEmittedAt.set(key, Date.now());
      this.domainVisualInitialized.add(key);
    }
    const fields = buildSensingDomainUpdateFields({
      id,
      transform,
      azimuth: fmt(centerAzimuth, 2)
    }, staticFields, includeStatic);
    return `${fields.join(',')}\n`;
  }

  sensingDomainSegmentToAcmiLine(key, from, to, color, lineWidth) {
    const segment = calculateTrackSegment(from, to);
    if (!segment || segment.length < 1) return '';
    const id = this.getDomainVisualObjectId(key);
    const transform = [
      fmt(segment.lon, 7),
      fmt(segment.lat, 7),
      fmt(segment.alt, 2),
      '0',
      '0',
      fmt(segment.yaw, 2)
    ].join('|');

    const fields = [
      `${id},T=${transform}`,
      'Type=Misc+Static',
      `Name=${HIDDEN_NATIVE_LABEL_TEXT}`,
      `Label=${HIDDEN_NATIVE_LABEL_TEXT}`,
      `Color=${color}`,
      `Length=${fmt(segment.length, 1)}`,
      `Width=${fmt(lineWidth, 1)}`,
      'Height=2',
      'Visible=0.65',
      'Importance=0'
    ];
    return `${fields.join(',')}\n`;
  }

  getDomainVisualObjectId(key) {
    if (!this.domainVisualObjectIds.has(key)) {
      this.domainVisualObjectIds.set(key, this.nextDomainVisualObjectId);
      this.nextDomainVisualObjectId += 1;
    }
    return this.domainVisualObjectIds.get(key);
  }

  getSensingDomainVisualKey(position = {}, record = {}) {
    void position;
    if (record.visualSlotKey) return record.visualSlotKey;
    return sanitizeAcmiValue(record.key) || this.getSensingDomainRecordVisualIdentity(record);
  }

  getSensingDomainOrigin(position = {}, metadata = {}, record = {}, displayAltitude = 0, followPosition = false) {
    void metadata;
    const infoLon = Number(record.info?.lon);
    const infoLat = Number(record.info?.lat);
    const positionLon = Number(position.lon);
    const positionLat = Number(position.lat);
    const polygonCenter = this.getSensingDomainPolygonCenter(record);
    const lon = followPosition && Number.isFinite(positionLon)
      ? positionLon
      : (Number.isFinite(infoLon) ? infoLon : (polygonCenter?.lon ?? positionLon));
    const lat = followPosition && Number.isFinite(positionLat)
      ? positionLat
      : (Number.isFinite(infoLat) ? infoLat : (polygonCenter?.lat ?? positionLat));
    const alt = Number.isFinite(Number(displayAltitude))
      ? Number(displayAltitude) + SENSING_DOMAIN_VISUAL_ALTITUDE_OFFSET_METERS
      : SENSING_DOMAIN_VISUAL_ALTITUDE_OFFSET_METERS;
    return {
      ...position,
      lon: Number.isFinite(lon) ? lon : 0,
      lat: Number.isFinite(lat) ? lat : 0,
      alt
    };
  }

  getSensingDomainPolygonCenter(record = {}) {
    const polygon = Array.isArray(record.position?.polygon) ? record.position.polygon : [];
    let lonSum = 0;
    let latSum = 0;
    let count = 0;
    for (const point of polygon) {
      const lon = Number(point?.lon);
      const lat = Number(point?.lat);
      if (!Number.isFinite(lon) || !Number.isFinite(lat)) continue;
      lonSum += lon;
      latSum += lat;
      count += 1;
    }
    if (count === 0) return null;
    return {
      lon: lonSum / count,
      lat: latSum / count
    };
  }

  getSensingDomainRange(record = {}, origin = null, polygon = []) {
    const range = Number(record.position?.radius ?? record.info?.radius);
    if (Number.isFinite(range) && range >= SENSING_DOMAIN_VISUAL_MIN_RANGE_METERS) {
      return Math.min(range, SENSING_DOMAIN_VISUAL_MAX_RANGE_METERS);
    }
    if (origin && Array.isArray(polygon) && polygon.length > 0) {
      const polygonRange = polygon.reduce((maxRange, point) => {
        const distance = horizontalDistanceMeters(origin, point);
        return Number.isFinite(distance) ? Math.max(maxRange, distance) : maxRange;
      }, 0);
      if (polygonRange >= SENSING_DOMAIN_VISUAL_MIN_RANGE_METERS) {
        return Math.min(polygonRange, SENSING_DOMAIN_VISUAL_MAX_RANGE_METERS);
      }
    }
    return null;
  }

  getSensingDomainAzimuth(position = {}, record = {}) {
    const azimuth = Number(
      record.position?.directionAzimuth ??
      record.info?.directionAzimuth ??
      record.info?.azm
    );
    return normalizeAngle360(Number.isFinite(azimuth) ? azimuth : Number(position.yaw) || 0);
  }

  getSensingDomainAzimuthAperture(record = {}) {
    const aperture = Number(record.info?.dazm);
    if (!Number.isFinite(aperture) || aperture <= 0) return 360;
    return Math.min(360, Math.max(1, Math.abs(aperture)));
  }

  getSensingDomainElevationAperture(record = {}) {
    const aperture = Number(record.info?.dpch);
    if (!Number.isFinite(aperture) || aperture <= 0) return 1;
    return Math.min(180, Math.max(1, Math.abs(aperture)));
  }

  getSensingDomainLineWidth(range) {
    const numericRange = Number(range);
    if (!Number.isFinite(numericRange) || numericRange <= 0) return SENSING_DOMAIN_VISUAL_MIN_WIDTH_METERS;
    return clamp(
      numericRange / 800,
      SENSING_DOMAIN_VISUAL_MIN_WIDTH_METERS,
      SENSING_DOMAIN_VISUAL_MAX_WIDTH_METERS
    );
  }

  pointAtBearing(origin, bearing, distanceMeters) {
    return offsetPositionMeters(
      { ...origin, yaw: normalizeAngle360(bearing) },
      distanceMeters,
      0,
      0
    );
  }

  getSensingDomainColor(record = {}) {
    const usage = Number(record.position?.usageType ?? record.info?.usageType);
    switch (usage) {
      case 1:
        return 'Green';
      case 3:
        return 'Yellow';
      case 7:
        return 'Orange';
      case 8:
        return 'Orange';
      case 9:
        return 'Violet';
      case 254:
        return 'Cyan';
      case 255:
        return 'Red';
      default:
        return 'Orange';
    }
  }

  getObjectId(key) {
    if (!this.objectIds.has(key)) {
      this.objectIds.set(key, this.nextObjectId);
      this.nextObjectId += 1;
    }
    return this.objectIds.get(key);
  }

  getObjectName(position, metadata) {
    const name = metadata.name || sanitizeAcmiValue(position.sourceId || position.key);
    return name;
  }

  getDisplayName(key, modelName, label, position = {}, metadata = {}, objectType = '') {
    void key;
    const rawName = metadata.displayName || metadata.label || label || position.sourceId || position.key || modelName;
    const compactName = compactInstanceLabel(rawName, 32);
    void objectType;
    return compactName || modelName;
  }

  getObjectCallSign(position, metadata) {
    return compactInstanceLabel(metadata.label || metadata.name || position.sourceId || position.key || '', 28);
  }

  shouldSuppressNativeLabel(position = {}, objectType = '') {
    void objectType;
    return Boolean(position.attached || position.attachedTo);
  }

  getObjectFloatingLabel(position, metadata, displayAltitude = 0) {
    const agentId = sanitizeAcmiLabelValue(this.getObjectAgentId(position, metadata));
    const lines = [
      ['agentId', agentId],
      ['Longitude', formatCompactHemisphere(position.lon, 'E', 'W')],
      ['Latitude', formatCompactHemisphere(position.lat, 'N', 'S')],
      ['Altitude', formatPanelNumber(displayAltitude, 1, ' m')],
      ['Speed', formatPanelNumber(position.speed, 1, ' m/s')]
    ]
      .map(([label, value]) => {
        const text = sanitizeAcmiLabelValue(value);
        return text ? `${label}: ${text}` : '';
      })
      .filter(Boolean);
    return lines.join(TACVIEW_LABEL_LINE_BREAK);
  }

  getObjectAgentIds(position = {}, metadata = {}) {
    const ids = [
      ...(Array.isArray(metadata.ids) ? metadata.ids : []),
      ...positionIds(position)
    ].map((id) => sanitizeAcmiValue(id)).filter(Boolean);
    return [...new Set(ids)];
  }

  getObjectAgentId(position = {}, metadata = {}) {
    const candidates = [
      position.sourceId,
      position.targetId,
      position.key,
      position.hexId,
      ...(Array.isArray(metadata.ids) ? metadata.ids : [])
    ].map((id) => sanitizeAcmiValue(id)).filter(Boolean);
    const numericId = candidates.find((id) => /^\d{8,}$/.test(id));
    return numericId || candidates[0] || '';
  }

  getObjectCustomParams(position = {}, metadata = {}) {
    const ids = this.getObjectAgentIds(position, metadata);

    for (const id of ids) {
      const params = this.customParamsByAgent.get(id);
      if (params && params.length > 0) return params;
    }
    return [];
  }

  getObjectDomainPosition(position = {}, metadata = {}) {
    return this.getObjectCachedAuxiliaryData(this.domainPositionByAgent, position, metadata);
  }

  getObjectDomainInfo(position = {}, metadata = {}) {
    return this.getObjectCachedAuxiliaryData(this.domainInfoByAgent, position, metadata);
  }

  getObjectDomainRecords(position = {}, metadata = {}, options = {}) {
    const ids = this.getObjectAgentIds(position, metadata);

    const keys = new Set();
    for (const id of ids) {
      const mappedKeys = this.domainKeysByAgent.get(id);
      if (mappedKeys) {
        for (const key of mappedKeys) keys.add(key);
      }
      if (this.domainRecordsByKey.has(id)) keys.add(id);
    }

    const records = [...keys]
      .map((key) => this.domainRecordsByKey.get(key))
      .filter((record) => record && (record.position || record.info))
      .sort((a, b) => {
        const timeDelta = (b.updatedAt || 0) - (a.updatedAt || 0);
        return timeDelta || String(a.key).localeCompare(String(b.key));
      });

    if (options.applyAllowlist === false) return records;

    const domainAllowlist = this.getSelectedDomainAllowlist(position, metadata);
    if (!domainAllowlist) return records;
    if (domainAllowlist.size === 0) return [];
    return records.filter((record) => this.domainRecordMatchesAllowlist(record, domainAllowlist));
  }

  getSelectedDomainAllowlist(position = {}, metadata = {}) {
    const ids = this.getObjectAgentIds(position, metadata);
    for (const id of ids) {
      const cached = this.selectedDomainAllowlistByAgent.get(id);
      if (cached && cached.allowlist instanceof Set) return cached.allowlist;
    }
    return null;
  }

  domainRecordMatchesAllowlist(record, allowlist) {
    if (!record || !(allowlist instanceof Set)) return true;
    const candidates = [
      record.key,
      ...(record.ids ? [...record.ids] : []),
      record.position?.sensingMediaId,
      record.position?.sourceId,
      record.position?.targetId,
      record.info?.sensingMediaId,
      record.info?.fieldId,
      record.info?.sensorId
    ].map((value) => sanitizeAcmiValue(value)).filter(Boolean);
    return candidates.some((value) => allowlist.has(value));
  }

  getObjectCachedAuxiliaryData(map, position = {}, metadata = {}) {
    const ids = this.getObjectAgentIds(position, metadata);

    for (const id of ids) {
      const value = map.get(id);
      if (value) return value;
    }
    return null;
  }

  isSelectedPanelObject(position = {}, metadata = {}) {
    if (!this.selectedAgentId) return false;
    return this.getObjectAgentIds(position, metadata).includes(this.selectedAgentId);
  }

  invalidatePanelDataForAgent(agentId) {
    const id = sanitizeAcmiValue(agentId);
    if (!id) return;
    for (const position of this.lastPositions.values()) {
      const metadata = this.getPositionMetadata(position);
      if (this.getObjectAgentIds(position, metadata).includes(id)) {
        this.panelDataSamples.delete(position.key);
      }
    }
  }

  shouldEmitPanelData(positionKey, encodedPanelRows, isFullPanel) {
    const key = sanitizeAcmiValue(positionKey);
    if (!key || !encodedPanelRows) return false;

    const now = Date.now();
    const mode = isFullPanel ? 'full' : 'light';
    const refreshMs = isFullPanel ? this.panelFullRefreshMs : this.panelLightRefreshMs;
    const previous = this.panelDataSamples.get(key);
    const shouldEmit =
      !previous ||
      previous.mode !== mode ||
      now - previous.emittedAt >= refreshMs;

    if (shouldEmit) {
      this.panelDataSamples.set(key, {
        mode,
        encodedPanelRows,
        emittedAt: now
      });
    }

    return shouldEmit;
  }

  shouldEmitPanelLiveData(positionKey, encodedPanelRows, options = {}) {
    const key = sanitizeAcmiValue(positionKey);
    if (!key || !encodedPanelRows) return false;

    const now = Date.now();
    const previous = this.panelLiveDataSamples.get(key);
    const shouldEmit =
      options.forcePanelLiveData ||
      !previous ||
      previous.encodedPanelRows !== encodedPanelRows ||
      now - previous.emittedAt >= this.panelLiveRefreshMs;

    if (shouldEmit) {
      this.panelLiveDataSamples.set(key, {
        encodedPanelRows,
        emittedAt: now
      });
    }

    return shouldEmit;
  }

  shouldBuildPanelLiveData(positionKey, options = {}) {
    if (options.forcePanelLiveData || options.forcePanelData) return true;

    const key = sanitizeAcmiValue(positionKey);
    if (!key) return false;

    const previous = this.panelLiveDataSamples.get(key);
    return !previous || Date.now() - previous.emittedAt >= this.panelLiveRefreshMs;
  }

  shouldBuildPanelData(positionKey, isFullPanel, options = {}) {
    if (options.forcePanelData) return true;

    const key = sanitizeAcmiValue(positionKey);
    if (!key) return false;

    const now = Date.now();
    const mode = isFullPanel ? 'full' : 'light';
    const refreshMs = isFullPanel ? this.panelFullRefreshMs : this.panelLightRefreshMs;
    const previous = this.panelDataSamples.get(key);
    return !previous || previous.mode !== mode || now - previous.emittedAt >= refreshMs;
  }

  getObjectBasePanelRows(position = {}, metadata = {}, attitude = {}, displayAltitude = 0) {
    const rows = [];
    const agentId = sanitizeAcmiValue(this.getObjectAgentId(position, metadata));
    addPanelRow(rows, '__agentId', agentId);
    addPanelRow(rows, '__recordSig', this.recordSig);
    addPanelRow(rows, '__bridgeControlUrl', this.controlPublicUrl);
    addPanelRow(rows, '__bridgeControlToken', this.controlCapability);
    addPanelRow(rows, 'agentId', agentId);
    addPanelRow(rows, 'Instance', metadata.label || metadata.name || position.sourceId || position.key);

    addPanelSection(rows, 'Position / Attitude');
    addPanelRow(rows, 'Longitude', formatDegreesWithHemisphere(position.lon, 'E', 'W'));
    addPanelRow(rows, 'Latitude', formatDegreesWithHemisphere(position.lat, 'N', 'S'));
    addPanelRow(rows, 'Altitude', formatPanelNumber(displayAltitude, 2, ' m'));
    addPanelRow(rows, 'Yaw', formatPanelNumber(attitude.yaw, 2, ' deg'));
    addPanelRow(rows, 'Roll', formatPanelNumber(attitude.roll, 2, ' deg'));
    addPanelRow(rows, 'Pitch', formatPanelNumber(attitude.pitch, 2, ' deg'));
    addPanelRow(rows, 'Speed', formatPanelNumber(position.speed, 2, ' m/s'));
    return rows;
  }

  getObjectPanelRows(position = {}, metadata = {}, attitude = {}, displayAltitude = 0, customParams = [], options = {}) {
    const rows = this.getObjectBasePanelRows(position, metadata, attitude, displayAltitude);
    const includeDetails = options.includeDetails !== false;
    if (!includeDetails) return rows;

    if (options.includeDomains !== false) {
      const domainRecords = this.getObjectDomainRecords(position, metadata);
      for (let index = 0; index < domainRecords.length; index += 1) {
        const domainRecord = domainRecords[index];
        const domainRows = buildDomainPanelRows(domainRecord.position, domainRecord.info);
        if (domainRows.length === 0) continue;
        addPanelSection(rows, 'Sensing Domain');
        addPanelRow(rows, 'Sensor ID', domainRecord.info?.sensorId);
        if (domainRecords.length > 1) {
          addPanelRow(rows, 'Domain Index', `${index + 1}/${domainRecords.length}`);
        }
        rows.push(...domainRows);
      }
    }

    if (options.includeCustomParams !== false && customParams.length > 0) {
      addPanelSection(rows, 'Custom Params');
      for (const param of customParams) {
        addPanelRow(rows, param.name, param.value);
      }
    }

    if (options.includeIntelTargets !== false) {
      const intelTargetRows = this.getObjectIntelTargetRows(position, metadata);
      if (intelTargetRows.length > 0) {
        rows.push(...intelTargetRows);
      }
    }
    return rows;
  }

  getObjectType(position, metadata = {}) {
    return (
      metadata.type ||
      normalizeTacviewType(metadata.label) ||
      normalizeTacviewType(metadata.name) ||
      normalizeTacviewType(position.sourceId) ||
      normalizeTacviewType(position.key) ||
      this.type
    );
  }

  getObjectShape(position, metadata = {}, modelName = '', objectType = '') {
    return (
      metadata.shape ||
      tacviewShapeAlias(modelName, objectType) ||
      tacviewShapeAlias(metadata.label, objectType) ||
      tacviewShapeAlias(position.sourceId, objectType) ||
      tacviewShapeAlias(position.key, objectType)
    );
  }

  getTacviewAttitude(position, metadata = {}) {
    const rule = this.getAttitudeRule(position, metadata);
    return {
      roll: toTacviewDegrees(position.roll, rule.unit === 'radian') * rule.rollSign,
      pitch: toTacviewDegrees(position.pitch, rule.unit === 'radian') * rule.pitchSign,
      yaw: normalizeAngle360(toTacviewDegrees(position.yaw, rule.unit === 'radian') * rule.yawSign + rule.yawOffset),
      ruleName: rule.name,
      unit: rule.unit
    };
  }

  getAttitudeRule(position, metadata = {}) {
    const text = getObjectSearchText(position, metadata);
    const configuredRule = this.attitudeRules.find((rule) => rule.matcher && text.includes(rule.matcher));
    if (configuredRule) {
      return { ...configuredRule, name: configuredRule.matcher };
    }
    if (isPx4LikeObject(position, metadata)) {
      const unit = this.getPx4AttitudeUnit(position, metadata);
      return {
        name: `px4-auto-${unit}`,
        unit,
        rollSign: this.rollSign,
        pitchSign: this.pitchSign,
        yawSign: this.yawSign,
        yawOffset: this.yawOffset
      };
    }
    if (isJ16LikeObject(position, metadata)) {
      return {
        name: 'j16-su30',
        unit: 'degree',
        rollSign: -1,
        pitchSign: -1,
        yawSign: 1,
        yawOffset: 0
      };
    }
    return {
      name: 'default',
      unit: 'degree',
      rollSign: this.rollSign,
      pitchSign: this.pitchSign,
      yawSign: this.yawSign,
      yawOffset: this.yawOffset
    };
  }

  getPx4AttitudeUnit(position = {}, metadata = {}) {
    const key = sanitizeAcmiValue(position.key || position.sourceId || '');
    const cached = key ? this.attitudeUnits.get(key) : '';
    const angles = [position.roll, position.pitch, position.yaw]
      .map((value) => Math.abs(Number(value)))
      .filter((value) => Number.isFinite(value));
    const maxAngle = angles.length > 0 ? Math.max(...angles) : 0;
    const degreeThreshold = Math.PI * 2 + 0.01;

    if (maxAngle > degreeThreshold) {
      if (key) this.attitudeUnits.set(key, 'degree');
      this.logUnitDetectionOnce(
        `att:${key}:degree`,
        `[units] attitude key=${key} unit=degree rawRoll=${fmt(Number(position.roll) || 0, 4)} rawPitch=${fmt(Number(position.pitch) || 0, 4)} rawYaw=${fmt(Number(position.yaw) || 0, 4)} name=${sanitizeAcmiValue(metadata.name || metadata.label || '')}`
      );
      return 'degree';
    }

    if (cached) return cached;

    if (maxAngle > 0.001 && key) {
      this.attitudeUnits.set(key, 'radian');
      this.logUnitDetectionOnce(
        `att:${key}:radian`,
        `[units] attitude key=${key} unit=radian rawRoll=${fmt(Number(position.roll) || 0, 4)} rawPitch=${fmt(Number(position.pitch) || 0, 4)} rawYaw=${fmt(Number(position.yaw) || 0, 4)} name=${sanitizeAcmiValue(metadata.name || metadata.label || '')}`
      );
    }
    return 'radian';
  }

  maybeLogAttitude(position, metadata, attitude) {
    if (this.debugAttitudeMatchers.length === 0 || this.debugAttitudeSamples <= 0) return;
    const text = getObjectSearchText(position, metadata);
    const matched = this.debugAttitudeMatchers.find((matcher) => matcher === '*' || text.includes(matcher));
    if (!matched) return;

    const key = String(position.key || position.sourceId || matched || 'unknown');
    const count = this.debugAttitudeCounts.get(key) || 0;
    if (count >= this.debugAttitudeSamples) return;
    this.debugAttitudeCounts.set(key, count + 1);
    console.log(
      `[attitude] key=${key} match=${matched} rule=${attitude.ruleName} unit=${attitude.unit} ` +
      `rawRoll=${fmt(Number(position.roll) || 0, 4)} rawPitch=${fmt(Number(position.pitch) || 0, 4)} rawYaw=${fmt(Number(position.yaw) || 0, 4)} ` +
      `outRoll=${fmt(attitude.roll, 4)} outPitch=${fmt(attitude.pitch, 4)} outYaw=${fmt(attitude.yaw, 4)} ` +
      `name=${sanitizeAcmiValue(metadata.name || metadata.label || '')}`
    );
  }

  getObjectRadius(position, metadata = {}) {
    const type = this.getObjectType(position, metadata);
    if (type.includes('Weapon+Missile') || type.includes('Weapon+Rocket')) return 3;
    if (type.includes('Weapon+Bomb')) return 3;
    if (type.includes('Air+FixedWing') || type.includes('Air+Rotorcraft')) return 12;
    if (type.includes('Ground+Vehicle')) return 8;
    if (type.includes('Sea+Watercraft')) return 30;
    return 4;
  }

  getObjectDisplayAltitude(position, objectType = '') {
    const altitude = Number(position.alt);
    const terrainElevation = Number(position.terrainElevation);
    const isGroundObject = objectType.includes('Ground+Vehicle') || objectType.includes('Ground+Static');
    if (isGroundObject && Math.abs(Number.isFinite(altitude) ? altitude : 0) < 1 && Number.isFinite(terrainElevation)) {
      return terrainElevation + GROUND_DISPLAY_ALTITUDE_OFFSET_METERS;
    }
    return Number.isFinite(altitude) ? altitude : 0;
  }

  getObjectAgl(position, objectType = '') {
    const altitude = Number(position.alt);
    const terrainElevation = Number(position.terrainElevation);
    const isGroundObject = objectType.includes('Ground+Vehicle') || objectType.includes('Ground+Static');
    if (!isGroundObject) return null;

    const isNearSourceGround = Math.abs(Number.isFinite(altitude) ? altitude : 0) < 1;
    const isNearTerrain = Number.isFinite(terrainElevation) && Math.abs(altitude - terrainElevation) < 1;
    if (isNearSourceGround || isNearTerrain) {
      return GROUND_DISPLAY_ALTITUDE_OFFSET_METERS;
    }
    return null;
  }

  trackMetadataCoverage(position, metadata = {}) {
    if (this.metadataAliases <= 0) return;

    const key = String(position.key || position.sourceId || position.hexId || '').trim();
    if (!key) return;

    if (metadata.matched) {
      this.metadataMatchedKeys.add(key);
      this.metadataUnmatchedKeys.delete(key);
      this.metadataUnmatchedSamples.delete(key);
      return;
    }

    if (this.metadataMatchedKeys.has(key)) return;
    this.metadataUnmatchedKeys.add(key);
    if (this.metadataUnmatchedSamples.size < 12) {
      this.metadataUnmatchedSamples.set(key, {
        key,
        sourceId: position.sourceId || '',
        hexId: position.hexId || ''
      });
    }
  }

  getObjectColor(key, metadata = {}) {
    if (metadata.color) {
      return metadata.color;
    }
    if (!this.objectColors.has(key)) {
      const color = this.colorPalette[this.objectColors.size % this.colorPalette.length];
      this.objectColors.set(key, color);
    }
    return this.objectColors.get(key);
  }

  getPositionMetadata(position) {
    const metadata = this.metadataIndex.lookup(position);
    if (!position.inheritedSideFromKey) return metadata;

    const carrierMetadata = this.metadataIndex.lookup({
      key: position.inheritedSideFromKey,
      sourceId: position.inheritedSideFromKey,
      hexId: '',
      targetId: ''
    });
    if (!carrierMetadata.side && !carrierMetadata.color && !carrierMetadata.coalition) {
      return metadata;
    }
    return {
      ...metadata,
      side: carrierMetadata.side || metadata.side,
      color: carrierMetadata.color || metadata.color,
      coalition: carrierMetadata.coalition || metadata.coalition
    };
  }

  writeAcmiHeader(stream) {
    const lines = [
      'FileType=text/acmi/tacview\n',
      'FileVersion=2.2\n',
      `0,RecordingTime=${new Date(this.startedAt).toISOString()}\n`,
      `0,ReferenceTime=${new Date(this.startedAt).toISOString()}\n`,
      `0,Title=${sanitizeAcmiValue(this.title)}\n`,
      '0,DataRecorder=LaViC Tacview Bridge\n',
      '0,DataSource=LaViC\n'
    ];
    stream.write(lines.join(''));
  }

  writeSnapshot(stream) {
    if (this.clientSnapshotHistoryMs > 0 && this.historyPackets.length > 0) {
      for (const history of this.historyPackets) {
        stream.write(history.packet);
      }
    }

    if (this.lastPositions.size > 0) {
      const elapsed = (Date.now() - this.startedAt) / 1000;
      const lines = [`#${fmt(elapsed, 2)}\n`];
      const displayPositions = [];
      for (const position of this.lastPositions.values()) {
        if (this.isAttachedPosition(position)) continue;
        const displayPosition = this.getDisplayPosition(position);
        displayPositions.push(displayPosition);
        lines.push(this.positionToAcmiLine(displayPosition, {
          forceProperties: true,
          forceLabel: true,
          forcePanelLiveData: true,
          forcePanelData: true,
          forceCustomParams: true,
          panelIncludeDetails: false
        }));
      }
      lines.push(...this.buildSensingDomainVisualLines(displayPositions, {
        removeStale: false,
        force: true,
        forceInitialVisibility: true
      }));
      stream.write(lines.join(''));
    }
  }

  broadcast(packet, options = {}) {
    const packetBytes = Buffer.byteLength(packet);
    this.stats.lastPacketBytes = packetBytes;
    this.stats.packetsOut += 1;
    if (this.fileStream) {
      this.fileStream.write(packet);
    }
    for (const client of this.clients) {
      if (!client.destroyed) {
        const bufferedBytes = Number(client.writableLength || client.bufferSize || 0);
        if (bufferedBytes > this.stats.clientMaxBufferedBytes) {
          this.stats.clientMaxBufferedBytes = bufferedBytes;
        }
        if (!options.mustWrite && this.tacviewClientMaxBufferBytes > 0 && bufferedBytes > this.tacviewClientMaxBufferBytes) {
          this.stats.clientPacketsDropped += 1;
          continue;
        }
        if (!client.write(packet)) {
          this.stats.clientBackpressureEvents += 1;
        }
      }
    }
  }

  status() {
    return {
      recordSig: this.recordSig,
      title: this.title,
      wsConnected: this.stats.websocketConnected,
      tacviewAddress: `${this.listenHost}:${this.listenPort}`,
      acmiFileEnabled: Boolean(this.config.acmiFileEnabled),
      outputFile: this.outputFile,
      outputFileActive: Boolean(this.outputTempFile),
      entities: this.lastPositions.size,
      snapshotObjects: this.snapshotObjects,
      snapshotPositions: this.snapshotPositions,
      metadataAliases: this.metadataAliases,
      metadataSource: this.metadataSource,
      campSig: this.config.campSig || '',
      metadataMatchedEntities: this.metadataMatchedKeys.size,
      metadataUnmatchedEntities: this.metadataUnmatchedKeys.size,
      metadataUnmatchedSamples: [...this.metadataUnmatchedSamples.values()],
      frameRateHz: Math.round(1000 / this.frameIntervalMs),
      smoothMotion: this.smoothMotion,
      smoothingFactor: this.smoothingFactor,
      smoothingDurationFactor: this.smoothingDurationFactor,
      smoothingExtrapolateMs: this.smoothingExtrapolateMs,
      selectedAgentId: this.selectedAgentId,
      selectedTargetRefreshMs: this.selectedTargetRefreshMs,
      intelTargetsEnabled: this.intelTargetsEnabled,
      intelTargetFetchSpacingMs: this.intelTargetFetchSpacingMs,
      intelTargetInitialDelayMs: this.intelTargetInitialDelayMs,
      intelTargetPanelLimit: this.intelTargetPanelLimit,
      intelTargetRequestTimeoutMs: this.intelTargetRequestTimeoutMs,
      intelTargetCandidates: this.stats.intelTargetCandidates,
      panelFullRefreshMs: this.panelFullRefreshMs,
      panelLightRefreshMs: this.panelLightRefreshMs,
      panelLiveRefreshMs: this.panelLiveRefreshMs,
      labelRefreshMs: this.labelRefreshMs,
      objectPropertyRefreshMs: this.objectPropertyRefreshMs,
      clientSnapshotHistoryMs: this.clientSnapshotHistoryMs,
      tacviewClientMaxBufferBytes: this.tacviewClientMaxBufferBytes,
      selectedTargetCount: this.selectedAgentId ? (this.selectedTargetsByAgent.get(this.selectedAgentId)?.targets?.length || 0) : 0,
      selectedDomainCount: this.selectedAgentId ? (this.selectedDomainAllowlistByAgent.get(this.selectedAgentId)?.allowlist?.size || 0) : 0,
      controlPublicUrl: this.controlPublicUrl,
      attitudeSigns: {
        roll: this.rollSign,
        pitch: this.pitchSign,
        yaw: this.yawSign
      },
      yawOffset: this.yawOffset,
      attitudeRules: this.attitudeRules.length,
      debugAttitude: this.debugAttitudeMatchers,
      ...this.stats
    };
  }
}

function redactToken(url) {
  try {
    const parsed = new URL(url);
    if (parsed.searchParams.has('token')) {
      parsed.searchParams.set('token', '<redacted>');
    }
    return parsed.toString();
  } catch {
    return '<invalid-url>';
  }
}

function buildDoeInstDataUrl(baseUrl, recordSig) {
  const url = new URL(baseUrl);
  const prefix = url.pathname.replace(/\/$/, '');
  url.pathname = prefix.endsWith('/api/v1')
    ? `${prefix}/lavic_doe/getDoeInstData`
    : '/api/v1/lavic_doe/getDoeInstData';
  url.search = '';
  url.searchParams.set('recordSig', recordSig);
  return url.toString();
}

function buildApiUrl(baseUrl, service, endpoint, params = {}) {
  const url = new URL(baseUrl);
  const prefix = url.pathname.replace(/\/$/, '');
  const apiPrefix = prefix.endsWith('/api/v1') ? prefix : '/api/v1';
  url.pathname = `${apiPrefix}/${service}/${endpoint}`;
  url.search = '';
  for (const [key, value] of Object.entries(params)) {
    if (value !== undefined && value !== null && String(value).trim()) {
      url.searchParams.set(key, value);
    }
  }
  return url.toString();
}

function postJson(url, token, body, timeoutMs = 5000) {
  const transport = url.startsWith('https:') ? https : http;
  const payload = Buffer.from(JSON.stringify(body ?? {}), 'utf8');
  return new Promise((resolve, reject) => {
    const requestUrl = new URL(url);
    const headers = {
      'Content-Type': 'application/json',
      'Content-Length': payload.length
    };
    if (token) headers.Authorization = `admin-Token=${token}`;

    const req = transport.request({
      protocol: requestUrl.protocol,
      hostname: requestUrl.hostname,
      port: requestUrl.port,
      path: `${requestUrl.pathname}${requestUrl.search}`,
      method: 'POST',
      headers
    }, (res) => {
      const chunks = [];
      res.on('data', (chunk) => chunks.push(chunk));
      res.on('end', () => {
        const text = Buffer.concat(chunks).toString('utf8');
        if ((res.statusCode ?? 0) < 200 || (res.statusCode ?? 0) >= 300) {
          reject(new Error(`HTTP ${res.statusCode}: ${text.slice(0, 160)}`));
          return;
        }
        try {
          resolve(text ? JSON.parse(text) : {});
        } catch (error) {
          reject(new Error(`invalid JSON response: ${error.message}`));
        }
      });
    });
    req.on('error', reject);
    req.setTimeout(timeoutMs, () => {
      req.destroy(new Error('request timed out'));
    });
    req.end(payload);
  });
}

function parseMaybeJson(value) {
  if (typeof value !== 'string') return value;
  const text = value.trim();
  if (!text) return value;
  if (!text.startsWith('{') && !text.startsWith('[')) return value;
  try {
    return JSON.parse(text);
  } catch {
    return value;
  }
}

function unwrapResponsePayload(value, maxDepth = 8) {
  let current = value;
  for (let i = 0; i < maxDepth; i += 1) {
    const parsed = parseMaybeJson(current);
    const unwrapped = unwrapResponseData(parsed);
    if (unwrapped === current || (unwrapped === parsed && parsed === current)) {
      return parsed;
    }
    current = unwrapped;
  }
  return parseMaybeJson(current);
}

function arrayFromMaybeJson(value) {
  const parsed = unwrapResponsePayload(value);
  return Array.isArray(parsed) ? parsed : [];
}

async function loadSimulationMetadata(baseUrl, simulationSig, token) {
  const [patterns, camps] = await Promise.all([
    readMetadataSource(buildApiUrl(baseUrl, 'lavic-core', 'getRunPatternBySId', { key: simulationSig }), token),
    readMetadataSource(buildApiUrl(baseUrl, 'lavic-core', 'getAllCamp'), token).catch(() => null)
  ]);
  return {
    runningPatterns: unwrapResponseData(patterns),
    camps: unwrapResponseData(camps)
  };
}

async function loadInstanceTreeMetadata(baseUrl, simulationSig, campSig, token) {
  return unwrapResponseData(await readMetadataSource(
    buildApiUrl(baseUrl, 'lavic-core', 'getInstanceBySId', { key: simulationSig, campSig }),
    token
  ));
}

function unwrapResponseData(value) {
  if (!value || typeof value !== 'object') return value;
  return value.data ?? value.result ?? value.records ?? value;
}

async function readMetadataSource(source, token) {
  const text = String(source ?? '').trim();
  if (!text) return null;
  if (text.startsWith('{') || text.startsWith('[')) {
    return JSON.parse(text);
  }
  if (/^https?:\/\//i.test(text)) {
    return JSON.parse(await readHttpText(text, token));
  }
  const filePath = path.resolve(process.cwd(), text);
  return JSON.parse(fs.readFileSync(filePath, 'utf8'));
}

function readHttpText(url, token) {
  const transport = url.startsWith('https:') ? https : http;
  return new Promise((resolve, reject) => {
    const headers = token ? { Authorization: `admin-Token=${token}` } : {};
    const req = transport.get(url, { headers }, (res) => {
      const chunks = [];
      res.on('data', (chunk) => chunks.push(chunk));
      res.on('end', () => {
        const body = Buffer.concat(chunks).toString('utf8');
        if ((res.statusCode ?? 0) < 200 || (res.statusCode ?? 0) >= 300) {
          reject(new Error(`HTTP ${res.statusCode}: ${body.slice(0, 160)}`));
          return;
        }
        resolve(body);
      });
    });
    req.on('error', reject);
    req.setTimeout(5000, () => {
      req.destroy(new Error('metadata request timed out'));
    });
  });
}

class SessionManager {
  constructor(config, parser) {
    this.config = config;
    this.parser = parser;
    this.sessions = new Map();
  }

  async startSession(request) {
    const recordSig = request.recordSig || extractRecordSig(request.wsUrl);
    if (!recordSig) {
      throw new Error('recordSig or wsUrl is required');
    }

    const ownerToken = String(request.token || '');
    const existingSession = this.sessions.get(recordSig);
    if (existingSession && !secureTokenEqual(existingSession.config.token, ownerToken)) {
      throw createHttpError(403, 'session belongs to another authenticated user');
    }

    if (existingSession) {
      await this.stopSession(recordSig);
    }

    const sessionConfig = {
      ...this.config,
      ...request,
      recordSig,
      lavicBaseUrl: request.lavicBaseUrl || request.lavic || this.config.lavic,
      wsUrl: request.wsUrl || request.ws,
      listen: request.listen || request.tacviewListen || this.config.listen,
      outputDir: request.outputDir || this.config.outputDir,
      trailHistorySeconds: request.trailHistorySeconds ?? this.config.trailHistorySeconds,
      tacticalTrails: request.tacticalTrails ?? this.config.tacticalTrails,
      tacticalTrailIntervalSeconds: request.tacticalTrailIntervalSeconds ?? this.config.tacticalTrailIntervalSeconds,
      tacticalTrailWidthMeters: request.tacticalTrailWidthMeters ?? this.config.tacticalTrailWidthMeters,
      tacticalTrailHeightMeters: request.tacticalTrailHeightMeters ?? this.config.tacticalTrailHeightMeters,
      tacticalTrailMaxSegments: request.tacticalTrailMaxSegments ?? this.config.tacticalTrailMaxSegments,
      metadata: request.metadata ?? this.config.metadata,
      metadataFetchEnabled: request.metadataFetchEnabled ?? this.config.metadataFetchEnabled,
      simulationSig: request.simulationSig ?? this.config.simulationSig,
      sideMap: request.sideMap ?? this.config.sideMap,
      nameMap: request.nameMap ?? this.config.nameMap,
      typeMap: request.typeMap ?? this.config.typeMap,
      showSideInName: request.showSideInName ?? this.config.showSideInName,
      campSig: request.campSig ?? this.config.campSig,
      smoothMotion: request.smoothMotion ?? this.config.smoothMotion,
      smoothingFactor: request.smoothingFactor ?? this.config.smoothingFactor,
      smoothingDurationFactor: request.smoothingDurationFactor ?? this.config.smoothingDurationFactor,
      smoothingExtrapolateMs: request.smoothingExtrapolateMs ?? this.config.smoothingExtrapolateMs,
      attachedWeaponSpacingMeters: request.attachedWeaponSpacingMeters ?? this.config.attachedWeaponSpacingMeters,
      rollSign: request.rollSign ?? this.config.rollSign,
      pitchSign: request.pitchSign ?? this.config.pitchSign,
      yawSign: request.yawSign ?? this.config.yawSign,
      yawOffset: request.yawOffset ?? this.config.yawOffset,
      attitudeRules: request.attitudeRules ?? this.config.attitudeRules,
      debugAttitude: request.debugAttitude ?? this.config.debugAttitude,
      debugAttitudeSamples: request.debugAttitudeSamples ?? this.config.debugAttitudeSamples,
      controlPublicUrl: normalizeControlPublicUrl(
        request.bridgeControlUrl || request.controlPublicUrl || this.config.controlPublicUrl,
        this.config.control
      ),
      selectedTargetRefreshMs: request.selectedTargetRefreshMs ?? this.config.selectedTargetRefreshMs,
      intelTargetsEnabled: request.intelTargetsEnabled ?? this.config.intelTargetsEnabled,
      intelTargetFetchSpacingMs: request.intelTargetFetchSpacingMs ?? this.config.intelTargetFetchSpacingMs,
      intelTargetInitialDelayMs: request.intelTargetInitialDelayMs ?? this.config.intelTargetInitialDelayMs,
      intelTargetPanelLimit: request.intelTargetPanelLimit ?? this.config.intelTargetPanelLimit,
      intelTargetRequestTimeoutMs: request.intelTargetRequestTimeoutMs ?? this.config.intelTargetRequestTimeoutMs,
      panelFullRefreshMs: request.panelFullRefreshMs ?? this.config.panelFullRefreshMs,
      panelLightRefreshMs: request.panelLightRefreshMs ?? this.config.panelLightRefreshMs,
      panelLiveRefreshMs: request.panelLiveRefreshMs ?? this.config.panelLiveRefreshMs,
      labelRefreshMs: request.labelRefreshMs ?? this.config.labelRefreshMs,
      objectPropertyRefreshMs: request.objectPropertyRefreshMs ?? this.config.objectPropertyRefreshMs,
      clientSnapshotHistorySeconds: request.clientSnapshotHistorySeconds ?? this.config.clientSnapshotHistorySeconds,
      scenarioSnapshot: request.scenarioSnapshot ?? request.snapshot ?? this.config.scenarioSnapshot,
      acmiFileEnabled: request.acmiFileEnabled ?? this.config.acmiFileEnabled
    };
    await this.stopSessionsUsingListenPort(recordSig, sessionConfig.listen, ownerToken);
    const session = new TacviewSession(sessionConfig, this.parser);
    await session.start();
    this.sessions.set(recordSig, session);
    return session.status();
  }

  setSelectedAgent(recordSig, agentId) {
    const session = this.sessions.get(recordSig);
    if (!session) return null;
    return session.setSelectedAgent(agentId);
  }

  async getIntelTargetsPanel(recordSig, agentId, options = {}) {
    const session = this.sessions.get(recordSig);
    if (!session) return null;
    return session.getIntelTargetsPanel(agentId, options);
  }

  getSession(recordSig) {
    return this.sessions.get(recordSig) || null;
  }

  isSessionAuthorized(recordSig, token) {
    const session = this.getSession(recordSig);
    return Boolean(session && secureTokenEqual(session.config.token, token));
  }

  isControlCapabilityAuthorized(recordSig, capability) {
    const session = this.getSession(recordSig);
    return Boolean(session && secureTokenEqual(session.controlCapability, capability));
  }

  async stopSessionsUsingListenPort(recordSig, listen, ownerToken) {
    const { port } = splitHostPort(listen || this.config.listen, '127.0.0.1', 42674);
    const conflictingSessions = [...this.sessions.entries()].filter(([key, session]) => {
      if (key === recordSig) return false;
      const sessionPort = Number(session.listenPort || splitHostPort(session.config.listen, '127.0.0.1', 42674).port);
      return sessionPort === port;
    });
    if (conflictingSessions.some(([, session]) => !secureTokenEqual(session.config.token, ownerToken))) {
      throw createHttpError(409, `Tacview listen port ${port} is already used by another authenticated session`);
    }
    for (const [key] of conflictingSessions) {
      await this.stopSession(key);
    }
  }

  async stopSession(recordSig) {
    const session = this.sessions.get(recordSig);
    if (!session) return false;
    session.stopping = true;
    await session.stop();
    this.sessions.delete(recordSig);
    return true;
  }

  async stopAll() {
    for (const recordSig of [...this.sessions.keys()]) {
      await this.stopSession(recordSig);
    }
  }

  activeOutputFiles() {
    return [...this.sessions.values()]
      .map((session) => session.outputTempFile)
      .filter(Boolean);
  }

  updateScenarioSnapshot(recordSig, snapshot) {
    const session = this.sessions.get(recordSig);
    if (!session) return null;
    const result = session.applyScenarioSnapshot(snapshot);
    return {
      ...session.status(),
      snapshotApplied: result
    };
  }

  list() {
    return [...this.sessions.values()].map((session) => session.status());
  }

  listAuthorized(token) {
    return [...this.sessions.values()]
      .filter((session) => secureTokenEqual(session.config.token, token))
      .map((session) => session.status());
  }
}

function extractRecordSig(wsUrl) {
  if (!wsUrl) return null;
  const match = String(wsUrl).match(/\/connect\/([^/?#]+)/);
  return match ? decodeURIComponent(match[1]) : null;
}

function startControlServer(manager, listen) {
  const { host, port } = splitHostPort(listen, '127.0.0.1', 42673);
  const allowedOrigins = parseAllowedOrigins(process.env.TACVIEW_CONTROL_ALLOWED_ORIGINS || '');
  const server = http.createServer(async (req, res) => {
    setCorsHeaders(req, res, allowedOrigins);
    if (req.method === 'OPTIONS') {
      res.writeHead(204);
      res.end();
      return;
    }

    try {
      if (req.method === 'GET' && req.url === '/health') {
        sendJson(res, 200, { ok: true, sessions: manager.list().length });
        return;
      }
      if (req.method === 'GET' && req.url === '/api/sessions') {
        const token = requireAuthorization(req);
        sendJson(res, 200, { sessions: manager.listAuthorized(token) });
        return;
      }
      if (req.method === 'GET') {
        const requestUrl = new URL(req.url, 'http://127.0.0.1');
        if (requestUrl.pathname === '/api/sessions/intel-targets') {
          const recordSig = requestUrl.searchParams.get('recordSig') || extractRecordSig(requestUrl.searchParams.get('wsUrl'));
          const agentId = requestUrl.searchParams.get('agentId') || requestUrl.searchParams.get('selectedAgentId') || '';
          if (!recordSig) {
            sendText(res, 400, 'error=recordSig%20is%20required');
            return;
          }
          const capability = String(req.headers['x-tacview-control-token'] || '');
          if (!manager.isControlCapabilityAuthorized(recordSig, capability)) {
            sendText(res, 403, 'error=forbidden');
            return;
          }
          const result = await manager.getIntelTargetsPanel(recordSig, agentId, {
            page: requestUrl.searchParams.get('page'),
            pageSize: requestUrl.searchParams.get('pageSize'),
            force: requestUrl.searchParams.get('force')
          });
          if (!result) {
            sendText(res, 404, 'error=session%20not%20found');
            return;
          }
          if (requestUrl.searchParams.get('format') === 'json') {
            sendJson(res, 200, result);
          } else {
            sendText(res, 200, result.encoded || '');
          }
          return;
        }
      }
      if (req.method === 'POST' && req.url === '/api/sessions/start') {
        const body = await readJsonBody(req);
        const token = requireAuthorization(req);
        if (body.token && !secureTokenEqual(body.token, token)) {
          throw createHttpError(403, 'authorization token does not match request token');
        }
        body.token = token;
        if (!body.controlPublicUrl && !body.bridgeControlUrl) {
          body.controlPublicUrl = getRequestBaseUrl(req);
        }
        const status = await manager.startSession(body);
        sendJson(res, 200, status);
        return;
      }
      if (req.method === 'POST' && req.url === '/api/sessions/snapshot') {
        const body = await readJsonBody(req);
        const recordSig = body.recordSig || extractRecordSig(body.wsUrl);
        if (!recordSig) {
          sendJson(res, 400, { error: 'recordSig is required' });
          return;
        }
        requireSessionAuthorization(req, manager, recordSig);
        const status = manager.updateScenarioSnapshot(recordSig, body.scenarioSnapshot || body.snapshot || body);
        sendJson(res, status ? 200 : 404, status || { error: 'session not found' });
        return;
      }
      if (req.method === 'POST' && req.url === '/api/sessions/selected-agent') {
        const body = await readJsonBody(req);
        const recordSig = body.recordSig || extractRecordSig(body.wsUrl);
        if (!recordSig) {
          sendJson(res, 400, { error: 'recordSig is required' });
          return;
        }
        requireSessionAuthorization(req, manager, recordSig);
        const status = manager.setSelectedAgent(recordSig, body.agentId || body.selectedAgentId || '');
        sendJson(res, status ? 200 : 404, status || { error: 'session not found' });
        return;
      }
      if (req.method === 'POST' && req.url === '/api/sessions/stop') {
        const body = await readJsonBody(req);
        if (!body.recordSig) {
          sendJson(res, 400, { error: 'recordSig is required' });
          return;
        }
        requireSessionAuthorization(req, manager, body.recordSig);
        const stopped = await manager.stopSession(body.recordSig);
        sendJson(res, stopped ? 200 : 404, { stopped });
        return;
      }
      sendJson(res, 404, { error: 'not found' });
    } catch (error) {
      sendJson(res, error.statusCode || 500, { error: error.message });
    }
  });

  server.listen(port, host, () => {
    console.log(`[control] listening on http://${host}:${port}`);
  });
  return server;
}

function setCorsHeaders(req, res, allowedOrigins) {
  const origin = String(req.headers.origin || '');
  if (isOriginAllowed(origin, allowedOrigins)) {
    res.setHeader('Access-Control-Allow-Origin', origin.replace(/\/$/, ''));
    res.setHeader('Vary', 'Origin');
  }
  res.setHeader('Access-Control-Allow-Methods', 'GET,POST,OPTIONS');
  res.setHeader('Access-Control-Allow-Headers', 'Content-Type,Authorization,X-Tacview-Control-Token');
}

function createHttpError(statusCode, message) {
  const error = new Error(message);
  error.statusCode = statusCode;
  return error;
}

function requireAuthorization(req) {
  const token = extractAuthorizationToken(req.headers);
  if (!token) throw createHttpError(401, 'authentication required');
  return token;
}

function requireSessionAuthorization(req, manager, recordSig) {
  const token = requireAuthorization(req);
  if (!manager.isSessionAuthorized(recordSig, token)) {
    throw createHttpError(403, 'session access denied');
  }
  return token;
}

function sendJson(res, status, data) {
  res.writeHead(status, { 'Content-Type': 'application/json; charset=utf-8' });
  res.end(`${JSON.stringify(data, null, 2)}\n`);
}

function sendText(res, status, text) {
  res.writeHead(status, {
    'Content-Type': 'text/plain; charset=utf-8',
    'Cache-Control': 'no-store'
  });
  res.end(`${text || ''}\n`);
}

function getRequestBaseUrl(req) {
  const proto = String(req.headers['x-forwarded-proto'] || '').split(',')[0].trim() || 'http';
  const host = String(req.headers['x-forwarded-host'] || req.headers.host || '').split(',')[0].trim();
  if (!host) return '';
  const prefix = String(req.headers['x-forwarded-prefix'] || '').split(',')[0].trim().replace(/\/$/, '');
  return `${proto}://${host}${prefix}`;
}

async function readJsonBody(req) {
  const chunks = [];
  for await (const chunk of req) {
    chunks.push(chunk);
  }
  if (chunks.length === 0) return {};
  return JSON.parse(Buffer.concat(chunks).toString('utf8'));
}

async function main() {
  const args = parseArgs(process.argv.slice(2));
  if (args.help) {
    printHelp();
    return;
  }

  const parser = new PositionParser(args.proto);
  await parser.init();
  const manager = new SessionManager(args, parser);
  fs.mkdirSync(args.outputDir, { recursive: true });

  let cleanupRunning = false;
  const runAcmiCleanup = async () => {
    if (cleanupRunning) return;
    cleanupRunning = true;
    try {
      const result = await cleanupAcmiRecordings({
        outputDir: args.outputDir,
        retentionDays: Number(args.acmiRetentionDays),
        maxTotalBytes: Number(args.acmiMaxTotalGb) * 1024 * 1024 * 1024,
        activeFiles: manager.activeOutputFiles(),
        dryRun: args.acmiCleanupDryRun
      });
      if (result.deletedFiles.length > 0) {
        console.log(`[retention] ${result.dryRun ? 'would remove' : 'removed'} ${result.deletedFiles.length} ACMI files (${result.deletedBytes} bytes)`);
      }
    } catch (error) {
      console.error(`[retention] cleanup failed: ${error.message}`);
    } finally {
      cleanupRunning = false;
    }
  };
  await runAcmiCleanup();
  const cleanupIntervalMs = Math.max(1, Number(args.acmiCleanupIntervalMinutes) || 60) * 60 * 1000;
  const cleanupTimer = setInterval(runAcmiCleanup, cleanupIntervalMs);
  cleanupTimer.unref();

  let controlServer = null;
  if (args.controlEnabled) {
    controlServer = startControlServer(manager, args.control);
  }

  if (args.ws || args.recordSig) {
    await manager.startSession({
      recordSig: args.recordSig,
      wsUrl: args.ws,
      lavicBaseUrl: args.lavic,
      token: args.token,
      listen: args.listen,
      title: args.title,
      trailHistorySeconds: args.trailHistorySeconds,
      tacticalTrails: args.tacticalTrails,
      tacticalTrailIntervalSeconds: args.tacticalTrailIntervalSeconds,
      tacticalTrailWidthMeters: args.tacticalTrailWidthMeters,
      tacticalTrailHeightMeters: args.tacticalTrailHeightMeters,
      tacticalTrailMaxSegments: args.tacticalTrailMaxSegments,
      metadata: args.metadata,
      metadataFetchEnabled: args.metadataFetchEnabled,
      simulationSig: args.simulationSig,
      sideMap: args.sideMap,
      nameMap: args.nameMap,
      typeMap: args.typeMap,
      showSideInName: args.showSideInName,
      campSig: args.campSig,
      smoothMotion: args.smoothMotion,
      smoothingFactor: args.smoothingFactor,
      attachedWeaponSpacingMeters: args.attachedWeaponSpacingMeters,
      rollSign: args.rollSign,
      pitchSign: args.pitchSign,
      yawSign: args.yawSign,
      yawOffset: args.yawOffset,
      attitudeRules: args.attitudeRules,
      debugAttitude: args.debugAttitude,
      debugAttitudeSamples: args.debugAttitudeSamples
    });
  } else {
    console.log('[bridge] no session started yet; use the control API or restart with --recordSig/--ws');
  }

  let shuttingDown = false;
  const shutdown = async (signal) => {
    if (shuttingDown) return;
    shuttingDown = true;
    console.log(`[bridge] received ${signal}; closing active recordings`);
    clearInterval(cleanupTimer);
    if (controlServer) {
      await new Promise((resolve) => controlServer.close(resolve));
    }
    await manager.stopAll();
  };
  process.once('SIGTERM', () => shutdown('SIGTERM').catch((error) => {
    console.error(error);
    process.exitCode = 1;
  }));
  process.once('SIGINT', () => shutdown('SIGINT').catch((error) => {
    console.error(error);
    process.exitCode = 1;
  }));
}

main().catch((error) => {
  console.error(error);
  process.exitCode = 1;
});
