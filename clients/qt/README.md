# Hoshinoumi Qt 桌面客户端

当前版本：**v35.11.0.1 · 骨架**

定位：Qt 6 + QML + C++20 原生桌面壳。不是 WebView，不复制 Vue 页面。

## 已实现

```text
Qt 6 / CMake 工程
无边框窗口 + 自定义标题栏 + 窗口控制
会话 / 聊天 / 上下文 / 导航四区
左右两条竖向 SplitView（左侧栏、上下文栏）
标题栏设备后端状态 / 延迟 / base URL
设备 ID 持久化（QSettings）
设备 profile：platform / device_name / qt_version / supports
GET /healthz 健康探测（15 秒）
client_profile.json 本地能力文件
QML smoke preview（PySide6）
```

## 目录

```text
clients/qt/
├─ CMakeLists.txt
├─ src/main.cpp
├─ src/app_controller.h/.cpp
├─ qml/Main.qml
├─ qml/components/
│  ├─ TitleBar.qml
│  ├─ MenuBarStrip.qml
│  ├─ SplitHandle.qml
│  ├─ NavRail.qml
│  ├─ ConversationPane.qml
│  ├─ ChatPane.qml
│  └─ ContextPane.qml
└─ tools/qml_preview.py
```

## 构建

要求 Qt 6.5+（Quick / QuickControls2 / Network / Qml）。

```powershell
cmake -S clients/qt -B clients/qt/build -DCMAKE_PREFIX_PATH=D:\Qt\6.8.0\msvc2022_64
cmake --build clients/qt/build --config Release
clients/qt/build/Release/hoshinoumi-qt.exe
```

Windows 无控制台窗口；调试时可临时去掉 `WIN32_EXECUTABLE`。

## QML 预览（无需 C++ 编译）

当前机器 `.venv` 已有 PySide6，可直接加载同一套 QML：

```powershell
$env:QT_QPA_PLATFORM = "offscreen"
$env:QSG_RHI_BACKEND = "software"
.venv\Scripts\python.exe clients/qt/tools/qml_preview.py
```

输出：`clients/qt/tmp/qt-skeleton.png`

这只验证 QML 布局，不是正式客户端，也不代表 C++ 已编译。

## 本版边界

```text
只做骨架和窗口/设备 profile/健康探测
不接登录、聊天、记忆、存钱等业务 API
聊天/会话内容是设计占位，不伪造后端成功
状态卡拖出、新建聊天弹窗、SSE 属后续 Q2/Q7
```

设计基准：[docs/design/qt/v1/preview.html](../../docs/design/qt/v1/preview.html)
开发计划：[docs/versions/v35.11.md](../../docs/versions/v35.11.md)

## 当前环境说明

当前机器没有完整 Qt 6 C++ SDK（`D:\app\Qt` 为空），因此本轮只完成 QML smoke 验证；
`cmake` 构建需要在安装 Qt 6.5+ 后执行。不能把 PySide6 预览当成正式 Qt 构建通过。
