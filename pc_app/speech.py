import asyncio
import queue
import threading
from typing import Optional, Callable
import numpy as np

from config import config


class SpeechRecognizer:
    def __init__(self):
        self._running = False
        self._listening = False
        self._loop: Optional[asyncio.AbstractEventLoop] = None
        self._audio_queue = queue.Queue()
        self._thread: Optional[threading.Thread] = None
        self._on_result: Optional[Callable] = None
        self._engine = None
        self._recognizer = None

    async def start(self, on_result: Callable):
        self._on_result = on_result
        self._loop = asyncio.get_event_loop()

        engine = config.get("speech", "engine")

        if engine == "whisper":
            await self._init_whisper()
        elif engine == "google":
            await self._init_google()

        self._running = True
        self._thread = threading.Thread(target=self._listen_loop, daemon=True)
        self._thread.start()

    async def _init_whisper(self):
        try:
            from faster_whisper import WhisperModel
            model_size = "base"
            self._engine = WhisperModel(model_size, device="cpu", compute_type="int8")
        except ImportError:
            print("faster-whisper not installed, falling back to google speech recognition")
            await self._init_google()

    async def _init_google(self):
        try:
            import speech_recognition as sr
            self._recognizer = sr.Recognizer()
            self._recognizer.energy_threshold = config.get("speech", "energy_threshold")
            self._recognizer.pause_threshold = config.get("speech", "pause_threshold")
            self._engine = "google"
        except ImportError:
            print("speech_recognition not installed")
            self._engine = None

    def stop(self):
        self._running = False
        if self._thread:
            self._thread.join(timeout=2)

    async def listen_once(self, timeout: float = 5.0) -> Optional[str]:
        result = None

        def _listen():
            nonlocal result
            try:
                import speech_recognition as sr
                r = sr.Recognizer()
                with sr.Microphone() as source:
                    r.adjust_for_ambient_noise(source, duration=0.5)
                    audio = r.listen(source, timeout=timeout, phrase_time_limit=config.get("speech", "phrase_time_limit"))
                try:
                    result = r.recognize_google(audio)
                except sr.UnknownValueError:
                    result = None
                except sr.RequestError as e:
                    result = f"Speech recognition error: {e}"
            except Exception as e:
                result = f"Microphone error: {e}"

        loop = asyncio.get_event_loop()
        await loop.run_in_executor(None, _listen)
        return result

    def _listen_loop(self):
        import speech_recognition as sr
        r = sr.Recognizer()
        r.energy_threshold = config.get("speech", "energy_threshold")
        r.pause_threshold = config.get("speech", "pause_threshold")

        with sr.Microphone() as source:
            r.adjust_for_ambient_noise(source, duration=1)

        while self._running:
            try:
                with sr.Microphone() as source:
                    self._listening = True
                    audio = r.listen(source, timeout=1, phrase_time_limit=config.get("speech", "phrase_time_limit"))
                    self._listening = False

                    if not self._running:
                        break

                    try:
                        text = r.recognize_google(audio)
                        if text and self._on_result:
                            future = asyncio.run_coroutine_threadsafe(
                                self._on_result(text), self._loop
                            )
                            future.result(timeout=5)
                    except sr.UnknownValueError:
                        pass
                    except sr.RequestError:
                        pass
            except sr.WaitTimeoutError:
                continue
            except Exception as e:
                print(f"Listen error: {e}")
                continue

    def is_listening(self) -> bool:
        return self._listening
