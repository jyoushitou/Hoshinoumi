# 本地聊天存储、同步与离线直发

> 状态：计划（v35–v41）
> 目标：聊天记录本地优先、可离线写入/直发，联网后幂等同步；冲突不自动覆盖，由消息产生者选择保留哪份。
> 原则：本地 SQLite 是客户端真相，MySQL 是跨设备同步真相；同步是最终一致，不是实时强一致。

## 1. 分层

```text
客户端
  SQLite（WAL）
    messages / conversations / outbox / sync_cursor / conflicts
  本地 UI 直接读写 SQLite
  后台同步器 -> Gateway -> MySQL
  离线直发 DeepSeek（仅文本）

服务端
  Gateway 同步 API（Proto 优先，HTTP 回退）
  MySQL（chat_messages / sync_events / conflict_log / devices）
  QQ/Web 等其他 producer 同样写 outbox
```

## 2. SQLite 表

```sql
messages(
  local_id TEXT PRIMARY KEY,
  producer_id TEXT NOT NULL,      -- 设备/端 ID
  message_id TEXT NOT NULL,       -- 全局稳定 ID，产生时生成
  conversation_id TEXT NOT NULL,
  role TEXT NOT NULL,
  content TEXT NOT NULL,
  kind TEXT DEFAULT 'text',
  created_at INTEGER NOT NULL,
  updated_at INTEGER NOT NULL,
  revision INTEGER NOT NULL DEFAULT 1,
  origin TEXT NOT NULL,           -- local / qq / web / gateway
  sync_state TEXT NOT NULL,       -- local / pending / synced / conflict
  server_revision INTEGER,
  deleted INTEGER DEFAULT 0
);
outbox(
  op_id TEXT PRIMARY KEY,
  message_id TEXT NOT NULL,
  op TEXT NOT NULL,               -- upsert / delete / read
  payload TEXT NOT NULL,
  attempts INTEGER DEFAULT 0,
  next_retry_at INTEGER,
  created_at INTEGER
);
sync_cursor(stream TEXT PRIMARY KEY, cursor TEXT, updated_at INTEGER);
conflicts(
  conflict_id TEXT PRIMARY KEY,
  message_id TEXT NOT NULL,
  local_revision INTEGER,
  server_revision INTEGER,
  local_json TEXT,
  server_json TEXT,
  created_at INTEGER,
  resolved_by TEXT,
  resolution TEXT               -- local / server / merged
);
```

## 3. 同步协议

```text
push: op_id + message_id + revision + base_revision + payload
pull: cursor -> events（upsert/delete/read）
ack:  server_revision + cursor
```

规则：

```text
message_id 由产生者生成，重试不换 ID
upsert 幂等；同一 op_id 只应用一次
revision 单调递增；base_revision 用于检测并发修改
删除是 tombstone，不物理删
同步失败指数退避：5s/15s/60s/5min，联网/前台立即重试
```

## 4. 冲突

触发：

```text
同一 message_id
local.base_revision != server.revision
且内容/状态不同
```

处理：

```text
不自动 last-write-wins
写 conflicts 表，消息标记 conflict
产生者收到 conflict 通知
UI 展示“本地版本 / 服务器版本”
产生者选择：
  保留本地 -> 以新 revision 重新提交
  保留服务器 -> 丢弃本地改动
  合并（仅文本）-> 产生新 revision
选择写入 conflict_log，并同步给其他设备
```

原则：只有**产生该消息的设备/用户**能做选择；其他端只读等待。

## 5. 离线直发 DeepSeek

```text
允许：文本消息、普通聊天
不允许：图片/语音/工具/记忆写入/主动消息/Agent
```

流程：

```text
检测 Gateway 不可用
-> 本地生成 user message（sync_state=local）
-> 调 DeepSeek API（本地配置的 key）
-> 本地生成 assistant message
-> 写入 SQLite
-> 标记 offline_degraded=true
-> 联网后进入 outbox 补同步
```

降级体验必须明确：

```text
无长期记忆
无工具调用
无人设状态同步
无多端已读
可能重复/顺序不同
UI 显示“离线模式”
```

Key 安全：

```text
DPAPI 加密
不写日志
不进入同步 payload
```

## 6. MySQL 服务端

```sql
chat_messages(
  message_id VARCHAR(64) PRIMARY KEY,
  conversation_id VARCHAR(128),
  producer_id VARCHAR(64),
  role VARCHAR(16),
  content MEDIUMTEXT,
  revision INT,
  deleted TINYINT,
  created_at BIGINT,
  updated_at BIGINT
);
sync_events(
  seq BIGINT AUTO_INCREMENT PRIMARY KEY,
  message_id VARCHAR(64),
  op VARCHAR(16),
  revision INT,
  payload JSON,
  created_at BIGINT
);
conflict_log(...);
devices(device_id, last_cursor, last_seen_at);
```

索引：

```text
(conversation_id, created_at)
(producer_id, updated_at)
sync_events(seq)
```

## 7. 版本拆分

| 版本 | 内容 |
|---|---|
| v35.14.0.0 | SQLite schema / WAL / DAO / 本地写入 |
| v35.14.1.0 | outbox + sync_cursor 基础 |
| v36.4.0.0 | 本地优先读写；在线后台同步 |
| v36.4.1.0 | 同步调度、退避、前台触发 |
| v37.4.0.0 | revision/base_revision 冲突检测 |
| v37.4.1.0 | 产生者选择 UI + conflict_log |
| v39.4.0.0 | 离线直发 DeepSeek + 本地保存 |
| v39.4.1.0 | 离线模式 UI / 能力降级提示 |
| v40.5.0.0 | MySQL 同步服务 + 多设备 cursor |
| v40.5.1.0 | 去重/顺序/已读同步 |
| v41.8.0.0 | MySQL 迁移/回填/备份 |
| v41.8.1.0 | 冲突修复工具 / 审计 / 压测 |

## 8. 验收

```text
断网写消息不丢
恢复网络自动补传，不重复
两台设备同一消息冲突不静默覆盖
产生者选择后其他端最终一致
离线直发能聊，但明确显示降级
MySQL 可从 SQLite 全量回填
```

## 9. 不做

```text
不做实时强一致
不做自动合并所有冲突
不做离线图片/语音/工具
不把 DeepSeek key 同步到服务端
不物理删除聊天记录（先 tombstone）
```
