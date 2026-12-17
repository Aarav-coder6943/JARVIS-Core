import asyncio
import time
from typing import Optional, Callable, List, Dict, Any
from dataclasses import dataclass, field
from datetime import datetime

from config import config


@dataclass
class Notification:
    id: str = field(default_factory=lambda: f"notif_{datetime.now().timestamp()}")
    source: str = ""
    title: str = ""
    message: str = ""
    icon: str = ""
    timestamp: float = field(default_factory=time.time)
    duration: float = 5.0


class NotificationManager:
    def __init__(self):
        self._active: List[Notification] = []
        self._history: List[Notification] = []
        self._max_history = 50
        self._on_notification: Optional[Callable] = None
        self._running = False

    async def start(self, on_notification: Optional[Callable] = None):
        if not config.get("notifications", "enabled"):
            return
        self._on_notification = on_notification
        self._running = True

        if config.get("notifications", "windows_notifications"):
            await self._init_windows_listener()

        asyncio.create_task(self._cleanup_loop())

    async def _init_windows_listener(self):
        try:
            from plyer import Notification
            self._plyer_available = True
        except ImportError:
            self._plyer_available = False

    async def _cleanup_loop(self):
        while self._running:
            now = time.time()
            self._active = [n for n in self._active if now - n.timestamp < n.duration]
            await asyncio.sleep(1)

    async def send_notification(
        self,
        source: str,
        title: str,
        message: str,
        icon: str = "",
        duration: float = 5.0
    ):
        notif = Notification(
            source=source,
            title=title,
            message=message,
            icon=icon,
            duration=duration
        )
        self._active.append(notif)
        self._history.append(notif)
        if len(self._history) > self._max_history:
            self._history.pop(0)

        if self._on_notification:
            await self._on_notification(notif)

        try:
            if hasattr(self, "_plyer_available") and self._plyer_available:
                from plyer import Notification as PlyerNotif
                PlyerNotif.notify(
                    title=title,
                    message=message,
                    timeout=duration
                )
        except Exception:
            pass

    def get_active(self) -> List[Notification]:
        now = time.time()
        return [n for n in self._active if now - n.timestamp < n.duration]

    def get_history(self) -> List[Notification]:
        return self._history.copy()

    def clear(self):
        self._active.clear()

    def stop(self):
        self._running = False
