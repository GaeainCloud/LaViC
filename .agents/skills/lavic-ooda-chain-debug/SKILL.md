---
name: lavic-ooda-chain-debug
description: Debug LaViC OODA echo add/update/remove chains, coverage-frame/H3 sensing gaps, and targetinfo remove closure. Use when investigating echo recycling, missing remove events, unstable add/update/remove matching, or OODA chain logs.
---

# LaViC OODA Chain Debug

Use this skill for echo recycling problems where add/update/remove must be traced from sensing coverage through OODA and targetinfo publication.

## Hard Rules

1. Do not build Debug unless the user explicitly asks. Use Release by default.
2. Do not modify red-side fighter OODA behavior/scripts unless explicitly requested.
3. Do not add timeout-based echo cleanup. Remove must follow the sensing/OODA chain.
4. Clear `lavic_ooda_chain.log` before each validation run when iterating.
5. Keep generated/runtime artifacts in ignored runtime paths; do not clean broadly.
6. Production code defaults `LAVIC_OODA_CHAIN_LOG_COMPILED` to `0`; env flags alone must not emit OODA chain logs.

## Re-Enabling Logs For Debug

The production-safe default is compiled off. For a temporary diagnostic build, set `LAVIC_OODA_CHAIN_LOG_COMPILED=1` in the relevant engine compile flags or patch the local define during the investigation, then enable one of:

- `LAVIC_OODA_CHAIN_FILE_LOG=1`
- `LAVIC_DEBUG_OODA_CHAIN=1`
- `LAVIC_DEBUG_COVERAGE_ECHO=1`

Revert the compile-time gate before production delivery.

## Expected Remove Chain

The normal echo remove path is:

```text
H3 coverage / sensing result becomes invalid
-> SensorCluster / CommPhy stops reporting the sensing connection
-> targetinfo / sensing connection REMOVE(event_type=2) is produced
-> AgentDataDriver generates echo remove
-> DriverPool receives event_type=2
-> OODA evaluator receives event_type=2 + usage + modsig + field + aid/bid
-> matching OODA script runs remove behavior
-> downstream targetinfo remove / echo clear is published
```

For direct echo coverage diff fixes, also expect:

```text
sensing_field_tx source frame
-> DriverPool coverage source frame note
-> coverage_frame_absent_mark for missing target frames
-> coverage_frame_absent_confirm_remove after confirm frames
-> coverage_frame_diff_remove
-> echo_event_generate event_type=2
-> targetinfo_remove_publish
```

## Build, Deploy, and Log Reset

Use `$lavic-engine-build-run` for build/deploy details. In the default local amd64 native flow:

```bash
cd LaViCDeploy
BUILD_PACKAGE_TARGETS=Release ./scripts/dev/build-engine.sh
./scripts/dev/redeploy-static-engine.sh
truncate -s 0 .dev/runtime/serviceData/logs/lavic_ooda_chain.log
wc -l .dev/runtime/serviceData/logs/lavic_ooda_chain.log
```

If only clearing logs:

```bash
truncate -s 0 /home/node2/LaViC-Mono/LaViCDeploy/.dev/runtime/serviceData/logs/lavic_ooda_chain.log
wc -l /home/node2/LaViC-Mono/LaViCDeploy/.dev/runtime/serviceData/logs/lavic_ooda_chain.log
```

## Six-Minute Validation Run

Default scenario used for the echo OODA issue:

```bash
curl -sS -X POST http://127.0.0.1:7982/startSimulation \
  -H 'Content-Type: application/json' \
  -H 'X-UserId: 229023529002975232' \
  --data '{"startType":"simulation","simulationId":"sostep_232728568997834753"}'

for i in $(seq 1 12); do sleep 30; echo elapsed=$((i*30))s; done

curl --max-time 20 -sS -X POST http://127.0.0.1:7982/stopSimulation \
  -H 'Content-Type: application/json' \
  -H 'X-UserId: 229023529002975232' \
  --data '{"recordSig":"<recordSig-from-start>","isStopAll":false}' || true
```

If stop returns no body, retry once with `--max-time`. If the retry says the scenario is not started, treat it as already stopped and verify log size is stable:

```bash
stat -c '%s %y' "$LOG"; sleep 5; stat -c '%s %y' "$LOG"
```

## Core Log Variables

```bash
LOG=/home/node2/LaViC-Mono/LaViCDeploy/.dev/runtime/serviceData/logs/lavic_ooda_chain.log
```

Important stages:

- `sensing_field_tx`: source sensing field frame and H3 coverage list.
- `coverage_source_frame_note`: DriverPool saw a source frame, including empty frames.
- `coverage_frame_absent_mark`: active target missing from a finalized coverage frame.
- `coverage_frame_absent_reset`: target reappeared before confirm threshold.
- `coverage_frame_absent_confirm_remove`: missing confirmed.
- `coverage_frame_diff_remove`: DriverPool generated a remove from coverage diff.
- `echo_event_generate`: echo add/update/remove event generation.
- `targetinfo_remove_publish`: downstream remove publication.
- `sensing_conn_publish` / `sensing_conn_cache_write`: sensing connection publication/cache writes.
- `ooda_reevaluate_*`: OODA match/execution boundary.

## Standard Counts

```bash
wc -l "$LOG"
for p in coverage_source_frame_note coverage_source_frame_dispatch_remove \
  coverage_frame_pending_start coverage_frame_pending_merge coverage_frame_pending_advance \
  coverage_frame_diff_remove coverage_frame_absent_mark coverage_frame_absent_confirm_remove \
  echo_event_generate targetinfo_remove_publish targetinfo_sensing_remove_publish; do
  printf '%s ' "$p"
  rg -c "$p" "$LOG" || true
done
```

Per echo driver add/remove/update:

```bash
awk '/stage=echo_event_generate/ {
  driver=""; et="";
  for(i=1;i<=NF;i++){
    if($i ~ /^driver_id=/) driver=substr($i,11);
    if($i ~ /^event_type=/) et=substr($i,12);
  }
  if(driver && et) cnt[driver,et]++;
}
END {
  for(k in cnt){split(k,a,SUBSEP); seen[a[1]]=1}
  for(d in seen) printf "%s add=%d remove=%d update=%d\n", d, cnt[d,1]+0, cnt[d,2]+0, cnt[d,3]+0
}' "$LOG" | sort
```

Per target coverage-diff remove:

```bash
awk '/stage=coverage_frame_diff_remove/ {
  t=""; sf=""; mf="";
  for(i=1;i<=NF;i++){
    if($i ~ /^target=/) t=substr($i,8);
    if($i ~ /^source_frame=/) sf=substr($i,14);
    if($i ~ /^missing_frames=/) mf=substr($i,16);
  }
  if(t){cnt[t]++; if(sf=="1") sfcnt[t]++; lastmf[t]=mf}
}
END {
  for(t in cnt) printf "%s diff_remove=%d source_frame=%d last_missing=%s\n", t, cnt[t], sfcnt[t]+0, lastmf[t]
}' "$LOG" | sort
```

Per targetinfo remove:

```bash
awk '/stage=targetinfo_remove_publish/ {
  aid=""; bid="";
  for(i=1;i<=NF;i++){
    if($i ~ /^aid=/) aid=substr($i,5);
    if($i ~ /^bid=/) bid=substr($i,5);
  }
  if(aid){cnt[aid]++; key[aid]=bid}
}
END {
  for(a in cnt) printf "%s bid=%s remove_publish=%d\n", a, key[a], cnt[a]
}' "$LOG" | sort
```

## H3 Coverage Check

When an echo still has add/update but no remove, verify whether it is still covered before treating it as a remove bug.

1. Get the last source field frame:

```bash
awk '/stage=sensing_field_tx/ && /usage=8/ {line=$0} END{print line}' "$LOG"
```

2. Get the target's last detection event and `entity_hex`:

```bash
awk '/stage=driver_event_rx/ && /sensor_ulid=<source-agent>/ && /entity_ulid=<target-agent>/ {line=$0} END{print line}' "$LOG"
```

3. Convert a res15 target H3 to its res5 parent without a Python H3 package:

```bash
python3 - <<'PY'
def h3_parent(h, res):
    h = int(h)
    h &= ~(0xF << 52)
    h |= (res & 0xF) << 52
    for r in range(res + 1, 16):
        off = 3 * (15 - r)
        h &= ~(0x7 << off)
        h |= 0x7 << off
    return h

for name, value in {
    "target": 645346372128675917,
}.items():
    parent = h3_parent(value, 5)
    print(name, value, hex(value)[2:], "parent5", parent, hex(parent)[2:])
PY
```

If the parent5 value is present in the latest `h3_list`, the target is still covered and no remove should be expected yet.

## Diagnosis Rules

- `coverage_frame_diff_remove` exists and `targetinfo_remove_publish` exists: remove chain closed.
- `coverage_frame_diff_remove` exists but no `echo_event_generate event_type=2`: inspect DriverPool dispatch/filter.
- `echo_event_generate event_type=2` exists but no `targetinfo_remove_publish`: inspect OODA evaluator and targetinfo publish path.
- Repeated `coverage_frame_absent_mark missing_frames=1` followed by `coverage_frame_absent_reset`: H3/source coverage is flickering; do not force remove.
- Add/update continues near log tail and target H3 parent is in source `h3_list`: target is still perceived/covered.
- No source frames after target disappears: DriverPool cannot advance coverage diff; add source-frame logging/propagation rather than timeout cleanup.

## Finish Check

Before handing back code changes:

```bash
./LaViCDeploy/scripts/dev/finish-check.sh --scope changed
```
