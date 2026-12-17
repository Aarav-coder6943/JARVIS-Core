#ifndef RENDER_ENGINE_H
#define RENDER_ENGINE_H

#include <Arduino.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_GFX.h>

class RenderEngine {
public:
  RenderEngine(Adafruit_SSD1306 *display);

  void clear();
  void display();
  void setPixel(int16_t x, int16_t y, bool white);
  void drawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, bool white);
  void drawRect(int16_t x, int16_t y, int16_t w, int16_t h, bool white);
  void fillRect(int16_t x, int16_t y, int16_t w, int16_t h, bool white);
  void drawCircle(int16_t x, int16_t y, int16_t r, bool white);
  void fillCircle(int16_t x, int16_t y, int16_t r, bool white);
  void drawTriangle(int16_t x0, int16_t y0, int16_t x1, int16_t y1, int16_t x2, int16_t y2, bool white);
  void fillTriangle(int16_t x0, int16_t y0, int16_t x1, int16_t y1, int16_t x2, int16_t y2, bool white);
  void drawRoundRect(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r, bool white);
  void fillRoundRect(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r, bool white);
  void setTextSize(uint8_t size);
  void setTextColor(bool white);
  void setCursor(int16_t x, int16_t y);
  void print(const String &text);
  void println(const String &text);
  void drawBitmap(int16_t x, int16_t y, const uint8_t *bitmap, int16_t w, int16_t h, bool white);
  void drawXBitmap(int16_t x, int16_t y, const uint8_t *bitmap, int16_t w, int16_t h, bool white);

  // Anti-aliased circle (software approximation)
  void drawAACircle(int16_t x, int16_t y, int16_t r, bool white);

  // Gradient fill
  void drawVGradient(int16_t x, int16_t y, int16_t w, int16_t h);
  void drawHGradient(int16_t x, int16_t y, int16_t w, int16_t h);

  // Dimming effect
  void setBrightness(float level);
  float getBrightness() const;

private:
  Adafruit_SSD1306 *_display;
  float _brightness;
};

#endif
