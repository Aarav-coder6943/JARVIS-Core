# JARVIS Core — Desktop AI Companion

A futuristic desktop AI assistant with a dedicated OLED display driven by an ESP32, with all AI processing handled on your Windows laptop.

## Architecture

```
┌─────────────────────────────┐     WebSocket / HTTP      ┌──────────────────┐
│  Windows Laptop (Python)    │ ◄────────────────────────► │  ESP32 + OLED    │
│                             │        JSON messages       │                  │
│  • Speech recognition       │                            │  • OLED display  │
│  • AI (Ollama/OpenAI/Gemini)│    State: listening,       │  • Animations    │
│  • Text-to-speech           │    thinking, speaking...   │  • System info   │
│  • System monitoring        │                            │  • Notifications │
│  • Music detection          │    Data: CPU, RAM,         │  • Wi-Fi         │
│  • Weather & notifications  │    weather, music, ...     │  • Face mode     │
└─────────────────────────────┘                            └──────────────────┘
```

## Features

- **OLED UI** — Animated AI core, status text, system monitor, music info, weather, notifications, developer screen, face mode
- **AI Conversation** — Speech-to-text, LLM processing (Ollama, OpenAI, Gemini), text-to-speech
- **System Monitor** — CPU, RAM, GPU, disk, battery, network latency
- **Music Integration** — Spotify and system audio detection
- **Weather** — Live weather data via OpenWeatherMap or wttr.in
- **Notifications** — Forward Windows notifications to the OLED display
- **Smooth Animations** — Pulsing orb, waveform, rotating segments, equalizer, breathing, eye blink
- **Auto Wi-Fi Reconnect** — ESP32 automatically reconnects on disconnect
- **Night Mode** — Automatic dimming based on time of day
- **Screen Saver** — After inactivity timeout

## Project Structure

```
AI_display/
├── pc_app/                        # Python desktop application
│   ├── main.py                    # Entry point & app orchestration
│   ├── config.py                  # Configuration manager (JSON)
│   ├── ai.py                      # AI provider (Ollama/OpenAI/Gemini)
│   ├── speech.py                  # Speech recognition
│   ├── tts.py                     # Text-to-speech (Edge TTS / pyttsx3)
│   ├── system.py                  # System monitor (psutil)
│   ├── weather.py                 # Weather fetcher
│   ├── music.py                   # Music detection (Spotify/system)
│   ├── notifications.py           # Notification manager
│   ├── websocket_server.py        # WebSocket + HTTP fallback server
│   └── display.py                 # Display data & ESP32 communication
│
├── esp32/                         # ESP32 Arduino firmware
│   ├── jarvis_core.ino            # Main entry point
│   ├── Config.h / Config.cpp      # Persistent configuration (Preferences)
│   ├── StateManager.h/.cpp        # Device state & screen management
│   ├── AnimationManager.h/.cpp    # All OLED animations
│   ├── ScreenManager.h/.cpp       # Screen rendering & layout
│   ├── WebSocketClient.h/.cpp     # WebSocket + HTTP communication
│   └── RenderEngine.h/.cpp        # Low-level drawing & dimming
│
├── README.md
└── install.md                     # Installation guide
```

## Hardware

| Component          | Specification                    |
|--------------------|----------------------------------|
| ESP32 Dev Module   | Any ESP32 development board      |
| OLED Display       | 0.96" SSD1306 128x64, I2C       |
| Laptop             | Windows 10/11                    |
| Microphone         | Built-in laptop microphone       |
| Speakers           | Built-in or Bluetooth speaker    |

### Wiring (ESP32 ↔ OLED)

| OLED Pin | ESP32 Pin |
|----------|-----------|
| VCC      | 3.3V      |
| GND      | GND       |
| SCL      | GPIO 22   |
| SDA      | GPIO 21   |

*Note: Some OLED modules have VIN instead of VCC. I2C address is typically 0x3C.*

### System diagram

```mermaid
graph LR
    L["Windows laptop<br/>Python backend, AI (Ollama / OpenAI / Gemini), TTS"] <-->|"WebSocket / HTTP (JSON)"| E["ESP32 DevKit"]
    E <-->|"I2C (SDA 21 / SCL 22)"| O["SSD1306 OLED 128x64"]
    L --> M["Microphone"]
    L --> S["Speakers"]
```

## Quick Start

See [install.md](install.md) for full installation instructions.

### PC App
```bash
cd pc_app
pip install -r requirements.txt
python main.py
```

### ESP32
1. Open `esp32/jarvis_core.ino` in Arduino IDE
2. Install required libraries (see install.md)
3. Set your Wi-Fi credentials in config or via serial
4. Upload to ESP32

## Configuration

The PC app creates `pc_app/config.json` on first run. Edit this file to configure:

```json
{
  "ai": {
    "provider": "ollama",
    "ollama": { "model": "mistral", "base_url": "http://localhost:11434" },
    "openai": { "api_key": "sk-...", "model": "gpt-4o-mini" },
    "gemini": { "api_key": "...", "model": "gemini-2.0-flash" }
  },
  "speech": { "engine": "whisper", "wake_word": false },
  "tts": { "engine": "edge", "voice": "en-US-JennyNeural" },
  "websocket": { "host": "0.0.0.0", "port": 8765 },
  "weather": { "api_key": "", "city": "New York" }
}
```

## OLED Screens

- **Main** — Time, animated AI core, status text
- **Face** — Expressive AI face (happy, sad, confused, thinking, sleeping, excited)
- **System** — CPU/RAM/GPU/Disk usage bars, battery, network latency
- **Music** — Song title, artist, progress bar, play/pause, volume
- **Weather** — Temperature, condition, humidity, wind, city
- **Notification** — Slide-in notifications from PC apps
- **AI Conversation** — Listening/Thinking/Speaking states with scrolling text
- **Developer** — IP, FPS, Wi-Fi signal, free heap, uptime, firmware version

## Communication Protocol

Messages are JSON over WebSocket (with HTTP fallback):

```json
{
  "state": "thinking",
  "cpu": 32,
  "ram": 54,
  "song": "After Dark",
  "artist": "Mr Kitty",
  "weather_temp": "31°C",
  "notification_source": "Discord",
  "notification_title": "New Message",
  "face_mode": false,
  "night_mode": false,
  "brightness": 1.0,
  "screen": "main"
}
```

## AI Providers

- **Ollama** (local) — Free, private, runs on your machine
- **OpenAI** — GPT-4o-mini / GPT-4o (requires API key)
- **Gemini** — Google Gemini models (requires API key)

## Future Expansion

The codebase is designed to accommodate:

- INMP441 microphone (ESP32)
- MAX98357 speaker (ESP32)
- Joystick / Rotary encoder / Touch sensor
- RGB LEDs / Servo motors
- Gesture sensor / RFID
- Camera module
- Desktop pet mode
- Pomodoro timer
- To-do list
- Calendar reminders
- Weather alerts
- Plugin system

## License

MIT

---

**About the author:** I'm Aarav, a 15-year-old developer, and this project is one of my self-taught experiments. Found a bug or have an idea? Open an issue — I'd love to hear it.