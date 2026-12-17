#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>
#include <Preferences.h>

class ConfigManager {
public:
  ConfigManager();
  ~ConfigManager();

  void begin();
  void save();

  // Wi-Fi
  String getWifiSSID();
  String getWifiPassword();
  void setWifiSSID(const String &ssid);
  void setWifiPassword(const String &password);

  // Server
  String getServerHost();
  uint16_t getServerPort();
  bool getUseWebSocket();
  void setServerHost(const String &host);
  void setServerPort(uint16_t port);
  void setUseWebSocket(bool use);

  // Display
  int getScreenTimeout();
  bool getNightMode();
  float getBrightness();
  void setScreenTimeout(int seconds);
  void setNightMode(bool enabled);
  void setBrightness(float brightness);

  // System
  int getDefaultScreen();
  bool getFaceMode();
  void setDefaultScreen(int screen);
  void setFaceMode(bool enabled);

  // Firmware
  String getFirmwareVersion();

private:
  Preferences _prefs;
  void _initDefaults();
};

#endif
