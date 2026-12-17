#include "AnimationManager.h"
#include <math.h>

AnimationManager::AnimationManager(Adafruit_SSD1306 *display)
  : _display(display)
  , _brightness(1.0)
  , _nightMode(false)
  , _animationSpeed(1.0)
  , _lastBlink(0)
  , _lastRandomIdle(0)
{}

void AnimationManager::setBrightness(float brightness) {
  _brightness = constrain(brightness, 0.0, 1.0);
}

void AnimationManager::setNightMode(bool enabled) {
  _nightMode = enabled;
}

void AnimationManager::setAnimationSpeed(float speed) {
  _animationSpeed = constrain(speed, 0.1, 3.0);
}

void AnimationManager::update(unsigned long currentMillis) {
  // Random blink every 3-5 seconds
  if (currentMillis - _lastBlink > random(3000, 5000)) {
    _lastBlink = currentMillis;
  }

  // Random idle animation every 10-20 seconds
  if (currentMillis - _lastRandomIdle > random(10000, 20000)) {
    _lastRandomIdle = currentMillis;
    triggerRandomIdle();
  }
}

void AnimationManager::triggerRandomIdle() {
  // Future: trigger a random idle animation frame
}

// ──────────────────────────────────────────────
// IDLE - Slow pulsing orb
// ──────────────────────────────────────────────
void AnimationManager::idlePulse() {
  _display->fillCircle(64, 32, 12, SSD1306_WHITE);
  _display->drawCircle(64, 32, 16, SSD1306_WHITE);
  _display->drawCircle(64, 32, 20, SSD1306_WHITE);
}

// ──────────────────────────────────────────────
// LISTENING - Sound wave animation
// ──────────────────────────────────────────────
void AnimationManager::listeningWave() {
  uint8_t phase = (millis() / 100) % 4;
  _drawSoundWave(64, 32, 20, phase);
}

// ──────────────────────────────────────────────
// THINKING - Rotating segments
// ──────────────────────────────────────────────
void AnimationManager::thinkingRotate() {
  uint8_t phase = (millis() / 80) % 8;
  _drawRotatingSegments(64, 32, 18, phase);
}

// ──────────────────────────────────────────────
// SPEAKING - Equalizer bars
// ──────────────────────────────────────────────
void AnimationManager::speakingEqualizer() {
  uint8_t phase = (millis() / 60) % 8;
  _drawEqualizerBars(30, 20, 68, 24, phase);
}

// ──────────────────────────────────────────────
// ERROR - Blinking warning icon
// ──────────────────────────────────────────────
void AnimationManager::errorBlink() {
  bool visible = (millis() / 500) % 2 == 0;
  _drawWarningIcon(64, 28, 16, visible);
}

// ──────────────────────────────────────────────
// SLEEPING - Breathing circle
// ──────────────────────────────────────────────
void AnimationManager::sleepingBreath() {
  float phase = sin(millis() / 1000.0 * PI) * 0.5 + 0.5;
  _drawBreathingCircle(64, 32, 16, phase);
}

// ──────────────────────────────────────────────
// LOADING - Circular spinner
// ──────────────────────────────────────────────
void AnimationManager::loadingSpinner() {
  uint8_t phase = (millis() / 50) % 12;
  _drawSpinner(64, 32, 14, phase);
}

// ──────────────────────────────────────────────
// STARTUP LOGO
// ──────────────────────────────────────────────
void AnimationManager::startupLogo() {
  _display->setTextSize(1);
  _display->setTextColor(SSD1306_WHITE);
  _display->setCursor(20, 20);
  _display->println("JARVIS");
  _display->setCursor(16, 36);
  _display->println("CORE v1.0");
}

// ──────────────────────────────────────────────
// FACE EXPRESSIONS
// ──────────────────────────────────────────────
void AnimationManager::blinkEyes() {
  // Toggle between open/closed eyes
  static bool eyesOpen = true;
  static unsigned long lastToggle = 0;
  unsigned long now = millis();

  if (now - lastToggle > (eyesOpen ? random(3000, 5000) : 150)) {
    eyesOpen = !eyesOpen;
    lastToggle = now;
  }

  _drawEye(48, 28, eyesOpen);
  _drawEye(80, 28, eyesOpen);
}

// ──────────────────────────────────────────────
// SCREEN TRANSITION
// ──────────────────────────────────────────────
void AnimationManager::screenTransition() {
  static int16_t offset = -128;
  if (offset < 0) {
    offset += 16;
  } else {
    offset = -128;
  }
  // The caller should handle the offset
}

// ──────────────────────────────────────────────
// DRAWING HELPERS
// ──────────────────────────────────────────────

void AnimationManager::_drawPulsingOrb(int16_t x, int16_t y, uint8_t radius, uint8_t alpha) {
  float scale = 1.0 + 0.2 * sin(millis() / 1500.0 * PI);
  uint8_t r = radius * scale;
  _display->fillCircle(x, y, r, SSD1306_WHITE);
  _display->drawCircle(x, y, r + 3, SSD1306_WHITE);
  _display->drawCircle(x, y, r + 6, SSD1306_WHITE);
}

void AnimationManager::_drawSoundWave(int16_t x, int16_t y, uint8_t height, uint8_t phase) {
  int offsets[] = {0, -4, -2, 0, 2, 4, 0};
  for (int i = 0; i < 3; i++) {
    int index = (phase + i * 2) % 7;
    int h = height + offsets[index];
    _display->drawCircle(x, y, 6 + i * 6 + offsets[index] / 2, SSD1306_WHITE);
  }
}

void AnimationManager::_drawRotatingSegments(int16_t cx, int16_t cy, uint8_t radius, uint8_t phase) {
  for (int i = 0; i < 8; i++) {
    float angle = (i * 45 + phase * 45) * DEG_TO_RAD;
    int16_t x = cx + radius * cos(angle);
    int16_t y = cy + radius * sin(angle);
    if ((i + phase) % 2 == 0) {
      _display->fillCircle(x, y, 3, SSD1306_WHITE);
    }
  }
}

void AnimationManager::_drawEqualizerBars(int16_t x, int16_t y, uint8_t width, uint8_t height, uint8_t phase) {
  uint8_t barWidth = width / 8;
  for (int i = 0; i < 8; i++) {
    uint8_t barHeight = map(
      sin((i * 0.8 + phase) * PI) * 127 + 128,
      0, 255, 2, height
    );
    _display->fillRect(x + i * barWidth, y + height - barHeight, barWidth - 1, barHeight, SSD1306_WHITE);
  }
}

void AnimationManager::_drawWarningIcon(int16_t x, int16_t y, uint8_t size, bool visible) {
  if (!visible) return;
  // Triangle
  _display->drawTriangle(x, y - size / 2, x - size / 2, y + size / 2, x + size / 2, y + size / 2, SSD1306_WHITE);
  // Exclamation mark
  _display->drawFastVLine(x, y - size / 4, size / 4, SSD1306_WHITE);
  _display->drawPixel(x, y + size / 4 + 1, SSD1306_WHITE);
}

void AnimationManager::_drawBreathingCircle(int16_t x, int16_t y, uint8_t maxRadius, float phase) {
  uint8_t r = maxRadius * (0.5 + 0.5 * phase);
  _display->drawCircle(x, y, r, SSD1306_WHITE);
  if (r > 3) {
    _display->drawCircle(x, y, r - 2, SSD1306_WHITE);
  }
}

void AnimationManager::_drawSpinner(int16_t cx, int16_t cy, uint8_t radius, uint8_t phase) {
  for (int i = 0; i < 12; i++) {
    float angle = (i * 30 + phase * 30) * DEG_TO_RAD;
    int16_t x = cx + radius * cos(angle);
    int16_t y = cy + radius * sin(angle);
    uint8_t brightness = (i + phase) % 12 < 6 ? SSD1306_WHITE : SSD1306_BLACK;
    _display->drawPixel(x, y, brightness);
    _display->drawPixel(x + 1, y, brightness);
  }
}

void AnimationManager::_drawEye(int16_t x, int16_t y, bool open) {
  if (open) {
    _display->drawCircle(x, y, 5, SSD1306_WHITE);
    _display->fillCircle(x, y, 2, SSD1306_WHITE);
  } else {
    _display->drawLine(x - 5, y, x + 5, y, SSD1306_WHITE);
  }
}

void AnimationManager::drawFace(int16_t cx, int16_t cy, const String &expression) {
  _drawFace(cx, cy, expression);
}

void AnimationManager::_drawFace(int16_t cx, int16_t cy, const String &expression) {
  // Eyes
  if (expression == "sleeping") {
    _drawEye(cx - 16, cy - 8, false);
    _drawEye(cx + 16, cy - 8, false);
  } else {
    _drawEye(cx - 16, cy - 8, true);
    _drawEye(cx + 16, cy - 8, true);
  }

  // Mouth
  if (expression == "happy" || expression == "excited") {
    _display->drawCircle(cx, cy + 10, 8, SSD1306_WHITE);
    _display->fillCircle(cx, cy + 10, 4, SSD1306_WHITE);
  } else if (expression == "sad") {
    _display->drawCircle(cx, cy + 18, 8, SSD1306_WHITE);
    _display->drawPixel(cx, cy + 18, SSD1306_BLACK);
  } else if (expression == "confused") {
    _display->drawLine(cx - 6, cy + 8, cx + 6, cy + 16, SSD1306_WHITE);
  } else if (expression == "sleeping") {
    _display->drawCircle(cx, cy + 14, 4, SSD1306_WHITE);
  } else {
    // Neutral - slight smile
    _display->drawLine(cx - 6, cy + 10, cx, cy + 14, SSD1306_WHITE);
    _display->drawLine(cx, cy + 14, cx + 6, cy + 10, SSD1306_WHITE);
  }
}
