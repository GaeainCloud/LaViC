#!/bin/bash
group_name=1
local_ip=192.168.2.107
gaeactor_hub_http_port=18087
gaeactor_hub_websocket_port=31769
gaeactor_hub_heartbeat_port=31770

gaeactor_hub_manager_http_port=18088
gaeactor_hub_manager_websocket_port=18092

redis_ip=127.0.0.1
redis_port=16379
redis_pwd="${REDIS_PASSWORD:?Set REDIS_PASSWORD before starting the group}"


./run_group_cmd.sh ${group_name} ${local_ip} ${gaeactor_hub_http_port} ${gaeactor_hub_websocket_port} ${gaeactor_hub_heartbeat_port} ${gaeactor_hub_manager_http_port} ${gaeactor_hub_manager_websocket_port} ${redis_ip} ${redis_port} "${redis_pwd}"
