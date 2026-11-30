# SSE 唤醒：只发“有新消息”，客户端收到后拉 outbox。
from __future__ import annotations

import asyncio
import hmac

from aiohttp import web

from ..delivery import hub, runtime
from ..infra import repo_delivery, tenant


async def handle_events(request):
    try:
        endpoint_id = int(request.query.get("endpoint_id") or 0)
    except ValueError:
        return web.json_response({"ok": False, "error": "bad_endpoint"}, status=400)
    token = (request.query.get("endpoint_token") or "").strip()
    row = repo_delivery.endpoint_by_id(tenant.owner_id(), endpoint_id)
    if not row or not row.get("enabled") or not token:
        return web.json_response({"ok": False, "error": "endpoint_auth_failed"}, status=403)
    if not hmac.compare_digest(row.get("token_hash", ""), hub.hash_token(token)):
        return web.json_response({"ok": False, "error": "endpoint_auth_failed"}, status=403)

    response = web.StreamResponse(status=200, headers={
        "Content-Type": "text/event-stream; charset=utf-8",
        "Cache-Control": "no-cache, no-store",
        "Connection": "keep-alive",
        "X-Accel-Buffering": "no",
    })
    await response.prepare(request)
    await response.write(b"event: ready\ndata: {}\n\n")
    queue = runtime.subscribe(row.get("user_id") or tenant.owner_id())
    try:
        while True:
            try:
                item = await asyncio.wait_for(queue.get(), timeout=20)
            except asyncio.TimeoutError:
                await response.write(b": ping\n\n")
            else:
                import json
                kind = str(item.get("event") or "messages")
                data = json.dumps(item.get("data") or {}, ensure_ascii=False)
                await response.write(("event: " + kind + "\ndata: " + data + "\n\n").encode())
    except (asyncio.CancelledError, ConnectionResetError, ConnectionAbortedError):
        pass
    finally:
        runtime.unsubscribe(row.get("user_id") or tenant.owner_id(), queue)
    return response
