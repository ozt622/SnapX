"""
SnapX 翻译服务
默认使用 MyMemory 免费翻译（无需 API Key）
也支持有道翻译 API、百度翻译 API（需要配置 Key）
"""

import hashlib
import time
import uuid
import asyncio
import httpx
from deep_translator import MyMemoryTranslator
from fastapi import APIRouter, HTTPException
from pydantic import BaseModel
from config import YOUDAO_APP_KEY, YOUDAO_APP_SECRET, BAIDU_APP_ID, BAIDU_SECRET_KEY

router = APIRouter()

# 有道翻译 API 地址
YOUDAO_API_URL = "https://openapi.youdao.com/api"

# 百度翻译 API 地址
BAIDU_API_URL = "https://fanyi-api.baidu.com/api/trans/vip/translate"


class TranslateRequest(BaseModel):
    text: str
    from_lang: str = "auto"
    to_lang: str = "zh"
    engine: str = "mymemory"  # mymemory | youdao | baidu


class TranslateResponse(BaseModel):
    source_text: str
    translated_text: str
    from_lang: str
    to_lang: str
    engine: str


def _normalize_lang(lang: str) -> str:
    """标准化语言代码为 MyMemory 格式"""
    lang_map = {
        "zh": "zh-CN",
        "zh-CN": "zh-CN",
        "zh-TW": "zh-TW",
        "en": "en-US",
        "en-US": "en-US",
        "en-GB": "en-GB",
        "ja": "ja-JP",
        "ko": "ko-KR",
        "fr": "fr-FR",
        "de": "de-DE",
        "ru": "ru-RU",
        "es": "es-ES",
        "pt": "pt-PT",
        "it": "it-IT",
        "ar": "ar-SA",
        "auto": "en-US",  # auto 默认当成英文
    }
    return lang_map.get(lang, lang)


def _normalize_lang_baidu(lang: str) -> str:
    """标准化语言代码为百度格式"""
    lang_map = {
        "zh": "zh",
        "en": "en",
        "ja": "jp",
        "ko": "kor",
        "fr": "fra",
        "de": "de",
        "ru": "ru",
        "es": "spa",
        "pt": "pt",
        "it": "it",
        "ar": "ara",
        "auto": "auto",
    }
    return lang_map.get(lang, lang)


async def mymemory_translate(text: str, from_lang: str, to_lang: str) -> dict:
    """MyMemory 免费翻译（无需 API Key）"""
    source = _normalize_lang(from_lang) if from_lang != "auto" else "en-US"
    target = _normalize_lang(to_lang)

    def _do():
        translator = MyMemoryTranslator(source=source, target=target)
        return translator.translate(text)

    loop = asyncio.get_running_loop()
    translated = await loop.run_in_executor(None, _do)

    return {
        "translated": translated,
        "engine": "mymemory"
    }


async def youdao_translate(text: str, from_lang: str, to_lang: str) -> dict:
    """有道翻译"""
    if not YOUDAO_APP_KEY or not YOUDAO_APP_SECRET:
        raise HTTPException(400, "有道 API Key 未配置，请在 python_service/config.py 中设置")

    salt = str(uuid.uuid4())
    curtime = str(int(time.time()))
    sign_str = YOUDAO_APP_KEY + _youdao_truncate(text) + salt + curtime + YOUDAO_APP_SECRET
    sign = hashlib.sha256(sign_str.encode()).hexdigest()

    params = {
        "q": text,
        "appKey": YOUDAO_APP_KEY,
        "salt": salt,
        "from": _normalize_lang_baidu(from_lang),
        "to": _normalize_lang_baidu(to_lang),
        "sign": sign,
        "signType": "v3",
        "curtime": curtime,
    }

    async with httpx.AsyncClient(timeout=10.0) as client:
        resp = await client.post(YOUDAO_API_URL, data=params)
        data = resp.json()

        if data.get("errorCode") != "0":
            raise HTTPException(400, f"有道翻译失败: {data.get('errorCode')}")

        return {
            "translated": "".join(data.get("translation", [])),
            "engine": "youdao"
        }


async def baidu_translate(text: str, from_lang: str, to_lang: str) -> dict:
    """百度翻译"""
    if not BAIDU_APP_ID or not BAIDU_SECRET_KEY:
        raise HTTPException(400, "百度 API Key 未配置")

    salt = str(int(time.time() * 1000))
    sign_str = BAIDU_APP_ID + text + salt + BAIDU_SECRET_KEY
    sign = hashlib.md5(sign_str.encode()).hexdigest()

    params = {
        "q": text,
        "from": _normalize_lang_baidu(from_lang),
        "to": _normalize_lang_baidu(to_lang),
        "appid": BAIDU_APP_ID,
        "salt": salt,
        "sign": sign,
    }

    async with httpx.AsyncClient(timeout=10.0) as client:
        resp = await client.get(BAIDU_API_URL, params=params)
        data = resp.json()

        if "error_code" in data:
            raise HTTPException(400, f"百度翻译失败: {data.get('error_msg', '')}")

        translations = data.get("trans_result", [])
        translated = "".join([t.get("dst", "") for t in translations])

        return {
            "translated": translated,
            "engine": "baidu"
        }


def _youdao_truncate(text: str) -> str:
    """有道 API 单次请求文本长度限制"""
    if len(text) <= 20:
        return text
    return text[:10] + str(len(text)) + text[-10:]


@router.post("/translate", response_model=TranslateResponse)
async def translate(request: TranslateRequest):
    """翻译接口"""
    if not request.text or not request.text.strip():
        raise HTTPException(400, "翻译文本不能为空")

    try:
        if request.engine == "youdao":
            result = await youdao_translate(request.text, request.from_lang, request.to_lang)
        elif request.engine == "baidu":
            result = await baidu_translate(request.text, request.from_lang, request.to_lang)
        else:
            # 默认 MyMemory（免费，无需 API Key）
            result = await mymemory_translate(request.text, request.from_lang, request.to_lang)

        return TranslateResponse(
            source_text=request.text,
            translated_text=result["translated"],
            from_lang=request.from_lang,
            to_lang=request.to_lang,
            engine=result["engine"]
        )

    except HTTPException:
        raise
    except Exception as e:
        raise HTTPException(500, f"翻译服务异常: {str(e)}")
