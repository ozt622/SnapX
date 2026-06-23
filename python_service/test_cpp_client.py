"""
SnapX C++ 客户端模拟测试
使用 httpx 以与 Qt C++ OCRClient / TranslateClient 相同的方式发送 HTTP 请求
"""

import base64
import httpx
import asyncio
import sys
import os

SERVICE_URL = "http://localhost:19528"


async def test_full_flow():
    """模拟完整 C++ → Python 交互流程"""
    print("=" * 60)
    print("  SnapX C++ 客户端模拟测试")
    print("  模拟 OCRClient / TranslateClient HTTP 调用")
    print("=" * 60)

    async with httpx.AsyncClient() as client:
        # ── 1. 健康检查 ──
        print("\n[1] 健康检查 (PythonServiceManager::onHealthCheck)")
        r = await client.get(f"{SERVICE_URL}/health")
        data = r.json()
        print(f"    响应: {r.status_code} | OCR就绪: {data.get('ocr_ready')} | 加载中: {data.get('ocr_loading')}")
        assert r.status_code == 200

        # ── 2. OCR 识别 (OCRClient::recognize) ──
        print("\n[2] OCR 识别 (OCRClient::recognize → POST /ocr/recognize)")

        # 读取测试图片并 base64 编码（与 C++ ImageUtil::imageToBase64 一致）
        img_path = os.path.join(os.path.dirname(__file__), "test_image.png")
        if not os.path.exists(img_path):
            import test_image_gen
            test_image_gen.create_test_image()

        with open(img_path, "rb") as f:
            img_b64 = base64.b64encode(f.read()).decode()

        payload = {
            "image_base64": img_b64,
            "region": None  # 同 C++ 默认不传 region 时的行为
        }

        try:
            r = await client.post(
                f"{SERVICE_URL}/ocr/recognize",
                json=payload,
                timeout=60.0
            )
            if r.status_code == 200:
                data = r.json()
                print(f"    识别成功 | 耗时: {data['elapsed_ms']}ms | 文字块: {len(data['blocks'])}")
                print(f"    完整文本: \"{data['full_text']}\"")
            else:
                detail = r.json().get("detail", r.text)
                print(f"    识别失败: HTTP {r.status_code}")
                print(f"    原因: {detail[:200]}")
        except httpx.TimeoutException:
            print("    请求超时 - PaddleOCR 模型可能正在首次加载（正常现象）")

        # ── 3. 翻译 (TranslateClient::translate) ──
        print("\n[3] 翻译 (TranslateClient::translate → POST /translate)")

        trans_payload = {
            "text": "Hello World",
            "from_lang": "auto",
            "to_lang": "zh",
            "engine": "youdao"
        }

        r = await client.post(
            f"{SERVICE_URL}/translate",
            json=trans_payload,
            timeout=10.0
        )
        if r.status_code == 200:
            data = r.json()
            print(f"    翻译成功: \"{data['source_text']}\" → \"{data['translated_text']}\"")
        elif r.status_code == 400:
            data = r.json()
            print(f"    需要配置 API Key: {data.get('detail', '')[:100]}")
        else:
            print(f"    翻译失败: HTTP {r.status_code}")

        # ── 4. 关闭服务 (PythonServiceManager::stopService → POST /shutdown) ──
        print("\n[4] 关闭服务 (PythonServiceManager::stopService → POST /shutdown)")
        # 不实际执行关闭，仅展示接口存在
        print("    接口: POST /shutdown (跳过实际执行)")

    print("\n" + "=" * 60)
    print("  C++ 客户端模拟测试完成")
    print("=" * 60)


if __name__ == "__main__":
    asyncio.run(test_full_flow())
