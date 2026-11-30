# 每用户单例运行时：有事件才安排一次 flush，无 while 轮询。
from __future__ import annotations

import asyncio
from collections import deque

_runtimes = {}


class UserRuntime:
    def __init__(self, user_id):
        self.user_id = str(user_id)
        self.inbox = deque()
        self.mailboxes = set()
        self.flush_scheduled = False
        self.failures = 0
        self.dead_letters = 0


def get_runtime(user_id):
    uid = str(user_id)
    rt = _runtimes.get(uid)
    if rt is None:
        rt = UserRuntime(uid)
        _runtimes[uid] = rt
    return rt


def subscribe(user_id):
    q = asyncio.Queue(maxsize=64)
    get_runtime(user_id).mailboxes.add(q)
    return q


def unsubscribe(user_id, q):
    rt = _runtimes.get(str(user_id))
    if not rt:
        return
    rt.mailboxes.discard(q)
    if not rt.mailboxes and not rt.inbox and not rt.flush_scheduled:
        _runtimes.pop(str(user_id), None)


def publish(user_id, kind, data=None):
    try:
        loop = asyncio.get_running_loop()
    except RuntimeError:
        return
    rt = get_runtime(user_id)
    rt.inbox.append({"event": str(kind or "messages"), "data": data or {}})
    if not rt.flush_scheduled:
        rt.flush_scheduled = True
        loop.call_soon(_flush, str(user_id))


def _flush(user_id):
    rt = _runtimes.get(str(user_id))
    if not rt:
        return
    batch = list(rt.inbox)
    rt.inbox.clear()
    try:
        if batch:
            for box in list(rt.mailboxes):
                for event in batch:
                    try:
                        box.put_nowait(event)
                    except asyncio.QueueFull:
                        # 不阻塞：丢这一批，客户端最终用 history/outbox 对账
                        break
        rt.failures = 0
    except Exception as exc:
        rt.failures += 1
        # 只把本批放回队首；已投递的可能重复，但事件是幂等的
        for event in reversed(batch):
            rt.inbox.appendleft(event)
        if rt.failures > 3:
            for _ in range(len(batch)):
                if rt.inbox:
                    rt.inbox.popleft()
            rt.dead_letters += len(batch)
            rt.failures = 0
            try:
                import logging
                logging.getLogger("delivery.runtime").exception(
                    "[runtime] flush 连续失败，丢弃 %s 个事件（%s）", len(batch), exc)
            except Exception:
                pass
    finally:
        rt.flush_scheduled = False
        if rt.inbox and not rt.flush_scheduled:
            rt.flush_scheduled = True
            loop = asyncio.get_running_loop()
            if rt.failures:
                loop.call_later(min(2.0, 0.05 * (2 ** rt.failures)), _flush, str(user_id))
            else:
                loop.call_soon(_flush, str(user_id))
