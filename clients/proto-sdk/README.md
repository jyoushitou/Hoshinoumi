# Nao Proto SDK (C++17)

不依赖 Qt，复用 Gateway Proto(27008)。

## API

```cpp
nao::proto::Client client(io, "127.0.0.1", 27008);
client.start();
client.login(user, password, device, [](const nao::proto::ClientResponse& r) {
    // r.status(), r.error(), r.data()
});
client.requestJson("/api/history?target_id=...", "GET", token, device, "", cb);
```

规则：

```text
12 字节 CommonNet 帧（8 msg_id + 4 length）
request_id -> pending 回调
连接 __ready__ 前请求排队
连接失败/断开通过 state 回调通知
单帧上限 1 MB
```

## 构建

```powershell
cmake -S clients/proto-sdk -B clients/proto-sdk/build `
  -DCMAKE_PREFIX_PATH=D:/vcpkg/installed/x64-mingw-static
cmake --build clients/proto-sdk/build
```

需要 Qt MinGW 工具链（与 CommonNet/protobuf 静态库 ABI 一致）。

## 冒烟

```powershell
$env:NAO_TEST_USER='82289153'
$env:NAO_TEST_PASSWORD='...'
clients/proto-sdk/build/nao-proto-sdk-smoke.exe
```

输出 `status=200` 即登录成功。
