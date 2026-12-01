# QQ ingress 到共享线程池的准入调度（v35.12.0.1）
# 线程池只做轻量准入；真正的异步业务仍回到主事件循环。
from __future__ import annotations

import asyncio

from .pools import get_qq_pool


def dispatch_message(d, ws, handler, loop, tasks, ws_map, done_cb):
    """把普通 QQ 消息先投递到 QQ 共享池，再由主循环启动异步处理。"""
    try:
        get_qq_pool().submit(_admit, d, ws, handler, loop, tasks, ws_map, done_cb)
        return True
    except Exception:
        return False


def _admit(d, ws, handler, loop, tasks, ws_map, done_cb):
    if getattr(ws, "closed", False):
        return
    loop.call_soon_threadsafe(_start, d, ws, handler, loop, tasks, ws_map, done_cb)


def _start(d, ws, handler, loop, tasks, ws_map, done_cb):
    if getattr(ws, "closed", False):
        return
    try:
        task = asyncio.create_task(handler(d, ws))
        tasks.add(task)
        ws_map[task] = ws
        task.add_done_callback(done_cb)
    except Exception:
        pass
