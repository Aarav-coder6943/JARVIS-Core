#include "Config.h"

ConfigManager::ConfigManager() {}

ConfigManager::~ConfigManager() {
  _prefs.end();
}

void ConfigManager::begin() {
  _prefs.begin("jarvis", false);
  _initDefaults();
}

void ConfigManager::_initDefaults() {
  if (!_prefs.isKey("wifi_ssid")) _prefs.putString("wifi_ssid", "Home wifi 5G");
  if (!_prefs.isKey("wifi_pass")) _prefs.putString("wifi_pass", "66251025");
  if (!_prefs.isKey("server_host")) _prefs.putString("server_host", "192.168.1.34");
  if (!_prefs.isKey("server_port")) _prefs.putUShort("server_port", 8765);
  if (!_prefs.isKey("use_ws")) _prefs.putBool("use_ws", true);
  if (!_prefs.isKey("screen_timeout")) _prefs.putInt("screen_timeout", 30);
  if (!_prefs.isKey("night_mode")) _prefs.putBool("night_mode", false);
  if (!_prefs.isKey("brightness")) _prefs.putFloat("brightness", 1.0);
  if (!_prefs.isKey("default_screen")) _prefs.putInt("default_screen", 0);
  if (!_prefs.isKey("face_mode")) _prefs.putBool("face_mode", false);
}

void ConfigManager::save() {
  _prefs.end();
  _prefs.begin("jarvis", false);
}

String ConfigManager::getWifiSSID() { return _prefs.getString("wifi_ssid", "Home wifi 5G"); }
String ConfigManager::getWifiPassword() { return _prefs.getString("wifi_pass", "66251025"); }
void ConfigManager::setWifiSSID(const String &ssid) { _prefs.putString("wifi_ssid", ssid); }
void ConfigManager::setWifiPassword(const String &password) { _prefs.putString("wifi_pass", password); }

String ConfigManager::getServerHost() { return _prefs.getString("server_host", "192.168.1.34"); }
uint16_t ConfigManager::getServerPort() { return _prefs.getUShort("server_port", 8765); }
bool ConfigManager::getUseWebSocket() { return _prefs.getBool("use_ws", true); }
void ConfigManager::setServerHost(const String &host) { _prefs.putString("server_host", host); }
void ConfigManager::setServerPort(uint16_t port) { _prefs.putUShort("server_port", port); }
void ConfigManager::setUseWebSocket(bool use) { _prefs.putBool("use_ws", use); }

int ConfigManager::getScreenTimeout() { return _prefs.getInt("screen_timeout", 30); }
bool ConfigManager::getNightMode() { return _prefs.getBool("night_mode", false); }
float ConfigManager::getBrightness() { return _prefs.getFloat("brightness", 1.0); }
void ConfigManager::setScreenTimeout(int seconds) { _prefs.putInt("screen_timeout", seconds); }
void ConfigManager::setNightMode(bool enabled) { _prefs.putBool("night_mode", enabled); }
void ConfigManager::setBrightness(float brightness) { _prefs.putFloat("brightness", brightness); }

int ConfigManager::getDefaultScreen() { return _prefs.getInt("default_screen", 0); }
bool ConfigManager::getFaceMode() { return _prefs.getBool("face_mode", false); }
void ConfigManager::setDefaultScreen(int screen) { _prefs.putInt("default_screen", screen); }
void ConfigManager::setFaceMode(bool enabled) { _prefs.putBool("face_mode", enabled); }

String ConfigManager::getFirmwareVersion() { return "1.0.0"; }
