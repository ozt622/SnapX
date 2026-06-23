# SnapX 打包脚本 - 开箱即用版
# 将部署目录打包为可分发的 ZIP 文件

$ErrorActionPreference = "Stop"

Write-Host "========================================" -ForegroundColor Cyan
Write-Host "  SnapX 打包脚本" -ForegroundColor Cyan
Write-Host "========================================" -ForegroundColor Cyan
Write-Host ""

$ProjectDir = Split-Path -Parent $PSScriptRoot
$DeployDir  = Join-Path $ProjectDir "deploy\SnapX"
$OutputDir  = Join-Path $ProjectDir "deploy"
$Version    = "1.0.0"

if (-not (Test-Path (Join-Path $DeployDir "SnapX.exe"))) {
    Write-Host "[ERROR] Deploy directory not found. Run deploy.ps1 first!" -ForegroundColor Red
    exit 1
}

$dateVer = Get-Date -Format "yyyyMMdd"
$zipName = "SnapX_v${Version}_${dateVer}.zip"
$zipPath = Join-Path $OutputDir $zipName

if (Test-Path $zipPath) { Remove-Item -Force $zipPath }

Write-Host "Creating: $zipName ..." -ForegroundColor Yellow
Add-Type -AssemblyName System.IO.Compression.FileSystem
[System.IO.Compression.ZipFile]::CreateFromDirectory($DeployDir, $zipPath, [System.IO.Compression.CompressionLevel]::Optimal, $false)

$sizeMB = [math]::Round((Get-Item $zipPath).Length / 1MB, 1)

Write-Host ""
Write-Host "========================================" -ForegroundColor Green
Write-Host "  Package ready!" -ForegroundColor Green
Write-Host ""
Write-Host "  File : $zipName"
Write-Host "  Size : $sizeMB MB"
Write-Host "  Path : $zipPath"
Write-Host ""
Write-Host "  To share: send this ZIP"
Write-Host "  Recipient: Unzip -> double-click SnapX.exe"
Write-Host ""
Write-Host "  No Python, no setup, no downloads needed!"
Write-Host "========================================" -ForegroundColor Green
