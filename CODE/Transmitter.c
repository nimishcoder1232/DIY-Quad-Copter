#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>

typedef struct {
  float throttle;
  float x;
  float y;
  float z;
  bool arm;
} ControlPacket;

ControlPacket packet;

uint8_t receiverMac[] = {0x30, 0xED, 0xA0, 0xA4, 0xD8, 0x38};

esp_now_peer_info_t peer;

float lx = 0;
float ly = 0;
float rx = 0;
float ry = 0;

unsigned long lastTime;

float throttle = 0.0f;
bool armed = true;

void setup() {
  Serial.begin(9600);
  Serial.setTimeout(15);
  WiFi.mode(WIFI_STA);
  esp_now_init();

  memset(&peer, 0, sizeof(peer));
  memcpy(peer.peer_addr, receiverMac, 6);
  peer.channel = 0;
  peer.encrypt = false;

  esp_now_add_peer(&peer);

  lastTime = millis();
}

void loop() {
  float dt = (millis() - lastTime) / 1000.0f;
  lastTime = millis();

  if (Serial.available()) {
    String line = Serial.readStringUntil('\n');
    line.trim();

    if (line == "ABORT") {
      Serial.println("ABORT RECEIVED");

      armed = false;
      throttle = 0.0f;

      packet.throttle = 0;
      packet.x = 0;
      packet.y = 0;
      packet.z = 0;
      packet.arm = false;

      esp_now_send(receiverMac, (uint8_t*)&packet, sizeof(packet));
      return;
    }

    if (sscanf(line.c_str(), "%f,%f,%f,%f", &lx, &ly, &rx, &ry) == 4) {
      if (armed) {
        packet.throttle = throttle;   // Left stick up/down (0.0 – 0.8)
        packet.x = rx * 20;           // Right stick left/right (roll)
        packet.y = ry * 20;           // Right stick up/down (pitch)
        packet.z = 0;                 // Rotation disabled````
      } else {
        packet.throttle = 0;
        packet.x = 0;
        packet.y = 0;
        packet.z = 0;
        packet.arm = false;
      }

      esp_now_send(receiverMac, (uint8_t*)&packet, sizeof(packet));
    }
  }

  if (armed) {
    if (fabs(ly) > 0.1f) {
      throttle += ly * 0.5f * dt;
    }
    throttle = constrain(throttle, 0.0f, 0.8f);
  }
}