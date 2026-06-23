"""
SnapX Python 服务配置
"""

# OCR 配置 (EasyOCR)
OCR_CONFIG = {
    "lang_list": ["ch_sim", "en"],   # 中文简体 + 英文
    "gpu": False,                     # 使用 CPU
    "model_storage_directory": "./models",  # 模型存储目录（相对于 python_service/）
}

# 有道翻译 API 配置
YOUDAO_APP_KEY = ""
YOUDAO_APP_SECRET = ""

# 百度翻译 API 配置（备用）
BAIDU_APP_ID = ""
BAIDU_SECRET_KEY = ""

# 服务端口
SERVER_PORT = 19528
