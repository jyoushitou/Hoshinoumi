# v35.12 执行域：QQ / Owner / Client / AI
from .pools import QQPool, OwnerThread, ClientPool, get_qq_pool, get_owner_thread, get_client_pool
from .ai_pool import AIPool, get_ai_pool
from .hooks import HookSpec, HookRegistry, registry
from .watchdog import Watchdog, get_watchdog

__all__ = ["QQPool", "OwnerThread", "ClientPool", "get_qq_pool", "get_owner_thread", "get_client_pool", "AIPool", "get_ai_pool", "HookSpec", "HookRegistry", "registry", "Watchdog", "get_watchdog"]
