"""
SnapX Python 服务入口
启动 FastAPI 服务，提供 OCR 识别和翻译接口
"""

import sys
import os
import argparse
import threading
import uvicorn
from fastapi import FastAPI
from contextlib import asynccontextmanager

# 嵌入式 Python 不会自动将当前目录加入 sys.path，手动加入以确保本地模块可导入
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from ocr_service import router as ocr_router
from translate_service import router as translate_router
from config import SERVER_PORT

_ocr_ready = False
_ocr_loading = False


def _load_ocr_in_background():
    """后台线程加载 OCR 模型，不阻塞服务启动"""
    global _ocr_ready, _ocr_loading
    _ocr_loading = True
    print("[SnapX Service] 后台加载 OCR 引擎中...")
    try:
        from ocr_service import get_ocr_reader
        get_ocr_reader()
        _ocr_ready = True
        print("[SnapX Service] OCR 引擎就绪")
    except Exception as e:
        print(f"[SnapX Service] OCR 引擎加载失败: {e}")
    finally:
        _ocr_loading = False


@asynccontextmanager
async def lifespan(app: FastAPI):
    """应用生命周期管理"""
    # 后台加载 OCR 模型，不阻塞启动
    t = threading.Thread(target=_load_ocr_in_background, daemon=True)
    t.start()

    yield

    print("[SnapX Service] 服务关闭")


app = FastAPI(
    title="SnapX Service",
    description="SnapX 截屏工具的 OCR 识别与翻译后端服务",
    version="1.0.0",
    lifespan=lifespan,
)

# 注册路由
app.include_router(ocr_router)
app.include_router(translate_router)


@app.get("/health")
async def health_check():
    """健康检查接口"""
    global _ocr_ready, _ocr_loading
    return {
        "status": "ok",
        "service": "SnapX Service",
        "ocr_ready": _ocr_ready,
        "ocr_loading": _ocr_loading,
    }


@app.post("/shutdown")
async def shutdown():
    """关闭服务"""
    import os
    os._exit(0)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description="SnapX Python Service")
    parser.add_argument("--port", type=int, default=SERVER_PORT, help="服务端口")
    parser.add_argument("--host", type=str, default="127.0.0.1", help="绑定地址")
    args = parser.parse_args()

    print(f"[SnapX Service] 启动服务: http://{args.host}:{args.port}")
    print(f"[SnapX Service] API 文档: http://{args.host}:{args.port}/docs")

    uvicorn.run(
        "main:app",
        host=args.host,
        port=args.port,
        reload=False,
        log_level="warning",
    )
