# Installation Guide

## PC Application (Windows)

### Prerequisites

- Python 3.10 or later
- Windows 10/11
- Working microphone and speakers

### Step 1: Clone / Navigate

```bash
cd AI_display/pc_app
```

### Step 2: Install Dependencies

Create a virtual environment (recommended):

```bash
python -m venv venv
venv\Scripts\activate
```

Install required packages:

```bash
pip install -r requirements.txt
```

If `requirements.txt` doesn't exist yet, create it with:

```bash
pip install asyncio aiohttp websockets flask flask-cors psutil pycaw comtypes pyaudio speechrecognition edge-tts pygame pillow
# Optional:
pip install faster-whisper spotipy plyer
```

**Note for PyAudio:** If `pip install pyaudio` fails on Windows, download the wheel from:
https://www.lfd.uci.edu/~gohlke/pythonlibs/#pyaudio

Then install it with:
```bash
pip install PyAudio-0.2.11-cp39-cp39-win_amd64.whl
```

### Step 3: AI Provider Setup

Choose one (or more):

#### Ollama (Recommended — Free & Local)

1. Download from https://ollama.com
2. Install and run:
   ```bash
   ollama pull mistral
   ```
3. Ollama runs on `http://localhost:11434` by default

#### OpenAI

1. Get an API key from https://platform.openai.com
2. Set it in `config.json`:
   ```json
   { "ai": { "openai": { "api_key": "sk-..." } } }
   ```

#### Gemini

1. Get an API key from https://aistudio.google.com
2. Set it in `config.json`:
   ```json
   { "ai": { "gemini": { "api_key": "..." } } }
   ```

### Step 4: Configure

Edit `config.json` (auto-generated on first run):

```json
{
  "websocket": { "host": "0.0.0.0", "port": 8765 },
  "esp32": { "use_websocket": true }
}
```

Note your PC's **local IP address** for ESP32 configuration:
```bash
ipconfig
# Look for "IPv4 Address" under your active network adapter
```

### Step 5: Run

```bash
python main.py
```

---

## ESP32 Firmware

### Prerequisites

- Arduino IDE (https://www.arduino.cc/en/software)
- ESP32 board support installed
- Required libraries (see below)

### Step 1: Install ESP32 Board Support

1. Open Arduino IDE
2. Go to **File → Preferences**
3. Add this URL to "Additional Boards Manager URLs":
   ```
   https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
   ```
4. Go to **Tools → Board → Boards Manager**
5. Search for "ESP32" and install "esp32 by Espressif Systems"

### Step 2: Install Libraries

Go to **Tools → Manage Libraries** and install:

| Library                  | Author              | Version |
|--------------------------|---------------------|---------|
| ArduinoJson              | Benoit Blanchon     | 6.x     |
| WebSocketsClient         | Markus Sattler      | 2.x     |
| Adafruit SSD1306         | Adafruit            | 2.x     |
| Adafruit GFX             | Adafruit            | 1.x     |

### Step 3: Configure Wi-Fi

**Option A — Set via Code (quick start):**

Edit `esp32/Config.cpp` or add to `setup()` in `jarvis_core.ino`:

```cpp
configManager.setWifiSSID("YourWiFiSSID");
configManager.setWifiPassword("YourWiFiPassword");
```

**Option B — Set via Serial Monitor:**

1. Upload the firmware
2. Open Serial Monitor (115200 baud)
3. If no Wi-Fi configured, ESP32 starts in AP mode
4. Connect to "JARVIS-Core" Wi-Fi network (password: "jarvis123")
5. Navigate to `http://192.168.4.1` in your browser
6. Enter your Wi-Fi credentials

### Step 4: Configure PC Server Host

Set your PC's local IP address:

```cpp
configManager.setServerHost("192.168.1.100");  // Replace with your PC's IP
configManager.setServerPort(8765);
configManager.setUseWebSocket(true);
```

### Step 5: Upload

1. Select **Tools → Board → ESP32 Dev Module**
2. Select the correct COM port
3. Click **Upload**

### Step 6: Verify

Open Serial Monitor (115200 baud). You should see:

```
JARVIS Core v1.0 - Booting...
Connecting to Wi-Fi: YourWiFiSSID
......
Wi-Fi connected!
IP: 192.168.1.xxx
Connecting to PC server: 192.168.1.yyy:8765
Connected to PC server.
JARVIS Core ready.
```

---

## Wiring Diagram

```
ESP32 Dev Module         0.96" SSD1306 OLED
┌─────────────┐          ┌──────────────┐
│           3V3├─────────┤VCC            │
│           GND├─────────┤GND            │
│   GPIO 22   ├─────────┤SCL            │
│   GPIO 21   ├─────────┤SDA            │
└─────────────┘          └──────────────┘

I2C Address: 0x3C (default for most SSD1306 modules)
```

**Note for 128x64 OLED:** Some displays ship with the I2C address 0x3D. If the display doesn't work, check the module's datasheet or use an I2C scanner sketch.

---

## Troubleshooting

### ESP32 won't connect to Wi-Fi
- Check SSID and password in config
- Ensure 2.4GHz Wi-Fi is available (ESP32 doesn't support 5GHz)
- Check that the Wi-Fi router isn't blocking new devices

### OLED shows nothing
- Check wiring (VCC → 3.3V, GND → GND, SCL → GPIO 22, SDA → GPIO 21)
- Try I2C address 0x3D instead of 0x3C
- Ensure OLED is 3.3V compatible (some modules are 5V)

### PC app can't find microphone
- Check Windows privacy settings: Settings → Privacy & Security → Microphone
- Ensure microphone is enabled and not muted
- Try a different microphone source

### ESP32 disconnects frequently
- Reduce WebSocket ping interval
- Check Wi-Fi signal strength
- Move ESP32 closer to the router

### WebSocket connection refused
- Check that the PC app is running on the laptop
- Verify the IP address and port in ESP32 config
- Check Windows Firewall — ensure port 8765 (or configured port) is open
- Try disabling Windows Defender Firewall temporarily to test

### Audio output issues
- Check that speakers are not muted
- For Edge-TTS, ensure internet connectivity
- For pyttsx3, check that SAPI5 voices are installed

---

## Running Without ESP32

The Python app runs independently. The OLED display is optional — the app functions as a desktop AI assistant even without the ESP32 connected.
