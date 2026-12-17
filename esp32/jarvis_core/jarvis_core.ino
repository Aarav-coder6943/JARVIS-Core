/*
 * JARVIS Core - ESP32 Firmware
 * Desktop AI Companion OLED Display
 * 
 * Hardware:
 *   - ESP32 Dev Module
 *   - 0.96" SSD1306 OLED 128x64 (I2C)
 * 
 * Wiring:
 *   OLED VCC  -> ESP32 3.3V
 *   OLED GND  -> ESP32 GND
 *   OLED SCL  -> ESP32 GPIO 22
 *   OLED SDA  -> ESP32 GPIO 21
 * 
 * Libraries Required:
 *   - WiFi (built-in)
 *   - ArduinoJson (v6)
 *   - WebSocketsClient (by Markus Sattler)
 *   - Adafruit SSD1306
 *   - Adafruit GFX
 *   - Preferences (built-in)
 */

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <WiFi.h>
#include <ArduinoJson.h>

#include "Config.h"
#include "StateManager.h"
#include "AnimationManager.h"
#include "ScreenManager.h"
#include "WebSocketClient.h"
#include "RenderEngine.h"

// ─── OLED Configuration ──────────────────────────────────────────
#define SCREEN_WIDTH  128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1
#define OLED_ADDR     0x3C

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// ─── Manager Instances ──────────────────────────────────────────
ConfigManager   configManager;
StateManager    stateManager;
AnimationManager animManager(&display);
ScreenManager   screenManager(&display, &stateManager, &animManager);
JARVISWebSocket wsClient;
RenderEngine    renderEngine(&display);

// ─── Timing ─────────────────────────────────────────────────────
unsigned long lastAnimUpdate   = 0;
unsigned long lastScreenUpdate = 0;
unsigned long lastWsLoop       = 0;
unsigned long lastStateSend    = 0;
const unsigned long animInterval     = 33;   // ~30 FPS
const unsigned long screenInterval   = 100;  // 10 FPS
const unsigned long wsLoopInterval   = 10;
const unsigned long stateSendInterval = 500; // Send state every 500ms

// ─── Data Buffer ────────────────────────────────────────────────
JsonDocument incomingData;

// ─── Forward Declarations ──────────────────────────────────────
void onWebSocketMessage(const JsonDocument &doc);
void onWebSocketConnected();
void onWebSocketDisconnected();
void processIncomingData(const JsonDocument &doc);
void sendDeviceState();

// ─── Setup ─────────────────────────────────────────────────────
void setup() {
  Serial.begin(115200);
  Serial.println("\n\nJARVIS Core v1.0 - Booting...");

  // Initialize configuration with user's network
  configManager.begin();
  configManager.setWifiSSID("Home wifi 5G");
  configManager.setWifiPassword("66251025");
  configManager.setServerHost("192.168.1.34");
  configManager.setServerPort(8765);
  configManager.setUseWebSocket(true);
  configManager.save();
  stateManager.setState(DeviceState::BOOTING);

  Serial.println("Wi-Fi: Home wifi 5G");
  Serial.println("Server: 192.168.1.34:8765");

  // Initialize OLED
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println("OLED init failed!");
    for (;;) delay(1000);
  }

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(20, 20);
  display.println("JARVIS CORE");
  display.setCursor(16, 36);
  display.println("v" + configManager.getFirmwareVersion());
  display.display();
  delay(2000);

  // Initialize managers
  screenManager.begin();

  // Connect to Wi-Fi
  stateManager.setState(DeviceState::CONNECTING_WIFI);
  _connectWiFi();

  // Connect to PC server
  _connectToServer();

  // Animation startup
  display.clearDisplay();
  animManager.startupLogo();
  display.display();
  delay(1500);

  stateManager.setState(DeviceState::IDLE);
  Serial.println("JARVIS Core ready.");
}

// ─── Main Loop ─────────────────────────────────────────────────
void loop() {
  unsigned long now = millis();

  // WebSocket loop (non-blocking)
  if (now - lastWsLoop >= wsLoopInterval) {
    lastWsLoop = now;
    wsClient.loop();
  }

  // Animation update
  if (now - lastAnimUpdate >= animInterval) {
    lastAnimUpdate = now;
    animManager.update(now);
  }

  // Screen update
  if (now - lastScreenUpdate >= screenInterval) {
    lastScreenUpdate = now;
    screenManager.render();
  }

  // Send device state to server
  if (now - lastStateSend >= stateSendInterval) {
    lastStateSend = now;
    sendDeviceState();
  }

  // Check Wi-Fi connection, reconnect if needed
  if (WiFi.status() != WL_CONNECTED && stateManager.getState() != DeviceState::CONNECTING_WIFI) {
    Serial.println("Wi-Fi disconnected. Reconnecting...");
    stateManager.setState(DeviceState::CONNECTING_WIFI);
    _connectWiFi();
  }
}

// ─── Wi-Fi Connection ──────────────────────────────────────────
void _connectWiFi() {
  String ssid = configManager.getWifiSSID();
  String password = configManager.getWifiPassword();

  if (ssid.length() == 0) {
    // Fallback to SoftAP for configuration
    WiFi.softAP("JARVIS-Core", "jarvis123");
    Serial.println("Wi-Fi not configured. AP mode: JARVIS-Core");
    stateManager.setState(DeviceState::ERROR);
    return;
  }

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid.c_str(), password.c_str());

  Serial.print("Connecting to Wi-Fi: ");
  Serial.println(ssid);

  unsigned long timeout = millis() + 15000;
  while (WiFi.status() != WL_CONNECTED && millis() < timeout) {
    delay(500);
    Serial.print(".");
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWi-Fi connected!");
    Serial.print("IP: ");
    Serial.println(WiFi.localIP());
    stateManager.setState(DeviceState::CONNECTED);
  } else {
    Serial.println("\nWi-Fi connection failed!");
    stateManager.setState(DeviceState::OFFLINE);
  }
}

// ─── PC Server Connection ──────────────────────────────────────
void _connectToServer() {
  String host = configManager.getServerHost();
  uint16_t port = configManager.getServerPort();
  bool useWs = configManager.getUseWebSocket();

  Serial.print("Connecting to PC server: ");
  Serial.print(host);
  Serial.print(":");
  Serial.println(port);

  wsClient.setOnMessage(onWebSocketMessage);
  wsClient.setOnConnected(onWebSocketConnected);
  wsClient.setOnDisconnected(onWebSocketDisconnected);
  wsClient.setReconnectInterval(3000);

  if (useWs) {
    wsClient.begin(host, port);
  } else {
    wsClient.beginHttp(host, port);
  }
}

// ─── WebSocket Callbacks ───────────────────────────────────────
void onWebSocketMessage(const JsonDocument &doc) {
  processIncomingData(doc);
}

void onWebSocketConnected() {
  Serial.println("Connected to PC server.");
  stateManager.setState(DeviceState::CONNECTED);

  // Send device info
  JsonDocument info;
  info["type"] = "device_info";
  info["firmware"] = configManager.getFirmwareVersion();
  info["ip"] = WiFi.localIP().toString();
  info["heap"] = ESP.getFreeHeap();
  wsClient.send(info);
}

void onWebSocketDisconnected() {
  Serial.println("Disconnected from PC server.");
  if (WiFi.status() == WL_CONNECTED) {
    stateManager.setState(DeviceState::OFFLINE);
  }
}

// ─── Data Processing ───────────────────────────────────────────
void processIncomingData(const JsonDocument &doc) {
  // State updates
  if (doc.containsKey("state")) {
    const char *stateStr = doc["state"];
    if      (strcmp(stateStr, "listening") == 0) stateManager.setState(DeviceState::LISTENING);
    else if (strcmp(stateStr, "thinking")  == 0) stateManager.setState(DeviceState::THINKING);
    else if (strcmp(stateStr, "speaking")  == 0) stateManager.setState(DeviceState::SPEAKING);
    else if (strcmp(stateStr, "idle")      == 0) stateManager.setState(DeviceState::IDLE);
    else if (strcmp(stateStr, "sleeping")  == 0) stateManager.setState(DeviceState::SLEEPING);
    else if (strcmp(stateStr, "error")     == 0) stateManager.setState(DeviceState::ERROR);
    else if (strcmp(stateStr, "updating")  == 0) stateManager.setState(DeviceState::UPDATING);
    else if (strcmp(stateStr, "connected") == 0) stateManager.setState(DeviceState::CONNECTED);
    else if (strcmp(stateStr, "offline")   == 0) stateManager.setState(DeviceState::OFFLINE);
  }

  // Screen changes
  if (doc.containsKey("screen")) {
    const char *screenStr = doc["screen"];
    if      (strcmp(screenStr, "main")           == 0) stateManager.setScreen(Screen::MAIN);
    else if (strcmp(screenStr, "face")           == 0) stateManager.setScreen(Screen::FACE);
    else if (strcmp(screenStr, "system")         == 0) stateManager.setScreen(Screen::SYSTEM);
    else if (strcmp(screenStr, "music")          == 0) stateManager.setScreen(Screen::MUSIC);
    else if (strcmp(screenStr, "weather")        == 0) stateManager.setScreen(Screen::WEATHER);
    else if (strcmp(screenStr, "notification")   == 0) stateManager.setScreen(Screen::NOTIFICATION);
    else if (strcmp(screenStr, "ai_conversation") == 0) stateManager.setScreen(Screen::AI_CONVERSATION);
    else if (strcmp(screenStr, "developer")      == 0) stateManager.setScreen(Screen::DEVELOPER);
  }

  // Face mode
  if (doc.containsKey("face_mode")) {
    stateManager.setFaceMode(doc["face_mode"]);
  }
  if (doc.containsKey("face_expression")) {
    stateManager.setFaceExpression(doc["face_expression"].as<String>());
  }

  // Night mode
  if (doc.containsKey("night_mode")) {
    stateManager.setNightMode(doc["night_mode"]);
  }

  // Brightness
  if (doc.containsKey("brightness")) {
    stateManager.setBrightness(doc["brightness"]);
  }

  // Notifications
  if (doc.containsKey("notification_source")) {
    screenManager.showNotification(
      doc["notification_source"].as<String>(),
      doc["notification_title"].as<String>(),
      doc["notification_message"].as<String>()
    );
  }

  // System data - passed to screen manager via JSON
  {
    String jsonStr;
    serializeJson(doc, jsonStr);
    screenManager.setSystemData(jsonStr);
  }
}

// ─── Send Device State to PC ───────────────────────────────────
void sendDeviceState() {
  JsonDocument state;
  state["type"] = "device_state";
  state["ip"] = WiFi.localIP().toString();
  state["rssi"] = WiFi.RSSI();
  state["heap"] = ESP.getFreeHeap();
  state["uptime"] = millis() / 1000;
  state["firmware"] = configManager.getFirmwareVersion();
  state["state"] = stateManager.getStateString();
  state["screen"] = static_cast<int>(stateManager.getScreen());
  state["face_mode"] = stateManager.getFaceMode();
  state["night_mode"] = stateManager.getNightMode();

  wsClient.send(state);
}
