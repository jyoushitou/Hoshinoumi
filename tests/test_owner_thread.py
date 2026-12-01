import threading
import time

from bot.runtime.pools import OwnerThread


def test_owner_single_thread_serial():
    owner = OwnerThread(name="test-owner")
    try:
        active = []
        peak = []

        def work(i):
            active.append(i)
            peak.append(len(active))
            time.sleep(0.05)
            active.remove(i)
            return i

        futures = [owner.submit(work, i) for i in range(3)]
        assert [f.result(timeout=2) for f in futures] == [0, 1, 2]
        assert max(peak) == 1
    finally:
        owner.shutdown()
