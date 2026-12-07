# Linux（X11 / Wayland）构建与运行

状态：v35.13.3.0 代码层支持已加，尚未在 Linux 真机验收。

## 依赖

```bash
# Debian / Ubuntu
sudo apt install build-essential cmake ninja-build protobuf-compiler libprotobuf-dev \
  qt6-base-dev qt6-declarative-dev qt6-multimedia-dev qt6-svg-dev \
  qml6-module-qtquick qml6-module-qtquick-controls qml6-module-qtquick-layouts \
  libxcb-cursor0
```

CommonNet 由 vcpkg / Conan 提供，需要能 `find_package(jyoushitou-commonnet CONFIG REQUIRED)`。

## 构建

```bash
cmake -S clients/qt -B clients/qt/build-linux -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_PREFIX_PATH=/usr/lib/x86_64-linux-gnu/cmake
cmake --build clients/qt/build-linux
```

## 启动

```bash
# Wayland（默认）
./clients/qt/build-linux/hoshinoumi-qt

# 强制 X11
QT_QPA_PLATFORM=xcb ./clients/qt/build-linux/hoshinoumi-qt

# 强制 Wayland
QT_QPA_PLATFORM=wayland ./clients/qt/build-linux/hoshinoumi-qt
```

## HiDPI / 多显示器

- Qt 6 默认启用高 DPI 缩放；客户端设置 `PassThrough` 舍入策略，支持 125% / 150% 等分数缩放。
- 窗口位置会写入 `window/geometry`，下次启动恢复；如果保存位置不在任何屏幕内，会移回主屏中心。
- 设置页显示当前屏幕名、分辨率、DPR、显示服务器（xcb / wayland）。
- Wayland 下窗口绝对坐标受 compositor 限制，恢复位置可能被忽略。

## Portal / 密钥环 / 单实例

- 文件选择使用 Qt 6 FileDialog；Wayland 下由 xdg-desktop-portal 提供原生文件选择器。缺少 portal 时退回 Qt 对话框。
- token 优先写入 Secret Service：安装 `secret-tool`（libsecret-tools）后保存为 `keyring:<id>`；未安装时退回本地 Base64 文件。
- 单实例：`$TMPDIR/hoshinoumi-qt.lock` + `hoshinoumi-qt-single` 本地 socket；第二次启动会唤起已有窗口并退出。
- 设置页会显示当前密钥后端（DPAPI / Linux Secret Service / 文件 Base64）。

## 打包

deb / rpm：

```bash
./clients/qt/packaging/linux/build-deb-rpm.sh
```

输出在 `clients/qt/build-linux/*.deb`、`*.rpm`。使用 CPack，依赖由 `shlibdeps` / RPM autoreq 自动补。

AppImage：

```bash
export APPIMAGETOOL=/path/to/appimagetool
./clients/qt/packaging/linux/build-appimage.sh
```

输出 `clients/qt/build-linux/Hoshinoumi-x86_64.AppImage`。AppImage 需要 `appimagetool`，脚本不会自动下载。

## 说明

- Wayland 下窗口拖动依赖 `QWindow::startSystemMove()`，由 compositor 决定；不支持的 compositor 需要鼠标按住标题栏移动。
- Wayland 无全局窗口坐标，悬浮窗的绝对定位可能受 compositor 限制。
- 开机自启写 XDG autostart：`~/.config/autostart/hoshinoumi-qt.desktop`。
- 托盘需要桌面环境支持 StatusNotifier / AppIndicator；无托盘时窗口仍可用，状态会写 `trayAvailable=false`。
- 系统通知走 `org.freedesktop.Notifications` D-Bus；没有通知服务时回退托盘气泡。
- 后续 v35.13.3.2 补托盘 / XDG 自启 / D-Bus 通知（代码已加，待真机），v35.13.3.3 补 Portal 文件选择 / 密钥环 / 单实例，v35.13.3.4 补 AppImage / deb / rpm。
