# 主动消息多端投递

## 目标

同一句主动消息，不只发 QQ，而是发给所有在线客户端。

## 链路

```text
主动消息 / 定时任务
  -> send_short_reply
  -> QQ 出站（NapCat）
  -> repo_conversation.append
  -> DeliveryHub.fanout_text
       -> client_endpoints 中所有 enabled endpoint
       -> delivery_outbox 入队

Web 在线端
  -> 登录后 POST /api/endpoints 注册（kind=web）
  -> 建立 /events SSE 长连接
  -> 收到 event: messages 立即拉 /api/endpoints/{id}/messages
  -> 站内 toast + 当前聊天追加
  -> ack 标记 delivered

轮询兜底
  -> SSE 在线时 60 秒一次（只做兜底）
  -> SSE 断开且页面可见 3 秒
  -> 页面隐藏 15 秒
  -> 断线/异常退避
```

## Web 注册

```text
name: web-<device_id 前 8 位>
kind: web
token 只在注册时返回，保存在 localStorage:
  hsh_web_delivery
```

## 主动消息验收

```text
fanout_text -> 所有 enabled endpoint
Web 拉取 -> 200
ack -> 200 delivered
站内 toast 出现
当前聊天出现同一句话
```

## 说明

- QQ 和 Web 是两条独立投递通道；NapCat 断线时 Web 仍能收到。
- Web 已用 SSE 唤醒，轮询作为断线兜底；后续可替换为 WebSocket。
- 原生 Qt / Android 也可以注册 endpoint，用 X-Endpoint-Token 拉取并 ack。
