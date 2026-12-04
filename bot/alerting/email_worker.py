# v35.12.4 邮件告警：唯一专用线程 + 有界队列 + 本地 outbox + 重试/限频
from __future__ import annotations

import json
import os
import queue
import smtplib
import threading
import time
import uuid
from collections import deque
from email.message import EmailMessage
from pathlib import Path

Q = queue.Queue(maxsize=int(os.getenv("NAO_ALERT_QUEUE", "32")))
OUTBOX = Path(os.getenv("NAO_ALERT_OUTBOX", "data/alert_outbox"))
CONFIG_PATH = Path(os.getenv("NAO_ALERT_CONFIG", "config/alert_email.json"))
_last_sent = {}
_lock = threading.Lock()
_config_cache = (0.0, {})
_rate_window = deque()
_rate_lock = threading.Lock()
RATE_MAX = int(os.getenv("NAO_ALERT_RATE_MAX", "5"))
RATE_WINDOW_SEC = float(os.getenv("NAO_ALERT_RATE_WINDOW", "60"))
MAX_ATTEMPTS = int(os.getenv("NAO_ALERT_MAX_ATTEMPTS", "8"))


def _config():
    """从 config/alert_email.json 读取 SMTP 配置；文件缺失视为关闭。"""
    global _config_cache
    try:
        mtime = CONFIG_PATH.stat().st_mtime
    except OSError:
        return {}
    if _config_cache[0] == mtime:
        return _config_cache[1]
    try:
        data = json.loads(CONFIG_PATH.read_text(encoding="utf-8"))
        if not isinstance(data, dict):
            data = {}
    except Exception:
        data = {}
    _config_cache = (mtime, data)
    return data


def _enabled():
    return bool(_config().get("enabled", False))


def _fingerprint(kind, message):
    return f"{kind}:{str(message)[:120]}"


def _item_path(item):
    return OUTBOX / f"{item.get('op_id') or uuid.uuid4().hex}.json"


def _write_item(item, path=None):
    OUTBOX.mkdir(parents=True, exist_ok=True)
    path = Path(path) if path else _item_path(item)
    tmp = path.with_suffix(".tmp")
    tmp.write_text(json.dumps(item, ensure_ascii=False, indent=2), encoding="utf-8")
    tmp.replace(path)
    return path


def _drop_item(path):
    try:
        Path(path).unlink()
    except OSError:
        pass


def _next_retry(attempts):
    return time.time() + min(3600, 30 * (2 ** max(0, attempts - 1)))


def _rate_limited():
    now = time.time()
    with _rate_lock:
        while _rate_window and now - _rate_window[0] > RATE_WINDOW_SEC:
            _rate_window.popleft()
        if len(_rate_window) >= RATE_MAX:
            return True
        _rate_window.append(now)
        return False


def _smtp_send(item):
    cfg = _config()
    smtp = cfg.get("smtp") if isinstance(cfg.get("smtp"), dict) else {}
    host = str(smtp.get("host") or cfg.get("smtp_host") or "")
    port = int(smtp.get("port") or cfg.get("smtp_port") or 587)
    to_raw = cfg.get("to") or cfg.get("alert_to") or ""
    to_addr = ", ".join(str(x) for x in to_raw if str(x).strip()) if isinstance(to_raw, list) else str(to_raw)
    from_addr = str(cfg.get("from") or cfg.get("alert_from") or smtp.get("user") or "")
    if not host or not to_addr or not from_addr:
        raise RuntimeError("smtp_not_configured")
    msg = EmailMessage()
    msg["Subject"] = f"[Hoshinoumi] {item['severity']}: {item['kind']}"
    msg["From"] = from_addr
    msg["To"] = to_addr
    msg.set_content(item["message"])
    timeout = float(smtp.get("timeout") or cfg.get("smtp_timeout") or 10)
    with smtplib.SMTP(host, port, timeout=timeout) as client:
        if bool(smtp.get("tls", cfg.get("smtp_tls", True))):
            client.starttls()
        user = str(smtp.get("user") or cfg.get("smtp_user") or "")
        password = str(smtp.get("password") or cfg.get("smtp_password") or "")
        if user and password:
            client.login(user, password)
        client.send_message(msg)


class EmailWorker(threading.Thread):
    def __init__(self):
        super().__init__(name="nao-email-alert", daemon=True)
        self._stop = threading.Event()

    def run(self):
        self._replay()
        while not self._stop.wait(0.5):
            try:
                item = Q.get(timeout=1)
            except queue.Empty:
                self._replay()
                continue
            try:
                self._send(item)
            except Exception:
                pass
            finally:
                Q.task_done()
                self._replay()

    def _replay(self):
        if not OUTBOX.exists():
            return
        now = time.time()
        for path in sorted(OUTBOX.glob("*.json")):
            try:
                item = json.loads(path.read_text(encoding="utf-8"))
            except Exception:
                continue
            if item.get("status") in ("sent", "failed"):
                _drop_item(path)
                continue
            if float(item.get("next_retry") or 0) > now:
                continue
            try:
                self._send(item, path)
            except Exception:
                pass

    def _send(self, item, path=None):
        fp = item["fingerprint"]
        now = time.time()
        with _lock:
            if now - _last_sent.get(fp, 0) < 600:
                if path:
                    _drop_item(path)
                return
        path = _write_item(item, path)
        if not _enabled():
            _drop_item(path)
            return
        if _rate_limited():
            item["next_retry"] = now + RATE_WINDOW_SEC
            _write_item(item, path)
            return
        try:
            _smtp_send(item)
            with _lock:
                _last_sent[fp] = now
            _drop_item(path)
        except Exception as exc:
            item["attempts"] = int(item.get("attempts") or 0) + 1
            item["last_error"] = str(exc)[:300]
            if item["attempts"] >= MAX_ATTEMPTS:
                item["status"] = "failed"
                item["next_retry"] = 0
            else:
                item["next_retry"] = _next_retry(item["attempts"])
            _write_item(item, path)


_worker = None


def start_email_worker():
    global _worker
    if _worker is None or not _worker.is_alive():
        _worker = EmailWorker()
        _worker.start()
    return _worker


def alert(kind, message, severity="error"):
    try:
        start_email_worker()
        now = time.time()
        item = {
            "op_id": uuid.uuid4().hex,
            "kind": str(kind),
            "message": str(message)[:8000],
            "severity": str(severity),
            "time": time.strftime("%Y-%m-%d %H:%M:%S"),
            "fingerprint": _fingerprint(kind, message),
            "attempts": 0,
            "next_retry": 0,
            "status": "pending",
        }
        # 先落盘再入队：进程崩溃后仍可补发
        _write_item(item)
        try:
            Q.put_nowait(item)
        except queue.Full:
            pass
        return True
    except Exception:
        return False


def stop_email_worker(timeout=5.0):
    """主循环结束后调用：停止并等待邮件线程退出。"""
    global _worker
    worker = _worker
    if not worker:
        return True
    worker._stop.set()
    if worker.is_alive():
        worker.join(timeout)
    _worker = None
    return not worker.is_alive()
