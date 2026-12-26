param(
    [string]$QtPrefix = "C:\Qt\6.8.3\msvc2022_64",
    [string]$Configuration = "Release"
)

$ErrorActionPreference = "Stop"
$projectRoot = Split-Path -Parent $PSScriptRoot
$buildDirectory = Join-Path $projectRoot "build\cmake-release"
$vswhere = "C:\Program Files (x86)\Microsoft Visual Studio\Installer\vswhere.exe"
if (-not (Test-Path -LiteralPath $vswhere)) {
    throw "未找到 Visual Studio Installer。请先安装 Visual Studio 2022 C++ 工具。"
}
$cmake = & $vswhere -latest -products * -find "Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe" | Select-Object -First 1
if (-not $cmake) {
    throw "未找到 Visual Studio 自带的 CMake。"
}
if (-not (Test-Path -LiteralPath (Join-Path $QtPrefix "lib\cmake\Qt6\Qt6Config.cmake"))) {
    throw "Qt 6 路径无效：$QtPrefix"
}

& $cmake --fresh -S $projectRoot -B $buildDirectory -G "Visual Studio 17 2022" -A x64 "-DCMAKE_PREFIX_PATH=$($QtPrefix.Replace('\','/'))"
if ($LASTEXITCODE -ne 0) {
    throw "CMake 配置失败。"
}
& $cmake --build $buildDirectory --config $Configuration --parallel 8
if ($LASTEXITCODE -ne 0) {
    throw "C++ 编译失败。"
}
Write-Host "CraftFlow 已构建：$buildDirectory\bin\$Configuration\CraftFlow.exe"

