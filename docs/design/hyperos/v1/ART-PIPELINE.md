# 本地生图流水线（ComfyUI + Illustrious XL v2.0）

> 用途：给客户端出 Q 版头像、立绘、贴图。不是运行时依赖，只给开发和素材生成用。
> 安装位置：`E:\ai\ComfyUI`（约 15 GB：ComfyUI 本体 + torch cu128 + 6.6 GB 底模）

## 1. 组成

```text
E:\ai\ComfyUI\
├── ComfyUI\                     源码（github master）
│   └── models\checkpoints\Illustrious-XL-v2.0.safetensors   SDXL 动漫底模，6.6 GB
├── venv\                        Python 3.13 + torch 2.11 cu128（Blackwell / sm_120 可用）
├── pdl.py                       8 线程分段下载器（断点续传）
└── downloads\                   日志与临时包
```

## 2. 启动

```powershell
cd E:\ai\ComfyUI\ComfyUI
..\venv\Scripts\python.exe main.py --listen 127.0.0.1 --port 8188
```

打开 <http://127.0.0.1:8188> 是 Web UI；脚本走同一套 HTTP API。

> Blackwell 显卡必须 torch ≥ 2.7 + cu128，否则会出现 `no kernel image is available`。

## 3. 生图

仓库里的 [scripts/gen_art.py](../../../scripts/gen_art.py) 直接调 ComfyUI：

```powershell
# Q 版头像 8 张（随机种子）
python scripts\gen_art.py --prompt "masterpiece, best quality, chibi, 1girl, tomori nao, white hair, long hair, blue eyes, school uniform, green bow, smile, looking at viewer, upper body, simple background" --count 8 --size 1024 --out data\images\gen

# 固定种子复现
python scripts\gen_art.py --prompt "..." --seed 123456 --count 1

# 竖版立绘
python scripts\gen_art.py --prompt "..." --width 832 --height 1216
```

参数默认：`steps 30 / cfg 6.0 / euler_ancestral / normal`（Illustrious 推荐区间）。

## 4. 提示词约定

- **用 Danbooru 风格 tag**，逗号分隔，质量词放最前：`masterpiece, best quality,`
- **对外发布的素材不要写角色名**（`tomori nao` 只在本机自用图里用）；用特征描述：
  `white hair, long hair, blue eyes, school uniform, green bow`
- 头像加 `simple background, upper body, looking at viewer`；
- 负面词统一：`lowres, bad anatomy, bad hands, extra digits, worst quality, low quality, watermark, text, signature, blurry`

## 5. 产物落点

```text
docs/design/hyperos/v1/assets/nao-chibi.png       256×256  悬浮球 / 灵动岛 / 小窗
docs/design/hyperos/v1/assets/nao-chibi@512.png   512×512  人设卡 / 关于页（以后）
```

出图后处理：裁方 → 缩到 256/512 → 覆盖 assets → 重出 `overlay-*.png` 截图。

## 6. 以后可能加的东西

```text
LoRA                        固定画风 / 固定角色
IP-Adapter                  用参考图保证「像」
rembg / 自写抠图             透明背景头像
模型扩充                     Animagine XL 4.0 / NoobAI-XL 1.1（同 SDXL，直接换 ckpt）
```
