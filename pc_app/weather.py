import asyncio
import aiohttp
from typing import Optional, Dict, Any

from config import config


class WeatherMonitor:
    def __init__(self):
        self._data: Dict[str, Any] = {
            "temperature": "--",
            "condition": "--",
            "humidity": "--",
            "wind_speed": "--",
            "city": config.get("weather", "city"),
            "icon": "--"
        }
        self._running = False

    async def start(self):
        if not config.get("weather", "enabled"):
            return
        self._running = True
        await self._update()
        asyncio.create_task(self._update_loop())

    def stop(self):
        self._running = False

    async def _update_loop(self):
        while self._running:
            await asyncio.sleep(600)
            await self._update()

    async def _update(self):
        api_key = config.get("weather", "api_key")
        city = config.get("weather", "city")
        units = config.get("weather", "units")

        if api_key:
            await self._fetch_openweathermap(api_key, city, units)
        else:
            await self._fetch_wttr(city, units)

    async def _fetch_openweathermap(self, api_key: str, city: str, units: str):
        try:
            url = f"https://api.openweathermap.org/data/2.5/weather?q={city}&appid={api_key}&units={units}"
            async with aiohttp.ClientSession() as session:
                async with session.get(url) as resp:
                    if resp.status == 200:
                        data = await resp.json()
                        self._data["temperature"] = f"{round(data['main']['temp'])}°"
                        self._data["condition"] = data["weather"][0]["main"]
                        self._data["humidity"] = f"{data['main']['humidity']}%"
                        self._data["wind_speed"] = f"{data['wind']['speed']} m/s"
                        self._data["city"] = data["name"]
        except Exception as e:
            print(f"Weather fetch error: {e}")

    async def _fetch_wttr(self, city: str, units: str):
        try:
            url = f"https://wttr.in/{city}?format=j1"
            async with aiohttp.ClientSession() as session:
                async with session.get(url) as resp:
                    if resp.status == 200:
                        data = await resp.json()
                        current = data["current_condition"][0]
                        self._data["temperature"] = f"{current['temp_C']}°C" if units == "metric" else f"{current['temp_F']}°F"
                        self._data["condition"] = current["weatherDesc"][0]["value"]
                        self._data["humidity"] = f"{current['humidity']}%"
                        self._data["wind_speed"] = f"{current['windspeedKmph']} km/h"
                        self._data["city"] = city
        except Exception as e:
            print(f"wttr.in fetch error: {e}")

    def get_data(self) -> Dict[str, Any]:
        return self._data.copy()
