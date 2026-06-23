# 截屏工具 - 开发设计文档

## 一、项目概述

### 1.1 项目名称
**SnapX** —— 全功能截屏标注工具

### 1.2 项目目标
开发一款 Windows 平台下的桌面截屏工具，支持截屏、贴图、画线标注、文字添加、OCR 文字识别与翻译等核心功能。

### 1.3 技术栈

| 层级 | 技术 | 说明 |
|------|------|------|
| UI 框架 | Qt 6.x (C++17) | 主程序 GUI，截屏交互，标注画布 |
| 截屏能力 | Qt + Windows API | 全屏/区域/窗口截屏 |
| OCR 服务 | Python (FastAPI) | 提供 OCR 识别接口 |
| 翻译服务 | Python (FastAPI) | 提供翻译接口 |
| 进程通信 | HTTP (localhost) | C++ 客户端 ↔ Python 服务端 |
| OCR 引擎 | PaddleOCR / Tesseract | 中文识别能力 |
| 翻译引擎 | 百度翻译 API / 有道 API | 多语言翻译 |
| 图像处理 | OpenCV | 截图后处理与 OCR 预处理 |
| 打包部署 | NSIS / WiX Toolset | Windows 安装包 |

---

## 二、系统架构

### 2.1 整体架构图

```
┌─────────────────────────────────────────────────────────┐
│                     SnapX 主程序 (Qt/C++)                │
│                                                         │
│  ┌──────────┐  ┌──────────┐  ┌──────────┐  ┌─────────┐ │
│  │ 截屏模块  │  │ 贴图模块  │  │ 标注模块  │  │ 设置模块 │ │
│  └────┬─────┘  └────┬─────┘  └────┬─────┘  └────┬────┘ │
│       │              │              │             │      │
│  ┌────┴──────────────┴──────────────┴─────────────┴───┐ │
│  │                  核心框架层                          │ │
│  │  ┌─────────┐  ┌──────────┐  ┌──────────────────┐  │ │
│  │  │ 全局热键 │  │ 系统托盘  │  │ HTTP Client (IPC)│  │ │
│  │  └─────────┘  └──────────┘  └────────┬─────────┘  │ │
│  └──────────────────────────────────────┼────────────┘ │
└─────────────────────────────────────────┼──────────────┘
                                          │ HTTP (localhost:19528)
┌─────────────────────────────────────────┼──────────────┐
│               Python 服务进程            │               │
│  ┌──────────────────┐  ┌───────────────┴────────────┐ │
│  │   OCR 识别引擎    │  │      翻译引擎               │ │
│  │  (PaddleOCR)     │  │  (百度/有道 API)           │ │
│  └──────────────────┘  └────────────────────────────┘ │
│          FastAPI REST Server (:19528)                  │
└───────────────────────────────────────────────────────┘
```

### 2.2 模块依赖关系

```
全局热键 → 触发 → 截屏模块 → 产生 → 截图数据
                                      │
                    ┌─────────────────┼─────────────────┐
                    ↓                 ↓                   ↓
               贴图模块          标注模块            OCR/翻译模块
              （悬浮窗口）    （画线/矩形/文字）    （调用Python服务）
```

---

## 三、功能模块详细设计

### 3.1 截屏模块 (CaptureModule)

#### 3.1.1 功能描述
- 全局热键触发截屏
- 支持全屏截图、区域截图、窗口截图三种模式
- 截屏时显示遮罩层，鼠标拖动选择区域
- 实时显示选区尺寸（像素）
- 支持截图后直接进入标注模式
- 截图结果保存到剪贴板

#### 3.1.2 核心类设计

```cpp
// CaptureScreen  ——  全屏遮罩 + 选区交互
class CaptureScreen : public QWidget {
public:
    enum Mode { FullScreen, Region, Window };

    void startCapture(Mode mode);
    QPixmap getCapturedPixmap() const;

signals:
    void captureFinished(const QPixmap& pixmap);
    void captureCancelled();

private:
    void paintEvent(QPaintEvent*) override;       // 绘制半透明遮罩和选区边框
    void mousePressEvent(QMouseEvent*) override;
    void mouseMoveEvent(QMouseEvent*) override;
    void mouseReleaseEvent(QMouseEvent*) override;
    void keyPressEvent(QKeyEvent*) override;      // ESC 取消, Enter 确认

    QRect m_selectionRect;
    bool m_isSelecting = false;
    Mode m_mode = Region;
};
```

#### 3.1.3 交互流程

```
用户按下热键 (Ctrl+Shift+X)
       │
       ▼
全屏截图并缓存 → 显示全屏遮罩层 (半透明黑色)
       │
       ▼
用户拖动鼠标选择区域 → 选区显示为清晰区域 + 尺寸标签
       │
       ├── Enter / 双击 → 确认截图 → 弹出标注工具栏
       ├── ESC          → 取消截图
       └── Ctrl+C       → 直接复制到剪贴板
```

---

### 3.2 贴图模块 (PinModule)

#### 3.2.1 功能描述
- 将截图以无边框置顶窗口形式显示在屏幕上
- 支持多张贴图同时存在
- 贴图支持缩放、拖动、关闭
- 贴图可右键进行复制、保存、标注

#### 3.2.2 核心类设计

```cpp
// PinWindow  ——  单张贴图窗口
class PinWindow : public QWidget {
public:
    explicit PinWindow(const QPixmap& pixmap, QWidget* parent = nullptr);

    void setPixmap(const QPixmap& pixmap);
    void setOpacity(qreal opacity);

protected:
    void paintEvent(QPaintEvent*) override;
    void mousePressEvent(QMouseEvent*) override;
    void mouseMoveEvent(QMouseEvent*) override;
    void mouseDoubleClickEvent(QMouseEvent*) override;
    void wheelEvent(QWheelEvent*) override;         // 滚轮缩放
    void contextMenuEvent(QContextMenuEvent*) override;

private:
    QPixmap m_pixmap;
    qreal m_scaleFactor = 1.0;
    QPoint m_dragStartPos;
};

// PinManager  ——  贴图管理器
class PinManager : public QObject {
public:
    PinWindow* createPin(const QPixmap& pixmap);
    void closeAll();
    QList<PinWindow*> activePins() const;

private:
    QList<PinWindow*> m_pins;
};
```

#### 3.2.3 窗口属性设置

```cpp
// 关键窗口标志
setWindowFlags(Qt::FramelessWindowHint |       // 无边框
               Qt::WindowStaysOnTopHint |       // 置顶
               Qt::Tool |                       // 不在任务栏显示
               Qt::SubWindow);                  // 子窗口特性
setAttribute(Qt::WA_TranslucentBackground);     // 半透明背景
setAttribute(Qt::WA_DeleteOnClose);             // 关闭时自动销毁
```

---

### 3.3 标注模块 (AnnotationModule)

#### 3.3.1 功能描述
- 在截图上进行标注：矩形框、椭圆框、箭头、画笔涂鸦、文字
- 支持撤销/重做
- 颜色、线宽可选择
- 文字支持字体、大小、颜色设置
- 标注结果可导出为带标注层的图片

#### 3.3.2 标注元素类层次

```cpp
// 标注元素基类
class AnnotationItem {
public:
    virtual ~AnnotationItem() = default;
    virtual void paint(QPainter* painter) = 0;
    virtual QRect boundingRect() const = 0;
    virtual bool contains(const QPointF& point) const = 0;
    virtual void moveBy(const QPointF& delta) = 0;

    // 序列化 / 反序列化
    virtual QJsonObject toJson() const = 0;
    virtual void fromJson(const QJsonObject& json) = 0;

    QColor color;
    int lineWidth = 2;
};

// 矩形
class RectItem : public AnnotationItem { ... };

// 椭圆
class EllipseItem : public AnnotationItem { ... };

// 箭头
class ArrowItem : public AnnotationItem { ... };

// 画笔（自由线条）
class PenItem : public AnnotationItem {
    QList<QPointF> points;
};

// 文字
class TextItem : public AnnotationItem {
    QString text;
    QFont font;
};
```

#### 3.3.3 标注画布

```cpp
class AnnotationCanvas : public QGraphicsView {
public:
    void setImage(const QPixmap& pixmap);
    QPixmap renderAnnotatedImage() const;

    // 工具切换
    enum Tool { Select, Rect, Ellipse, Arrow, Pen, Text };
    void setCurrentTool(Tool tool);

    // 撤销/重做
    void undo();
    void redo();

    void setPenColor(const QColor& color);
    void setPenWidth(int width);

signals:
    void toolChanged(Tool tool);

private:
    QGraphicsScene* m_scene;
    QUndoStack* m_undoStack;
    Tool m_currentTool = Select;
};
```

#### 3.3.4 标注工具栏设计

```
┌─────────────────────────────────────────────────────────┐
│  [选择] [矩形] [椭圆] [箭头] [画笔] [文字] │ [撤销][重做] │ [颜色] [线宽] │ [✓完成] [✕取消] │
└─────────────────────────────────────────────────────────┘
```

---

### 3.4 OCR 识别模块 (OCRModule)

#### 3.4.1 功能描述
- 对截图区域进行文字识别
- 返回识别文字内容和位置信息
- 支持中英文混合识别
- 识别结果显示为可选择文本

#### 3.4.2 C++ 端设计

```cpp
class OCRClient : public QObject {
public:
    explicit OCRClient(const QString& serverUrl = "http://localhost:19528");

    // 异步 OCR 识别
    void recognize(const QImage& image, const QRect& region);

signals:
    void recognitionFinished(const OCRResult& result);
    void recognitionFailed(const QString& error);

private:
    QNetworkAccessManager* m_networkManager;
    QString m_serverUrl;
};

struct OCRResult {
    struct TextBlock {
        QString text;
        QRectF boundingBox;
        double confidence;
    };
    QVector<TextBlock> blocks;
    QString fullText() const;  // 拼接全部文本
};
```

#### 3.4.3 Python 端设计

```python
# ocr_service.py
import numpy as np
from fastapi import FastAPI, HTTPException
from pydantic import BaseModel
from paddleocr import PaddleOCR
import base64
import cv2

app = FastAPI()
ocr_engine = PaddleOCR(use_angle_cls=True, lang='ch', use_gpu=True)


class OCRRequest(BaseModel):
    image_base64: str       # base64 编码的图片
    region: dict = None     # 可选：{x, y, w, h} 指定区域


class OCRResponse(BaseModel):
    blocks: list            # 识别文本块列表
    full_text: str          # 完整文本
    elapsed_ms: float       # 耗时


@app.post("/ocr/recognize")
async def recognize(request: OCRRequest):
    # 解码图片
    img_data = base64.b64decode(request.image_base64)
    nparr = np.frombuffer(img_data, np.uint8)
    img = cv2.imdecode(nparr, cv2.IMREAD_COLOR)

    # 裁剪区域（如果指定）
    if request.region:
        r = request.region
        img = img[r['y']:r['y']+r['h'], r['x']:r['x']+r['w']]

    # OCR 识别
    results = ocr_engine.ocr(img, cls=True)

    # 构造响应
    blocks = []
    full_parts = []
    for line in results[0]:
        bbox, (text, confidence) = line
        blocks.append({
            "text": text,
            "bbox": bbox,
            "confidence": round(confidence, 4)
        })
        full_parts.append(text)

    return OCRResponse(
        blocks=blocks,
        full_text=''.join(full_parts),
        elapsed_ms=0.0
    )
```

---

### 3.5 翻译模块 (TranslateModule)

#### 3.5.1 功能描述
- 对截图中识别的文字进行翻译
- 支持中→英、英→中、日→中等多种语言对
- 翻译结果可覆盖显示在原图文字位置
- 支持多种翻译引擎切换

#### 3.5.2 架构设计

```cpp
// 翻译请求
class TranslateClient : public QObject {
public:
    void translate(const QString& text,
                   const QString& fromLang = "auto",
                   const QString& toLang = "zh");

signals:
    void translationFinished(const QString& source,
                             const QString& translated);
    void translationFailed(const QString& error);
};
```

#### 3.5.3 Python 端翻译服务

```python
# translate_service.py
from fastapi import FastAPI
from pydantic import BaseModel
import httpx

app = FastAPI()


class TranslateRequest(BaseModel):
    text: str
    from_lang: str = "auto"
    to_lang: str = "zh"
    engine: str = "baidu"   # baidu | youdao | google


class TranslateResponse(BaseModel):
    source_text: str
    translated_text: str
    from_lang: str
    to_lang: str
    engine: str


# 百度翻译 API 示例
BAIDU_APP_ID = "your_app_id"
BAIDU_SECRET_KEY = "your_secret_key"


@app.post("/translate")
async def translate(request: TranslateRequest):
    if request.engine == "baidu":
        result = await baidu_translate(
            request.text, request.from_lang, request.to_lang
        )
    elif request.engine == "youdao":
        result = await youdao_translate(
            request.text, request.from_lang, request.to_lang
        )
    else:
        raise HTTPException(400, "Unsupported engine")

    return TranslateResponse(
        source_text=request.text,
        translated_text=result["translated"],
        from_lang=request.from_lang,
        to_lang=request.to_lang,
        engine=request.engine
    )
```

---

### 3.6 全局热键模块 (HotkeyModule)

```cpp
class GlobalHotkeyManager : public QObject {
public:
    static GlobalHotkeyManager* instance();

    // 注册全局热键
    bool registerHotkey(const QString& id,
                        Qt::KeyboardModifiers modifiers,
                        Qt::Key key);

    // 注销热键
    void unregisterHotkey(const QString& id);

signals:
    void hotkeyActivated(const QString& id);

private:
    // Windows 原生热键注册（RegisterHotKey API）
    bool nativeRegister(unsigned int id, UINT modifiers, UINT vk);
    bool nativeEventFilter(void* msg);

    QHash<QString, unsigned int> m_hotkeyIds;
    unsigned int m_nextId = 1;
};
```

**默认热键方案：**
| 功能 | 快捷键 |
|------|--------|
| 区域截图 | `Ctrl + Shift + X` |
| 全屏截图 | `Ctrl + Shift + A` |
| 窗口截图 | `Ctrl + Shift + W` |
| OCR 识别 | `Ctrl + Shift + O` |
| 贴图 | `Ctrl + Shift + P` |

---

### 3.7 系统托盘模块 (TrayModule)

```cpp
class SystemTray : public QObject {
public:
    void init();
    void showNotification(const QString& title, const QString& message);

private:
    QSystemTrayIcon* m_trayIcon;
    QMenu* m_trayMenu;

    // 托盘菜单
    //   ├── 截图
    //   │    ├── 区域截图
    //   │    ├── 全屏截图
    //   │    └── 窗口截图
    //   ├── 显示贴图 (N)
    //   ├── 设置
    //   ├── ──────────
    //   └── 退出
};
```

---

## 四、进程间通信协议 (IPC)

### 4.1 REST API 设计

**Base URL:** `http://localhost:19528`

| 方法 | 路径 | 说明 |
|------|------|------|
| `GET` | `/health` | 健康检查 |
| `POST` | `/ocr/recognize` | OCR 识别 |
| `POST` | `/translate` | 翻译 |
| `POST` | `/shutdown` | 关闭服务 |

### 4.2 服务生命周期管理

```cpp
class PythonServiceManager : public QObject {
public:
    void startService();            // 启动 Python 服务
    void stopService();             // 停止 Python 服务
    bool isRunning() const;

signals:
    void serviceReady();            // 服务就绪
    void serviceStopped();

private:
    QProcess* m_pythonProcess;
    QTimer* m_healthCheckTimer;    // 定期健康检查

    void onHealthCheckTimeout();
};
```

**启动流程：**
```
Qt 主程序启动
    │
    ├── 检查 Python 环境 (是否安装, 依赖是否完整)
    │
    ├── QProcess 启动 python ocr_service.py
    │
    ├── 轮询 GET /health 直到返回 200
    │
    └── 服务就绪 → 设置 m_serviceReady = true
```

---

## 五、目录结构

```
screenshot/
├── CMakeLists.txt                    # CMake 构建配置
├── README.md
├── DEVELOPMENT_DOC.md
│
├── src/                              # C++ 源码
│   ├── main.cpp                      # 程序入口
│   ├── app/
│   │   ├── Application.h/cpp         # QApplication 子类，应用级初始化
│   │   └── Config.h/cpp              # 配置管理（QSettings）
│   │
│   ├── capture/
│   │   ├── CaptureScreen.h/cpp       # 截屏遮罩窗口
│   │   ├── ScreenGrabber.h/cpp       # 屏幕截取工具类
│   │   └── CaptureToolbar.h/cpp      # 截屏后的快捷工具栏
│   │
│   ├── pin/
│   │   ├── PinWindow.h/cpp           # 贴图窗口
│   │   └── PinManager.h/cpp          # 贴图管理器
│   │
│   ├── annotation/
│   │   ├── AnnotationCanvas.h/cpp    # 标注画布（QGraphicsView）
│   │   ├── AnnotationToolbar.h/cpp   # 标注工具栏
│   │   ├── items/
│   │   │   ├── AnnotationItem.h      # 标注基类
│   │   │   ├── RectItem.h/cpp
│   │   │   ├── EllipseItem.h/cpp
│   │   │   ├── ArrowItem.h/cpp
│   │   │   ├── PenItem.h/cpp
│   │   │   └── TextItem.h/cpp
│   │   └── commands/
│   │       ├── AddItemCommand.h/cpp  # 添加标注（撤销命令）
│   │       └── MoveItemCommand.h/cpp # 移动标注（撤销命令）
│   │
│   ├── ocr/
│   │   ├── OCRClient.h/cpp           # OCR HTTP 客户端
│   │   └── OCRResultDialog.h/cpp     # OCR 结果展示窗口
│   │
│   ├── translate/
│   │   └── TranslateClient.h/cpp     # 翻译 HTTP 客户端
│   │
│   ├── service/
│   │   └── PythonServiceManager.h/cpp # Python 服务进程管理
│   │
│   ├── hotkey/
│   │   └── GlobalHotkeyManager.h/cpp # 全局热键管理
│   │
│   ├── tray/
│   │   └── SystemTray.h/cpp          # 系统托盘
│   │
│   └── utils/
│       ├── ImageUtil.h/cpp           # 图像工具（裁剪、缩放、base64）
│       └── ScreenUtil.h/cpp          # 屏幕信息工具
│
├── python_service/                   # Python 服务
│   ├── requirements.txt
│   ├── main.py                       # 服务入口
│   ├── ocr_service.py                # OCR 服务
│   ├── translate_service.py          # 翻译服务
│   ├── config.py                     # 配置文件（API Key 等）
│   └── utils/
│       └── image_utils.py            # 图像处理工具
│
├── resources/                        # 资源文件
│   ├── icons/                        # 图标
│   │   ├── app.ico
│   │   ├── capture.png
│   │   ├── pin.png
│   │   ├── ocr.png
│   │   └── ...
│   ├── styles/
│   │   └── main.qss                  # 全局样式表
│   └── resources.qrc                 # Qt 资源文件
│
├── tests/                            # 测试（以具体实现为准）
│   ├── CMakeLists.txt
│   └── test_capture.cpp
│
└── scripts/                          # 构建/打包脚本
    ├── build.bat
    ├── package.bat
    └── setup_venv.bat               # Python 虚拟环境初始化
```

---

## 六、开发阶段规划

### 第一阶段：基础框架搭建（约 5 天）
- [ ] CMake 项目结构搭建
- [ ] 系统托盘 + 右键菜单
- [ ] 全局热键注册
- [ ] Python 服务进程管理（启停、健康检查）
- [ ] 基础配置系统

### 第二阶段：截屏核心（约 5 天）
- [ ] 全屏截图 + 选区遮罩交互
- [ ] 区域截图
- [ ] 窗口截图（Windows API 枚举窗口）
- [ ] 截图结果写入剪贴板
- [ ] 截屏后快捷工具栏

### 第三阶段：贴图功能（约 3 天）
- [ ] 贴图窗口（无边框、置顶、可拖动、可缩放）
- [ ] 多贴图管理
- [ ] 贴图右键菜单

### 第四阶段：标注系统（约 7 天）
- [ ] 标注画布（QGraphicsScene/View）
- [ ] 矩形、椭圆、箭头、画笔工具
- [ ] 文字添加工具
- [ ] 撤销/重做（QUndoStack）
- [ ] 标注工具栏
- [ ] 标注导出

### 第五阶段：OCR 集成（约 4 天）
- [ ] Python OCR 服务开发（PaddleOCR）
- [ ] C++ HTTP 客户端（异步请求）
- [ ] OCR 结果展示窗口
- [ ] 截图 → OCR 一键流程

### 第六阶段：翻译集成（约 3 天）
- [ ] Python 翻译服务（百度/有道 API 对接）
- [ ] 翻译结果显示
- [ ] OCR → 翻译联动流程

### 第七阶段：UI/UX 打磨 + 测试 + 打包（约 5 天）
- [ ] QSS 样式美化
- [ ] 交互细节优化
- [ ] 单元测试 & 集成测试
- [ ] NSIS 打包脚本
- [ ] 文档完善

**总计预估：约 32 天**

---

## 七、关键技术决策

### 7.1 为什么选择 PaddleOCR？
- 中文识别准确率高（业界 TOP 级别）
- 开源免费，无 API 调用次数限制
- 支持旋转文字检测（`use_angle_cls=True`）
- GPU 加速推理快（支持 CUDA）

### 7.2 为什么用 HTTP 而不是其他 IPC？
- 跨语言最简单的方案（Python 生态成熟）
- FastAPI 自带 Swagger 文档，调试方便
- 异步支持好（asyncio + httpx）
- 未来可扩展为远程服务（局域网截图共享）

### 7.3 为什么标注用 QGraphicsScene 而不是 QPainter？
- QGraphicsScene 天然支持 item 选择、移动、缩放
- 内置碰撞检测
- QUndoStack 配合 QGraphicsItem 容易实现撤销/重做
- 序列化方便

### 7.4 截图实现方案
- 使用 `QScreen::grabWindow(0)` 获取全屏截图
- 遮罩层使用 `QWidget` + 半透明背景实现
- 选区外区域绘制半透明黑色遮罩（`QPainter::CompositionMode_DestinationOut`）

---

## 八、配置系统设计

```ini
; config.ini
[General]
language=zh-CN
auto_start=false
auto_check_update=true

[Capture]
default_mode=region
copy_to_clipboard=true
show_magnifier=true

[Hotkey]
capture_region=Ctrl+Shift+X
capture_full=Ctrl+Shift+A
capture_window=Ctrl+Shift+W
ocr=Ctrl+Shift+O
pin=Ctrl+Shift+P

[OCR]
server_port=19528
engine=paddleocr
language=ch

[Translate]
engine=baidu
from_lang=auto
to_lang=zh
baidu_app_id=
baidu_secret_key=
```

---

## 九、技术决策确认（已确认）

| # | 问题 | 决策 |
|---|------|------|
| 1 | OCR 引擎 | ✅ PaddleOCR（离线，中文强） |
| 2 | 翻译引擎 | ✅ 有道 API 为主，支持自定义切换 |
| 3 | GIF 录制 | ❌ 不需要 |
| 4 | 云端图床 | ❌ 不需要 |
| 5 | Python 分发 | ✅ 打包时嵌入 Python 解释器 |
| 6 | 跨平台 | ✅ 仅 Windows |
| 7 | 多语言 UI | ❌ 不需要 i18n |

---

## 十、附录

### 10.1 第三方依赖清单

**C++ (vcpkg/Conan):**
- Qt 6.x (Widgets, Network, LinguistTools)
- OpenCV (可选，用于图像预处理)

**Python (pip):**
- fastapi, uvicorn
- paddlepaddle-gpu / paddlepaddle (CPU版)
- paddleocr
- httpx
- numpy, opencv-python-headless

### 10.2 开发环境要求

| 工具 | 版本要求 |
|------|---------|
| Visual Studio 2022 | 17.x (MSVC 2022) |
| CMake | 3.21+ |
| Qt 6 | 6.5+ |
| Python | 3.10+ |
| vcpkg | 最新版 |
