#include "StateManager.h"

StateManager::StateManager()
  : _currentState(DeviceState::BOOTING)
  , _currentScreen(Screen::MAIN)
  , _stateStartTime(0)
  , _faceMode(false)
  , _faceExpression("neutral")
  , _nightMode(false)
  , _brightness(1.0)
  , _screenSaver(false)
{}

void StateManager::setState(DeviceState state) {
  if (_currentState != state) {
    _currentState = state;
    _stateStartTime = millis();
  }
}

DeviceState StateManager::getState() const {
  return _currentState;
}

const char* StateManager::getStateString() const {
  switch (_currentState) {
    case DeviceState::BOOTING:        return "BOOTING";
    case DeviceState::CONNECTING_WIFI: return "CONNECTING";
    case DeviceState::CONNECTED:      return "CONNECTED";
    case DeviceState::OFFLINE:        return "OFFLINE";
    case DeviceState::LISTENING:      return "LISTENING";
    case DeviceState::THINKING:       return "THINKING";
    case DeviceState::SPEAKING:       return "SPEAKING";
    case DeviceState::IDLE:           return "IDLE";
    case DeviceState::SLEEPING:       return "SLEEPING";
    case DeviceState::ERROR:          return "ERROR";
    case DeviceState::UPDATING:       return "UPDATING";
    default:                          return "UNKNOWN";
  }
}

unsigned long StateManager::getStateStartTime() const {
  return _stateStartTime;
}

unsigned long StateManager::getStateDuration() const {
  return millis() - _stateStartTime;
}

void StateManager::setScreen(Screen screen) {
  _currentScreen = screen;
}

Screen StateManager::getScreen() const {
  return _currentScreen;
}

void StateManager::nextScreen() {
  int current = static_cast<int>(_currentScreen);
  current = (current + 1) % 8;
  _currentScreen = static_cast<Screen>(current);
}

void StateManager::previousScreen() {
  int current = static_cast<int>(_currentScreen);
  current = (current - 1 + 8) % 8;
  _currentScreen = static_cast<Screen>(current);
}

void StateManager::setFaceMode(bool enabled) {
  _faceMode = enabled;
}

bool StateManager::getFaceMode() const {
  return _faceMode;
}

void StateManager::setFaceExpression(const String &expression) {
  _faceExpression = expression;
}

String StateManager::getFaceExpression() const {
  return _faceExpression;
}

void StateManager::setNightMode(bool enabled) {
  _nightMode = enabled;
}

bool StateManager::getNightMode() const {
  return _nightMode;
}

void StateManager::setBrightness(float brightness) {
  _brightness = constrain(brightness, 0.0, 1.0);
}

float StateManager::getBrightness() const {
  return _brightness;
}

void StateManager::setScreenSaver(bool enabled) {
  _screenSaver = enabled;
}

bool StateManager::getScreenSaver() const {
  return _screenSaver;
}
