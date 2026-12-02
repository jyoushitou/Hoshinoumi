# v35.12.4 邮件告警：唯一专用线程 + 有界队列（v35 先做）
from __future__ import annotations

import json
import os
import queue
import smtplib
import threading
import time
from email.message import EmailMessage
from pathlib import Path

Q = queue.Queue(maxsize=int(os.getenv("NAO_ALERT_QUEUE", "32")))
OUTBOX = Path(os.getenv("NAO_ALERT_OUTBOX", "data/alert_outbox"))
_last_sent = {}
_lock = threading.Lock()


def _enabled():
    return os.getenv("NAO_ALERT_EMAIL_ENABLED", "0") not in ("0", "false", "False", "")


def _fingerprint(kind, message):
    return f"{kind}:{str(message)[:120]}"


class EmailWorker(threading.Thread):
    def __init__(self):
        super().__init__(name="nao-email-alert", daemon=True)
        self._stop = threading.Event()

    def run(self):
        while not self._stop.wait(0.5):
            try:
                item = Q.get(timeout=1)
            except queue.Empty:
                continue
            try:
                self._send(item)
            except Exception:
                pass
            finally:
                Q.task_done()

    def _send(self, item):
        fp = item["fingerprint"]
        now = time.time()
        with _lock:
            if now - _last_sent.get(fp, 0) < 600:
                return
            _last_sent[fp] = now
        OUTBOX.mkdir(parents=True, exist_ok=True)
        path = OUTBOX / f"{int(now)}-{abs(hash(fp)) & 0xffffff}.json"
        path.write_text(json.dumps(item, ensure_ascii=False, indent=2), encoding="utf-8")
        if not _enabled():
            return
        host = os.getenv("NAO_SMTP_HOST", "")
        to_addr = os.getenv("NAO_ALERT_TO", "")
        from_addr = os.getenv("NAO_ALERT_FROM", os.getenv("NAO_SMTP_USER", ""))
        if not host or not to_addr or not from_addr:
            return
        msg = EmailMessage()
        msg["Subject"] = f"[Hoshinoumi] {item['severity']}: {item['kind']}"
        msg["From"] = from_addr
        msg["To"] = to_addr
        msg.set_content(item["message"])
        port = int(os.getenv("NAO_SMTP_PORT", "587"))
        timeout = float(os.getenv("NAO_SMTP_TIMEOUT", "10"))
        with smtplib.SMTP(host, port, timeout=timeout) as smtp:
            if os.getenv("NAO_SMTP_TLS", "1") not in ("0", "false", "False"):
                smtp.starttls()
            user = os.getenv("NAO_SMTP_USER", "")
            password = os.getenv("NAO_SMTP_PASSWORD", "")
            if user and password:
                smtp.login(user, password)
            smtp.send_message(msg)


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
        item = {"kind": str(kind), "message": str(message)[:8000],
                "severity": str(severity), "time": time.strftime("%Y-%m-%d %H:%M:%S"),
                "fingerprint": _fingerprint(kind, message)}
        Q.put_nowait(item)
        return True
    except queue.Full:
        return False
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
