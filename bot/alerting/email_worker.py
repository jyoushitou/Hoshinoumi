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
CONFIG_PATH = Path(os.getenv("NAO_ALERT_CONFIG", "config/alert_email.json"))
_last_sent = {}
_lock = threading.Lock()
_config_cache = (0.0, {})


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
        cfg = _config()
        if not _enabled():
            return
        smtp = cfg.get("smtp") if isinstance(cfg.get("smtp"), dict) else {}
        host = str(smtp.get("host") or cfg.get("smtp_host") or "")
        port = int(smtp.get("port") or cfg.get("smtp_port") or 587)
        to_raw = cfg.get("to") or cfg.get("alert_to") or ""
        if isinstance(to_raw, list):
            to_addr = ", ".join(str(x) for x in to_raw if str(x).strip())
        else:
            to_addr = str(to_raw)
        from_addr = str(cfg.get("from") or cfg.get("alert_from") or smtp.get("user") or "")
        if not host or not to_addr or not from_addr:
            return
        msg = EmailMessage()
        msg["Subject"] = f"[Hoshinoumi] {item['severity']}: {item['kind']}"
        msg["From"] = from_addr
        msg["To"] = to_addr
        msg.set_content(item["message"])
        timeout = float(smtp.get("timeout") or cfg.get("smtp_timeout") or 10)
        with smtplib.SMTP(host, port, timeout=timeout) as smtp:
            if bool(smtp.get("tls", cfg.get("smtp_tls", True))):
                smtp.starttls()
            user = str(smtp.get("user") or cfg.get("smtp_user") or "")
            password = str(smtp.get("password") or cfg.get("smtp_password") or "")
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
