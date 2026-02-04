# NodeMCU WebSocket Controller

A **real-time NodeMCU / ESP8266 button controller** that sends button presses over WebSockets to a cloud server (Fly.io) and displays them in the browser in real time.

---

## Features

- Real-time button press updates (`PRESSED` / `RELEASED`)
- Works over **SSL WebSockets (`wss://`)**
- Live browser display of button states
- Easy to extend to **multiple buttons or LED feedback**
- Fully hosted backend via **Fly.io**
- Frontend can be hosted on **GitHub Pages, Vercel, or any static site host**

---

## Hardware Requirements

- NodeMCU (ESP8266) or ESP32
- Momentary push button(s)
- Jumper wires / breadboard

---

## NodeMCU Wiring

- Button connected to **D1** (or any GPIO)
- Other side connected to **GND**
- Uses `INPUT_PULLUP`, so button press = LOW

---

## NodeMCU Code Setup

1. Install Arduino libraries:
   - ESP8266WiFi
   - WebSocketsClient
   - WiFiClientSecureBearSSL

2. Update the NodeMCU sketch:

```cpp
#include <ESP8266WiFi.h>
#include <WebSocketsClient.h>
#include <WiFiClientSecureBearSSL.h>

const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

const char* ws_host = "YOUR_FLY_IO_APP.fly.dev";
const uint16_t ws_port = 443;
const char* ws_path = "/";

WebSocketsClient webSocket;
const int buttonPin = D1;
bool lastState = HIGH;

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
    default: break;
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(buttonPin, INPUT_PULLUP);

  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected!");
  Serial.print("IP: "); Serial.println(WiFi.localIP());

  webSocket.beginSSL(ws_host, ws_port, ws_path);
  webSocket.onEvent(webSocketEvent);
  webSocket.setReconnectInterval(3000);
}

void loop() {
  webSocket.loop();

  bool currentState = digitalRead(buttonPin);
  if (currentState != lastState) {
    lastState = currentState;
    String stateStr = currentState == LOW ? "PRESSED" : "RELEASED";

    String msg = "{ \"device\":\"controller-01\", \"input\":\"up\", \"state\":\"" + stateStr + "\" }";
    webSocket.sendTXT(msg);
    Serial.println("Sent: " + msg);
    delay(50);
  }
}
```

---

## Frontend Setup

1. Create an HTML file (GitHub Pages / Vercel) with:

```html
<!DOCTYPE html>
<html>
<head>
  <title>NodeMCU WebSocket Input</title>
  <style>
    body { font-family: sans-serif; text-align: center; margin-top: 50px; }
    .state { font-size: 48px; margin-top: 20px; }
  </style>
</head>
<body>

<h1>NodeMCU Input (Real-Time)</h1>
<div class="state" id="state">Waiting…</div>

<script>
  const socket = new WebSocket("wss://YOUR_FLY_IO_APP.fly.dev");

  socket.onopen = () => console.log("WebSocket connected");

  socket.onmessage = (event) => {
    const data = JSON.parse(event.data);
    document.getElementById("state").textContent =
      `Button ${data.input} is ${data.state}`;
  };

  socket.onclose = () => console.log("WebSocket disconnected");
</script>

</body>
</html>
```

2. Replace `YOUR_FLY_IO_APP.fly.dev` with your Fly.io app URL.
3. Deploy to GitHub Pages or Vercel. Open the page and press the button — the state updates **live**.

---

## Deployment Notes

- NodeMCU must use **beginSSL()** for Fly.io `wss://`
- For local testing, you can temporarily use `ws://` on port 80
- Fly.io logs: `fly logs` → monitor connections
- Debounce in code prevents multiple rapid triggers

---

## Extending

- **Multiple buttons**: Add pins + unique `"input"` in JSON
- **LED feedback**: Frontend sends JSON to NodeMCU, ESP parses it, turns on/off LEDs
- **Device IDs**: Include `"device":"controller-01"` for multiple controllers

---

## Troubleshooting

| Symptom | Fix |
|---------|-----|
| WebSocket disconnected | Check Fly.io logs for connection. Ensure NodeMCU `beginSSL` uses the right host. |
| Browser shows 426 | WebSocket not connected; ensure frontend uses `wss://` and NodeMCU server is running. |
| Arduino compile error | Make sure all required libraries are installed (`ESP8266WiFi`, `WebSocketsClient`, `WiFiClientSecureBearSSL`) and quotes in JSON are escaped. |

---

## License

MIT — free to use, modify, and share.

