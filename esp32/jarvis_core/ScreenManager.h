#ifndef SCREEN_MANAGER_H
#define SCREEN_MANAGER_H

#include <Arduino.h>
#include <Adafruit_SSD1306.h>
#include "StateManager.h"
#include "AnimationManager.h"
#include "Config.h"

class ScreenManager {
public:
  ScreenManager(Adafruit_SSD1306 *display, StateManager *state, AnimationManager *anim);

  void begin();
  void render();
  void setSystemData(const String &json);
  void showNotification(const String &source, const String &title, const String &message);

private:
  Adafruit_SSD1306 *_display;
  StateManager *_state;
  AnimationManager *_anim;
  ConfigManager _config;

  // Incoming data
  int _cpu, _ram, _gpu, _battery, _disk, _latency;
  String _currentTime, _currentDate;
  String _song, _artist, _weatherTemp, _weatherCondition, _weatherHumidity, _weatherWind, _weatherCity;
  String _notificationSource, _notificationTitle, _notificationMessage;
  String _aiConversation;
  String _ip, _firmware;
  bool _musicPlaying;
  int _musicVolume, _musicProgress;

  unsigned long _notificationStart;
  unsigned long _lastScreenChange;

  void _renderMainScreen();
  void _renderFaceScreen();
  void _renderSystemScreen();
  void _renderMusicScreen();
  void _renderWeatherScreen();
  void _renderNotificationScreen();
  void _renderAIConversationScreen();
  void _renderDeveloperScreen();
  void _renderStatusBar();
  void _renderTopBar();
  void _renderBottomStatus();
  void _renderStateAnimation();
};

#endif
