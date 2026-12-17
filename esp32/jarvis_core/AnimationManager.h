#ifndef ANIMATION_MANAGER_H
#define ANIMATION_MANAGER_H

#include <Arduino.h>
#include <Adafruit_SSD1306.h>

class AnimationManager {
public:
  AnimationManager(Adafruit_SSD1306 *display);

  void update(unsigned long currentMillis);

  // Animation types
  void idlePulse();
  void listeningWave();
  void thinkingRotate();
  void speakingEqualizer();
  void errorBlink();
  void sleepingBreath();
  void loadingSpinner();
  void startupLogo();
  void blinkEyes();
  void screenTransition();

  // Settings
  void setBrightness(float brightness);
  void setNightMode(bool enabled);
  void setAnimationSpeed(float speed);

  // Draw face (public for ScreenManager)
  void drawFace(int16_t cx, int16_t cy, const String &expression);

  // Random idle
  void triggerRandomIdle();

private:
  Adafruit_SSD1306 *_display;
  float _brightness;
  bool _nightMode;
  float _animationSpeed;

  unsigned long _lastBlink;
  unsigned long _lastRandomIdle;

  // Helper drawing functions
  void _drawPulsingOrb(int16_t x, int16_t y, uint8_t radius, uint8_t alpha);
  void _drawSoundWave(int16_t x, int16_t y, uint8_t height, uint8_t phase);
  void _drawRotatingSegments(int16_t cx, int16_t cy, uint8_t radius, uint8_t phase);
  void _drawEqualizerBars(int16_t x, int16_t y, uint8_t width, uint8_t height, uint8_t phase);
  void _drawWarningIcon(int16_t x, int16_t y, uint8_t size, bool visible);
  void _drawBreathingCircle(int16_t x, int16_t y, uint8_t maxRadius, float phase);
  void _drawSpinner(int16_t cx, int16_t cy, uint8_t radius, uint8_t phase);
  void _drawFace(int16_t cx, int16_t cy, const String &expression);
  void _drawEye(int16_t x, int16_t y, bool open);
};

#endif
