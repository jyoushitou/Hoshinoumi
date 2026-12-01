# QQ 业务执行域：独立线程 + 单事件循环 + WebSocket 代理（v35.12.0.1）
from __future__ import annotations

import asyncio
import threading


class QQExecutor:
    def __init__(self):
        self._loop = None
        self._thread = None
        self._lock = threading.Lock()

    def _ensure(self):
        with self._lock:
            if self._loop and self._thread and self._thread.is_alive():
                return self._loop
            ready = threading.Event()
            self._loop = asyncio.new_event_loop()

            def run():
                asyncio.set_event_loop(self._loop)
                self._loop.call_soon(ready.set)
                self._loop.run_forever()

            self._thread = threading.Thread(target=run, name="nao-qq-exec", daemon=True)
            self._thread.start()
            ready.wait(2)
            return self._loop

    def submit(self, coro):
        loop = self._ensure()
        from .watchdog import get_watchdog
        lease = get_watchdog().lease(f"qq:{id(coro)}", timeout=180)

        async def _wrapped():
            try:
                return await coro
            finally:
                lease.finish()

        return asyncio.run_coroutine_threadsafe(_wrapped(), loop)

    def stop(self):
        loop = self._loop
        if loop:
            loop.call_soon_threadsafe(loop.stop)


_executor = None


def get_qq_executor():
    global _executor
    if _executor is None:
        _executor = QQExecutor()
    return _executor


class WsProxy:
    """QQ 业务线程通过代理把 ws 操作送回主循环。"""

    def __init__(self, ws, main_loop):
        self._ws = ws
        self._main_loop = main_loop

    @property
    def closed(self):
        return bool(getattr(self._ws, "closed", False))

    async def send(self, data):
        loop = asyncio.get_running_loop()
        if loop is self._main_loop:
            return await self._ws.send(data)
        fut = asyncio.run_coroutine_threadsafe(self._ws.send(data), self._main_loop)
        return await asyncio.wrap_future(fut)

    async def send_bytes(self, data):
        loop = asyncio.get_running_loop()
        if loop is self._main_loop:
            return await self._ws.send(data)
        fut = asyncio.run_coroutine_threadsafe(self._ws.send(data), self._main_loop)
        return await asyncio.wrap_future(fut)

    async def ping(self):
        loop = asyncio.get_running_loop()
        if loop is self._main_loop:
            return await self._ws.ping()
        fut = asyncio.run_coroutine_threadsafe(self._ws.ping(), self._main_loop)
        return await asyncio.wrap_future(fut)

    async def close(self):
        loop = asyncio.get_running_loop()
        if loop is self._main_loop:
            return await self._ws.close()
        fut = asyncio.run_coroutine_threadsafe(self._ws.close(), self._main_loop)
        return await asyncio.wrap_future(fut)

    def __getattr__(self, name):
        return getattr(self._ws, name)
