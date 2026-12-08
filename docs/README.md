<p align="center">
  <img src="design/logo/hoshinoumi.svg" width="72" height="72" alt="Hoshinoumi Logo">
</p>

# Hoshinoumi（REC）· 文档索引

> **当前事实：后端 v35.2.1.0，网关 v26.4.0，schema 33，测试 13150 条**（2026-11-18）
> v27–v34 已完成；v35.1/v35.2 已实现；v36–v41 规划中。
>
> 这里只放“现在有效”的文档；开发计划单独维护，历史文档明确标注。
> 如果文档与代码冲突，以代码和测试为准，并回来改文档。

## 先读哪几篇

| 顺序 | 文档 | 为什么先读 |
|---|---|---|
| 1 | [../README.md](../README.md) | 项目是什么、怎么跑、命令、限制 |
| 2 | [ARCHITECTURE.md](ARCHITECTURE.md) | 分层、一条消息的生命周期 |
| 3 | [DB-DESIGN.md](DB-DESIGN.md) | 表职责、字段规范 |
| 4 | [DEVELOPMENT-CADENCE.md](DEVELOPMENT-CADENCE.md) | 每个版本的试运行/下版本启动/介绍视频节奏 |
| [PRESENTATION-QA.md](PRESENTATION-QA.md) | 项目分享的问答底稿、演示翻车预案、不能展示的信息 |
| [发布检查清单.md](发布检查清单.md) | 改完/发版前逐项过 |
| 5 | [存储后端与备份.md](存储后端与备份.md) | 换库/备份/恢复 |

## 当前有效文档

| 文档 | 内容 | 维护状态 |
|---|---|---|
| [../README.md](../README.md) | 总览、快速开始、命令、配置、限制 | ✅ 现行（v35.2.1.0） |
| [design/logo/README.md](design/logo/README.md) | 项目 Logo 彩色/单色版与使用规则 | ✅ 现行 |
| [ARCHITECTURE.md](ARCHITECTURE.md) | 分层图、消息生命周期、调度/出站 | ✅ 现行（以实际代码为准） |
| [DB-DESIGN.md](DB-DESIGN.md) | 数据库设计与表职责 | ✅ 现行（DDL 以 `bot/infra/schema.py` 为准） |
| [存储后端与备份.md](存储后端与备份.md) | MySQL/SQLite 备份、恢复、换后端 | ✅ 现行 |
| [发布检查清单.md](发布检查清单.md) | 代码/环境/文档/打包/部署 5 组检查 | ✅ 现行 |
| [NAMING.md](NAMING.md) | 项目命名、缩写、兼容边界 | ✅ 现行 |
| [RELEASE-NOTES.md](RELEASE-NOTES.md) | 发布记录（只追加，旧记录保留） | 🕘 历史 |
| [gateway/README.md](../gateway/README.md) | C++ 网关构建/配置/Docker | ✅ 现行 |
| [../integrations/dsh/README.md](../integrations/dsh/README.md) | DSH 只读工具桥 / manifest | ✅ 现行（v35.2.1.0） |

## 开发计划（单独维护）

开发计划**不在这个索引里展开**，避免和事实文档混在一起：

| 入口 | 内容 |
|---|---|
| [ROADMAP.md](ROADMAP.md) | 全部大版本的总表、依赖、验收 |
| [versions/](versions/) | 每个大版本一个 `vN.md` |
| [HANDOFF.md](HANDOFF.md) | 交接用的当前状态/坑/下一步 |

> 规则：新功能先写进 `docs/versions/vN.md`；已发布版本冻结；bug 记进当前开发版本的「遗留问题」。

## 历史文档（保留，但不再代表当前事实）

| 文档 | 是什么 | 怎么读 |
|---|---|---|
| [V6-功能.md](V6-功能.md) | v6 的功能清单（74 项） | 历史需求池，不代表已实现 |
| [V14-后续清单.md](V14-后续清单.md) | v14 之后的 13 项后续需求 | 历史需求池 |
| [ARCH-REVIEW.md](ARCH-REVIEW.md) | v18.20 的架构审查（6.2/10） | 历史审查；问题可能已修 |
| [升级到v18.20.md](升级到v18.20.md) | 从 v18.4 升到 v18.20 的步骤 | 历史升级路径；新版本看 README |
| [RELEASE-NOTES.md](RELEASE-NOTES.md) | 发布记录 | 只追加，旧记录保留原文 |

## 文档维护约定

1. **事实文档**（README/ARCHITECTURE/DB-DESIGN/存储/发布清单）随代码改，版本号、表数、命令数、测试数必须同步。
2. **计划文档**（ROADMAP/versions/HANDOFF）只管“接下来做什么”，不抄当前事实。
3. **历史文档**只加日期和“历史”标注，不追着改内容；需要新事实就写新文档。
4. 改完文档跑一次 `git diff --check`，别留行尾空格/坏表格。

---

## 历史索引（v5/v6 时期，保留原文）

> 下面是旧版文档索引，保留是为了不丢历史；当前事实以上文为准。

> **当时：v19.5.7 试运行** → 试运行结束后进入 v20 网关（一）。


> **协作规矩（2026-11 起）**
>
> 1. **任何新功能，先写进 `docs/versions/vN.md` 的开发计划**，不先写代码
> 2. 计划里写清：要做什么、验收标准、涉及文件、风险
> 3. 只在**当前版本号**内迭代；已发布版本冻结，不回头改
> 4. 一个功能一个功能做，每做完一个停下来确认
> 5. 新发现的 bug 记进**当前开发版本的**「遗留问题」，不往已发布版本塞
> 6. 版本号**只增不减**；不插入重排已发布的版本


| 版本 | 文档 | 内容 | 状态 |
|---|---|---|---|
| **v5** | 已归档 | **重构 + 修复**：7 条 bug（F 轨道）+ 拆分与抽象（R 轨道） | 已完成 |
| **v6+** | [V6-功能.md](V6-功能.md) | 74 项功能清单（按人味 / 记忆 / 生活 / 关系分组） | 待启动 |
| **v6 拆解** | 已归档 | 74 项 → **22 个可独立交付的功能单元**，含依赖图与推进顺序 | 已完成 |
| **v6~v13 路线图** | [ROADMAP.md](ROADMAP.md) | 版本主题、单元分配、验收与排期（当前以 ROADMAP 为准） | 现行 |
| **发布检查** | [发布检查清单.md](发布检查清单.md) | 每版必过的 5 组检查（代码 / 环境 / 文档 / 打包 / 部署） | 常用 |
| **命名** | [NAMING.md](NAMING.md) | Hoshinoumi（REC）的正式写法、缩写与兼容边界 | 现行 |
| **v14+ 后续** | [V14-后续清单.md](V14-后续清单.md) | 13 项后续需求（A~D 分组，v14+ 独立编号体系） | 待排期 |
| **单版计划** | [versions/](versions/) | 每版一个文件：[v6](versions/v6.md) · [v7](versions/v7.md) · [v8](versions/v8.md) · [v9](versions/v9.md) · [v10](versions/v10.md) · [v11](versions/v11.md) · [v12](versions/v12.md) · [v13](versions/v13.md) · [v14](versions/v14.md) | 方案稿 |

## 版本约定

- **超出 v6–v13 范围的新需求**：先写进 [V14-后续清单.md](V14-后续清单.md)，**不直接改代码**；明确指定后才做。
- **v5 只动结构 + 修已知缺陷**：不加新功能。
- **v6 才加功能**：人味、记忆、关系那一整套。
- **一个提交只做一件事**：修 bug 的提交不改结构，重构的提交不改行为。

## 先后顺序

```
v5：R0 冒烟 → F1~F7 修复 → R1 端口 → R2 斩环 → R3 模型 → R4 传输 → R5 命令 → R6 仓储 → 回归
                              ↓
v6：P1 会说话 → P2 说实话 → P2.5 长感官 → P3 有生活 → P4 记得住 → P4.5/4.6 关系 → P5 不散架 → P6 能力
```

## 已从 v6 移入 v5 的条目

| v6 编号 | 功能 | 移入 v5 |
|---|---|---|
| A2 | 兜底隔离 | F2 |
| A4 | 无动作省略 | F1 |
| A5 | 代码模式通道 | F3（同根） |
| D21 | 时间感知 | F7 |
| E30 | 图片链路 | F4 |

| 版本 | 计划 | 内容 | 状态 |
|---|---|---|---|
| **v16** | [versions/v16.md](versions/v16.md) | 空闲时自己读小说（番茄/起点，记进度、聊剧情） | 规划中 |
| **v17** | [versions/v17.md](versions/v17.md) | 执行模型重构（16 个次版本，v17.17.0 已发布） | ✅ 已发布 |
| **v18** | [versions/v18.md](versions/v18.md) | 情感的深刻度：记忆分量 → 事实卡 → 情绪跨天 …（21 个次版本，18.0–18.20） | ✅ 已完成（v18.20.0） |
| **v19** | [versions/v19.md](versions/v19.md) | 架构重构 + 对话同步底座：迁移单一入口、`conversation_messages`、`!history`、语音分段 | 🚧 试运行（v19.5.7） |
| **v20** | [versions/v20.md](versions/v20.md) | 网关（一）核心：C++/Drogon + REST↔gRPC 代理 | 规划中 |
| **v21** | [versions/v21.md](versions/v21.md) | 网关（二）owner 鉴权：JWT/刷新/失败锁定 | 规划中 |
| **v22** | [versions/v22.md](versions/v22.md) | 网关（三）安全：限流/审计/TLS/`!gw` | 规划中 |
| **v23** | [versions/v23.md](versions/v23.md) | 多用户 + 亲密度负值/修复，归零降私聊回复 | ✅ 已完成（v23.5.1） |
| **v24** | [versions/v24.md](versions/v24.md) | 读书修复 + 本地 TXT/EPUB + 摘要入长期记忆 | ✅ 已完成（v24.9.4） |
| **v25** | [versions/v25.md](versions/v25.md) | 热更新 + 配置动态化（配置/热加载/ingress/蓝绿/准入/清理/上线提示） | ✅ 已完成（v25.7.0） |
| **v26** | [versions/v26.md](versions/v26.md) | 内部通讯升级 + 模糊指令归一化 | ✅ 已完成（v26.7.4） |
| **v27** | [versions/v27.md](versions/v27.md) | 插件注册表基础：Manifest/Registry/快照 | ✅ 已完成（v27.8.0） |
| **v28** | [versions/v28.md](versions/v28.md) | DB pool + 插件运行时 + 交互回归 + cron 对账 | ✅ 已完成（v28.9.1） |
| **v29** | [versions/v29.md](versions/v29.md) | 模型层契约 + native + 环境门禁 + 阅读静默 | ✅ 已完成（v29.4.2） |
| **v30** | [versions/v30.md](versions/v30.md) | 模型层插件接入 | ✅ 已完成（v30.2.0） |
| **v31** | [versions/v31.md](versions/v31.md) | 记忆层契约 + native + 动态帮助 | ✅ 已完成（v31.3.0） |
| **v32** | [versions/v32.md](versions/v32.md) | 记忆层插件接入 + 钩子批量修改 + 多行命令 | ✅ 已完成（v32.4.0） |
| **v33** | [versions/v33.md](versions/v33.md) | 接口层收口（v33.1–v33.7） | ✅ 已完成（v34.3.0.0） |
| **v34** | [versions/v34.md](versions/v34.md) | 学习规划 + 主账号情境感知（v34.0–v34.3） | ✅ 已完成（v34.3.0.0） |
| **v35** | [versions/v35.md](versions/v35.md) | 多端与客户端；已实现 v35.1.0.0 本机健康检查、v35.2.1.0 DSH 只读工具桥 | 🚧 v35.2.1.0 |
| **v36** | [versions/v36.md](versions/v36.md) | 单角色陪伴核心：状态同步、上下文预算、主动 burst | 规划中 |
| **v37** | [versions/v37.md](versions/v37.md) | 情绪与关系深化：多维关系、阶段语气、状态联动 | 规划中 |
| **v38** | [versions/v38.md](versions/v38.md) | 多端 UI 重绘：Qt / Electron / Web 统一 token 与组件（Android 走 v35.14/v35.15 原生） | 规划中 |
| **v39** | [versions/v39.md](versions/v39.md) | 世界与外出：地点、出门、照片、世界书补充 | 规划中 |
| **v40** | [versions/v40.md](versions/v40.md) | 2D 场景与动作：房间、Live2D/Spine、穿搭、日记 | 规划中 |
| **v41** | [versions/v41.md](versions/v41.md) | 稳定运行 / 设备 / Agent / 微信 / 嵌入式（最后） | 规划中 |




> v33 一次收口六层接口，统一约束见 [INTERFACE-PLAN-v27-v36.md](INTERFACE-PLAN-v27-v36.md)，运行时契约见 [PLUGIN-RUNTIME-DESIGN.md](PLUGIN-RUNTIME-DESIGN.md)。




> 文档里所有 vXXX 功能都是核心功能；v24–v41 本身是核心代码里的接口/功能定义，
> 不是插件，也不是功能实现。
> 插件接口只给第三方做优化/性能扩展，后续版本不会用插件接口实现功能。
> 核心功能只能在启动前通过 `config/features.json` / `NAO_FEATURES` 关闭。

> 完整发布计划（次版本/小版本拆分）见 **[ROADMAP.md](ROADMAP.md)**。

> 数据库设计见 **[DB-DESIGN.md](DB-DESIGN.md)**（一表一职责）。
> 架构审查见 **[ARCH-REVIEW.md](ARCH-REVIEW.md)**（分层/环/巨石函数，含修复顺序）。
> 架构图见 **[ARCHITECTURE.md](ARCHITECTURE.md)**（分层/消息流/调度模型/架构债）。

## 故障复盘

- [2026-11-15 上线后失联](POSTMORTEM-2026-11-15-STARTUP-HANG.md)

## 宣传片

- [v23–v30 宣传片 HTML](video/demo-v23-v30.html) · [分镜与 Q&A](video/v23-v30-outline.md)

## 宣传片

- [v27–v34 宣传片 HTML（约 6:17）](video/demo-v27-v34.html) · [分镜/旁白](video/v27-v34-outline.md)
- [v27–v33 旧宣传片](video/demo-v27-v33.html) · [分镜](video/v27-v33-outline.md)
- [v23–v30 旧宣传片](video/demo-v23-v30.html) · [分镜](video/v23-v30-outline.md)
