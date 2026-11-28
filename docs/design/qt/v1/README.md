# Hoshinoumi Qt / QML 桌面设计稿 v1

参考 `docs/design/v35/web/hoshinoumi-web-v35.5.html` 的浅色三栏语言，重做为 Qt 原生桌面稿。

## HTML 动效预览

直接双击打开：

```text
docs/design/qt/v1/preview.html
docs/design/qt/v1/preview.html?mode=chat
```

这是可交互的 HTML 模拟稿，不是静态截图。默认打开 Chat；Agent 是**未来 Agent Runtime 的设计预览**，当前后端并未实现多步执行器。

```text
左侧 5 个分组：

```text
C 对话   主页 / Chat / Code / Agent / Shell / 人设
W 工作   任务 / 工具 / 命令 / 定时任务
D 数据   记忆 / 文件 / 关系
L 生活   存钱 / 周计划 / 阅读 / 健康 / 日记
S 系统   设置 / 信息 / 日志 / 插件 / 下载
```

按 VS Code 三段式：

```text
顶部：会话 / 查看 / 运行 / 工具 / 数据 / 帮助
左侧：活动栏插件图标（气泡 / 公文包 / 数据库 / 心 / 滑杆）
子页：左侧栏顶部固定显示当前组子页，中间分线可上下拖动，下面是会话列表；两块各自支持滚轮滚动
```

活动栏就是插件入口：对话 / 工作 / 数据 / 生活 / 系统，各有独立图标。点击插件后，左侧栏只显示该插件的子页，不再混入其它插件内容。

```text
Chat 插件 -> 左侧显示会话列表
工作插件 -> 任务 / 工具 / 命令（51 条，按 8 组展示，支持搜索） / 定时
数据插件 -> 记忆 / 文件 / 关系
生活插件 -> 存钱 / 周计划 / 阅读 / 健康 / 日记
系统插件 -> 信息 / 日志 / 插件 / 下载
设置不在插件子页里；从底部头像 / 设置按钮进入
```

侧边栏只放插件最终子页：普通插件是页列表，插件也可以提供自己的自定义侧边栏。不再显示插件设置/管理卡片。Agent / Shell 标注“预览”。默认 Chat。
顶部菜单项对应应用功能：

```text
会话  打开 Chat / 新建群聊 / 全部已读 / 搜索
查看  显示隐藏会话栏 / 上下文 / 动画
运行  Agent 预览 / 重播 / 停止
工具  任务 / 工具 / 命令 / 定时 / 插件
数据  记忆 / 文件 / 关系 / 存钱 / 阅读 / 健康
帮助  设计说明 / 关于 / 检查更新
```
左下角竖排：schema 35 / 设置（滑杆图标）/ 账号头像 J。头像和设置都进入设置页。
Chat / Code / Agent / Shell 模式切换
会话列表点击切换
Agent 执行时间线自动播放
工具结果逐条出现
Shell 审批 批准/拒绝
重播 Agent 运行
聊天输入 + 输入中 + 模拟回复
窗口按屏幕大小自动缩放
约 5 秒跑完一次 Agent 演示
`?mode=chat` 直接打开聊天态
`?page=tasks` / `?page=memory` / `?page=files` / `?page=tools` / `?page=settings` 直达页面
`?group=work` 直接切到工作组子页
```


```text
1440 x 900
标题栏 34
左侧导航 64
会话列表 292
聊天主区 780
右侧上下文 304
```

![HTML Agent 预览](shots/preview-agent.png)

![HTML Chat 预览](shots/preview-chat.png)

QML 渲染稿：

![Agent 运行](shots/agent.png)

![聊天](shots/chat.png)

## 设计定位

不是把 Web 页面塞进 QWebEngine，而是按 Qt/QML 原生控件重排：

```text
QML Rectangle / Layout / Text / Loader
Qt Quick Controls 作为行为控件
后续接 QAbstractListModel / QAbstractItemModel
```

## 视觉

```text
背景          #f2f7fd
面板          #ffffff / #f8fbff
主文字        #1e3a5f / #314a65
弱文字        #8a9bb0 / #a2b2c6
主蓝          #2563eb
浅蓝底        #eef4ff / #dbeafe
成功          #1f9d6b
警告          #b7791f / #fff8e6
错误          #b91c1c / #fff5f5
边框          #e3ebf7 / #dbe8ff
圆角          7 / 9 / 10 / 12
```

字体：

```text
Microsoft YaHei UI
Consolas（代码 / 数字）
```

## 结构

### 标题栏

```text
HOSHINOUMI · AGENT DESKTOP
本地后端 · 24ms
127.0.0.1:27005
最小化 / 最大化 / 关闭
```

### 左侧导航

```text
H logo
C  会话
A  Agent
T  任务
M  记忆
F  文件
G  工具
S  设置
schema 35 状态
```

激活项使用浅蓝底 + 左侧 3px 蓝条。

### 会话列表

```text
品牌 / QT 0.1
搜索
运行中
  Agent 运行 #128
最近会话
  友利奈绪 / 代码模式 / 星之海学园 / 摄影部 / NapCat 测试群
底部本地后端状态
```

运行中会话使用浅蓝选中卡片；未读使用蓝色数字；免打扰后续显示在行尾。

### 聊天主区

```text
头部：头像 / 名称 / 在线 / 模式胶囊 / 搜索 / 更多
消息：日期 / 头像 / 气泡 / 记忆 chip / 时间 / 已读
底部：Chat / Code / Agent / Shell + 输入框 + 发送
```

外发消息头像在气泡左侧，整组右对齐，与 Web 设计稿一致。

### Agent 运行视图

```text
运行摘要
  #128 / 运行中 / STEP 3/8 / 12.4k tokens
指令
执行轨迹
  理解目标            done
  read_file           done + 工具结果
  search_memory       running + 结果占位
  生成变更方案         pending
下一步计划
Shell 待审批
```

执行轨迹使用时间线 + 工具结果条；不把工具调用伪装成普通聊天气泡。

### 右侧上下文

Chat：

```text
人设卡
她的状态（心情 / 精力 / 正在）
关系
存钱 / 记忆快捷
本地 runtime
```

Agent：

```text
Agent 运行中
上下文占用
工具列表（read_file / search_memory / shell）
Shell 待审批
关系
本地 runtime
```

## QML 文件

```text
Main.qml
components/TitleBar.qml
components/NavRail.qml
components/ConversationPane.qml
components/ChatPane.qml
components/AgentRunPane.qml
components/ContextPane.qml
render.py
```

`Main.qml` 通过 `agentMode` 切换 Chat / Agent 两种状态。

## 渲染

```text
.venv\Scripts\python.exe docs/design/qt/v1/render.py agent docs/design/qt/v1/shots/agent.png
.venv\Scripts\python.exe docs/design/qt/v1/render.py chat  docs/design/qt/v1/shots/chat.png
```

依赖 PySide6；脚本会加载系统 Microsoft YaHei / Segoe UI 字体。

## 落成 Qt 应用时

```text
QMainWindow
  QQuickWidget / QQuickView
    Main.qml
```

数据层建议：

```text
ConversationModel : QAbstractListModel
MessageModel      : QAbstractListModel
ToolRunModel      : QAbstractListModel
AgentRunModel     : QAbstractListModel
```

交互信号：

```text
selectConversation(targetId)
sendMessage(text)
switchMode(mode)
approveTool(callId, approved)
cancelRun(runId)
```

不要把这些状态继续塞进全局单例；Qt 侧应通过 model + signal 驱动，和现有后端 `/api/conversations`、`/api/chat`、`/api/chat/mode` 对齐。

## 状态与边界

```text
这是设计稿，不是已编译的 Qt 应用
数据为展示用示例
窗口尺寸针对 1440 x 900
小于 1180 应切到两栏 / 隐藏右侧上下文
小于 820 交给手机客户端，不复用桌面三栏
```
