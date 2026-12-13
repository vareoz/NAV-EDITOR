$RootDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$Port = if ($env:COMMON_AGENT_WEB_PORT) { $env:COMMON_AGENT_WEB_PORT } else { "5175" }
$BunCommand = if ($env:AGENT_RUNTIME_BUN_COMMAND) { $env:AGENT_RUNTIME_BUN_COMMAND } else { "bun.exe" }
$env:COMMON_AGENT_DISABLE_PROCESS_SANDBOX = if ($env:COMMON_AGENT_DISABLE_PROCESS_SANDBOX) { $env:COMMON_AGENT_DISABLE_PROCESS_SANDBOX } else { "false" }
& $BunCommand --external-crash-reporter --preload "$RootDir\runtime\agent-runtime-addon-preload.mjs" "$RootDir\runtime\app-server.mjs" --host 127.0.0.1 --port $Port
