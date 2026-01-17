#include <WiFi.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <LittleFS.h>
#include <ArduinoJson.h>
#include <Wire.h>
#include <MPU6050.h>

AsyncWebServer server(80);
AsyncWebSocket ws("/ws");

MPU6050 mpu;

float throttle, yaw, pitch, roll;
unsigned long lastPacket = 0;

// Websocket handler
void onWsEvent(AsyncWebSocket *server,
               AsyncWebSocketClient *client,
               AwsEventType type,
               void *arg,
               uint8_t *data,
               size_t len) {

  if (type == WS_EVT_DATA) {
    StaticJsonDocument<200> doc;
    deserializeJson(doc, data);

    throttle = doc["throttle"];
    yaw      = doc["yaw"];
    pitch    = doc["pitch"];
    roll     = doc["roll"];

    lastPacket = millis();
  }
}

// WiFi and Server Setup
void setup() {
  // -------------------------------
  // 1. SAFETY: Motor pins OFF at boot
  // -------------------------------
  int motorPins[] = {25, 26, 27, 14, 12, 13, 32, 33};
  for (int i = 0; i < 8; i++) {
    pinMode(motorPins[i], OUTPUT);
    digitalWrite(motorPins[i], LOW);
  }

  // -------------------------------
  // 2. Serial Monitor
  // -------------------------------
  Serial.begin(115200);
  delay(1000);
  Serial.println("\nBooting ESP32...");

  // -------------------------------
  // 3. WiFi Access Point
  // -------------------------------
  WiFi.mode(WIFI_AP);
  WiFi.softAP("ESP32_DRONE", "12345678");

  IPAddress ip = WiFi.softAPIP();
  Serial.print("AP IP address: ");
  Serial.println(ip);   // MUST print 192.168.4.1

  // -------------------------------
  // 4. LittleFS Mount
  // -------------------------------
  if (!LittleFS.begin(true)) {   // true = auto-format if failed
    Serial.println("LittleFS mount FAILED");
    return;
  }
  Serial.println("LittleFS mounted successfully");

   // Debug: list files
  File root = LittleFS.open("/");
  File file = root.openNextFile();
  while (file) {
    Serial.print("FS file: ");
    Serial.println(file.name());
    file = root.openNextFile();
  }

  // -------------------------------
  // 5. Serve index.html properly
  // -------------------------------
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request) {
    request->send(LittleFS, "/index.html", "text/html");
  });

  // Serve CSS / JS / other files
  server.serveStatic("/", LittleFS, "/")
        .setDefaultFile("index.html");

  // -------------------------------
  // 6. WebSocket
  // -------------------------------
  ws.onEvent(onWsEvent);
  server.addHandler(&ws);

  // -------------------------------
  // 7. Start server
  // -------------------------------
  server.begin();
  Serial.println("HTTP server started");
}



// IMU Logic (MPU6050)
int16_t ax, ay, az, gx, gy, gz;

void readMPU() {
  mpu.getMotion6(&ax,&ay,&az,&gx,&gy,&gz);
}

// Motor Control
void motor(int a, int b, int spd) {
  spd = constrain(spd, -255, 255);

  if (spd >= 0) {
    analogWrite(a, spd);
    analogWrite(b, 0);
  } else {
    analogWrite(a, 0);
    analogWrite(b, -spd);
  }
}

// Motor mixing 
void mix() {
  int m1 = throttle + pitch + roll - yaw;
  int m2 = throttle + pitch - roll + yaw;
  int m3 = throttle - pitch - roll - yaw;
  int m4 = throttle - pitch + roll + yaw;

  motor(25,26,m1);
  motor(27,14,m2);
  motor(12,13,m3);
  motor(32,33,m4);
}


// Main loop
void loop() {
  readMPU();
  mix();

  if (millis() - lastPacket > 500) {
    throttle = 0;
  }

  delay(5);
}
