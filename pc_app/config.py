import os
import json
from pathlib import Path


CONFIG_FILE = Path(__file__).parent / "config.json"

DEFAULT_CONFIG = {
    "ai": {
        "provider": "ollama",
        "ollama": {
            "model": "mistral",
            "base_url": "http://localhost:11434",
            "temperature": 0.7,
            "max_tokens": 500
        },
        "openai": {
            "model": "gpt-4o-mini",
            "api_key": "",
            "temperature": 0.7,
            "max_tokens": 500
        },
        "gemini": {
            "model": "gemini-2.0-flash",
            "api_key": "",
            "temperature": 0.7,
            "max_tokens": 500
        },
        "system_prompt": "You are JARVIS, a helpful AI assistant. Be concise, helpful, and slightly witty."
    },
    "speech": {
        "engine": "whisper",
        "wake_word": False,
        "wake_word_detection": "hey_jarvis",
        "energy_threshold": 300,
        "pause_threshold": 0.8,
        "phrase_time_limit": 5
    },
    "tts": {
        "engine": "edge",
        "voice": "en-US-JennyNeural",
        "volume": 0.8,
        "speed": 1.0
    },
    "display": {
        "enabled": True,
        "default_screen": "main",
        "screen_timeout": 30,
        "night_mode_start": "22:00",
        "night_mode_end": "07:00",
        "brightness": 1.0,
        "auto_brightness": False
    },
    "system": {
        "monitor_interval": 1.0,
        "show_cpu": True,
        "show_ram": True,
        "show_gpu": False,
        "show_network": True,
        "show_disk": True,
        "show_battery": True
    },
    "weather": {
        "enabled": True,
        "api_key": "",
        "city": "New York",
        "units": "metric"
    },
    "music": {
        "enabled": True,
        "source": "system",
        "spotify_client_id": "",
        "spotify_client_secret": ""
    },
    "notifications": {
        "enabled": True,
        "discord": False,
        "whatsapp": False,
        "email": False,
        "calendar": False,
        "windows_notifications": True
    },
    "websocket": {
        "host": "0.0.0.0",
        "port": 8765,
        "ssl": False
    },
    "http": {
        "host": "0.0.0.0",
        "port": 5000
    },
    "esp32": {
        "use_websocket": True,
        "reconnect_delay": 3
    },
    "hotkey": {
        "listen": "ctrl+shift+j",
        "toggle_mic": "ctrl+shift+m",
        "screensaver": "ctrl+shift+s"
    }
}


class Config:
    def __init__(self):
        self.data = DEFAULT_CONFIG.copy()
        self._load()

    def _load(self):
        if CONFIG_FILE.exists():
            try:
                with open(CONFIG_FILE, "r") as f:
                    loaded = json.load(f)
                self._deep_update(self.data, loaded)
            except (json.JSONDecodeError, OSError):
                pass
        self._save()

    def _save(self):
        try:
            with open(CONFIG_FILE, "w") as f:
                json.dump(self.data, f, indent=2)
        except OSError:
            pass

    def _deep_update(self, base, update):
        for key, value in update.items():
            if key in base and isinstance(base[key], dict) and isinstance(value, dict):
                self._deep_update(base[key], value)
            else:
                base[key] = value

    def get(self, *keys):
        value = self.data
        for key in keys:
            if isinstance(value, dict):
                value = value.get(key)
            else:
                return None
        return value

    def set(self, *keys, value):
        target = self.data
        for key in keys[:-1]:
            if key not in target:
                target[key] = {}
            target = target[key]
        target[keys[-1]] = value
        self._save()

    def __getitem__(self, key):
        return self.data[key]

    def __repr__(self):
        return json.dumps(self.data, indent=2)


config = Config()
