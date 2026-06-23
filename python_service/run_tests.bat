@echo off
chcp 65001 >nul
cd /d "%~dp0"

echo.
echo ============================================
echo   SnapX 一键测试流程
echo ============================================
echo.

:: 检查 venv
if not exist ".venv\Scripts\python.exe" (
    echo [错误] 虚拟环境不存在，请先运行 setup_venv.bat
    pause
    exit /b 1
)

:: 生成测试图片
echo [1/4] 生成测试图片...
.venv\Scripts\python.exe test_image_gen.py
if %errorlevel% neq 0 (
    echo [错误] 测试图片生成失败
    pause
    exit /b 1
)
echo.

:: 启动服务（后台）
echo [2/4] 启动 Python 服务...
start "SnapX-Service" /B .venv\Scripts\python.exe main.py --port 19528

:: 等待服务就绪
echo [3/4] 等待服务就绪...
:wait_loop
timeout /t 1 /nobreak >nul
curl -s http://localhost:19528/health >nul 2>&1
if %errorlevel% neq 0 goto wait_loop
echo         服务已就绪
echo.

:: 运行测试
echo [4/4] 运行测试...
echo.

echo ═══════════════════════════════════════════
echo   测试 1: C++ 客户端 HTTP 模拟
echo ═══════════════════════════════════════════
.venv\Scripts\python.exe test_cpp_client.py
echo.

echo ═══════════════════════════════════════════
echo   测试 2: 端到端集成测试
echo ═══════════════════════════════════════════
.venv\Scripts\python.exe test_e2e.py
echo.

:: 清理：关闭服务
echo [清理] 关闭服务...
curl -s -X POST http://localhost:19528/shutdown >nul 2>&1
echo         服务已关闭

echo.
echo ============================================
echo   测试完成
echo ============================================
pause
