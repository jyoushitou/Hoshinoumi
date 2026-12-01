# 钩子分类/优先级（v35.12.0.5）
from __future__ import annotations

from dataclasses import dataclass


P0_OWNER = 0
P1_PRIVATE = 10
P2_GROUP = 20
P3_BACKGROUND = 30

CATEGORIES = {
    "timed": P3_BACKGROUND,
    "message": P1_PRIVATE,
    "state": P1_PRIVATE,
    "media": P2_GROUP,
    "system": P0_OWNER,
}


@dataclass(frozen=True)
class HookSpec:
    kind: str
    category: str
    priority: int
    timeout: float = 30.0
    retries: int = 1
    affinity: str = "client"


class HookRegistry:
    def __init__(self):
        self._specs = {}

    def register(self, spec: HookSpec):
        if not spec.kind:
            raise ValueError("hook kind required")
        if spec.category not in CATEGORIES:
            raise ValueError("unknown category: " + spec.category)
        self._specs[spec.kind] = spec
        return spec

    def get(self, kind):
        try:
            return self._specs[kind]
        except KeyError:
            raise KeyError("unregistered hook: " + str(kind))

    def ordered(self):
        return sorted(self._specs.values(), key=lambda s: (s.priority, s.kind))

    def specs(self):
        return dict(self._specs)


registry = HookRegistry()
