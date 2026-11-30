# Hoshinoumi Qt 桌面客户端

当前版本：**v35.11.0.5 · 设置 / 后端地址 / Windows DPAPI 密钥保护**

定位：Qt 6 + QML + C++20 原生桌面壳。不是 WebView，不复制 Vue 页面。

## 已实现

```text
Qt 6 / CMake / Ninja 工程（Qt 6.11.2 MinGW 已编译通过）
无边框窗口 + 自定义标题栏 + 窗口控制
会话 / 聊天 / 上下文 / 导航四区
左右两条竖向 SplitView（左侧栏、上下文栏）
标题栏设备后端状态 / 延迟 / base URL
设备 ID 持久化（JSON settings）
设备 profile：platform / device_name / qt_version / supports
GET /healthz 健康探测（15 秒）
client_profile.json 本地能力文件
QQ + 密码登录 / POST /api/login
access + refresh token 持久化 / 冷启动恢复
401 自动 refresh / refresh 失败回登录
首次设置 setup code 输入
退出登录
SSE /events 实时通道（DeliveryHub endpoint）
主动消息站内 toast
QML smoke preview（PySide6）
```

## 目录

```text
clients/qt/
├─ CMakeLists.txt
├─ CMakePresets.json          Qt 6.11.2 MinGW 预设
├─ src/main.cpp
├─ src/app_controller.h/.cpp  窗口 / 设备 / healthz / login / token
├─ qml/Main.qml
├─ qml/components/
│  ├─ LoginOverlay.qml
│  ├─ TitleBar.qml
│  ├─ MenuBarStrip.qml
│  ├─ SplitHandle.qml
│  ├─ NavRail.qml
│  ├─ ConversationPane.qml
│  ├─ ChatPane.qml
│  ├─ ContextPane.qml
│  └─ AgentRunPane.qml
└─ tools/qml_preview.py
```

## 构建（当前机器）

Qt：`D:\path\QT\6.11.2\mingw_64`
编译器：`D:\path\QT\Tools\mingw1310_64`
CMake preset 已写入 `CMakePresets.json`。

```powershell
cmake --preset windows-mingw-qt -S clients/qt
cmake --build clients/qt/build-mingw
clients/qt/build-mingw/hoshinoumi-qt.exe
```

如果从 IDE（CLion / Qt Creator）打开：

```text
打开 clients/qt/CMakeLists.txt
选择 CMakePresets.json 的 windows-mingw-qt
重新加载 CMake 项目
```

`compile_commands.json` 已生成在 `clients/qt/build-mingw/`，C++ 头文件跳转/补全即可正常解析。

`build-mingw/` 已在 `.gitignore` 中，不提交构建产物。

## 登录

首次启动显示登录层：

```text
后端地址
QQ
密码（至少 8 位）
```

登录成功后会：

```text
保存 access token + QQ + device_id
隐藏登录层
标题栏显示已连接 / 延迟
```

冷启动时用已保存 token 请求 `/api/status`：

```text
2xx  -> 直接进入主界面
401/403 -> 清理 token，回到登录层
```

本地设置文件优先写到：

```text
QStandardPaths::AppConfigLocation/settings.ini
```

若该目录不可写，回退：

```text
<exe目录>/data/settings.ini
临时目录/hoshinoumi-qt-settings.ini
```

access / refresh token 在 Windows 上使用 **DPAPI（当前用户）** 加密后写入 JSON：

```text
dpapi:....
```

旧版明文 token 会在启动时自动迁移为 DPAPI；Linux 密钥环（libsecret）留到 v35.11.0.5 之后。

设置入口：标题栏“设置”，可修改后端地址、看设备 ID / 实时状态 / 密钥后端、刷新状态、退出登录、保存。修改后端地址会清除 token 并要求重新登录。

## 开发冒烟参数

```powershell
# 自动登录并截图（仅本地调试）
hoshinoumi-qt.exe --login-smoke <QQ> <密码> --screenshot clients/qt/tmp/login.png

# 已验证持久化后，不带参数启动会自动恢复会话
hoshinoumi-qt.exe
```

不要在公开日志/视频里带真实密码。

## QML 预览（无需 C++ 编译）

当前机器 `.venv` 已有 PySide6，可直接加载同一套 QML：

```powershell
.venv\Scripts\python.exe clients/qt/tools/qml_preview.py
```

登录层预览：

```powershell
$env:QT_PREVIEW_LOGIN = "1"
.venv\Scripts\python.exe clients/qt/tools/qml_preview.py
```

输出：`clients/qt/tmp/qt-skeleton.png`

这只是 QML 布局冒烟，不是正式客户端。

## 本版边界

```text
已完成：窗口 / 设备 profile / healthz / 登录 / token / 冷启动恢复
未接：注册 setup flow 的自动建号（只支持已建用户的 setup code）/ 聊天 / 记忆 / 存钱 / 系统通知 / Linux libsecret
聊天、会话内容是设计占位，不伪造后端成功
状态卡拖出、新建聊天弹窗、SSE 属后续 Q2/Q7
```

设计基准：[docs/design/qt/v1/preview.html](../../docs/design/qt/v1/preview.html)
开发计划：[docs/versions/v35.11.md](../../docs/versions/v35.11.md)
