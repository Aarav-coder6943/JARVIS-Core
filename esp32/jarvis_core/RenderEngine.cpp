#include "RenderEngine.h"

RenderEngine::RenderEngine(Adafruit_SSD1306 *display)
  : _display(display)
  , _brightness(1.0)
{}

void RenderEngine::clear() { _display->clearDisplay(); }
void RenderEngine::display() { _display->display(); }

void RenderEngine::setPixel(int16_t x, int16_t y, bool white) {
  if (random(0, 100) < _brightness * 100) {
    _display->drawPixel(x, y, white ? SSD1306_WHITE : SSD1306_BLACK);
  }
}

void RenderEngine::drawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, bool white) {
  _display->drawLine(x0, y0, x1, y1, white ? SSD1306_WHITE : SSD1306_BLACK);
}

void RenderEngine::drawRect(int16_t x, int16_t y, int16_t w, int16_t h, bool white) {
  _display->drawRect(x, y, w, h, white ? SSD1306_WHITE : SSD1306_BLACK);
}

void RenderEngine::fillRect(int16_t x, int16_t y, int16_t w, int16_t h, bool white) {
  if (_brightness >= 1.0) {
    _display->fillRect(x, y, w, h, white ? SSD1306_WHITE : SSD1306_BLACK);
  } else {
    // Dither for dimming
    for (int16_t py = y; py < y + h; py++) {
      for (int16_t px = x; px < x + w; px++) {
        setPixel(px, py, white);
      }
    }
  }
}

void RenderEngine::drawCircle(int16_t x, int16_t y, int16_t r, bool white) {
  _display->drawCircle(x, y, r, white ? SSD1306_WHITE : SSD1306_BLACK);
}

void RenderEngine::fillCircle(int16_t x, int16_t y, int16_t r, bool white) {
  _display->fillCircle(x, y, r, white ? SSD1306_WHITE : SSD1306_BLACK);
}

void RenderEngine::drawTriangle(int16_t x0, int16_t y0, int16_t x1, int16_t y1, int16_t x2, int16_t y2, bool white) {
  _display->drawTriangle(x0, y0, x1, y1, x2, y2, white ? SSD1306_WHITE : SSD1306_BLACK);
}

void RenderEngine::fillTriangle(int16_t x0, int16_t y0, int16_t x1, int16_t y1, int16_t x2, int16_t y2, bool white) {
  _display->fillTriangle(x0, y0, x1, y1, x2, y2, white ? SSD1306_WHITE : SSD1306_BLACK);
}

void RenderEngine::drawRoundRect(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r, bool white) {
  _display->drawRoundRect(x, y, w, h, r, white ? SSD1306_WHITE : SSD1306_BLACK);
}

void RenderEngine::fillRoundRect(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r, bool white) {
  _display->fillRoundRect(x, y, w, h, r, white ? SSD1306_WHITE : SSD1306_BLACK);
}

void RenderEngine::setTextSize(uint8_t size) { _display->setTextSize(size); }
void RenderEngine::setTextColor(bool white) { _display->setTextColor(white ? SSD1306_WHITE : SSD1306_BLACK); }
void RenderEngine::setCursor(int16_t x, int16_t y) { _display->setCursor(x, y); }

void RenderEngine::print(const String &text) { _display->print(text); }
void RenderEngine::println(const String &text) { _display->println(text); }

void RenderEngine::drawBitmap(int16_t x, int16_t y, const uint8_t *bitmap, int16_t w, int16_t h, bool white) {
  _display->drawBitmap(x, y, bitmap, w, h, white ? SSD1306_WHITE : SSD1306_BLACK);
}

void RenderEngine::drawXBitmap(int16_t x, int16_t y, const uint8_t *bitmap, int16_t w, int16_t h, bool white) {
  _display->drawXBitmap(x, y, bitmap, w, h, white ? SSD1306_WHITE : SSD1306_BLACK);
}

void RenderEngine::drawAACircle(int16_t x, int16_t y, int16_t r, bool white) {
  // Simple anti-aliased circle using multiple rings
  for (int16_t i = r - 2; i <= r; i++) {
    _display->drawCircle(x, y, i, white ? SSD1306_WHITE : SSD1306_BLACK);
  }
}

void RenderEngine::drawVGradient(int16_t x, int16_t y, int16_t w, int16_t h) {
  float step = _brightness / h;
  for (int16_t i = 0; i < h; i++) {
    float intensity = _brightness - (step * i);
    if (intensity > 0.5) {
      _display->drawFastHLine(x, y + i, w, SSD1306_WHITE);
    }
  }
}

void RenderEngine::drawHGradient(int16_t x, int16_t y, int16_t w, int16_t h) {
  float step = _brightness / w;
  for (int16_t i = 0; i < w; i++) {
    float intensity = _brightness - (step * i);
    if (intensity > 0.5) {
      _display->drawFastVLine(x + i, y, h, SSD1306_WHITE);
    }
  }
}

void RenderEngine::setBrightness(float level) {
  _brightness = constrain(level, 0.0, 1.0);
}

float RenderEngine::getBrightness() const {
  return _brightness;
}
