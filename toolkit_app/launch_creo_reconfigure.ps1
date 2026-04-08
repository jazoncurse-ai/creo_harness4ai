$ErrorActionPreference = "Stop"

$installer = "D:\PTC\Creo10M050\Creo 10.0.5.0\InstallManager\pim_re.exe"
$xmlDir = "D:\PTC\Creo10M050\Creo 10.0.5.0\Parametric\bin\pim\xml"

if (-not (Test-Path $installer)) {
    Write-Error "Cannot find Creo reconfigure launcher: $installer"
    exit 1
}

if (-not (Test-Path $xmlDir)) {
    Write-Error "Cannot find installer XML directory: $xmlDir"
    exit 1
}

Start-Process -FilePath $installer -ArgumentList "-xmlPath `"$xmlDir`""
Write-Host "Creo reconfigure launcher started."
