# Hoshinoumi Qt / QML 桌面设计稿 v1

参考 `docs/design/v35/web/hoshinoumi-web-v35.5.html` 的浅色语言，重做为 Qt 原生桌面稿。

## HTML 动效预览

直接双击打开：

```text
docs/design/qt/v1/preview.html
```

默认打开 Chat。这是可交互的 HTML 模拟稿，不是静态截图；Agent 是未来 Agent Runtime 的设计预览，当前后端并未实现多步执行器。

## 布局

按 VS Code 三段式：

```text
顶部：标题栏 + 会话 / 查看 / 运行 / 工具 / 数据 / 帮助
左侧：活动栏插件图标（对话 / 工作 / 数据 / 生活 / 系统）
子页：左侧栏顶部显示当前插件子页，中间分线可上下拖动，下面显示 Chat 会话列表；拖到顶/底会分别折叠会话区/子页区，双击把手可切换
```

左侧栏只放插件最终子页；设置不混进插件页，从底部滑杆 / 头像进入。

```text
对话   主页 / Chat / Code / Agent(预览) / Shell(预览) / 人设
工作   任务 / 工具 / 命令（51 条，按 8 组展示） / 定时任务
数据   记忆 / 文件 / 关系
生活   存钱 / 周计划 / 阅读 / 健康 / 日记
系统   信息 / 日志 / 插件 / 下载
```

底部竖排：schema 35 / 设置 / 账号头像 J。

## 已对齐 v35.5 的功能

```text
主页      14 个功能入口、运行状态、最近活动
Chat      多会话切换、新建会话、聊天内搜索、会话菜单、消息右键、
          多选消息、转发、撤回、删除、引用、输入发送
记忆      18 条总数、长期记忆、事件、关键词、画像、记忆卡
关系      档位、进度、维度、关系事件
存钱      余额 / 流水图表 / 3 个目标 / 定期 / 资金位置 / 新增目标
周计划    第 48 周、7 天 × 6 节、课程格、添加课程、导入 HTML
信息      实例 / 存储 / 备份 / 运行 / 数据库 / 计划 / 阅读 / 多端
人设      nao / student 卡片、导入 / 导出 / 激活 / 预览
命令      51 条真实注册表命令、分组、搜索、输入执行、结果面板
定时任务  3 个任务、运行 / 启停 / 删除、新增任务
日志      级别筛选、关键词搜索、刷新、清空、20 条
日记      月份、卡片、详情、写日记
插件      6 个已安装、待审批、权限、错误、启用 / 停止 / 审批 / 安装
下载      Android / Windows 客户端卡片与版本说明
设置      登录配置、连接、外观、运行时、版本
```

顶部菜单已接应用功能：全部已读、隐藏导航栏 / 会话栏 / 上下文、切换动画、重播 / 停止 Agent、页面跳转。

设置页可勾选左侧活动栏显示哪些快捷入口（对话 / 工作 / 数据 / 生活 / 系统），立即生效并记住；至少保留一个，可一键恢复默认。

右侧上下文支持拖动左边界缩放（220–480px），宽度会记住。奈绪状态卡按住拖出上下文栏后生成页内浮动状态窗，原卡片隐藏，关闭浮动窗恢复；浮动窗包含关系、心情、精力、孤独和四个快捷入口。

## 说明

- 设计稿使用本地 mock 数据，不连接真实后端；标注“设计稿”的按钮只做界面反馈。
- 命令目录来自真实命令注册表（51 条），命令执行结果为模拟。
- Agent / Shell 仍是设计预览，没有执行器。
- QML 组件（`Main.qml`、`components/`）是早期 v1 静态稿；本 README 的功能对齐以 HTML 动效预览为准。

## 快捷入口

```text
?page=home / memory / relation / savings / weekly / info / persona
?page=commands / cron / logs / diary / plugins / downloads / settings
?group=chat / work / data / life / system
```

## 尺寸

```text
1440 x 900
标题栏 34
菜单栏 28
左侧活动栏 56
子页/会话栏 292
右侧上下文 304
```

## 截图

```text
shots/preview-chat.png
shots/preview-home.png
shots/preview-memory.png
shots/preview-savings.png
shots/preview-commands.png
shots/preview-groups.png
shots/preview-agent.png
shots/preview-settings.png
shots/preview-nao-status.png
```
