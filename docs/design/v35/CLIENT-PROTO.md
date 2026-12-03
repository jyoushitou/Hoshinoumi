# v35.12 客户端 Proto 通讯计划

> 状态：计划
> 目标：Web 继续使用 HTTP/SSE；Qt 与自研客户端优先 protobuf；HTTP 同时作为 Web 主通道和原生客户端回退。
> 不做：本轮不引入微服务。

## 1. 拓扑

```text
Web / 旧客户端
  HTTP + SSE -> Nginx -> Gateway(HTTP 27005)

Qt / 自研客户端
  Protobuf/TCP -> Gateway(Proto 27008)
                    │
                    └─ 内部继续走现有 /internal proto -> Worker
```

Gateway 双栈，不复制业务逻辑：HTTP Router 与 Proto Router 共用同一套后端调用和鉴权结果。

## 2. 包与帧

新增 `proto/nao/v1/client_v1.proto`：

```proto
message ClientRequest {
  string request_id = 1;
  string path = 2;              // /api/login, /api/history ...
  string http_method = 3;       // GET/POST/PATCH/DELETE
  string token = 4;             // JWT access，登录请求为空
  string device_id = 5;
  google.protobuf.Struct params = 6;
  map<string,string> query = 7;
}

message ClientResponse {
  string request_id = 1;
  int32 status = 2;
  string error = 3;
  google.protobuf.Struct data = 4;
}

message ClientPush {
  string request_id = 1;         // 对应流式请求
  string event = 2;              // messages / refresh / chat_delta
  google.protobuf.Struct data = 3;
}
```

复用 CommonNet 12 字节帧：

```text
8 字节 msg_id + 4 字节 body length + protobuf body
```

业务消息 ID 从 1000 起；请求/响应/推送用 request_id 关联。

## 3. Gateway 端

```text
Net::Server::Server 监听 proto 端口
-> 解析 ClientRequest
-> 复用现有 JWT 校验 / device 绑定
-> 复用 BackendClient 调 /internal/*
-> ClientResponse
-> 流式请求：同连接推送 ClientPush(chat_delta)
```

配置新增：

```json
"protoListenHost": "127.0.0.1",
"protoListenPort": 27008,
"protoEnabled": true
```

协议错误码：

```text
400 bad_frame / invalid_proto
401 unauthorized
409 device_in_use
429 rate_limited
503 backend_unavailable
```

## 4. Qt 端

```text
clients/qt/src/proto_client.{h,cpp}
  QTcpSocket + 4/12 字节帧
  protobuf ClientRequest / ClientResponse
  request_id -> pending
  断线重连 + token refresh
  chat_delta 增量
```

Qt 保留 HTTP 仅用于：

```text
首次登录前的服务发现 / 健康检查（可选）
兼容回退开关
```

正式聊天、历史、发送、已读、撤回全部走 proto；不再为这些 API 使用 SSE。

## 5. 自研客户端

统一生成 `client_v1.proto`；语言无关要求：

```text
不依赖 Qt
帧长度上限 1MB
幂等 request_id
token 过期 -> 重连/refresh
流式 chat_delta 以 done=true 结束
```

## 6. 兼容与迁移

```text
阶段 1：新增 proto 契约 + 帧编解码测试
阶段 2：Gateway 双栈，HTTP 行为不变
阶段 3：Qt 登录/历史/发送走 proto，HTTP 回退开关保留
阶段 4：自研客户端接入
阶段 5：HTTP/SSE 继续作为 Web 主通道；Qt 主用 proto，HTTP 仅回退
```

## 7. 验收

```text
HTTP 现有接口零回归
Qt 冷启动 -> proto 登录 -> 会话/历史 -> 发送 -> chat_delta
断线重连后 request 不重复
同账号多设备 proto 推送
JWT 过期 refresh 后请求继续
```

## 8. 状态

```text
契约/计划        进行中
Gateway proto    ⬜
Qt proto client  ⬜
自研客户端       ⬜
双栈回归         ⬜
```
