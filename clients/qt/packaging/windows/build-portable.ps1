param(
    [string]$QtDir = "D:\path\QT\6.11.2\mingw_64",
    [string]$BuildDir = "clients/qt/build-mingw",
    [string]$OutDir = "clients/qt/dist"
)

$ErrorActionPreference = "Stop"
$root = (Resolve-Path (Join-Path $PSScriptRoot "../../../..")).Path
Set-Location $root
$env:PATH = "$QtDir\bin;$QtDir\..\Tools\mingw1310_64\bin;" + $env:PATH

& "E:\app\Cmake\bin\cmake.exe" --build $BuildDir
if ($LASTEXITCODE -ne 0) { throw "build failed" }

$stage = Join-Path $root "$BuildDir/package/Hoshinoumi"
if (Test-Path $stage) { Remove-Item $stage -Recurse -Force }
New-Item -ItemType Directory -Path $stage | Out-Null

$exe = Join-Path $root "$BuildDir/hoshinoumi-qt.exe"
Copy-Item $exe $stage
& (Join-Path $QtDir "bin/windeployqt.exe") --release --no-translations --qmldir (Join-Path $root "clients/qt/qml") (Join-Path $stage "hoshinoumi-qt.exe")
if ($LASTEXITCODE -ne 0) { throw "windeployqt failed" }

$helper = Join-Path $root "clients/qt/tools/share-helper/build/Release/share-helper.exe"
if (Test-Path $helper) { Copy-Item $helper $stage }

$dist = Join-Path $root $OutDir
New-Item -ItemType Directory -Path $dist -Force | Out-Null
$zip = Join-Path $dist "Hoshinoumi-Qt-35.13.4.1-win64.zip"
if (Test-Path $zip) { Remove-Item $zip -Force }
Compress-Archive -Path (Join-Path $stage "*") -DestinationPath $zip -CompressionLevel Optimal
Write-Output $zip
