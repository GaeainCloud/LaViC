#!/bin/bash
CRTDIR=$(pwd)
export LD_LIBRARY_PATH=$LD_LIBRARY_PATH:$CRTDIR
echo 'kill redis-server'
kill -9 $(ps -ef | grep redis-server | awk '{print $2}')

sleep 5s

echo 'start redis_server 'sh
cd $CRTDIR/redis-7.2.4/bin
./redis-server redis.conf &
cd ../../

sleep 2s

echo 'kill gaeactor-hub *'
kill $(ps -ef | grep gaeactor-hub | awk '{print $2}')

echo 'kill gaeactor-hub-manager *'
kill $(ps -ef | grep gaeactor-hub-manager | awk '{print $2}')

echo 'kill CommClusterService *'
kill $(ps -ef | grep CommClusterService | awk '{print $2}')

echo 'kill SensorClusterService *'
kill $(ps -ef | grep SensorClusterService | awk '{print $2}')

echo 'kill CommPhysicsLayerService *'
kill $(ps -ef | grep CommPhysicsLayerService | awk '{print $2}')

sleep 10s
echo 'start gaeactor-hub'
./gaeactor-hub &

sleep 2s
echo 'start gaeactor-hub-manager'
./gaeactor-hub-manager &

sleep 2s
echo 'start CommClusterService'
./CommClusterService &

sleep 2s
echo 'start CommPhysicsLayerService'
./CommPhysicsLayerService &


sleep 2s
echo 'start SensorClusterService'
./SensorClusterService 
