param(
    [string]$BuildDir = "build",
    [string]$Version = "0.1.0",
    [switch]$SkipBuild
)

$ErrorActionPreference = "Stop"
$env:DOTNET_CLI_TELEMETRY_OPTOUT = "1"
$root = Split-Path -Parent $PSScriptRoot
$buildPath = Join-Path $root $BuildDir
$appDir = Join-Path $buildPath "src\app"

if (-not $SkipBuild) {
    cmake --build $buildPath
    if ($LASTEXITCODE -ne 0) { throw "CMake build failed" }
}

$exe = Join-Path $appDir "ccross_winapi.exe"
$ui = Join-Path $appDir "ui\index.html"
$js = Join-Path $appDir "ui\assets\app.js"
$css = Join-Path $appDir "ui\assets\index.css"
$icon = Join-Path $root "assets\icon.ico"
foreach ($file in @($exe, $ui, $js, $css, $icon)) {
    if (-not (Test-Path -LiteralPath $file -PathType Leaf)) {
        throw "Missing package input: $file"
    }
}

Push-Location $root
try {
    dotnet tool restore
    if ($LASTEXITCODE -ne 0) { throw "WiX tool restore failed" }

    $outputDir = Join-Path $buildPath "packages"
    New-Item -ItemType Directory -Force -Path $outputDir | Out-Null
    $output = Join-Path $outputDir "CCross-$Version-x64.msi"
    $source = Join-Path $root "packaging\ccross.wxs"

    dotnet tool run wix -- build $source -arch x64 -o $output `
        -d "AppDir=$appDir" -d "IconFile=$icon" -d "ProductVersion=$Version"
    if ($LASTEXITCODE -ne 0) { throw "WiX build failed" }

    Get-Item -LiteralPath $output
} finally {
    Pop-Location
}
