# Hoshinoumi · HyperOS 4 设计稿 v1

## 演示

直接用浏览器打开：

```text
docs/design/hyperos/v1/preview.html
```

可选参数：

```text
preview.html?view=chat
preview.html?view=companion
preview.html?view=life
preview.html?view=tools
preview.html?view=me
preview.html?view=memory
preview.html?view=relation
preview.html?view=persona
preview.html?view=savings
preview.html?view=weekly
preview.html?view=info
preview.html?view=commands
preview.html?view=tasks
preview.html?view=files
preview.html?view=logs
preview.html?view=settings
preview.html?view=device
```

手机浏览器访问会自动全屏，不显示桌面说明栏。

## 底部入口

固定 5 个：

```text
Chat        聊天
陪伴        记忆 / 关系 / 人设
生活        存钱 / 周计划 / 信息
工具        命令 / 定时 / 文件 / 日志
我的        设置 / 设备 / 通知与隐私 / 关于
```

每个入口先进入二级目录，再进入具体功能页；详情页左上角可返回上级。

## 目录结构

```text
Chat
  会话 / 历史 / 发送 / 流式回复

陪伴
  记忆
  关系
  人设
  隐私（设置 shortcut）

生活
  存钱
  周计划
  信息

工具
  命令
  定时
  文件
  运行日志

我的
  设置
  设备与连接
  通知与隐私
  关于
```

## 已做交互

```text
底部 Dock 五入口切页
二级目录卡片进入详情
详情返回上级
最近会话 / 快捷入口跳转
聊天输入、发送、打字动画、逐字回复
记忆卡片展开
人设卡切换
深色模式切换
+ 打开底部功能面板
自动演示：轮播二级目录与详情
```

## 设计 tokens

```text
背景        #f4f6fa
表面        #ffffff
主色        #2563eb
辅助色      #7c3aed
成功        #0f9f76
正文        #121826
次级文字    #4b5565
分割线      rgba(18,24,38,.08)
圆角        26 / 18 px
Dock        64 px 高，23 px 圆角，玻璃模糊
动效        cubic-bezier(.22,1,.36,1)
```

## 下一步实现

```text
v35.14.0.0  HyperOS tokens / 组件冻结
v35.14.0.2  Compose 工程 / 导航 / 主题
v35.14.1.x  聊天 / 会话 / 流式
v35.14.2.x  记忆 / 关系 / 存钱 / 周计划 / 人设 / 信息
v35.14.2.7  命令（分组折叠）
v35.14.2.8  定时
v35.14.2.9  运行日志
v35.14.2.10 设置
v35.14.2.11 文件
v35.14.3.x  通知 / 小组件 / 小窗
```
