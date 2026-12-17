import asyncio
from typing import Optional, Dict, Any

from config import config


class MusicMonitor:
    def __init__(self):
        self._data: Dict[str, Any] = {
            "song": "--",
            "artist": "--",
            "playing": False,
            "volume": 0,
            "progress": 0
        }
        self._running = False

    async def start(self):
        if not config.get("music", "enabled"):
            return
        self._running = True

        source = config.get("music", "source")
        if source == "spotify":
            await self._init_spotify()
        else:
            await self._init_system()

        asyncio.create_task(self._update_loop())

    def stop(self):
        self._running = False

    async def _init_spotify(self):
        try:
            import spotipy
            from spotipy.oauth2 import SpotifyOAuth
            client_id = config.get("music", "spotify_client_id")
            client_secret = config.get("music", "spotify_client_secret")
            if client_id and client_secret:
                self._spotify = spotipy.Spotify(auth_manager=SpotifyOAuth(
                    client_id=client_id,
                    client_secret=client_secret,
                    redirect_uri="http://localhost:8888/callback",
                    scope="user-read-currently-playing user-read-playback-state"
                ))
        except ImportError:
            print("spotipy not installed, falling back to system audio")
            await self._init_system()

    async def _init_system(self):
        try:
            from pycaw.pycaw import AudioUtilities, IAudioEndpointVolume
            from comtypes import CLSCTX_ALL
            devices = AudioUtilities.GetSpeakers()
            interface = devices.Activate(IAudioEndpointVolume._iid_, CLSCTX_ALL, None)
            self._volume_interface = interface.QueryInterface(IAudioEndpointVolume)
        except ImportError:
            self._volume_interface = None
        except Exception:
            self._volume_interface = None

    async def _update_loop(self):
        while self._running:
            await self._update()
            await asyncio.sleep(2)

    async def _update(self):
        if hasattr(self, "_spotify"):
            await self._update_spotify()
        self._update_system_volume()

    async def _update_spotify(self):
        try:
            current = self._spotify.current_user_playing_track()
            if current and current.get("item"):
                self._data["song"] = current["item"]["name"]
                self._data["artist"] = ", ".join(a["name"] for a in current["item"]["artists"])
                self._data["playing"] = current.get("is_playing", False)
                progress = current.get("progress_ms", 0)
                duration = current["item"].get("duration_ms", 1)
                self._data["progress"] = (progress / duration) * 100
        except Exception:
            pass

    def _update_system_volume(self):
        if hasattr(self, "_volume_interface") and self._volume_interface:
            try:
                self._data["volume"] = round(self._volume_interface.GetMasterVolumeLevelScalar() * 100)
            except Exception:
                pass

    def get_data(self) -> Dict[str, Any]:
        return self._data.copy()
