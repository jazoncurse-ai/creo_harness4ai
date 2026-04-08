param(
    [string]$Query,
    [switch]$Auto,
    [int]$Limit = 10
)

$ScriptRoot = Split-Path -Parent $MyInvocation.MyCommand.Path
$KbScript = Join-Path $ScriptRoot 'knowledge_base\kb.js'

if ([string]::IsNullOrWhiteSpace($Query)) {
    node $KbScript build
    exit $LASTEXITCODE
}

if ($Auto) {
    & node $KbScript auto "$Query" --limit $Limit
    exit $LASTEXITCODE
}

& node $KbScript search "$Query" --limit $Limit
