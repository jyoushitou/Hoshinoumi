# 轻量 SSE 唤醒总线：只通知 endpoint 有新消息，不承载消息体。
import asyncio

_subscribers = {}


def subscribe(endpoint_id):
    q = asyncio.Queue(maxsize=8)
    _subscribers.setdefault(int(endpoint_id), set()).add(q)
    return q


def unsubscribe(endpoint_id, q):
    items = _subscribers.get(int(endpoint_id))
    if not items:
        return
    items.discard(q)
    if not items:
        _subscribers.pop(int(endpoint_id), None)


def publish(endpoint_ids, kind="messages"):
    try:
        asyncio.get_running_loop()
    except RuntimeError:
        return
    for endpoint_id in endpoint_ids:
        for q in list(_subscribers.get(int(endpoint_id), ())):
            try:
                q.put_nowait(str(kind or "messages"))
            except asyncio.QueueFull:
                pass
