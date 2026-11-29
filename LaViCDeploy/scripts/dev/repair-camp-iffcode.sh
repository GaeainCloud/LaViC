#!/usr/bin/env bash
# Repair one known configuration error without rewriting instances or model defaults.
set -euo pipefail
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
source "${SCRIPT_DIR}/common.sh"
if [[ $# != 4 ]]; then
  echo "Usage: $0 <campSig> <expected-old-iffCode> <correct-iffCode> <current-hub-url>" >&2
  exit 1
fi
require_env MONGO_APP_USERNAME
require_env MONGO_APP_PASSWORD
export MONGO_REPAIR_CAMP_SIG="$1" MONGO_REPAIR_OLD_IFF="$2" MONGO_REPAIR_NEW_IFF="$3"
export MONGO_REPAIR_ENGINE_INSTANCES
MONGO_REPAIR_ENGINE_INSTANCES="$(node --input-type=module - "$4" <<'NODE'
const base = new URL(process.argv[2]);
if (!['http:', 'https:'].includes(base.protocol)) throw Error('Invalid Hub URL');
const response = await fetch(base.toString().replace(/\/+$/, '') + '/AgentRuntimeState', {signal: AbortSignal.timeout(5000)});
if (!response.ok) throw Error('Engine snapshot unavailable');
const data = await response.json();
if (!Array.isArray(data.agents) || !data.agents.length) throw Error('No live instances');
console.log(JSON.stringify(data.agents.map(a => ({id: a.agentId, iffcode: a.iffcode}))));
NODE
)"
export MONGO_DATABASE="${MONGO_DATABASE:-lavic}" MONGO_AUTH_DATABASE="${MONGO_AUTH_DATABASE:-${MONGO_DATABASE}}"
docker exec -i -e MONGO_APP_USERNAME -e MONGO_APP_PASSWORD -e MONGO_DATABASE -e MONGO_AUTH_DATABASE \
  -e MONGO_REPAIR_CAMP_SIG -e MONGO_REPAIR_OLD_IFF -e MONGO_REPAIR_NEW_IFF -e MONGO_REPAIR_ENGINE_INSTANCES \
  "${MONGO_CONTAINER:-lavic-dev-mongo}" mongosh --quiet --nodb --file /dev/stdin <<'JS'
const env = process.env;
const db = connect(`mongodb://${encodeURIComponent(env.MONGO_APP_USERNAME)}:${encodeURIComponent(env.MONGO_APP_PASSWORD)}@127.0.0.1:27017/${encodeURIComponent(env.MONGO_DATABASE)}?authSource=${encodeURIComponent(env.MONGO_AUTH_DATABASE)}`);
const id = env.MONGO_REPAIR_CAMP_SIG, oldCode = env.MONGO_REPAIR_OLD_IFF, nextCode = env.MONGO_REPAIR_NEW_IFF;
if (!id || !oldCode || !nextCode || oldCode === nextCode) throw Error('Invalid repair arguments');
const camp = db.Camp.findOne({_id: id});
if (!camp) throw Error('Camp not found');
if (camp.iffCode === nextCode) { print('Already corrected: ' + id); quit(0); }
if (camp.iffCode !== oldCode) throw Error('Camp changed since inspection; refusing stale repair');
if (db.Camp.countDocuments({_id: {$ne: id}, iffCode: nextCode})) throw Error('Corrected code already belongs to another camp');
const live = new Map(JSON.parse(env.MONGO_REPAIR_ENGINE_INSTANCES).map(a => [a.id, a.iffcode]));
const members = db.AgentInstance.find({_id: {$in: [...live.keys()]}, agentCamp: id}, {_id: 1}).toArray();
const codes = [...new Set(members.map(a => live.get(a._id)))];
if (codes.length !== 1 || codes[0] !== nextCode) throw Error('Current engine instance codes do not unambiguously confirm this repair: ' + JSON.stringify(codes));
const backupId = `camp-iffcode:${id}:${oldCode}:${nextCode}`;
db.LavicConfigBackups.updateOne({_id: backupId}, {$setOnInsert: {createdAt: new Date(), camp, verifiedLiveInstances: members.length}}, {upsert: true});
const result = db.Camp.updateOne({_id: id, iffCode: oldCode}, {$set: {iffCode: nextCode}});
if (result.modifiedCount !== 1) throw Error('Concurrent change; repair not applied');
print(JSON.stringify({campSig: id, before: oldCode, after: nextCode, backupId, modifiedCount: result.modifiedCount}));
JS
