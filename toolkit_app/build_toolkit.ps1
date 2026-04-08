$ErrorActionPreference = "Stop"

$creoBase = "D:\PTC\Creo10M050\Creo 10.0.5.0"
$includeDir = Join-Path $creoBase "Common Files\protoolkit\includes"
$toolkitLibDir = Join-Path $creoBase "Common Files\protoolkit\x86e_win64\obj"
$srcFile = Join-Path $PSScriptRoot "src\codex_toolkit_bridge.c"
$outDir = Join-Path $PSScriptRoot "x86e_win64"
$outDll = Join-Path $outDir "codex_toolkit_bridge.dll"
$deployRoot = "D:\PTC\CodexToolkitBridge"
$deployDir = Join-Path $deployRoot "x86e_win64"
$deployDll = Join-Path $deployDir "codex_toolkit_bridge.dll"
$deployTextDir = Join-Path $deployRoot "text"
$deployProtkDat = Join-Path $deployRoot "protk.dat"
$toolkitLibs = @(
    Join-Path $toolkitLibDir "protk_dll_NU.lib"
    Join-Path $toolkitLibDir "ucore.lib"
    Join-Path $toolkitLibDir "udata.lib"
)
$systemLibs = @(
    "libcmt.lib"
    "kernel32.lib"
    "user32.lib"
    "wsock32.lib"
    "advapi32.lib"
    "mpr.lib"
    "winspool.lib"
    "netapi32.lib"
    "psapi.lib"
    "gdi32.lib"
    "shell32.lib"
    "comdlg32.lib"
    "ole32.lib"
    "ws2_32.lib"
)

function Fail($message) {
    Write-Error $message
    exit 1
}

function Publish-Toolkit {
    New-Item -ItemType Directory -Force -Path $deployDir | Out-Null
    New-Item -ItemType Directory -Force -Path $deployTextDir | Out-Null
    $publishedDll = $deployDll

    try {
        Copy-Item -Force $outDll $deployDll
    } catch [System.IO.IOException] {
        $versionedName = "codex_toolkit_bridge_{0}.dll" -f (Get-Date -Format "yyyyMMdd_HHmmss")
        $publishedDll = Join-Path $deployDir $versionedName
        Copy-Item -Force $outDll $publishedDll
    }

    Copy-Item -Recurse -Force (Join-Path $PSScriptRoot "text\*") $deployTextDir

    @"
NAME CodexToolkitBridge
STARTUP dll
EXEC_FILE $publishedDll
TEXT_DIR $deployTextDir
ALLOW_STOP TRUE
DELAY_START FALSE
REVISION CREO
END
"@ | Set-Content -Path $deployProtkDat -Encoding ASCII

    return $publishedDll
}

function Find-VcVars64 {
    $roots = @(
        "C:\BuildTools2019",
        "C:\Program Files\Microsoft Visual Studio",
        "C:\Program Files (x86)\Microsoft Visual Studio"
    )

    foreach ($root in $roots) {
        if (-not (Test-Path $root)) { continue }
        $candidates = Get-ChildItem $root -Recurse -Filter vcvars64.bat -ErrorAction SilentlyContinue | Select-Object -First 5
        if ($candidates) {
            return $candidates[0].FullName
        }
    }

    return $null
}

if (-not (Test-Path $includeDir)) {
    Fail "Missing Pro/TOOLKIT headers: $includeDir"
}

if (-not (Test-Path $toolkitLibDir)) {
    Fail "Missing Pro/TOOLKIT library directory: $toolkitLibDir"
}

foreach ($toolkitLib in $toolkitLibs) {
    if (-not (Test-Path $toolkitLib)) {
        Fail "Missing Pro/TOOLKIT library: $toolkitLib"
    }
}

$cl = Get-Command cl.exe -ErrorAction SilentlyContinue

New-Item -ItemType Directory -Force -Path $outDir | Out-Null

if ($cl) {
    Push-Location $outDir
    try {
        & $cl.Source /nologo /TC /c /GS /fp:precise /D_WSTDIO_DEFINED /D_USING_V110_SDK71_ /DPRO_MACHINE=36 /DPRO_OS=4 $srcFile "/I$includeDir"
        if ($LASTEXITCODE -ne 0) {
            Fail "Compilation failed with exit code $LASTEXITCODE"
        }
        $objFile = Join-Path $outDir "codex_toolkit_bridge.obj"
        & link.exe /nologo /subsystem:console /out:$outDll /debug:none /machine:amd64 /dll $objFile $toolkitLibs $systemLibs
        if ($LASTEXITCODE -ne 0) {
            Fail "Build failed with exit code $LASTEXITCODE"
        }
    } finally {
        Pop-Location
    }
} else {
    $vcvars64 = Find-VcVars64
    if (-not $vcvars64) {
        Fail "Neither cl.exe nor vcvars64.bat was found. Install Visual Studio Build Tools first."
    }

    $libArgs = ($toolkitLibs + $systemLibs) | ForEach-Object { "`"$_`"" }
    $cmd = "`"$vcvars64`" && cd /d `"$outDir`" && cl /nologo /TC /c /GS /fp:precise /D_WSTDIO_DEFINED /D_USING_V110_SDK71_ /DPRO_MACHINE=36 /DPRO_OS=4 `"$srcFile`" /I`"$includeDir`" && link /nologo /subsystem:console /out:`"$outDll`" /debug:none /machine:amd64 /dll codex_toolkit_bridge.obj $($libArgs -join ' ')"
    cmd.exe /c $cmd
    if ($LASTEXITCODE -ne 0) {
        Fail "Build failed with exit code $LASTEXITCODE"
    }
}

$publishedDll = Publish-Toolkit
Write-Host "Built: $outDll"
Write-Host "Published: $deployProtkDat"
Write-Host "Deploy DLL: $publishedDll"
