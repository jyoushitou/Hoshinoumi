# 每用户单例运行时：有事件才由线程池执行一次 flush，不在主循环跑用户回调。
from __future__ import annotations

import asyncio
import threading
import time
from collections import deque

from ..runtime.pools import get_client_pool, get_owner_thread

_runtimes = {}
_lock = threading.Lock()


class UserRuntime:
    def __init__(self, user_id):
        self.user_id = str(user_id)
        self.inbox = deque()
        self.mailboxes = set()
        self.flush_scheduled = False
        self.failures = 0
        self.dead_letters = 0
        self.loop = None
        self.last_flush_thread = None
        self.executor = None


def get_runtime(user_id):
    uid = str(user_id)
    with _lock:
        rt = _runtimes.get(uid)
        if rt is None:
            rt = UserRuntime(uid)
            _runtimes[uid] = rt
        return rt


def subscribe(user_id):
    loop = asyncio.get_running_loop()
    q = asyncio.Queue(maxsize=64)
    rt = get_runtime(user_id)
    rt.loop = loop
    rt.mailboxes.add(q)
    return q


def unsubscribe(user_id, q):
    rt = _runtimes.get(str(user_id))
    if not rt:
        return
    rt.mailboxes.discard(q)
    if not rt.mailboxes and not rt.inbox and not rt.flush_scheduled:
        with _lock:
            _runtimes.pop(str(user_id), None)


def _is_owner(user_id):
    uid = str(user_id)
    if uid in ("__owner__", "owner"):
        return True
    try:
        from ..infra import tenant
        return uid == str(tenant.owner_id())
    except Exception:
        return False


def _executor_for(rt):
    if rt.executor is None:
        rt.executor = get_owner_thread() if _is_owner(rt.user_id) else get_client_pool()
    return rt.executor


def publish(user_id, kind, data=None):
    rt = get_runtime(user_id)
    with _lock:
        rt.inbox.append({"event": str(kind or "messages"), "data": data or {}})
        if rt.flush_scheduled:
            return
        rt.flush_scheduled = True
    _executor_for(rt).submit(_flush_thread, str(user_id))


def _flush_thread(user_id):
    rt = _runtimes.get(str(user_id))
    if not rt:
        return
    rt.last_flush_thread = threading.get_ident()
    with _lock:
        batch = list(rt.inbox)
        rt.inbox.clear()
    try:
        if batch and rt.loop is not None:
            for box in list(rt.mailboxes):
                for event in batch:
                    # asyncio.Queue 只能在所属 loop 线程操作
                    rt.loop.call_soon_threadsafe(_put_nowait, box, event)
        rt.failures = 0
    except Exception:
        rt.failures += 1
        with _lock:
            for event in reversed(batch):
                rt.inbox.appendleft(event)
        if rt.failures > 3:
            with _lock:
                for _ in range(len(batch)):
                    if rt.inbox:
                        rt.inbox.popleft()
            rt.dead_letters += len(batch)
            rt.failures = 0
        else:
            # 退避在 worker 线程，不阻塞主循环
            time.sleep(min(2.0, 0.05 * (2 ** rt.failures)))
    finally:
        with _lock:
            rt.flush_scheduled = False
            pending = bool(rt.inbox)
            if pending and not rt.flush_scheduled:
                rt.flush_scheduled = True
        if pending:
            _executor_for(rt).submit(_flush_thread, str(user_id))


def _put_nowait(box, event):
    try:
        box.put_nowait(event)
    except asyncio.QueueFull:
        pass
