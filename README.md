# SnapX

轻量级 Windows 截图工具，支持 OCR 文字识别与多语言翻译。

## 功能

- **区域截图** — 全局热键（默认 Ctrl+Shift+X）呼出，框选任意区域截图
- **贴图置顶** — 截图后自动悬浮在桌面最顶层，方便对照参考
- **OCR 识别** — 截图文字识别，支持中英文，结果可复制
- **多语翻译** — 百度 / 有道等多引擎翻译，支持中英日韩等语言
- **标注编辑** — 矩形、箭头、画笔、文字等标注工具
- **开机自启** — 设置后自动启动

## 下载

前往 [Releases](../../releases) 页面下载最新版 `SnapX_v*.zip`。

解压到任意目录，双击 `SnapX.exe` 即可运行，无需安装 Python 或任何依赖。

## 构建

### 依赖

- Qt 6.x (with Qt6Widgets, Qt6Network, Qt6Svg)
- CMake 3.16+
- MinGW (mingw1310_64) 或 MSVC
- Python 3.10+（开发时需要，分发包已内嵌）

### 编译

```bash
cmake -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

### 打包

```powershell
# 部署（复制 exe + DLL + Python 运行时 + 依赖 + OCR 模型）
.\scripts\deploy.ps1

# 打包为 ZIP 分发包
.\scripts\package.ps1
```

## 项目结构

```
SnapX/
├── src/                  # C++ 源码
│   ├── app/              # 应用程序入口、配置、设置
│   ├── capture/          # 截图选区、工具栏
│   ├── pin/              # 贴图窗口
│   ├── annotation/       # 标注（箭头、画笔、矩形、文字）
│   ├── ocr/              # OCR 客户端 & 结果窗口
│   ├── translate/        # 翻译客户端
│   ├── service/          # Python 服务进程管理
│   ├── tray/             # 系统托盘
│   ├── hotkey/           # 全局热键
│   └── utils/            # 图像/屏幕工具
├── python_service/       # Python OCR & 翻译后端
├── resources/            # QSS 样式表、Qt 资源
├── scripts/              # 部署 & 打包脚本
└── tests/                # 测试
```

## 许可证

MIT License
