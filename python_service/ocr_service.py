"""
SnapX OCR 识别服务
基于 EasyOCR 的文字检测与识别
"""

import time
import base64
import traceback
import numpy as np
import cv2
from fastapi import APIRouter, HTTPException
from pydantic import BaseModel

router = APIRouter()

# 延迟加载 EasyOCR（避免导入时间过长）
_ocr_reader = None


def get_ocr_reader():
    global _ocr_reader
    if _ocr_reader is None:
        import easyocr
        from config import OCR_CONFIG
        _ocr_reader = easyocr.Reader(**OCR_CONFIG)
    return _ocr_reader


class OCRRequest(BaseModel):
    image_base64: str                     # base64 编码的 PNG/JPG 图片
    region: dict | None = None            # 可选裁剪区域 {x, y, w, h}


class TextBlock(BaseModel):
    text: str
    bbox: list                           # [[x1,y1],[x2,y2],[x3,y3],[x4,y4]]
    confidence: float


class OCRResponse(BaseModel):
    blocks: list[TextBlock] = []
    full_text: str = ""
    elapsed_ms: float = 0.0


@router.post("/ocr/recognize", response_model=OCRResponse)
async def recognize(request: OCRRequest):
    """
    OCR 文字识别接口
    """
    t_start = time.time()

    try:
        # 解码 base64 图片
        img_data = base64.b64decode(request.image_base64)
        nparr = np.frombuffer(img_data, np.uint8)
        img = cv2.imdecode(nparr, cv2.IMREAD_COLOR)

        if img is None:
            raise HTTPException(400, "无法解码图片数据")

        # 裁剪指定区域
        if request.region:
            r = request.region
            h, w = img.shape[:2]
            x = max(0, r.get("x", 0))
            y = max(0, r.get("y", 0))
            rw = min(r.get("w", w), w - x)
            rh = min(r.get("h", h), h - y)
            img = img[y:y+rh, x:x+rw]

        if img.size == 0:
            raise HTTPException(400, "裁剪区域无效")

        # EasyOCR 识别
        reader = get_ocr_reader()
        result = reader.readtext(img)

        # 构造响应
        blocks = []
        full_parts = []

        for (bbox, text, confidence) in result:
            # EasyOCR bbox 格式: [[x1,y1],[x2,y2],[x3,y3],[x4,y4]]
            bbox_list = []
            for point in bbox:
                if hasattr(point, 'tolist'):
                    bbox_list.append(point.tolist())
                elif isinstance(point, (list, tuple)):
                    bbox_list.append([float(point[0]), float(point[1])])
                else:
                    bbox_list.append([float(point[0]), float(point[1])])

            blocks.append(TextBlock(
                text=str(text) if text else "",
                bbox=bbox_list,
                confidence=round(float(confidence), 4)
            ))
            full_parts.append(str(text) if text else "")

        elapsed = (time.time() - t_start) * 1000

        return OCRResponse(
            blocks=blocks,
            full_text="".join(full_parts),
            elapsed_ms=round(elapsed, 1)
        )

    except HTTPException:
        raise
    except Exception as e:
        traceback.print_exc()
        raise HTTPException(500, f"OCR 识别失败: {str(e)}")
