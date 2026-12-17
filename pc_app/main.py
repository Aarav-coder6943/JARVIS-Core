#!/usr/bin/env python3
"""
JARVIS Core - Desktop AI Companion
Main entry point for the PC application.
"""

import asyncio
import time
import signal
import sys
from datetime import datetime
from typing import Optional

from config import config
from ai import AIProvider
from speech import SpeechRecognizer
from tts import TextToSpeech
from system import SystemMonitor
from weather import WeatherMonitor
from music import MusicMonitor
from notifications import NotificationManager, Notification
from websocket_server import WebSocketServer
from display import DisplayController, DisplayState


class JarvisCore:
    def __init__(self):
        self.display = DisplayController()
        self.ai = AIProvider()
        self.speech = SpeechRecognizer()
        self.tts = TextToSpeech()
        self.system = SystemMonitor()
        self.weather = WeatherMonitor()
        self.music = MusicMonitor()
        self.notifications = NotificationManager()
        self.ws_server = WebSocketServer()

        self._running = True
        self._active = False
        self._last_esp32_send = 0
        self._current_conversation = ""

    async def start(self):
        print("JARVIS Core starting...")
        self.display.set_state(DisplayState.BOOTING)

        await self.ws_server.start(on_message=self._on_ws_message)

        if config.get("display", "enabled"):
            self.display.set_websocket(self.ws_server)
            self.display.add_listener(self._on_display_update)

        await self.system.start()
        await self.weather.start()
        await self.music.start()
        await self.notifications.start(on_notification=self._on_notification)
        await self.ai.start()

        if config.get("speech", "wake_word"):
            await self.speech.start(on_result=self._on_speech_result)

        self.display.set_state(DisplayState.IDLE)

        print("JARVIS Core ready.")
        print(f"  AI Provider: {config.get('ai', 'provider')}")
        print(f"  TTS Engine: {config.get('tts', 'engine')}")
        print(f"  Speech Engine: {config.get('speech', 'engine')}")
        print(f"  Wake Word: {'Enabled' if config.get('speech', 'wake_word') else 'Disabled'}")
        if config.get("websocket", "ssl") == "false":
            print(f"  WebSocket: ws://{config.get('websocket', 'host')}:{config.get('websocket', 'port')}")
        else:
            print(f"  WebSocket: wss://{config.get('websocket', 'host')}:{config.get('websocket', 'port')}")

        await self._main_loop()

    async def _main_loop(self):
        while self._running:
            now = datetime.now()
            current_time = now.strftime("%H:%M")
            current_date = now.strftime("%Y-%m-%d")

            self.display.update(
                time=current_time,
                date=current_date,
            )

            sys_data = self.system.get_data()
            self.display.update(
                cpu=sys_data["cpu"],
                ram=sys_data["ram"],
                gpu=sys_data["gpu"],
                cpu_temp=sys_data["cpu_temp"],
                battery=sys_data["battery"],
                network=sys_data["network"],
                disk=sys_data["disk"],
                latency=sys_data["network_latency"],
            )

            weather_data = self.weather.get_data()
            self.display.update(
                weather_temp=weather_data["temperature"],
                weather_condition=weather_data["condition"],
                weather_humidity=weather_data["humidity"],
                weather_wind=weather_data["wind_speed"],
                weather_city=weather_data["city"],
            )

            music_data = self.music.get_data()
            self.display.update(
                song=music_data["song"],
                artist=music_data["artist"],
                music_playing=music_data["playing"],
                music_volume=music_data["volume"],
                music_progress=music_data["progress"],
            )

            active_notifs = self.notifications.get_active()
            if active_notifs:
                n = active_notifs[-1]
                self.display.update(
                    notification_source=n.source,
                    notification_title=n.title,
                    notification_message=n.message,
                )

            self.display.update(ai_conversation=self._current_conversation)

            await self._check_night_mode()
            await self.display.send_to_esp32()
            await asyncio.sleep(0.5)

    async def _check_night_mode(self):
        now = datetime.now()
        current_time = now.strftime("%H:%M")

        night_start = config.get("display", "night_mode_start")
        night_end = config.get("display", "night_mode_end")

        if night_start and night_end:
            is_night = current_time >= night_start or current_time < night_end
            self.display.update(night_mode=is_night)

            if config.get("display", "auto_brightness"):
                if is_night:
                    self.display.update(brightness=0.3)
                else:
                    self.display.update(brightness=1.0)

    async def _on_ws_message(self, client, message):
        if isinstance(message, str):
            import json
            try:
                data = json.loads(message)
                await self._handle_esp32_message(data)
            except json.JSONDecodeError:
                pass

    async def _handle_esp32_message(self, data: dict):
        if "request" in data:
            if data["request"] == "system_data":
                sys_data = self.system.get_data()
                await self.ws_server.send_to(data.get("client"), sys_data)
            elif data["request"] == "screen_change":
                self.display.set_screen(data.get("screen", "main"))

    async def _on_display_update(self, data):
        pass

    async def _on_speech_result(self, text: str):
        print(f"User said: {text}")
        self._current_conversation = text
        self.display.set_state(DisplayState.LISTENING)
        await self.display.send_to_esp32()

    async def listen_and_respond(self):
        self.display.set_state(DisplayState.LISTENING)
        await self.display.send_to_esp32()

        text = await self.speech.listen_once(timeout=8)
        if not text:
            self.display.set_state(DisplayState.IDLE)
            await self.display.send_to_esp32()
            return

        print(f"You: {text}")
        self._current_conversation = text
        await self.display.send_to_esp32()

        self.display.set_state(DisplayState.THINKING)
        await self.display.send_to_esp32()

        response = await self.ai.ask(text)
        print(f"JARVIS: {response}")

        self._current_conversation = response[:50]

        self.display.set_state(DisplayState.SPEAKING)
        await self.display.send_to_esp32()

        await self.tts.speak(response)

        self.display.set_state(DisplayState.IDLE)
        await self.display.send_to_esp32()

    async def _on_notification(self, notification: Notification):
        print(f"Notification [{notification.source}]: {notification.title} - {notification.message}")

    async def stop(self):
        print("\nShutting down JARVIS Core...")
        self._running = False
        self.speech.stop()
        self.tts.stop()
        self.system.stop()
        self.weather.stop()
        self.music.stop()
        self.notifications.stop()
        await self.ai.stop()
        await self.ws_server.stop()
        print("Goodbye.")


async def main():
    app = JarvisCore()

    def signal_handler():
        asyncio.create_task(app.stop())

    try:
        if sys.platform == "win32":
            asyncio.set_event_loop_policy(asyncio.WindowsSelectorEventLoopPolicy())

        loop = asyncio.get_event_loop()
        for sig_name in ("SIGINT", "SIGTERM"):
            sig = getattr(signal, sig_name, None)
            if sig is not None:
                try:
                    loop.add_signal_handler(sig, signal_handler)
                except NotImplementedError:
                    pass

        await app.start()
    except KeyboardInterrupt:
        await app.stop()
    except Exception as e:
        print(f"Fatal error: {e}")
        await app.stop()


if __name__ == "__main__":
    asyncio.run(main())
