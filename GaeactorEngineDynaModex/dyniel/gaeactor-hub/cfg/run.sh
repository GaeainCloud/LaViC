#!/bin/bash
CRTDIR=$(pwd)
export LD_LIBRARY_PATH=$LD_LIBRARY_PATH:$CRTDIR

echo 'start redis_server '
cd $CRTDIR/redis-7.2.4/bin
./redis-server redis.conf &
cd ../../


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
