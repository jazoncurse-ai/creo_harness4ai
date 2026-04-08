param(
  [Parameter(ValueFromRemainingArguments = $true)]
  [string[]]$Args
)

$ErrorActionPreference = "Stop"
$scriptRoot = Split-Path -Parent $MyInvocation.MyCommand.Path
Set-Location $scriptRoot

if (-not $Args -or $Args.Count -lt 1) {
  throw "Missing JavaScript file name."
}

$scriptName = $Args[0]
$scriptArgs = @()
if ($Args.Count -gt 1) {
  $scriptArgs = $Args[1..($Args.Count - 1)]
}

node $scriptName @scriptArgs
