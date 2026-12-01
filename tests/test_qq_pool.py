import threading
import time

from bot.runtime.pools import QQPool


def test_qq_pool_shared_and_bounded():
    pool = QQPool(workers=2, name="test")
    try:
        gate = threading.Event()
        started = []

        def work(i):
            started.append(i)
            gate.wait(2)
            return i

        futures = [pool.submit(work, i) for i in range(4)]
        deadline = time.time() + 2
        while len(started) < 2 and time.time() < deadline:
            time.sleep(0.01)
        assert len(started) == 2  # 只有两个 worker，不能无限开线程
        gate.set()
        assert sorted(f.result(timeout=2) for f in futures) == [0, 1, 2, 3]
        stats = pool.stats()
        assert stats["workers"] == 2
        assert stats["submitted"] == 4
    finally:
        pool.shutdown()
