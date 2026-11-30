# 表情目录 API（v35.11.1.5 后端补齐）
from __future__ import annotations

import base64
import mimetypes
from pathlib import Path

from .common import json_response

ROOT = Path(__file__).resolve().parents[2]


async def handle_list(request):
    """GET /api/stickers：返回 images 表中的图片 data URL，供客户端表情面板。"""
    from ..infra.conn import get_cursor
    c = get_cursor()
    rows = []
    try:
        c.execute("SELECT md5_hash,file_path,tags FROM images ORDER BY id DESC LIMIT 60")
        rows = [dict(r) for r in (c.fetchall() or [])]
    finally:
        try: c.close()
        except Exception: pass
    out = []
    for row in rows:
        raw_path = str(row.get("file_path") or "").strip()
        if not raw_path:
            continue
        path = Path(raw_path)
        if not path.is_absolute():
            path = ROOT / path
        if not path.is_file():
            continue
        try:
            body = path.read_bytes()
        except Exception:
            continue
        if not body or len(body) > 2 * 1024 * 1024:
            continue
        mime = mimetypes.guess_type(path.name)[0] or "image/png"
        out.append({
            "id": str(row.get("md5_hash") or ""),
            "tags": str(row.get("tags") or ""),
            "url": "data:" + mime + ";base64," + base64.b64encode(body).decode(),
        })
        if len(out) >= 60:
            break
    return json_response({"ok": True, "data": out, "count": len(out)})
