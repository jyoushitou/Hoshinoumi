import time
from bot.runtime.hooks import HookSpec, HookRegistry, P0_OWNER
from bot.runtime.watchdog import Watchdog


def test_hook_priority():
    reg = HookRegistry()
    reg.register(HookSpec("group_msg", "message", 20))
    reg.register(HookSpec("owner_cmd", "system", P0_OWNER))
    assert [h.kind for h in reg.ordered()] == ["owner_cmd", "group_msg"]


def test_watchdog_timeout():
    fired = []
    wd = Watchdog(interval=0.02, on_timeout=lambda l: fired.append(l.key))
    try:
        lease = wd.lease("slow", timeout=0.05)
        time.sleep(0.12)
        wd.tick()
        assert fired == ["slow"]
    finally:
        wd.stop()
