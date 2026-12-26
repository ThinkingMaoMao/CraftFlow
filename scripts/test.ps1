param(
    [string]$QtPrefix = "C:\Qt\6.8.3\msvc2022_64",
    [string]$Configuration = "Release"
)

$ErrorActionPreference = "Stop"
$projectRoot = Split-Path -Parent $PSScriptRoot
$testExe = Join-Path $projectRoot "build\cmake-release\bin\$Configuration\craftflow_tests.exe"
if (-not (Test-Path -LiteralPath $testExe)) {
    throw "尚未构建测试程序，请先运行 scripts\build.ps1。"
}
$env:PATH = (Join-Path $QtPrefix "bin") + ";" + $env:PATH
& $testExe
if ($LASTEXITCODE -ne 0) {
    throw "核心测试失败。"
}

