$ErrorActionPreference = "Stop"

$workspaceRoot = $PSScriptRoot
$worker = Join-Path $workspaceRoot "creo_hot_reload_worker.js"

if (-not (Test-Path $worker)) {
    Write-Error "Hot reload worker not found: $worker"
    exit 1
}

Add-Type -AssemblyName Microsoft.VisualBasic

$defaultPrompt = "create block 100x60x20"
$prompt = [Microsoft.VisualBasic.Interaction]::InputBox(
    "Enter a natural-language prompt. The latest planner code will be reloaded and Toolkit queue files will be generated.",
    "Creo Hot Reload",
    $defaultPrompt
)

if ([string]::IsNullOrWhiteSpace($prompt)) {
    Write-Host "Prompt canceled."
    exit 0
}

Push-Location $workspaceRoot
try {
    & node $worker --prompt $prompt
    exit $LASTEXITCODE
}
finally {
    Pop-Location
}
