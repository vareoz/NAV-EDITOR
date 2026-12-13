@echo off
setlocal EnableExtensions DisableDelayedExpansion
set "ROOT_DIR=%~dp0.."
if not defined AGENT_RUNTIME_BUN_COMMAND set "AGENT_RUNTIME_BUN_COMMAND=bun.exe"
"%AGENT_RUNTIME_BUN_COMMAND%" "%ROOT_DIR%\resources\lyra-cli-ipc\lyraCliIpcClient.mjs" %*
exit /b %errorlevel%
