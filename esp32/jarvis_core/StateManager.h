#ifndef STATE_MANAGER_H
#define STATE_MANAGER_H

#include <Arduino.h>

enum class DeviceState {
  BOOTING,
  CONNECTING_WIFI,
  CONNECTED,
  OFFLINE,
  LISTENING,
  THINKING,
  SPEAKING,
  IDLE,
  SLEEPING,
  ERROR,
  UPDATING
};

enum class Screen {
  MAIN,
  FACE,
  SYSTEM,
  MUSIC,
  WEATHER,
  NOTIFICATION,
  AI_CONVERSATION,
  DEVELOPER
};

class StateManager {
public:
  StateManager();

  void setState(DeviceState state);
  DeviceState getState() const;
  const char* getStateString() const;
  unsigned long getStateStartTime() const;
  unsigned long getStateDuration() const;

  void setScreen(Screen screen);
  Screen getScreen() const;
  void nextScreen();
  void previousScreen();

  void setFaceMode(bool enabled);
  bool getFaceMode() const;
  void setFaceExpression(const String &expression);
  String getFaceExpression() const;

  void setNightMode(bool enabled);
  bool getNightMode() const;

  void setBrightness(float brightness);
  float getBrightness() const;

  void setScreenSaver(bool enabled);
  bool getScreenSaver() const;

private:
  DeviceState _currentState;
  Screen _currentScreen;
  unsigned long _stateStartTime;

  bool _faceMode;
  String _faceExpression;
  bool _nightMode;
  float _brightness;
  bool _screenSaver;
};

#endif
