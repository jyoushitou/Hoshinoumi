# v35.11 事件运行时与轮询边界

> 状态：开发计划（2026-11-30）
> 适用范围：worker、gateway、Qt 桌面、Web 客户端

## 1. 约束

```text
允许多线程
同一个 user_id 最多一个死循环
不允许每个连接 / 每个 endpoint / 每个 job 各开一个轮询循环
异步 await 不阻塞，不算轮询
定时任务优先使用 call_at 钩子
```

## 2. 目标模型

每个 worker 进程只有一个常驻 asyncio 事件循环。

每个用户一个 `UserRuntime` 状态对象，不拥有线程、不拥有 while：

```text
UserRuntime[user_id]
  ├─ inbox
  ├─ SSE mailboxes
  ├─ flush_scheduled
  └─ timer hooks
```

有事件才安排一次 `loop.call_soon` flush；flush 处理当前批次；没有积压就停，不常驻循环。

```python
def publish(uid, event):
    rt = get_runtime(uid)
    rt.inbox.append(event)
    if not rt.flush_scheduled:
        rt.flush_scheduled = True
        loop.call_soon(flush_user, uid)
```

## 3. 各子系统

### SSE

连接只注册 mailbox，不自己 `while True` 拉取。统一 flush 写 mailbox；连接断开只注销。

事件协议：

```text
event: messages      有新消息，客户端拉 outbox
event: refresh       已读/撤回，客户端重新拉状态
event: chat_delta    流式增量，带 data {job_id, text, done}
```

### 聊天流

```text
POST /api/chat/stream 启动任务
-> AI delta 投递到 UserRuntime
-> flush 写 SSE chat_delta
-> done 后客户端以 /api/history 对账
```

旧轮询 `GET /api/chat/stream/{job}` 保留一个兼容周期，新 Qt 不再使用。

### 定时任务

保持 `loop.call_at` 一次性钩子；到点只 `publish` 到用户 runtime，不扫描、不轮询。

### Gateway

一个 io_context，不新增用户循环。SSE/chat_delta 通过 nginx 直达 worker 的 `/events`，gateway 只处理 REST。

## 4. 兼容与迁移

```text
阶段 1：加入 UserRuntime / flush 钩子，SSE/refresh 先接入；业务 API 不变
阶段 2：加入 chat_delta，保留 job 轮询 fallback
阶段 3：Qt 删除 QTimer，改 SSE
阶段 4：移除每连接 while；做重连/多端/顺序/背压测试
阶段 5：删除旧轮询接口
```

不改变数据库表结构；outbox 与历史仍是断线补偿。

## 5. 不变量

```text
count(UserRuntime[user_id]) <= 1
每个用户同一时刻最多一个待执行 flush
队列有界；满了丢 delta，最终以历史为准
同一用户事件串行处理
```

## 6. 回归测试

```text
登录 / refresh / 冷启动
SSE 断线重连
多设备同时在线
已读 / 撤回 refresh
文本 / 图片 / 语音发送
流式 delta 顺序与 done 对账
定时任务 call_at 触发
Web 旧 SSE 兼容
```
