import asyncio
import time
import platform
from typing import Dict, Any

from config import config


class SystemMonitor:
    def __init__(self):
        self._data = {
            "cpu": 0,
            "ram": 0,
            "gpu": 0,
            "cpu_temp": None,
            "network_latency": 0,
            "battery": None,
            "network": "Unknown",
            "disk": 0,
            "platform": platform.system(),
            "hostname": platform.node(),
        }
        self._running = False

    async def start(self):
        self._running = True
        asyncio.create_task(self._monitor_loop())

    def stop(self):
        self._running = False

    async def _monitor_loop(self):
        while self._running:
            await self._update_all()
            await asyncio.sleep(config.get("system", "monitor_interval"))

    async def _update_all(self):
        try:
            import psutil

            self._data["cpu"] = psutil.cpu_percent(interval=None)
            self._data["ram"] = psutil.virtual_memory().percent
            self._data["disk"] = psutil.disk_usage("/").percent

            battery = psutil.sensors_battery()
            if battery:
                self._data["battery"] = battery.percent

            temps = psutil.sensors_temperatures()
            if temps:
                for name, entries in temps.items():
                    if entries:
                        self._data["cpu_temp"] = entries[0].current
                        break

            net_addrs = psutil.net_if_addrs()
            net_stats = psutil.net_if_stats()
            for iface, addrs in net_addrs.items():
                if iface != "lo" and net_stats.get(iface) and net_stats[iface].isup:
                    for addr in addrs:
                        if addr.family == 2:
                            self._data["network"] = iface
                            break

            self._data["network_latency"] = await self._ping_latency()

        except ImportError:
            pass
        except Exception as e:
            print(f"System monitor error: {e}")

    async def _ping_latency(self) -> float:
        try:
            import subprocess
            import re
            param = "-n" if platform.system().lower() == "windows" else "-c"
            cmd = ["ping", param, "1", "8.8.8.8"]
            loop = asyncio.get_event_loop()
            result = await loop.run_in_executor(
                None, lambda: subprocess.run(cmd, capture_output=True, text=True, timeout=5)
            )
            if result.returncode == 0:
                if platform.system().lower() == "windows":
                    match = re.search(r"time[=<]\s*(\d+\.?\d*)", result.stdout)
                else:
                    match = re.search(r"time=(\d+\.?\d*)", result.stdout)
                if match:
                    return float(match.group(1))
            return 0
        except Exception:
            return 0

    def get_data(self) -> Dict[str, Any]:
        return self._data.copy()

    def get_summary(self) -> str:
        data = self._data
        parts = []
        if config.get("system", "show_cpu"):
            parts.append(f"CPU:{data['cpu']}%")
        if config.get("system", "show_ram"):
            parts.append(f"RAM:{data['ram']}%")
        if config.get("system", "show_battery") and data["battery"] is not None:
            parts.append(f"BAT:{data['battery']}%")
        return " | ".join(parts)
