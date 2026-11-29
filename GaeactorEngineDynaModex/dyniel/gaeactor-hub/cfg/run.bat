start ./redis-7.0.15/redis-server.exe ./redis-7.0.15/redis.conf 
timeout /t 2
start ./gaeactor-hub-manager.exe
timeout /t 10
start ./gaeactor-hub.exe
start ./LaViCDesktop.exe
timeout /t 1
start ./SensorClusterService.exe
timeout /t 1
start ./CommClusterService.exe
timeout /t 1
start ./CommPhysicsLayerService.exe
timeout /t 1
start ./CognitiveClusterService.exe
