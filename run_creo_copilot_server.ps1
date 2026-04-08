$ErrorActionPreference = "Stop"

$workspaceRoot = $PSScriptRoot
$serverScript = Join-Path $workspaceRoot "creo_copilot_server.js"
$healthUrl = "http://localhost:3001/api/health"

if (-not (Test-Path $serverScript)) {
    Write-Error "Copilot server script not found: $serverScript"
    exit 1
}

try {
    Invoke-RestMethod -Uri $healthUrl -TimeoutSec 2 | Out-Null
    Write-Host "Copilot server already running."
    exit 0
} catch {
    # Start a fresh server below.
}

Start-Process -FilePath "node" -ArgumentList @($serverScript) -WorkingDirectory $workspaceRoot
Write-Host "Copilot server launch requested."
