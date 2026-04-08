param(
    [Parameter(Position = 0, Mandatory = $true)]
    [string]$File,

    [Parameter(ValueFromRemainingArguments = $true)]
    [string[]]$Arguments
)

$ErrorActionPreference = "Stop"

$workspaceRoot = $PSScriptRoot

function Resolve-TargetPath([string]$inputPath) {
    if ([System.IO.Path]::IsPathRooted($inputPath)) {
        return [System.IO.Path]::GetFullPath($inputPath)
    }

    return [System.IO.Path]::GetFullPath((Join-Path $workspaceRoot $inputPath))
}

function Fail([string]$message) {
    Write-Error $message
    exit 1
}

$resolvedFile = Resolve-TargetPath $File

if (-not (Test-Path $resolvedFile)) {
    Fail "JavaScript file not found: $resolvedFile"
}

Push-Location $workspaceRoot
try {
    & node $resolvedFile @Arguments
    exit $LASTEXITCODE
}
finally {
    Pop-Location
}
