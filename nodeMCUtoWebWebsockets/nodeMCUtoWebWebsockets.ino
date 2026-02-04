#include <ESP8266WiFi.h>
#include <WebSocketsClient.h>
#include <WiFiClientSecureBearSSL.h>  // Required for SSL

// ======== WiFi & WebSocket Settings ========
const char* ssid = "YOUR-SSID";
const char* password = "PASSWORD";

const char* ws_host = "nodemcu-websocket-to-web.fly.dev";  // Fly.io URL
const uint16_t ws_port = 443;                               // SSL port
const char* ws_path = "/";

WebSocketsClient webSocket;

// ======== Button Settings ========
const int buttonPin = D1;       // NodeMCU D1
bool lastState = HIGH;          // HIGH = not pressed (INPUT_PULLUP)

// ======== WebSocket Event Handler ========
void webSocketEvent(WStype_t type, uint8_t* payload, size_t length) {
  switch (type) {
    case WStype_CONNECTED:
      Serial.println("WebSocket connected!");
      break;
    case WStype_DISCONNECTED:
      Serial.println("WebSocket disconnected");
      break;
    case WStype_TEXT:
      Serial.printf("Received: %s\n", payload);
      break;
    default:
      break;
  }
}

void setup() {
  Serial.begin(115200);
  delay(100);

  // ===== Setup Button =====
  pinMode(buttonPin, INPUT_PULLUP);

  // ===== Connect WiFi =====
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected!");
  Serial.print("IP: "); Serial.println(WiFi.localIP());

  // ===== Setup WebSocket SSL =====
  BearSSL::WiFiClientSecure client;
  client.setInsecure(); // Skip certificate validation (simplest for now)

  webSocket.beginSSL(ws_host, ws_port, ws_path);
  webSocket.onEvent(webSocketEvent);
  webSocket.setReconnectInterval(3000);  // Auto-reconnect every 3s
}

void loop() {
  webSocket.loop();

  // Read button
  bool currentState = digitalRead(buttonPin);

  if (currentState != lastState) {
    lastState = currentState;
    String stateStr = currentState == LOW ? "PRESSED" : "RELEASED";

    // Correct JSON string
    String msg = "{ \"device\":\"controller-01\", \"input\":\"up\", \"state\":\"" + stateStr + "\" }";

    webSocket.sendTXT(msg);
    Serial.println("Sent: " + msg);

    delay(50); // debounce
  }
}
