@echo off
setlocal EnableDelayedExpansion
if not defined REDIS_PASSWORD (
    >&2 echo Set REDIS_PASSWORD before starting the group.
    exit /b 1
)

set "redis_arg=!REDIS_PASSWORD!"
:: Emit escape positions only, so the password stays in the launcher environment.
set "redis_quote_check="
for /f "usebackq tokens=1,2" %%I in (`powershell.exe -NoProfile -NonInteractive -Command ^
    "$escapes = [regex]::Matches($env:REDIS_PASSWORD, '\\*\x22|\\+$');" ^
    "for ($i = $escapes.Count - 1; $i -ge 0; $i--) {" ^
    "$part = $escapes[$i];" ^
    "$position = $part.Index + $part.Length - [int]$part.Value.EndsWith([string][char]34);" ^
    "Write-Output ('{0} {1}' -f $position, ('\' * $part.Length)) };" ^
    "Write-Output 'done'"`) do (
    if "%%I"=="done" (
        set "redis_quote_check=1"
    ) else (
        set "redis_arg=!redis_arg:~0,%%I!%%J!redis_arg:~%%I!"
    )
)
if not defined redis_quote_check (
    >&2 echo Could not prepare the Redis password for the runtime.
    exit /b 1
)


set local_ip=127.0.0.1
set group_name=1
set gaeactor_hub_http_port=18187
set gaeactor_hub_websocket_port=31869
set gaeactor_hub_heartbeat_port=31870

set gaeactor_hub_manager_http_port=18188
set gaeactor_hub_manager_websocket_port=18192

set redis_ip=127.0.0.1
set redis_port=16379


start ./redis-7.0.15/redis-server.exe --bind %redis_ip% --port %redis_port% --requirepass "!redis_arg!"
timeout /t 5
start ./gaeactor-hub.exe %group_name% %local_ip% %gaeactor_hub_http_port% %gaeactor_hub_websocket_port% %gaeactor_hub_heartbeat_port% %gaeactor_hub_manager_websocket_port% %redis_ip% %redis_port% "!redis_arg!"
timeout /t 1
start ./gaeactor-hub-manager.exe %group_name% %local_ip% %gaeactor_hub_manager_http_port%  %gaeactor_hub_manager_websocket_port%  %redis_ip% %redis_port% "!redis_arg!"
timeout /t 1
start ./SensorClusterService.exe %group_name% %redis_ip% %redis_port% "!redis_arg!"
timeout /t 1
start ./CommClusterService.exe %group_name% %redis_ip% %redis_port% "!redis_arg!"
timeout /t 1
start ./CommPhysicsLayerService.exe %group_name% %redis_ip% %redis_port% "!redis_arg!"
