#include "ScreenManager.h"
#include <ArduinoJson.h>
#include <time.h>

ScreenManager::ScreenManager(Adafruit_SSD1306 *display, StateManager *state, AnimationManager *anim)
  : _display(display)
  , _state(state)
  , _anim(anim)
  , _cpu(0), _ram(0), _gpu(0), _battery(0), _disk(0), _latency(0)
  , _musicPlaying(false), _musicVolume(0), _musicProgress(0)
  , _notificationStart(0), _lastScreenChange(0)
{}

void ScreenManager::begin() {
  _display->clearDisplay();
  _display->setTextWrap(false);
}

void ScreenManager::render() {
  _display->clearDisplay();

  // Screen saver check
  if (_state->getScreenSaver()) {
    _display->drawPixel(random(128), random(64), SSD1306_WHITE);
    _display->display();
    return;
  }

  // Night mode dimming - just draw with fewer pixels for "dim" effect
  if (_state->getNightMode()) {
    // Invert display for night mode
    _display->invertDisplay(true);
  } else {
    _display->invertDisplay(false);
  }

  switch (_state->getScreen()) {
    case Screen::MAIN:             _renderMainScreen(); break;
    case Screen::FACE:             _renderFaceScreen(); break;
    case Screen::SYSTEM:           _renderSystemScreen(); break;
    case Screen::MUSIC:            _renderMusicScreen(); break;
    case Screen::WEATHER:          _renderWeatherScreen(); break;
    case Screen::NOTIFICATION:     _renderNotificationScreen(); break;
    case Screen::AI_CONVERSATION:  _renderAIConversationScreen(); break;
    case Screen::DEVELOPER:        _renderDeveloperScreen(); break;
  }

  _display->display();
}

// ──────────────────────────────────────────────
// MAIN SCREEN
// ──────────────────────────────────────────────
void ScreenManager::_renderMainScreen() {
  // Top bar - Current time
  _display->setTextSize(2);
  _display->setTextColor(SSD1306_WHITE);
  int timeX = _currentTime.length() > 0 ? map(128 - (_currentTime.length() * 12), 0, 128, 0, 64) : 40;
  _display->setCursor(timeX, 0);
  _display->println(_currentTime.length() > 0 ? _currentTime : "--:--");

  // Center - Animated AI core
  _renderStateAnimation();

  // Bottom - Status text
  _display->setTextSize(1);
  _display->setTextColor(SSD1306_WHITE);
  _display->setCursor(36, 54);
  _display->println(_state->getStateString());
}

// ──────────────────────────────────────────────
// FACE SCREEN
// ──────────────────────────────────────────────
void ScreenManager::_renderFaceScreen() {
  String expr = _state->getFaceExpression();

  if (_state->getState() == DeviceState::SLEEPING) {
    expr = "sleeping";
  } else if (_state->getState() == DeviceState::LISTENING) {
    expr = "thinking";
  } else if (_state->getState() == DeviceState::SPEAKING) {
    expr = "excited";
  } else if (_state->getState() == DeviceState::ERROR) {
    expr = "confused";
  }

  _anim->drawFace(64, 32, expr);
}

// ──────────────────────────────────────────────
// SYSTEM SCREEN
// ──────────────────────────────────────────────
void ScreenManager::_renderSystemScreen() {
  _display->setTextSize(1);
  _display->setCursor(0, 0);
  _display->print("CPU: "); _display->print(_cpu); _display->println("%");

  // CPU bar
  _display->drawRect(60, 2, 64, 6, SSD1306_WHITE);
  _display->fillRect(60, 2, map(_cpu, 0, 100, 0, 64), 6, SSD1306_WHITE);

  _display->setCursor(0, 12);
  _display->print("RAM: "); _display->print(_ram); _display->println("%");
  _display->drawRect(60, 14, 64, 6, SSD1306_WHITE);
  _display->fillRect(60, 14, map(_ram, 0, 100, 0, 64), 6, SSD1306_WHITE);

  _display->setCursor(0, 24);
  _display->print("GPU: "); _display->print(_gpu); _display->println("%");
  _display->drawRect(60, 26, 64, 6, SSD1306_WHITE);
  _display->fillRect(60, 26, map(_gpu, 0, 100, 0, 64), 6, SSD1306_WHITE);

  _display->setCursor(0, 36);
  _display->print("DSK: "); _display->print(_disk); _display->println("%");
  _display->drawRect(60, 38, 64, 6, SSD1306_WHITE);
  _display->fillRect(60, 38, map(_disk, 0, 100, 0, 64), 6, SSD1306_WHITE);

  _display->setCursor(0, 48);
  _display->print("BAT: ");
  if (_battery > 0) {
    _display->print(_battery); _display->println("%");
  } else {
    _display->println("N/A");
  }

  _display->setCursor(0, 56);
  _display->print("NET: "); _display->println(_latency);
}

// ──────────────────────────────────────────────
// MUSIC SCREEN
// ──────────────────────────────────────────────
void ScreenManager::_renderMusicScreen() {
  // Now Playing indicator
  _display->setTextSize(1);
  _display->setCursor(0, 0);
  _display->println("NOW PLAYING");

  // Song title - scroll if too long
  _display->setCursor(0, 12);
  String song = _song.length() > 16 ? _song.substring(0, 15) + "~" : _song;
  _display->println(song);

  // Artist
  _display->setCursor(0, 22);
  String artist = _artist.length() > 16 ? _artist.substring(0, 15) + "~" : _artist;
  _display->println(artist);

  // Progress bar
  _display->drawRect(0, 36, 128, 4, SSD1306_WHITE);
  _display->fillRect(0, 36, map(_musicProgress, 0, 100, 0, 128), 4, SSD1306_WHITE);

  // Play/Pause icon
  if (_musicPlaying) {
    // Play icon (triangle)
    _display->fillTriangle(10, 44, 10, 58, 22, 51, SSD1306_WHITE);
  } else {
    // Pause icon (two vertical bars)
    _display->fillRect(6, 44, 4, 14, SSD1306_WHITE);
    _display->fillRect(14, 44, 4, 14, SSD1306_WHITE);
  }

  // Volume
  _display->setCursor(30, 48);
  _display->print("VOL: "); _display->print(_musicVolume); _display->println("%");

  // Volume bar
  _display->drawRect(70, 50, 54, 6, SSD1306_WHITE);
  _display->fillRect(70, 50, map(_musicVolume, 0, 100, 0, 54), 6, SSD1306_WHITE);
}

// ──────────────────────────────────────────────
// WEATHER SCREEN
// ──────────────────────────────────────────────
void ScreenManager::_renderWeatherScreen() {
  _display->setTextSize(2);
  _display->setCursor(0, 0);
  _display->println(_weatherTemp);

  _display->setTextSize(1);
  _display->setCursor(0, 22);
  _display->println(_weatherCondition);

  _display->setCursor(0, 34);
  _display->print("H: "); _display->println(_weatherHumidity);

  _display->setCursor(0, 44);
  _display->print("W: "); _display->println(_weatherWind);

  _display->setCursor(0, 54);
  _display->println(_weatherCity);
}

// ──────────────────────────────────────────────
// NOTIFICATION SCREEN
// ──────────────────────────────────────────────
void ScreenManager::_renderNotificationScreen() {
  unsigned long elapsed = millis() - _notificationStart;

  // Slide-in animation
  int16_t offset = 0;
  if (elapsed < 200) {
    offset = map(elapsed, 0, 200, 128, 0);
  } else if (elapsed > 4500) {
    offset = map(constrain(elapsed, 4500, 5000), 4500, 5000, 0, 128);
    if (elapsed >= 5000) {
      _state->setScreen(Screen::MAIN);
      return;
    }
  }

  _display->setTextSize(1);
  _display->setCursor(4 - offset, 4);
  _display->print("["); _display->print(_notificationSource); _display->println("]");

  _display->setCursor(4 - offset, 18);
  _display->println(_notificationTitle);

  _display->setCursor(4 - offset, 32);
  _display->println(_notificationMessage.length() > 18 ? _notificationMessage.substring(0, 18) : _notificationMessage);
}

// ──────────────────────────────────────────────
// AI CONVERSATION SCREEN
// ──────────────────────────────────────────────
void ScreenManager::_renderAIConversationScreen() {
  switch (_state->getState()) {
    case DeviceState::LISTENING:
      _display->setCursor(28, 0);
      _display->println("LISTENING...");
      _anim->listeningWave();
      break;
    case DeviceState::THINKING:
      _display->setCursor(28, 0);
      _display->println("THINKING...");
      _anim->thinkingRotate();
      break;
    case DeviceState::SPEAKING:
      _display->setCursor(24, 0);
      _display->println("SPEAKING...");
      _anim->speakingEqualizer();
      break;
    default:
      _display->setCursor(40, 0);
      _display->println("READY");
      _anim->idlePulse();
      break;
  }

  // Scroll conversation text
  static unsigned long scrollTimer = 0;
  static int scrollOffset = 0;
  if (millis() - scrollTimer > 200) {
    scrollOffset = (scrollOffset + 1) % (_aiConversation.length() + 16);
    scrollTimer = millis();
  }

  _display->setTextSize(1);
  _display->setCursor(0, 54);

  String scrollText = _aiConversation + "         ";
  if (scrollText.length() > 16) {
    int start = scrollOffset % scrollText.length();
    String displayText = "";
    for (int i = 0; i < 16; i++) {
      displayText += scrollText[(start + i) % scrollText.length()];
    }
    _display->println(displayText);
  } else {
    _display->println(scrollText);
  }
}

// ──────────────────────────────────────────────
// DEVELOPER SCREEN
// ──────────────────────────────────────────────
void ScreenManager::_renderDeveloperScreen() {
  _display->setTextSize(1);
  _display->setCursor(0, 0);
  _display->print("IP: "); _display->println(_ip);

  _display->setCursor(0, 10);
  _display->print("FW: "); _display->println(_firmware);

  _display->setCursor(0, 20);
  _display->print("WiFi: "); _display->println(WiFi.RSSI());

  _display->setCursor(0, 30);
  _display->print("HEAP: "); _display->print(ESP.getFreeHeap() / 1024); _display->println("KB");

  _display->setCursor(0, 40);
  _display->print("UP: "); _display->print(millis() / 1000); _display->println("s");

  _display->setCursor(0, 50);
  _display->print("PING: "); _display->print(_latency); _display->println("ms");
}

// ──────────────────────────────────────────────
// STATE ANIMATION RENDERER
// ──────────────────────────────────────────────
void ScreenManager::_renderStateAnimation() {
  switch (_state->getState()) {
    case DeviceState::IDLE:
    case DeviceState::CONNECTED:
      _anim->idlePulse();
      break;
    case DeviceState::LISTENING:
      _anim->listeningWave();
      break;
    case DeviceState::THINKING:
      _anim->thinkingRotate();
      break;
    case DeviceState::SPEAKING:
      _anim->speakingEqualizer();
      break;
    case DeviceState::ERROR:
      _anim->errorBlink();
      break;
    case DeviceState::SLEEPING:
      _anim->sleepingBreath();
      break;
    case DeviceState::BOOTING:
    case DeviceState::CONNECTING_WIFI:
      _anim->loadingSpinner();
      break;
    case DeviceState::UPDATING:
      _anim->loadingSpinner();
      break;
    case DeviceState::OFFLINE:
      _anim->errorBlink();
      break;
  }
}

// ──────────────────────────────────────────────
// STATUS BAR
// ──────────────────────────────────────────────
void ScreenManager::_renderTopBar() {
  _display->setTextSize(1);
  _display->setCursor(0, 0);

  // Wi-Fi indicator
  if (WiFi.status() == WL_CONNECTED) {
    _display->print("[WiFi]");
  } else {
    _display->print("[---]");
  }

  _display->setCursor(80, 0);
  _display->println(_state->getStateString());
}

void ScreenManager::_renderBottomStatus() {
  _display->setTextSize(1);
  _display->setCursor(0, 56);
  _display->print("CPU:");
  _display->print(_cpu);
  _display->print(" RAM:");
  _display->print(_ram);
}

// ──────────────────────────────────────────────
// DATA RECEPTION
// ──────────────────────────────────────────────
void ScreenManager::setSystemData(const String &json) {
  JsonDocument doc;
  DeserializationError error = deserializeJson(doc, json);
  if (error) return;

  if (doc.containsKey("time"))               _currentTime = doc["time"].as<String>();
  if (doc.containsKey("date"))               _currentDate = doc["date"].as<String>();
  if (doc.containsKey("cpu"))                _cpu = doc["cpu"];
  if (doc.containsKey("ram"))                _ram = doc["ram"];
  if (doc.containsKey("gpu"))                _gpu = doc["gpu"];
  if (doc.containsKey("disk"))               _disk = doc["disk"];
  if (doc.containsKey("battery"))            _battery = doc["battery"];
  if (doc.containsKey("latency"))            _latency = doc["latency"];
  if (doc.containsKey("ip"))                 _ip = doc["ip"].as<String>();
  if (doc.containsKey("firmware"))           _firmware = doc["firmware"].as<String>();
  if (doc.containsKey("song"))               _song = doc["song"].as<String>();
  if (doc.containsKey("artist"))             _artist = doc["artist"].as<String>();
  if (doc.containsKey("music_playing"))      _musicPlaying = doc["music_playing"];
  if (doc.containsKey("music_volume"))       _musicVolume = doc["music_volume"];
  if (doc.containsKey("music_progress"))     _musicProgress = doc["music_progress"];
  if (doc.containsKey("weather_temp"))       _weatherTemp = doc["weather_temp"].as<String>();
  if (doc.containsKey("weather_condition"))  _weatherCondition = doc["weather_condition"].as<String>();
  if (doc.containsKey("weather_humidity"))   _weatherHumidity = doc["weather_humidity"].as<String>();
  if (doc.containsKey("weather_wind"))       _weatherWind = doc["weather_wind"].as<String>();
  if (doc.containsKey("weather_city"))       _weatherCity = doc["weather_city"].as<String>();
  if (doc.containsKey("ai_conversation"))    _aiConversation = doc["ai_conversation"].as<String>();
}

void ScreenManager::showNotification(const String &source, const String &title, const String &message) {
  _notificationSource = source;
  _notificationTitle = title;
  _notificationMessage = message;
  _notificationStart = millis();
  _state->setScreen(Screen::NOTIFICATION);
}
