$ErrorActionPreference = "Stop"

$xmlPath = "D:\PTC\Creo10M050\Creo 10.0.5.0\Parametric\bin\pim\xml\pma.p.xml"
$backupPath = "$xmlPath.codex-backup"
$packageNames = @(
    "api_toolkits",
    "protoolkit",
    "otk",
    "jotk",
    "uieditor"
)

if (-not (Test-Path $xmlPath)) {
    Write-Error "Cannot find installer XML: $xmlPath"
    exit 1
}

if (-not (Test-Path $backupPath)) {
    Copy-Item $xmlPath $backupPath -Force
}

$lines = Get-Content $xmlPath
$updated = @()

for ($i = 0; $i -lt $lines.Count; $i++) {
    $line = $lines[$i]
    foreach ($name in $packageNames) {
        if ($line -match "<PACKAGE" -and $line -match "name=""$([regex]::Escape($name))""") {
            if ($line -match 'install="N"') {
                $lines[$i] = $line -replace 'install="N"', 'install="Y"'
                $updated += $name
            }
        }
    }
}

Set-Content -Path $xmlPath -Value $lines -Encoding UTF8

Write-Host "Prepared installer XML for API Toolkits."
Write-Host "Backup:" $backupPath
Write-Host "Enabled packages:" ($updated -join ", ")
