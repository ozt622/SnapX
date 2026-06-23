# SnapX 部署脚本 - 开箱即用版
# Run this after building: cmake --build build --config Release
# 
# Generates deploy/SnapX/ with everything pre-installed (Python + deps + OCR models)
# Then run package.ps1 to create the distributable ZIP

$ErrorActionPreference = "Continue"
$project = Split-Path -Parent $PSScriptRoot
$dl      = "$project\deploy\SnapX"
$pySvc   = "$dl\python_service"
$pyDir   = "$pySvc\python"
$qtBin   = "D:\Softwares\development_Tools\Qt\6.11.1\mingw_64\bin"
$mingw   = "D:\Softwares\development_Tools\Qt\Tools\mingw1310_64\bin"

Write-Host "========================================" -ForegroundColor Cyan
Write-Host "  SnapX Deploy (pre-bundled)" -ForegroundColor Cyan
Write-Host "========================================" -ForegroundColor Cyan

# ── Step 1: Clean + copy app ──
Write-Host "[1/7] Copying app + DLLs..." -ForegroundColor Yellow
if (Test-Path $dl) { Remove-Item -Recurse -Force $dl }
New-Item -ItemType Directory -Force -Path "$pyDir\Lib\site-packages" | Out-Null
Copy-Item -Force "$project\build\SnapX.exe" $dl
& "$qtBin\windeployqt.exe" "$dl\SnapX.exe" --no-translations --no-system-d3d-compiler --no-opengl-sw *>$null
@("libstdc++-6.dll","libgcc_s_seh-1.dll","libwinpthread-1.dll") | %{
    $s = "$mingw\$_"; if (Test-Path $s) { Copy-Item -Force $s $dl }
}

# ── Step 2: Copy Python source ──
Write-Host "[2/7] Copying Python source..." -ForegroundColor Yellow
@("main.py","config.py","ocr_service.py","translate_service.py","requirements.txt") | %{
    Copy-Item -Force "$project\python_service\$_" $pySvc
}

# ── Step 3: Download Python embeddable ──
Write-Host "[3/7] Downloading Python 3.10 embeddable..." -ForegroundColor Yellow
$z = "$env:TEMP\_pe.zip"
[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
Invoke-WebRequest "https://www.python.org/ftp/python/3.10.11/python-3.10.11-embed-amd64.zip" -OutFile $z -UseBasicParsing
Add-Type -Assembly System.IO.Compression.FileSystem
[System.IO.Compression.ZipFile]::ExtractToDirectory($z, $pyDir)
Remove-Item $z

# ── Step 4: Configure _pth ──
Write-Host "[4/7] Configuring Python paths..." -ForegroundColor Yellow
$pth = Get-Content "$pyDir\python310._pth" -Raw
$pth = $pth -replace "#import site", "import site"
if ($pth -notmatch "Lib\\site-packages") { $pth = $pth.TrimEnd() + "`r`nLib\site-packages`r`n" }
Set-Content "$pyDir\python310._pth" $pth -NoNewline

# ── Step 5: Install pip + fix setuptools ──
Write-Host "[5/7] Installing pip..." -ForegroundColor Yellow
$gp = "$env:TEMP\_gp.py"
Invoke-WebRequest "https://bootstrap.pypa.io/get-pip.py" -OutFile $gp -UseBasicParsing
& "$pyDir\python.exe" $gp --no-warn-script-location *>$null
Remove-Item $gp

# Downgrade setuptools (torch requires <82, get-pip installs 82)
Write-Host "  Fixing setuptools version..." -ForegroundColor DarkYellow
Remove-Item -Recurse -Force "$pyDir\Lib\site-packages\setuptools*" -ErrorAction SilentlyContinue
& "$pyDir\python.exe" -m pip install "setuptools==75.8.2" -i https://pypi.tuna.tsinghua.edu.cn/simple --no-cache-dir *>$null
& "$pyDir\python.exe" -m pip --version 2>&1

# ── Step 6: Install all Python deps ──
Write-Host "[6/7] Installing Python packages (~5 min)..." -ForegroundColor Yellow
$packages = "fastapi","uvicorn","deep-translator","httpx","pydantic","python-multipart","easyocr","numpy","opencv-python-headless"
& "$pyDir\python.exe" -m pip install $packages -i https://pypi.tuna.tsinghua.edu.cn/simple --no-cache-dir 2>&1 | %{
    if ($_ -match "Successfully installed|ERROR") { Write-Host "  $_" }
}

# Verify
$ver = & "$pyDir\python.exe" -c "import fastapi,uvicorn,easyocr,numpy,cv2; print('easyocr='+easyocr.__version__)" 2>&1
Write-Host "  Verified: $ver" -ForegroundColor Green

# ── Step 7: Pre-download EasyOCR models ──
Write-Host "[7/7] Downloading EasyOCR models (~300MB, one-time)..." -ForegroundColor Yellow
& "$pyDir\python.exe" -c @"
import sys, os; sys.path.insert(0, r'$pySvc'); os.chdir(r'$pySvc')
from config import OCR_CONFIG
import easyocr
easyocr.Reader(**OCR_CONFIG)
print('Models OK')
"@ 2>&1 | %{ if ($_ -match "Models|Error|error") { Write-Host "  $_" } }

$modelCount = (Get-ChildItem "$pySvc\models" -Recurse -File -ErrorAction SilentlyContinue | Measure-Object).Count
Write-Host "  Model files: $modelCount" -ForegroundColor Green

# ── Summary ──
$size = [math]::Round(((Get-ChildItem $dl -Recurse -File | Measure-Object -Property Length -Sum).Sum) / 1MB, 1)
Write-Host ""
Write-Host "========================================" -ForegroundColor Green
Write-Host "  Deploy ready: $dl" -ForegroundColor Green
Write-Host "  Uncompressed: $size MB" -ForegroundColor Green
Write-Host ""
Write-Host "  Next: scripts\package.ps1" -ForegroundColor Green
Write-Host "  Recipient: Unzip -> double-click SnapX.exe" -ForegroundColor Green
Write-Host "========================================" -ForegroundColor Green
