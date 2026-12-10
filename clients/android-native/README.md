# Hoshinoumi · Android 原生客户端（骨架）

> Compose + Material3，按 `docs/design/hyperos/v1` 的设计稿搭的**框架**。
> 现有 `clients/android` 是 Capacitor 套壳，这个工程是 v35.14 起的原生实现。

## 环境

```text
AGP 9.5.3 · Kotlin 2.5.0（compose 插件）· Gradle 9.9.3
compileSdk 37 + compileSdkMinor 1 · minSdk 26 · targetSdk 37
JDK 21（Temurin）
SDK  E:\Develop\AndroidSDK17
```

> AGP 9 内置 Kotlin 支持，**不要**再 apply `org.jetbrains.kotlin.android`。

## 构建

工程没有生成 gradle wrapper（生成时下载发行版会被网络卡住），直接用本机的 Gradle 9.9.3：

```powershell
$env:JAVA_HOME = "C:\Program Files\Eclipse Adoptium\jdk-21.0.13.10002-hotspot"
$gradle = "D:\Desktop\Desktop\develop\NapCat+Pyhon\tmp\android-probe\gradle-9.9.3\bin\gradle.bat"
& $gradle -g "D:\Desktop\Desktop\develop\NapCat+Pyhon\tmp\gradle-home" -p clients\android-native assembleDebug
```

> `-g` 指向已缓存依赖的 GRADLE_USER_HOME；`dl.google.com` 在部分网络会被重置，
> 所以 `settings.gradle.kts` 里优先走阿里云 maven 镜像。

产物：`clients/android-native/app/build/outputs/apk/debug/app-debug.apk`

`local.properties` 里的 `sdk.dir` 不入库；`debug.keystore` 是工程内自带的调试签名（避免依赖 `~/.android`）。

## 目录

```text
app/src/main/java/dev/hoshinoumi/app/
├── MainActivity.kt              EdgeToEdge + NaoTheme + NaoApp
├── data/Demo.kt                 骨架阶段的假数据（后面换 Proto/HTTP）
├── ui/theme/                    Token（Color.kt）· Material3 主题（Theme.kt）
├── ui/components/
│   ├── Brand.kt                 BrandStar（Canvas 画 logo）· 头像 · 卡片 · Hero · NaoLine
│   └── Dock.kt                  底部 5 项玻璃 dock · PageTitle
├── ui/screens/
│   ├── HomeScreen.kt            首页：问候 / hero / 继续聊天 / 六宫格 / 今天 / 待办 / 考试
│   ├── HubScreen.kt             陪伴 / 生活 / 工具 / 我的 的一级页骨架 + 占位页
│   └── WeatherScreen.kt         天气：整屏天空 / 大温度 / 三日 / 逐小时 / 指标 / 生活建议
└── ui/nav/NaoNav.kt             NavHost + 路由常量 + 四个一级页的数据
```

## 对齐设计稿

| 设计稿 | token | 实现 |
|---|---|---|
| 背景 / 表面 | `#F4F6FA` / `#FFFFFF` | `Nao.Bg` / `Nao.Surface` |
| 主色 / 辅助 | `#2563EB` / `#7C3AED` | `Nao.Primary` / `Nao.Primary2` |
| 成功 / 警告 | `#0F9F76` / `#D97706` | `Nao.Mint` / `Nao.Amber` |
| 圆角 | 26 / 18 | `Shapes.extraLarge` / `medium` |
| dock | 64 高 · r23 · 5 列 | `NaoDock` |
| 首页 hero | 深蓝→紫渐变 | `HeroCard` |
| 天气页 | 整屏天空 | `WeatherScreen` 的 verticalGradient |

字号用 `sp` 直接对齐设计稿（28/18/16/11/9/8/7.5）。

## 已完成 / 待做

- ✅ 主题 token、底部导航、首页、天气页、四个一级 hub、20+ 条路由
- ✅ Canvas 画星轨 logo，不依赖图片资源
- ⏳ 各二级页仍是 `PlaceholderScreen`（聊天 / 周计划 / 存钱 / 设置 / 命令 …）
- ⏳ 真实数据：Proto 客户端、`/api/weekly`、QQ 头像（qlogo）、悬浮窗 Service
- ⏳ 深色模式、平板双栏、动效（按 v35.14 / v35.15 的排期）
