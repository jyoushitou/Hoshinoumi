# ===================== 实例用户目录（v35.9） =====================
# 新建私聊/群聊时列出实例内用户；不返回密码等敏感字段。
from __future__ import annotations

from ..infra import repo_users
from .common import json_response


def _row(row):
    return {
        "id": str(row.get("id") or ""),
        "name": str(row.get("nickname") or row.get("id") or ""),
        "nickname": str(row.get("nickname") or ""),
        "role": str(row.get("role") or "user"),
        "status": str(row.get("status") or "active"),
        "created_at": str(row.get("created_at") or ""),
    }


async def handle_list(request):
    rows = [_row(x) for x in repo_users.list_users() if str(x.get("id") or "")]
    return json_response({"ok": True, "data": rows, "count": len(rows)})
