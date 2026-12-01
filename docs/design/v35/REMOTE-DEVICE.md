# v35.12 设备远控与多端同步计划

> 状态：计划（借鉴 WorkBuddy 的设备工作台/远控体验）
> 原则：先同步、后远控；先自有客户端、后异构系统；默认安全确认。

## 1. 目标

让同一账号下的自有客户端成为可发现、可同步、可远控的设备：

```text
消息同步
通知同步
剪贴板/文件同步
任务移交
屏幕查看
键鼠远控（可选、需授权）
```

不限定 Linux：Windows、macOS、Linux 的自有客户端都可以注册为设备节点。

## 2. 设备模型

```text
device_id
name / platform / version
capabilities: message_sync, notification, clipboard, file, screen, input, wake
online / last_seen
trust_level: own / trusted / limited
```

复用现有 `client_endpoints` / `x-device-id`，新增能力上报：

```text
POST /api/devices/capabilities
GET  /api/devices
```

## 3. 同步优先

### 消息/通知

```text
任一设备已读 -> 其他设备 refresh
新消息 -> 所有在线设备推送
通知点击 -> deep link 到对应会话
```

复用现有 outbox + SSE/proto push。

### 剪贴板/文件

```text
显式“发送到设备”
短时有效
大小上限
端到端确认
```

### 任务移交

```text
在 A 设备创建任务 -> 选择 B 设备继续
任务状态与上下文同步
不默认后台执行
```

## 4. 远控会话

```text
设备 A 发起 -> Gateway 信令 -> 设备 B 弹出确认
B 允许后建立短时会话
优先 P2P（WebRTC/QUIC）
失败走 Gateway 中继
```

能力分层：

```text
view      只读屏幕
control   键鼠输入
file      文件传输
audio     语音（可选）
```

默认只给 `view`；`control` 必须单独授权，可随时断开。

## 5. 安全

```text
每次远控都需被控端确认
会话 token 短时有效
设备信任级别
操作审计
屏幕/剪贴板脱敏开关
一键断开 / 全局禁用
禁止静默后台控制
```

Gateway 只做信令与鉴权，不长期保存屏幕内容。

## 6. 协议

自有客户端继续走 proto 网关：

```text
ClientRequest  path=/api/devices/*
ClientPush     event=remote_signal / remote_frame
```

远控媒体面：

```text
MVP: WebSocket/QUIC 中继 + JPEG/VP8 帧
后续: WebRTC P2P
```

消息同步继续使用现有 `messages` / `refresh` / `chat_delta`。

## 7. 版本拆分

```text
v35.12.3.0  设备模型 / 能力上报 / 设备列表
v35.12.3.1  消息/通知多端同步
v35.12.3.2  剪贴板/文件发送
v35.12.3.3  远控信令 / 被控端确认
v35.12.3.4  屏幕查看（只读）
v35.12.3.5  键鼠控制（单独授权）
v35.12.3.6  P2P/中继 / 审计 / 压测
```

## 8. 验收

```text
同一账号两设备消息/已读同步
通知点击回到正确会话
远控必须被控端确认
拒绝/断开立即生效
无静默控制路径
```

## 9. 不做

```text
不做无确认远控
不做默认开机自启后台控制
不绕过系统权限
本轮不引入微服务
```
