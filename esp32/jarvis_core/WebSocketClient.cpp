#include "WebSocketClient.h"

JARVISWebSocket::JARVISWebSocket()
  : _useWebSocket(true)
  , _connected(false)
  , _reconnectInterval(3000)
  , _lastReconnectAttempt(0)
  , _lastHttpPoll(0)
  , _onMessageCallback(nullptr)
  , _onConnectedCallback(nullptr)
  , _onDisconnectedCallback(nullptr)
{}

JARVISWebSocket::~JARVISWebSocket() {
  if (_useWebSocket) {
    _ws.disconnect();
  }
}

void JARVISWebSocket::begin(const String &host, uint16_t port) {
  _host = host;
  _port = port;
  _useWebSocket = true;

  _ws.begin(host, port, "/");
  _ws.onEvent([this](WStype_t type, uint8_t *payload, size_t length) {
    this->_wsEvent(type, payload, length);
  });
  _ws.setReconnectInterval(_reconnectInterval);
  _ws.enableHeartbeat(15000, 3000, 2);
}

void JARVISWebSocket::beginHttp(const String &host, uint16_t port) {
  _host = host;
  _port = port;
  _useWebSocket = false;
}

void JARVISWebSocket::loop() {
  if (_useWebSocket) {
    _ws.loop();
  } else {
    // HTTP fallback polling
    if (millis() - _lastHttpPoll > 1000) {
      _lastHttpPoll = millis();
      _httpPoll();
    }
  }

  // Auto-reconnect
  if (!_connected && WiFi.status() == WL_CONNECTED) {
    if (millis() - _lastReconnectAttempt > _reconnectInterval) {
      _lastReconnectAttempt = millis();
      _attemptReconnect();
    }
  }
}

bool JARVISWebSocket::isConnected() const {
  return _connected;
}

void JARVISWebSocket::send(const JsonDocument &doc) {
  String msg;
  serializeJson(doc, msg);
  sendMessage(msg);
}

void JARVISWebSocket::sendMessage(const String &message) {
  if (_useWebSocket && _connected) {
    _ws.sendTXT(message);
  } else if (!_useWebSocket && _connected) {
    // HTTP POST
    WiFiClient client;
    if (client.connect(_host.c_str(), _port)) {
      client.println("POST /state HTTP/1.1");
      client.print("Host: ");
      client.print(_host);
      client.print(":");
      client.println(_port);
      client.println("Content-Type: application/json");
      client.print("Content-Length: ");
      client.println(message.length());
      client.println();
      client.println(message);
    }
    client.stop();
  }
}

void JARVISWebSocket::setOnMessage(void (*callback)(const JsonDocument &)) {
  _onMessageCallback = callback;
}

void JARVISWebSocket::setOnConnected(void (*callback)()) {
  _onConnectedCallback = callback;
}

void JARVISWebSocket::setOnDisconnected(void (*callback)()) {
  _onDisconnectedCallback = callback;
}

void JARVISWebSocket::setReconnectInterval(unsigned long ms) {
  _reconnectInterval = ms;
}

void JARVISWebSocket::forceReconnect() {
  if (_useWebSocket) {
    _ws.disconnect();
  }
  _connected = false;
  _lastReconnectAttempt = 0;
}

void JARVISWebSocket::_wsEvent(WStype_t type, uint8_t *payload, size_t length) {
  switch (type) {
    case WStype_DISCONNECTED:
      _connected = false;
      if (_onDisconnectedCallback) _onDisconnectedCallback();
      break;

    case WStype_CONNECTED:
      _connected = true;
      if (_onConnectedCallback) _onConnectedCallback();
      break;

    case WStype_TEXT: {
      JsonDocument doc;
      DeserializationError error = deserializeJson(doc, payload, length);
      if (!error && _onMessageCallback) {
        _onMessageCallback(doc);
      }
      break;
    }

    case WStype_ERROR:
      _connected = false;
      break;

    default:
      break;
  }
}

void JARVISWebSocket::_httpPoll() {
  WiFiClient client;
  if (client.connect(_host.c_str(), _port)) {
    client.println("GET /state HTTP/1.1");
    client.print("Host: ");
    client.print(_host);
    client.print(":");
    client.println(_port);
    client.println("Connection: keep-alive");
    client.println();

    unsigned long timeout = millis() + 2000;
    while (client.connected() && millis() < timeout) {
      if (client.available()) {
        String line = client.readStringUntil('\n');
        if (line.startsWith("{")) {
          JsonDocument doc;
          DeserializationError error = deserializeJson(doc, line);
          if (!error && _onMessageCallback) {
            _onMessageCallback(doc);
          }
        }
      }
    }
    client.stop();
  }
}

void JARVISWebSocket::_attemptReconnect() {
  if (_useWebSocket) {
    _ws.begin(_host, _port, "/");
  } else {
    _connected = WiFi.status() == WL_CONNECTED;
  }
}
