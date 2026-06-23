@echo off
chcp 65001 >nul
setlocal enabledelayedexpansion

echo ============================================
echo   SnapX Python 虚拟环境初始化脚本 (uv)
echo ============================================
echo.

:: 检测 uv
echo [1/5] 检测 uv...
where uv >nul 2>&1
if %errorlevel% neq 0 (
    echo [错误] 未找到 uv，请先安装 uv
    echo        安装命令: powershell -c "irm https://astral.sh/uv/install.ps1 | iex"
    echo        或访问: https://docs.astral.sh/uv/
    pause
    exit /b 1
)

for /f "tokens=2" %%v in ('uv --version 2^>^&1') do set UV_VER=%%v
echo        已检测到 uv %UV_VER%
echo.

:: 检测 / 安装 Python
echo [2/5] 检测 Python 版本...
set LOCAL_PY=.python-version
if exist "%LOCAL_PY%" (
    set /p TARGET_PY=<"%LOCAL_PY%"
    echo        目标 Python 版本: !TARGET_PY!
) else (
    set TARGET_PY=3.10
    echo        默认 Python 版本: !TARGET_PY!
)

uv python find !TARGET_PY! >nul 2>&1
if %errorlevel% neq 0 (
    echo        未找到 Python !TARGET_PY!，uv 将自动下载...
    uv python install !TARGET_PY!
    if %errorlevel% neq 0 (
        echo [错误] Python !TARGET_PY! 安装失败
        pause
        exit /b 1
    )
    echo        Python !TARGET_PY! 安装完成
) else (
    for /f "delims=" %%p in ('uv python find !TARGET_PY! 2^>^&1') do echo        已找到 Python: %%p
)
echo.

:: 创建虚拟环境
echo [3/5] 创建虚拟环境 .venv ...
if exist .venv (
    echo        虚拟环境已存在，跳过创建
    echo        如需重建请先删除 .venv 目录
) else (
    uv venv --python !TARGET_PY! .venv
    if %errorlevel% neq 0 (
        echo [错误] 创建虚拟环境失败
        pause
        exit /b 1
    )
    echo        虚拟环境创建成功
)
echo.

:: 安装依赖
echo [4/5] 安装项目依赖...
echo        从 requirements.txt 安装，uv 将并行下载...
echo.
uv pip install -r requirements.txt --python .venv\Scripts\python.exe
if %errorlevel% neq 0 (
    echo.
    echo [警告] 部分依赖安装可能失败
    echo        PaddlePaddle 如果安装失败，请尝试:
    echo        uv pip install paddlepaddle
    echo        或 GPU 版本:
    echo        uv pip install paddlepaddle-gpu
    echo.
) else (
    echo.
    echo        所有依赖安装完成！
)

:: 验证
echo.
echo ============================================
echo   验证关键依赖...
echo ============================================
echo.

.venv\Scripts\python.exe -c "import fastapi;      print('  fastapi             ', fastapi.__version__)" 2>nul || echo  [缺失] fastapi
.venv\Scripts\python.exe -c "import uvicorn;      print('  uvicorn             ', uvicorn.__version__)" 2>nul || echo  [缺失] uvicorn
.venv\Scripts\python.exe -c "import httpx;        print('  httpx               ', httpx.__version__)" 2>nul || echo  [缺失] httpx
.venv\Scripts\python.exe -c "import numpy;        print('  numpy               ', numpy.__version__)" 2>nul || echo  [缺失] numpy
.venv\Scripts\python.exe -c "import cv2;          print('  opencv-python       ', cv2.__version__)" 2>nul || echo  [缺失] opencv-python
.venv\Scripts\python.exe -c "import easyocr;      print('  easyocr             已安装')" 2>nul || echo  [缺失] easyocr

echo.
echo ============================================
echo   初始化完成！
echo ============================================
echo.
echo   启动服务:
echo     cd python_service
echo     .venv\Scripts\python.exe main.py
echo.

pause
