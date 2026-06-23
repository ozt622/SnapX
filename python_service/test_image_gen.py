"""
测试图片生成器 —— 生成包含中英文文字的图片用于 OCR 验证
"""
import cv2
import numpy as np


def create_test_image() -> np.ndarray:
    """生成一张 800x200 的测试图片，包含中英文文字"""
    img = np.ones((200, 800, 3), dtype=np.uint8) * 255

    font = cv2.FONT_HERSHEY_SIMPLEX
    font_chinese = cv2.FONT_HERSHEY_COMPLEX

    # 英文文本
    cv2.putText(img, "Hello SnapX OCR Test", (30, 60), font,
                1.0, (0, 0, 0), 2, cv2.LINE_AA)

    # 中文文本
    cv2.putText(img, "截图工具测试", (30, 120), font_chinese,
                1.5, (0, 0, 0), 2, cv2.LINE_AA)

    # 数字
    cv2.putText(img, "2026-06-17  12345", (30, 170), font,
                0.9, (0, 0, 0), 2, cv2.LINE_AA)

    return img


if __name__ == "__main__":
    img = create_test_image()
    cv2.imwrite("test_image.png", img)
    print("[OK] 测试图片已生成: test_image.png (800x200, 中英文混合)")
