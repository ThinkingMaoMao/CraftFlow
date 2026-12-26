param(
    [string]$QtPrefix = "C:\Qt\6.8.3\msvc2022_64",
    [string]$Configuration = "Release"
)

$ErrorActionPreference = "Stop"
$projectRoot = Split-Path -Parent $PSScriptRoot
& (Join-Path $PSScriptRoot "build.ps1") -QtPrefix $QtPrefix -Configuration $Configuration

$sourceExe = Join-Path $projectRoot "build\cmake-release\bin\$Configuration\CraftFlow.exe"
$packageDirectory = Join-Path $projectRoot "dist\CraftFlow"
$deployTool = Join-Path $QtPrefix "bin\windeployqt.exe"
New-Item -ItemType Directory -Path $packageDirectory -Force | Out-Null
Copy-Item -LiteralPath $sourceExe -Destination (Join-Path $packageDirectory "CraftFlow.exe") -Force

& $deployTool --release --compiler-runtime --no-system-d3d-compiler --no-opengl-sw --dir $packageDirectory (Join-Path $packageDirectory "CraftFlow.exe")
if ($LASTEXITCODE -ne 0) {
    throw "Qt 运行库部署失败。"
}

$visualStudioRoot = "C:\Program Files\Microsoft Visual Studio\2022\Community"
$crtDirectory = Get-ChildItem -LiteralPath (Join-Path $visualStudioRoot "VC\Redist\MSVC") -Filter "Microsoft.VC143.CRT" -Directory -Recurse |
    Where-Object { $_.FullName -match "\\x64\\Microsoft\.VC143\.CRT$" -and $_.FullName -notmatch "\\onecore\\" } |
    Sort-Object FullName -Descending |
    Select-Object -First 1
if (-not $crtDirectory) {
    throw "未找到 x64 Microsoft Visual C++ 运行库。"
}
Copy-Item -Path (Join-Path $crtDirectory.FullName "*.dll") -Destination $packageDirectory -Force

$dataDestination = Join-Path $packageDirectory "data"
New-Item -ItemType Directory -Path $dataDestination -Force | Out-Null
Copy-Item -LiteralPath (Join-Path $projectRoot "data\seed") -Destination $dataDestination -Recurse -Force
New-Item -ItemType Directory -Path (Join-Path $dataDestination "runtime") -Force | Out-Null
Write-Host "发布包已生成：$packageDirectory"

