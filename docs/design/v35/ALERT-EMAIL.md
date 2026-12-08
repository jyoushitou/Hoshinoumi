# v35.12.4 邮件告警线程计划

> 状态：计划
> 目标：一个专用线程负责发邮件；不可恢复异常时通知 owner。
> 原则：发信线程只做发信，不阻塞主循环；失败不影响业务。

## 1. 拓扑

```text
业务进程
  ├─ 主循环 / QQ loop / Owner / AI
  ├─ 告警入口 alert(kind, payload)
  │     -> 有界队列（不阻塞）
  └─ EmailWorker（唯一专用线程）
        -> SMTP / 重试 / 限频
```

只允许一个 EmailWorker 线程；不为每封邮件建线程。

## 2. 不可恢复异常

触发条件：

```text
进程启动失败
主循环未捕获异常
QQ executor 线程死亡
watchdog 连续超时
数据库不可用且无法降级
配置/密钥损坏
关键端口绑定失败
```

不触发：

```text
普通业务异常
单条消息失败
AI 超时（可降级）
用户输入错误
```

## 3. 邮件内容

```text
实例 ID / 主机名
版本 / 启动时间
异常类型 / 摘要 / traceback
最近 N 条错误日志
时间（CST）
请求/任务 ID（若有）
```

禁止包含：

```text
access/refresh token
密码
API key
完整聊天内容
```

## 4. 队列与重试

```text
有界队列（默认 32）
发送失败指数退避
最多 3 次
SMTP 超时 10s
失败只写本地日志，不阻塞
```

持久化：

```text
待发邮件落盘 data/alert_outbox/
重启后补发
成功/过期清理
```

## 5. 防邮件风暴

```text
fingerprint = 异常类型 + 关键栈帧
同一 fingerprint 冷却 10 分钟
全局限流：每小时最多 6 封
严重级别：
  critical 立即
  error    合并摘要
```

## 6. 配置

```text
config/alert_email.json
{
  "enabled": true,
  "smtp": {
    "host": "smtp.example.com",
    "port": 587,
    "user": "alert@example.com",
    "password": "CHANGE_ME",
    "tls": true,
    "timeout": 10
  },
  "from": "alert@example.com",
  "to": ["owner@example.com"]
}

模板：config/alert_email.example.json
配置文件不入库；只允许运行时读取
```

密码从环境/密钥存储读取，不写仓库。

## 7. 接入点

```text
run.py
  sys.excepthook
  threading.excepthook
  asyncio loop exception_handler

bot/runtime/watchdog.py
  连续超时 -> alert

bot/app/loop.py
  serve 启动失败 -> alert

bot/infra/conn.py
  DB 不可恢复 -> alert
```

## 8. 版本拆分

```text
v41.0.2.0  告警入口 / 有界队列 / 本地 outbox
v41.0.2.1  EmailWorker 线程 / SMTP / TLS
v41.0.2.2  异常钩子 / watchdog 接入
v41.0.2.3  限频 / 去重 / 重启补发 / 验收
```

## 9. 验收

```text
故意抛未捕获异常 -> 收到邮件
SMTP 挂掉 -> 主循环不阻塞
重启后待发邮件补发
同一异常 10 分钟内不重复轰炸
邮件不含 token/密码/聊天正文
```

## 10. 不做

```text
不为每封邮件建线程
不在主循环做 SMTP
不把邮件当唯一告警（本地日志仍保留）
```
