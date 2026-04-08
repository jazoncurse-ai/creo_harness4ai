$ErrorActionPreference = "Stop"
$scriptRoot = Split-Path -Parent $MyInvocation.MyCommand.Path
Set-Location $scriptRoot

$existing = Get-NetTCPConnection -LocalPort 3001 -State Listen -ErrorAction SilentlyContinue
if ($existing) {
  Write-Host "Creo Copilot server already listening on port 3001."
  exit 0
}

Start-Process powershell -ArgumentList @(
  "-NoProfile",
  "-ExecutionPolicy", "Bypass",
  "-File", (Join-Path $scriptRoot "run_js.ps1"),
  "creo_copilot_server.js"
) -WorkingDirectory $scriptRoot
