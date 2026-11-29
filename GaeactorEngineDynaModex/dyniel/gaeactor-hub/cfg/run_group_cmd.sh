#!/bin/bash
CRTDIR=$(pwd)
export LD_LIBRARY_PATH=$LD_LIBRARY_PATH:$CRTDIR
group_name=${1}
local_ip=${2}
gaeactor_hub_http_port=${3}
gaeactor_hub_websocket_port=${4}
gaeactor_hub_heartbeat_port=${5}

gaeactor_hub_manager_http_port=${6}
gaeactor_hub_manager_websocket_port=${7}

redis_ip=${8}
redis_port=${9}
redis_pwd="${10:-${REDIS_PASSWORD:?Set REDIS_PASSWORD or pass the Redis password}}"
export REDIS_PASSWORD="$redis_pwd"
START_MPAR_SAR_SERVICES="${START_MPAR_SAR_SERVICES:-0}"
export START_MPAR_SAR_SERVICES

echo ' group_name ' ${group_name}
echo ' local_ip ' ${local_ip}
echo ' gaeactor_hub_http_port ' ${gaeactor_hub_http_port}
echo ' gaeactor_hub_websocket_port ' ${gaeactor_hub_websocket_port}
echo ' gaeactor_hub_heartbeat_port ' ${gaeactor_hub_heartbeat_port}

echo ' gaeactor_hub_manager_http_port ' ${gaeactor_hub_manager_http_port}
echo ' gaeactor_hub_manager_websocket_port ' ${gaeactor_hub_manager_websocket_port}

echo ' redis_ip ' ${redis_ip}
echo ' redis_port ' ${redis_port}
echo ' START_MPAR_SAR_SERVICES ' ${START_MPAR_SAR_SERVICES}



if (echo >"/dev/tcp/${redis_ip}/${redis_port}") >/dev/null 2>&1; then
    echo "redis_server already listening on ${redis_ip}:${redis_port}"
else
    echo 'start redis_server 'sh
    cd $CRTDIR/redis-7.2.4/bin
    ./redis-server --bind ${redis_ip} --port ${redis_port} --requirepass "${redis_pwd}" &
    cd ../../
    sleep 5s
fi
echo 'start gaeactor-hub'
./gaeactor-hub ${group_name} ${local_ip} ${gaeactor_hub_http_port} ${gaeactor_hub_websocket_port} ${gaeactor_hub_heartbeat_port} ${gaeactor_hub_manager_websocket_port} ${redis_ip} ${redis_port} "${redis_pwd}" &

sleep 2s
echo 'start gaeactor-hub-manager'
./gaeactor-hub-manager ${group_name} ${local_ip} ${gaeactor_hub_manager_http_port} ${gaeactor_hub_manager_websocket_port} ${redis_ip} ${redis_port} "${redis_pwd}" &

sleep 2s
echo 'start CommClusterService'
./CommClusterService ${group_name} ${redis_ip} ${redis_port} "${redis_pwd}" &

sleep 2s
echo 'start SensorClusterService'
./SensorClusterService ${group_name} ${redis_ip} ${redis_port} "${redis_pwd}" &

sleep 2s
echo 'start CommPhysicsLayerService'
./CommPhysicsLayerService ${group_name} ${redis_ip} ${redis_port} "${redis_pwd}"
