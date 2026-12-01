# AI 收发池：同会话串行、全局有界并发（v35.12.0.4）
from __future__ import annotations

import asyncio


class AIPool:
    def __init__(self, max_concurrency=4):
        self.max_concurrency = max(1, int(max_concurrency))
        self._sem = None
        self._locks = {}
        self._loop = None

    def _ensure(self):
        loop = asyncio.get_running_loop()
        if self._sem is None or self._loop is not loop:
            self._loop = loop
            self._sem = asyncio.Semaphore(self.max_concurrency)
            self._locks = {}
        return self._sem

    def _lock(self, session_id):
        key = str(session_id or "")
        lock = self._locks.get(key)
        if lock is None:
            lock = asyncio.Lock()
            self._locks[key] = lock
        return lock

    async def run(self, session_id, factory):
        """factory 是 async callable；同一 session 串行，全局 max_concurrency。"""
        sem = self._ensure()
        from .watchdog import get_watchdog
        lease = get_watchdog().lease(f"ai:{session_id}", timeout=180)
        try:
            async with self._lock(session_id):
                async with sem:
                    return await factory()
        finally:
            lease.finish()


_pool = None


def get_ai_pool():
    global _pool
    if _pool is None:
        _pool = AIPool()
    return _pool
