# 流式聊天任务：POST 启动，GET 拉增量（v35.11.1.3）
from __future__ import annotations

import asyncio
import time
import uuid

from .common import json_response
from ..infra import repo_conversation, tenant

_JOBS = {}


def _cleanup():
    cutoff = time.time() - 600
    for jid, job in list(_JOBS.items()):
        if job.get("updated", 0) < cutoff:
            _JOBS.pop(jid, None)


async def _run(job_id, message, target_id, user_id):
    job = _JOBS[job_id]
    try:
        from ..ai.client import get_character_reply
        from ..delivery import hub

        def on_delta(delta):
            job["text"] += str(delta or "")
            job["updated"] = time.time()
            try:
                hub.notify_chat_delta(user_id, job_id, job["text"], False)
            except Exception:
                pass

        reply = await get_character_reply(message, target_id, on_delta=on_delta)
        if not reply:
            job.update(done=True, error="empty_reply", updated=time.time())
            return
        if not job["text"]:
            # fallback: provider 不支持流式时至少一次性给完整回复
            job["text"] = reply
        try:
            hub.notify_chat_delta(user_id, job_id, reply, True)
        except Exception:
            pass
        repo_conversation.append(user_id=user_id, target_id=target_id, content=message,
                                 role="user", channel="web", thread_id=f"web:private:{target_id}")
        repo_conversation.append(user_id=user_id, target_id=target_id, content=reply,
                                 role="assistant", channel="web", thread_id=f"web:private:{target_id}")
        job.update(done=True, reply=reply, updated=time.time())
    except Exception as exc:
        job.update(done=True, error=str(exc), updated=time.time())


async def handle_start(request):
    _cleanup()
    try:
        body = await request.json()
    except Exception:
        return json_response({"ok": False, "error": "invalid_json"}, 400)
    message = str(body.get("message") or "").strip()
    target = str(body.get("target_id") or "").strip()
    if not message:
        return json_response({"ok": False, "error": "empty_message"}, 400)
    if not target:
        return json_response({"ok": False, "error": "missing_target_id"}, 400)
    job_id = uuid.uuid4().hex
    _JOBS[job_id] = {"text": "", "done": False, "error": "", "updated": time.time()}
    asyncio.create_task(_run(job_id, message, target, tenant.owner_id()))
    return json_response({"ok": True, "job_id": job_id})


async def handle_get(request):
    job = _JOBS.get(str(request.match_info.get("job") or ""))
    if not job:
        return json_response({"ok": False, "error": "job_not_found"}, 404)
    return json_response({"ok": True, "job_id": str(request.match_info.get("job")),
                          "text": job.get("text", ""), "done": bool(job.get("done")),
                          "reply": job.get("reply", ""), "error": job.get("error", "")})
