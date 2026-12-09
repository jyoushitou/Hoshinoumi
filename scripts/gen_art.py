#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""调用本机 ComfyUI 生图（SDXL / Illustrious 系）。

用法：
  python scripts/gen_art.py --prompt "chibi, 1girl, white hair, blue eyes" --count 8
  python scripts/gen_art.py --prompt "..." --size 1024 --steps 30 --cfg 6 --seed 1234
  python scripts/gen_art.py --prompt "..." --out data/images/gen

依赖：本机跑着 ComfyUI（默认 http://127.0.0.1:8188），模型放在
  <ComfyUI>/models/checkpoints/<ckpt>
"""
from __future__ import annotations

import argparse
import json
import os
import random
import sys
import time
import urllib.parse
import urllib.request
import uuid

DEFAULT_API = os.getenv("NAO_COMFY_URL", "http://127.0.0.1:8188")
DEFAULT_CKPT = os.getenv("NAO_COMFY_CKPT", "Illustrious-XL-v2.0.safetensors")


def _post(url: str, payload: dict, timeout: int = 30) -> dict:
    data = json.dumps(payload).encode("utf-8")
    req = urllib.request.Request(url, data=data, headers={"Content-Type": "application/json"})
    with urllib.request.urlopen(req, timeout=timeout) as r:
        return json.loads(r.read().decode("utf-8"))


def _get(url: str, timeout: int = 30) -> bytes:
    with urllib.request.urlopen(url, timeout=timeout) as r:
        return r.read()


def wait_server(api: str, seconds: int = 90) -> bool:
    end = time.time() + seconds
    while time.time() < end:
        try:
            _get(api + "/system_stats", timeout=3)
            return True
        except Exception:
            time.sleep(2)
    return False


def build_graph(ckpt: str, pos: str, neg: str, w: int, h: int, steps: int,
                cfg: float, seed: int, sampler: str, scheduler: str, prefix: str) -> dict:
    return {
        "1": {"class_type": "CheckpointLoaderSimple", "inputs": {"ckpt_name": ckpt}},
        "2": {"class_type": "CLIPTextEncode", "inputs": {"text": pos, "clip": ["1", 1]}},
        "3": {"class_type": "CLIPTextEncode", "inputs": {"text": neg, "clip": ["1", 1]}},
        "4": {"class_type": "EmptyLatentImage", "inputs": {"width": w, "height": h, "batch_size": 1}},
        "5": {"class_type": "KSampler", "inputs": {
            "seed": seed, "steps": steps, "cfg": cfg,
            "sampler_name": sampler, "scheduler": scheduler, "denoise": 1.0,
            "model": ["1", 0], "positive": ["2", 0], "negative": ["3", 0], "latent_image": ["4", 0],
        }},
        "6": {"class_type": "VAEDecode", "inputs": {"samples": ["5", 0], "vae": ["1", 2]}},
        "7": {"class_type": "SaveImage", "inputs": {"filename_prefix": prefix, "images": ["6", 0]}},
    }


def generate(api: str, graph: dict, out_dir: str, name: str, timeout: int = 600) -> list:
    cid = str(uuid.uuid4())
    res = _post(api + "/prompt", {"prompt": graph, "client_id": cid})
    pid = res.get("prompt_id")
    if not pid:
        raise RuntimeError("提交失败: %s" % res)
    end = time.time() + timeout
    while time.time() < end:
        hist = json.loads(_get(api + "/history/" + pid).decode("utf-8"))
        entry = hist.get(pid)
        if entry:
            outs = []
            for node in entry.get("outputs", {}).values():
                for img in node.get("images", []):
                    q = urllib.parse.urlencode({
                        "filename": img["filename"],
                        "subfolder": img.get("subfolder", ""),
                        "type": img.get("type", "output"),
                    })
                    os.makedirs(out_dir, exist_ok=True)
                    dst = os.path.join(out_dir, name + "_" + img["filename"].split("_")[-1])
                    with open(dst, "wb") as f:
                        f.write(_get(api + "/view?" + q, timeout=120))
                    outs.append(dst)
            return outs
        time.sleep(1.5)
    raise TimeoutError("生成超时: %s" % pid)


def main(argv=None) -> int:
    ap = argparse.ArgumentParser(description="ComfyUI 生图")
    ap.add_argument("--prompt", required=True)
    ap.add_argument("--negative", default="lowres, bad anatomy, bad hands, extra digits, worst quality, low quality, watermark, text, signature, blurry")
    ap.add_argument("--ckpt", default=DEFAULT_CKPT)
    ap.add_argument("--api", default=DEFAULT_API)
    ap.add_argument("--size", type=int, default=1024)
    ap.add_argument("--width", type=int, default=0)
    ap.add_argument("--height", type=int, default=0)
    ap.add_argument("--steps", type=int, default=30)
    ap.add_argument("--cfg", type=float, default=6.0)
    ap.add_argument("--sampler", default="euler_ancestral")
    ap.add_argument("--scheduler", default="normal")
    ap.add_argument("--seed", type=int, default=-1)
    ap.add_argument("--count", type=int, default=1)
    ap.add_argument("--out", default="data/images/gen")
    ap.add_argument("--name", default="gen")
    args = ap.parse_args(argv)

    w = args.width or args.size
    h = args.height or args.size
    if not wait_server(args.api):
        print("ComfyUI 没在 %s 起来（先启动：python main.py --listen 127.0.0.1 --port 8188）" % args.api)
        return 2

    ok = 0
    for i in range(args.count):
        seed = args.seed if args.seed >= 0 else random.randint(1, 2 ** 31 - 1)
        if args.count > 1 and args.seed >= 0:
            seed += i
        graph = build_graph(args.ckpt, args.prompt, args.negative, w, h,
                            args.steps, args.cfg, seed, args.sampler, args.scheduler,
                            "%s_%d" % (args.name, seed))
        try:
            files = generate(args.api, graph, args.out, "%s" % args.name)
        except Exception as e:
            print("失败 seed=%s: %s" % (seed, e))
            continue
        for f in files:
            print("OK %s" % f)
            ok += 1
        meta = {"prompt": args.prompt, "negative": args.negative, "seed": seed,
                "size": [w, h], "steps": args.steps, "cfg": args.cfg,
                "sampler": args.sampler, "scheduler": args.scheduler, "ckpt": args.ckpt}
        with open(os.path.join(args.out, "%s_%d.json" % (args.name, seed)), "w", encoding="utf-8") as f:
            json.dump(meta, f, ensure_ascii=False, indent=1)
    print("完成 %d 张 -> %s" % (ok, args.out))
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
