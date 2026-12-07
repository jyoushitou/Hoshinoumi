# Qt 客户端发布检查

## Windows 便携包

```powershell
.\clients\qt\packaging\windowsuild-portable.ps1
```

输出：

```text
clients/qt/dist/Hoshinoumi-Qt-35.13.4.1-win64.zip
```

脚本执行：

```text
cmake --build clients/qt/build-mingw
windeployqt --release --no-translations
复制 share-helper.exe
Compress-Archive
```

## 验收

```text
登录 / 冷启动 token
Chat 发送与历史
记忆 / 关系 / 存钱 / 周计划 / 人设 / 命令 / 定时 / 日志 / 设置 / 文件
独立聊天窗 / 状态悬浮窗
紧凑模式 / 置顶
首帧日志 [qt] first frame
```

## 无障碍

```text
导航分组、登录按钮/输入框、人设操作按钮、文件上传
均设置 Accessible.name
```

## 已知限制

```text
Qt 包不含 Qt 安装器；发布为 zip
Windows 安装器/签名未接
Linux deb/rpm/AppImage 需在 Linux 机器产出
```
