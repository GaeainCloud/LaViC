#!/bin/bash
CRTDIR=$(pwd)
export LD_LIBRARY_PATH=$LD_LIBRARY_PATH:$CRTDIR
echo $LD_LIBRARY_PATH
echo 'kill redis-server'
kill -9 $(ps -ef | grep redis-server | awk '{print $2}')


sleep 2s
echo 'kill gaeactor-hub *'
kill $(ps -ef | grep gaeactor-hub | awk '{print $2}')

sleep 2s
echo 'kill gaeactor-hub-manager *'
kill $(ps -ef | grep gaeactor-hub-manager | awk '{print $2}')

sleep 2s
echo 'kill CommClusterService *'
kill $(ps -ef | grep CommClusterService | awk '{print $2}')

sleep 2s
echo 'kill SensorClusterService *'
kill $(ps -ef | grep SensorClusterService | awk '{print $2}')

echo 'kill CommPhysicsLayerService *'
kill $(ps -ef | grep CommPhysicsLayerService | awk '{print $2}')
