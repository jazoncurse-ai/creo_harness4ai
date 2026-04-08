$ErrorActionPreference = "Stop"

$installerDir = Join-Path $PSScriptRoot "installers"
$installerPath = Join-Path $installerDir "vs_BuildTools.exe"
$downloadUrl = "https://aka.ms/vs/17/release/vs_BuildTools.exe"

New-Item -ItemType Directory -Force -Path $installerDir | Out-Null

if (-not (Test-Path $installerPath)) {
    Write-Host "Downloading Visual Studio Build Tools bootstrapper..."
    Invoke-WebRequest -Uri $downloadUrl -OutFile $installerPath
}

$args = @(
    "--wait",
    "--includeRecommended",
    "--add", "Microsoft.VisualStudio.Workload.VCTools",
    "--add", "Microsoft.VisualStudio.Component.VC.Tools.x86.x64"
)

Write-Host "Launching Build Tools installer..."
Start-Process -FilePath $installerPath -ArgumentList $args
Write-Host "Installer started:" $installerPath
