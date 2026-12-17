#ifndef WS_CLIENT_H
#define WS_CLIENT_H

#include <Arduino.h>
#include <WiFi.h>
#include <WebSocketsClient.h>
#include <ArduinoJson.h>

class JARVISWebSocket {
public:
  JARVISWebSocket();
  ~JARVISWebSocket();

  void begin(const String &host, uint16_t port);
  void beginHttp(const String &host, uint16_t port);
  void loop();
  bool isConnected() const;
  void send(const JsonDocument &doc);
  void sendMessage(const String &message);

  void setOnMessage(void (*callback)(const JsonDocument &doc));
  void setOnConnected(void (*callback)());
  void setOnDisconnected(void (*callback)());

  void setReconnectInterval(unsigned long ms);
  void forceReconnect();

private:
  WebSocketsClient _ws;
  WiFiClient _httpClient;

  String _host;
  uint16_t _port;
  bool _useWebSocket;
  bool _connected;
  unsigned long _reconnectInterval;
  unsigned long _lastReconnectAttempt;
  unsigned long _lastHttpPoll;

  void (*_onMessageCallback)(const JsonDocument &doc);
  void (*_onConnectedCallback)();
  void (*_onDisconnectedCallback)();

  void _wsEvent(WStype_t type, uint8_t *payload, size_t length);
  void _httpPoll();
  void _attemptReconnect();
};

#endif
