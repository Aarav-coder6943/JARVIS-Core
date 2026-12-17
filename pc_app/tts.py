import asyncio
from typing import Optional
from config import config


class TextToSpeech:
    def __init__(self):
        self._engine = None
        self._engine_type = config.get("tts", "engine")
        self._playing = False

    async def start(self):
        if self._engine_type == "edge":
            await self._init_edge()
        elif self._engine_type == "pyttsx3":
            await self._init_pyttsx3()

    async def _init_edge(self):
        try:
            import edge_tts
            self._engine = edge_tts
        except ImportError:
            print("edge-tts not installed, falling back to pyttsx3")
            self._engine_type = "pyttsx3"
            await self._init_pyttsx3()

    async def _init_pyttsx3(self):
        try:
            import pyttsx3
            self._engine = pyttsx3.init()
            self._engine.setProperty("volume", config.get("tts", "volume"))
            rate = self._engine.getProperty("rate")
            self._engine.setProperty("rate", rate * config.get("tts", "speed"))
        except ImportError:
            print("pyttsx3 not installed")
            self._engine = None

    async def speak(self, text: str) -> None:
        self._playing = True
        try:
            if self._engine_type == "edge" and self._engine:
                voice = config.get("tts", "voice")
                communicate = self._engine.Communicate(text, voice=voice)
                await communicate.save("response.mp3")
                await self._play_audio_file("response.mp3")
            elif self._engine_type == "pyttsx3" and self._engine:
                loop = asyncio.get_event_loop()
                await loop.run_in_executor(None, self._engine.say, text)
                await loop.run_in_executor(None, self._engine.runAndWait)
        except Exception as e:
            print(f"TTS error: {e}")
        finally:
            self._playing = False

    async def _play_audio_file(self, filepath: str):
        try:
            import pygame
            pygame.mixer.init()
            pygame.mixer.music.load(filepath)
            pygame.mixer.music.set_volume(config.get("tts", "volume"))
            pygame.mixer.music.play()
            while pygame.mixer.music.get_busy():
                await asyncio.sleep(0.1)
            pygame.mixer.music.unload()
        except ImportError:
            import subprocess
            import os
            if os.name == "nt":
                import winsound
                winsound.PlaySound(filepath, winsound.SND_FILENAME)
            else:
                subprocess.run(["aplay", filepath], capture_output=True)
        except Exception as e:
            print(f"Audio playback error: {e}")

    def stop(self):
        self._playing = False
        try:
            import pygame
            if pygame.mixer.get_init():
                pygame.mixer.music.stop()
        except ImportError:
            pass

    def is_playing(self) -> bool:
        return self._playing
