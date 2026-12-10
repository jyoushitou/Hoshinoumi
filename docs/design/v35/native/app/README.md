# 原生客户端截图（v35.14 骨架）

> 工程：`clients/android-native`（Compose，按 `docs/design/hyperos/v1` 实现）
> 设备：Android 17 模拟器 · 1080×1920 @420dpi
> APK：`clients/android-native/app/build/outputs/apk/debug/app-debug.apk`（12.9 MB）

| 页面 | 截图 | 说明 |
|---|---|---|
| 首页 | ![home](app/home.png) | 问候 + hero + 继续聊天 + 六宫格 + 今天 + 待办 + 考试 |
| 天气 | ![weather](app/weather.png) | 整屏天空 + 大温度 + 三日预报 + 逐小时曲线 + 指标卡 |
| 生活 | ![life](app/life.png) | hub 页：存钱 / 周计划 / 天气 / 信息 / 热量 |
| 工具 | ![tools](app/tools.png) | hub 页：命令 / 插件 / 下载 / 定时 / 日志 |

## 已实现（骨架）

```text
主题      颜色 / 圆角 / 字号 token（对齐 SPEC.md）
导航      NavHost + 24 条路由 + 底部 5 项 dock
首页      完整布局（含待办、考试条、六宫格）
天气页    完整布局（渐变天空、曲线、指标六宫格、生活建议）
一级页    陪伴 / 生活 / 工具 / 我的（hero + 2 列入口 + 最近列表）
二级页    20+ 个占位页（统一 PlaceholderScreen：标题 + 待实现说明 + 状态占位）
```

## 待接

```text
Proto 客户端 / HTTP API      聊天、记忆、周计划、存钱
QQ 头像（qlogo）              头像占位 → AsyncImage
悬浮窗 Service                悬浮球 / 灵动岛
深色模式 / 平板双栏             v35.14 / v35.15 排期
```
