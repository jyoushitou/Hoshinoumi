# v35.11 事件运行时与轮询边界


## 0. 改造原则

保留现有后端骨架，不为了新能力重建一套架构：

```text
ingress -> handler -> context -> AI -> send -> persist -> scheduler
outbox / SSE / DB / Gateway 保持原位
```

只在现有接缝上改进：

```text
bot/executors/proactive.py   主动意图 / burst
bot/chat/send.py             拆条 / 间隔 / 回复取消
bot/ai/client.py             prompt 与流式
bot/memory/                  检索与预算
bot/server/routes_stream.py  chat_delta
```

不新增：

```text
Companion Engine 层
本地一次性后台任务层
第二套消息投递
第二套定时系统
```

可借鉴成熟方案的做法，但必须落在现有模块内；优先复用 `send_short_reply`、`outbox`、`call_at`、SSE。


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
QQ 私聊 + QQ 群聊：共用同一个有界线程池
Owner：单独一条线程/循环，所有 owner 直连事件串行进入
```

约束：

```text
不按 peer 建线程
不按群建线程
私聊和群聊都在同一个 QQ 池内多路复用
QQ 池 worker 数量固定
Owner 线程不参与 QQ 池
同一会话不创建循环，只提交任务
```

### B. 自有客户端侧

```text
Web / Qt / 移动端：共享另一个有界线程池
按 session 多路复用
不为每个 SSE 连接、每个 endpoint、每个请求建线程
```

### 线程间通信

```text
主循环 -> 用户线程/池：线程安全 queue.put
执行线程 -> 主循环/SSE：loop.call_soon_threadsafe
定时钩子：挂到所属执行线程的 loop.call_at
```

### 失败隔离

```text
QQ 池 worker 卡死：池内替换 worker，其他会话继续
Owner 线程卡死：单独告警/重启，不阻塞主循环
自有客户端池卡死：主循环仍可服务，池 supervisor 替换
主循环卡死：属于架构违规，用户代码不允许回主循环
```

### 不变量

```text
QQ 私聊/群聊共用池，不按会话建循环
Owner 只有一条循环
自有客户端只共享池
主循环永不执行用户 hook
每个池 worker 只有一个事件循环
```


## 8. AI 池、钩子分类与监控（2026-11-30 补充）

### AI 收发池

```text
QQ/客户端执行池只负责接入、记录、投递
AI 请求进入独立 AI 池
AI 回复进入独立 outbound 队列
```

```text
session queue（每会话 FIFO）
  -> coalescer（可选短窗口合并）
  -> AI worker pool
  -> outbound queue
  -> delivery / QQ / client
```

规则：

```text
同一会话同时最多一个在途 AI 请求
连续消息先全部落库，再合并成一批上下文
合并不是覆盖：保留每条消息和顺序
可配置窗口；超时/不同意图不合并
群聊默认只记录，命中触发条件才进 AI 池
```

### 钩子分类

```text
timed hook    call_at，只负责到点投递，不执行业务
message hook  新消息
state hook    已读/撤回/在线状态
media hook    图片/语音/文件
system hook   启动/退出/重载/健康检查
```

每类钩子登记：

```text
priority
timeout
retry
affinity（owner / qq_pool / client_pool）
```

优先级：

```text
P0 owner
P1 私聊
P2 群聊
P3 后台维护
```

钩子只做入队和轻量路由，业务在执行池。

### 卡死监控

```text
worker 心跳/lease
-> 进程内 watchdog 发现超时
-> 替换 worker、任务重试（幂等）
-> 监控线程自身失效时，外部 supervisor 通过心跳文件/端口重启进程
```

允许 worker 在监控发现前短暂卡死，但必须有：

```text
lease 超时
任务幂等键
替换/重启策略
告警
```

Python 线程无法强杀；真正的硬隔离使用进程池或独立微服务。

### CPU 密集微服务

```text
先 profiling 找热点
确认是 CPU 瓶颈后拆到 Rust/C++/Go 微服务
本地 RPC/HTTP，超时、熔断、降级
Python 只做编排
```

不提前拆；I/O 等待仍留在 AI 池。


## 9. 本次升级范围说明（2026-11-30）

```text
本次升级不引入任何 Rust/C++/Go 微服务。
检索、图片、JSON、搜索等优化全部在 Python 进程内完成。
微服务只作为未来候选，不进入本轮实现和提交。
```

## 9. CPU 热点与优化顺序（2026-11-30）

先采样，不先拆微服务。候选热点：

```text
1. 记忆检索 / BM25 / 分词 / 融合排序
2. 图片解码、压缩、GIF 抽帧、base64
3. 历史与表情 data URL 序列化
4. 全局 LIKE 搜索（后续 FTS5）
5. prompt 构造 / 回复解析
6. 启动迁移 / 哈希
```

优先优化：

```text
1. py-spy/cProfile 采样，确认 CPU 占比
2. 历史媒体改为签名 URL / 缩略图，不内联 data URL
3. 全局搜索加 SQLite FTS5
4. 记忆检索加缓存，避免每轮全量重建
5. 图片处理放独立进程池，不阻塞 AI worker
```

暂不拆 Rust/Go 微服务。只有采样证明 CPU 是主要瓶颈后再拆：

```text
检索服务
图片处理服务
大规模全文搜索
```

不拆：钩子分发、JSON 小对象、消息记录、SSE、定时器。
