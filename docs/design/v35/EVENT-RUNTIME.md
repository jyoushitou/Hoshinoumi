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


## 7. 线程拓扑（2026-11-30 确认）

按两块拆分，主循环只做 I/O 和转发，不执行用户回调。

### A. QQ 侧

```text
QQ 私聊：每个私聊对象一个独立线程 + 一个事件循环
QQ 群聊：共享有界线程池，群会话在池内多路复用
Owner：单独一条线程/循环，所有 owner 直连事件串行进入
```

约束：

```text
私聊线程 key = qq_private:<peer_id>
同一 peer 最多一个线程
线程空闲 TTL 回收
私聊线程数设上限，超限排队
群聊不按群建线程
Owner 线程不参与群聊池
```

### B. 自有客户端侧

```text
Web / Qt / 移动端：共享有界线程池
按 session 多路复用
不为每个 SSE 连接、每个 endpoint、每个请求建线程
```

### 线程间通信

```text
主循环 -> 用户线程：线程安全 queue.put
用户线程 -> SSE 主循环：loop.call_soon_threadsafe
定时钩子：挂在所属线程的 loop.call_at
```

### 失败隔离

```text
QQ 私聊线程卡死：只影响该 peer；watchdog 重启该线程
群聊池 worker 卡死：池内替换 worker，其他群继续
Owner 线程卡死：单独告警/重启，不阻塞主循环
自有客户端池卡死：主循环仍可服务，池 supervisor 替换
```

### 不变量

```text
每个私聊 peer 最多一个线程/循环
群聊只共享池，不按群开循环
Owner 只有一条循环
自有客户端只共享池
主循环永不执行用户 hook
```
