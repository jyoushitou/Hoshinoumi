# QQ 私聊 + 群聊共享线程池（v35.12.0.1）
# 固定 worker，不为每个 peer/群建线程；任务只做有界工作。
from __future__ import annotations

import os
from concurrent.futures import ThreadPoolExecutor, Future


def _env_int(name, default):
    try:
        return max(1, int(os.getenv(name, default)))
    except (TypeError, ValueError):
        return default


class QQPool:
    """QQ 私聊和群聊共用的有界执行池。"""

    def __init__(self, workers=None, name="qq"):
        self.name = name
        self.workers = int(workers or _env_int("NAO_QQ_POOL_WORKERS", 4))
        self._executor = ThreadPoolExecutor(
            max_workers=self.workers, thread_name_prefix=f"nao-{name}")
        self.submitted = 0
        self.failed = 0

    def submit(self, fn, *args, **kwargs) -> Future:
        self.submitted += 1
        future = self._executor.submit(fn, *args, **kwargs)
        future.add_done_callback(self._done)
        return future

    def _done(self, future):
        if future.cancelled() or future.exception() is not None:
            self.failed += 1

    def stats(self):
        return {
            "name": self.name,
            "workers": self.workers,
            "submitted": self.submitted,
            "failed": self.failed,
        }

    def shutdown(self, wait=True):
        self._executor.shutdown(wait=wait, cancel_futures=False)


_qq_pool = None


def get_qq_pool():
    global _qq_pool
    if _qq_pool is None:
        _qq_pool = QQPool()
    return _qq_pool


class OwnerThread:
    """Owner 专用单线程：串行、不被 QQ/Client 池挤占。"""

    def __init__(self, name="owner"):
        self.name = name
        self.workers = 1
        self._executor = ThreadPoolExecutor(max_workers=1, thread_name_prefix="nao-owner")
        self.submitted = 0
        self.failed = 0

    def submit(self, fn, *args, **kwargs):
        self.submitted += 1
        future = self._executor.submit(fn, *args, **kwargs)
        future.add_done_callback(self._done)
        return future

    def _done(self, future):
        if future.cancelled() or future.exception() is not None:
            self.failed += 1

    def stats(self):
        return {"name": self.name, "workers": 1,
                "submitted": self.submitted, "failed": self.failed}

    def shutdown(self, wait=True):
        self._executor.shutdown(wait=wait, cancel_futures=False)


_owner = None


def get_owner_thread():
    global _owner
    if _owner is None:
        _owner = OwnerThread()
    return _owner


class ClientPool:
    """Web / Qt / 移动端共用有界线程池。"""

    def __init__(self, workers=None, name="client"):
        self.name = name
        self.workers = int(workers or _env_int("NAO_CLIENT_POOL_WORKERS", 4))
        self._executor = ThreadPoolExecutor(
            max_workers=self.workers, thread_name_prefix="nao-client")
        self.submitted = 0
        self.failed = 0

    def submit(self, fn, *args, **kwargs):
        self.submitted += 1
        future = self._executor.submit(fn, *args, **kwargs)
        future.add_done_callback(self._done)
        return future

    def _done(self, future):
        if future.cancelled() or future.exception() is not None:
            self.failed += 1

    def stats(self):
        return {"name": self.name, "workers": self.workers,
                "submitted": self.submitted, "failed": self.failed}

    def shutdown(self, wait=True):
        self._executor.shutdown(wait=wait, cancel_futures=False)


_client = None


def get_client_pool():
    global _client
    if _client is None:
        _client = ClientPool()
    return _client
