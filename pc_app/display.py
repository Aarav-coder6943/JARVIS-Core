import asyncio
import time
from typing import Optional, Dict, Any
from dataclasses import dataclass, field
from enum import Enum

from config import config


class DisplayState(Enum):
    BOOTING = "booting"
    CONNECTING = "connecting"
    CONNECTED = "connected"
    OFFLINE = "offline"
    LISTENING = "listening"
    THINKING = "thinking"
    SPEAKING = "speaking"
    IDLE = "idle"
    SLEEPING = "sleeping"
    ERROR = "error"
    UPDATING = "updating"


@dataclass
class DisplayData:
    state: DisplayState = DisplayState.IDLE
    time: str = ""
    date: str = ""
    cpu: int = 0
    ram: int = 0
    gpu: int = 0
    cpu_temp: Optional[float] = None
    battery: Optional[int] = None
    network: str = ""
    disk: int = 0
    latency: float = 0
    song: str = ""
    artist: str = ""
    music_playing: bool = False
    music_volume: int = 0
    music_progress: float = 0
    weather_temp: str = ""
    weather_condition: str = ""
    weather_humidity: str = ""
    weather_wind: str = ""
    weather_city: str = ""
    notification_source: str = ""
    notification_title: str = ""
    notification_message: str = ""
    ai_conversation: str = ""
    ip: str = "0.0.0.0"
    fps: float = 0
    wifi_signal: int = 0
    free_heap: int = 0
    uptime: int = 0
    firmware: str = ""
    face_mode: bool = False
    face_expression: str = "neutral"
    night_mode: bool = False
    brightness: float = 1.0
    screen: str = "main"
    plugin_data: Dict[str, Any] = field(default_factory=dict)


class DisplayController:
    def __init__(self):
        self.data = DisplayData()
        self._websocket = None
        self._listeners = []
        self._last_send = 0
        self._send_interval = 0.1

    def set_websocket(self, ws):
        self._websocket = ws

    def add_listener(self, callback):
        self._listeners.append(callback)

    def update(self, **kwargs):
        for key, value in kwargs.items():
            if hasattr(self.data, key):
                setattr(self.data, key, value)
        self._notify()

    def set_state(self, state: DisplayState):
        self.data.state = state
        self._notify()

    def set_screen(self, screen: str):
        self.data.screen = screen
        self._notify()

    def set_face_mode(self, enabled: bool, expression: str = "neutral"):
        self.data.face_mode = enabled
        self.data.face_expression = expression
        self._notify()

    def set_plugin_data(self, plugin: str, data: dict):
        self.data.plugin_data[plugin] = data
        self._notify()

    def _notify(self):
        for cb in self._listeners:
            try:
                cb(self.data)
            except Exception:
                pass

    async def send_to_esp32(self):
        if not self._websocket:
            return

        now = time.time()
        if now - self._last_send < self._send_interval:
            return
        self._last_send = now

        payload = {
            "state": self.data.state.value,
            "screen": self.data.screen,
            "time": self.data.time,
            "date": self.data.date,
            "cpu": self.data.cpu,
            "ram": self.data.ram,
            "gpu": self.data.gpu,
            "cpu_temp": self.data.cpu_temp,
            "battery": self.data.battery,
            "network": self.data.network,
            "disk": self.data.disk,
            "latency": self.data.latency,
            "song": self.data.song,
            "artist": self.data.artist,
            "music_playing": self.data.music_playing,
            "music_volume": self.data.music_volume,
            "music_progress": self.data.music_progress,
            "weather_temp": self.data.weather_temp,
            "weather_condition": self.data.weather_condition,
            "weather_humidity": self.data.weather_humidity,
            "weather_wind": self.data.weather_wind,
            "weather_city": self.data.weather_city,
            "notification_source": self.data.notification_source,
            "notification_title": self.data.notification_title,
            "notification_message": self.data.notification_message,
            "ai_conversation": self.data.ai_conversation,
            "ip": self.data.ip,
            "fps": self.data.fps,
            "wifi_signal": self.data.wifi_signal,
            "free_heap": self.data.free_heap,
            "uptime": self.data.uptime,
            "firmware": self.data.firmware,
            "face_mode": self.data.face_mode,
            "face_expression": self.data.face_expression,
            "night_mode": self.data.night_mode,
            "brightness": self.data.brightness,
            "plugin_data": self.data.plugin_data,
        }

        try:
            await self._websocket.broadcast(payload)
        except Exception:
            pass
