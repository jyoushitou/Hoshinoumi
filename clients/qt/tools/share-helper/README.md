# Windows native share helper

MSVC + C++/WinRT 独立进程，Qt (MinGW) 通过 QProcess 调用。

## 构建

```powershell
cmake -S clients/qt/tools/share-helper -B clients/qt/tools/share-helper/build -G "Visual Studio 18 2026" -A x64
cmake --build clients/qt/tools/share-helper/build --config Release
```

输出：

```text
clients/qt/tools/share-helper/build/Release/share-helper.exe
```

Qt 构建时会复制到：

```text
clients/qt/build-mingw/share-helper.exe
```

## 调用

```text
share-helper.exe <file> <hwnd>
```

成功时保持进程 60 秒，等待 Windows 分享面板。
