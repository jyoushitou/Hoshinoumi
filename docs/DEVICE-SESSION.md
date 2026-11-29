# 设备登录限制（v1）

## 规则

```text
同一账号可以登录多台设备。
同一台设备同时只能登录一个账号。
新账号登录时，如果该设备已有其他账号，返回 409 device_in_use。
切换账号必须先退出当前账号。
```

## 设备 ID

Web 端首次启动生成并保存在 localStorage：

```text
hsh_device_id
```

所有 API 请求带：

```text
x-device-id: <uuid>
```

登录请求也使用这个 header。缺失或长度不在 `8..128` 时：

```text
400 device_required
```

原生 Qt / 移动端建议使用系统 MachineGuid / ANDROID_ID 作为设备 ID，而不是随机 UUID。

## 网关会话

网关维护：

```text
device_id -> { sid, user_id }
```

登录成功时：

```text
同一用户同设备 -> 复用 sid
不同用户同设备 -> 409 device_in_use
同用户不同设备 -> 各自 sid，允许
```

JWT 里增加：

```text
sid     设备会话 id
device  设备 id
```

每次 `/api/*` 鉴权都会校验：

```text
token.sid == device_sessions[token.device].sid
x-device-id 与 token.device 一致
```

退出登录调用：

```text
POST /api/logout
```

只清除当前设备的绑定。

设备会话持久化到：

```text
data/device_sessions.json
```

该文件已在 `.gitignore`，网关重启后会恢复，不会让所有设备掉线。

## 验证结果

```text
同设备登录 owner -> 200
同设备登录另一账号 -> 409 device_in_use
另一设备登录另一账号 -> 200
同账号两台设备 -> 200
退出后同设备换账号 -> 200
跨设备使用旧 token -> 401
网关重启后原 token -> 200
```

## 边界

- Web 设备 ID 存在 localStorage，清空浏览器数据会生成新设备；这是浏览器端的固有限制。
- 同一浏览器的多个标签共享设备 ID，因此不能同时挂两个账号。
- 同一账号在其他浏览器/设备上仍可登录，这是需求允许的。
- 若需要更强设备绑定，Windows Qt 端改用注册表 MachineGuid；Android 使用 ANDROID_ID / Keystore。
