# 单个全局 worker lease 监控线程（v35.12.0.5）
from __future__ import annotations

import threading
import time


class Lease:
    def __init__(self, key, timeout=30.0):
        self.key = key
        self.timeout = float(timeout)
        self.last = time.monotonic()
        self.done = False

    def beat(self):
        self.last = time.monotonic()

    def finish(self):
        self.done = True


class Watchdog:
    def __init__(self, interval=1.0, on_timeout=None):
        self.interval = float(interval)
        self.on_timeout = on_timeout
        self._leases = {}
        self._lock = threading.Lock()
        self._stop = threading.Event()
        self._thread = None

    def lease(self, key, timeout=30.0):
        lease = Lease(key, timeout)
        with self._lock:
            self._leases[lease.key] = lease
        return lease

    def remove(self, key):
        with self._lock:
            self._leases.pop(str(key), None)

    def tick(self):
        now = time.monotonic()
        expired = []
        with self._lock:
            for key, lease in list(self._leases.items()):
                if lease.done:
                    self._leases.pop(key, None)
                elif now - lease.last > lease.timeout:
                    self._leases.pop(key, None)
                    expired.append(lease)
        for lease in expired:
            if self.on_timeout:
                self.on_timeout(lease)

    def start(self):
        if self._thread and self._thread.is_alive():
            return
        self._stop.clear()
        self._thread = threading.Thread(
            target=self._run, name="nao-watchdog", daemon=True)
        self._thread.start()

    def _run(self):
        while not self._stop.wait(self.interval):
            try:
                self.tick()
            except Exception:
                pass

    def stop(self, timeout=2.0):
        self._stop.set()
        if self._thread:
            self._thread.join(timeout)


_watchdog = None


def _on_timeout(lease):
    try:
        from ..log import log_err
        log_err(f"[watchdog] 任务超时: {lease.key} > {lease.timeout:.0f}s")
        from ..alerting.email_worker import alert
        alert("watchdog_timeout", f"任务超时: {lease.key} > {lease.timeout:.0f}s", "critical")
    except Exception:
        pass


def get_watchdog():
    global _watchdog
    if _watchdog is None:
        _watchdog = Watchdog(on_timeout=_on_timeout)
    return _watchdog
