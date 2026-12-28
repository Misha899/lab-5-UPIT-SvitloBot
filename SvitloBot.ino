#include <WiFi.h>
#include "secrets.h"
#include <SD.h>

const int POWER_SENSE_PIN = 34;
const int SD_CS_PIN = 5;

const unsigned long CHECK_INTERVAL = 1000;

bool powerOn = true;
unsigned long lastCheck = 0;
unsigned long outageStart = 0;

void connectWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to Wi-Fi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println(" connected");
}

void sendWeeklyStats() {
  sendTelegram("Weekly stats: 0 outages");
}

bool readPowerState() {
  return digitalRead(POWER_SENSE_PIN) == LOW;
}

void sendTelegram(const String &text) {
  Serial.println("[Telegram] " + text);
}

void logToSD(const String &event) {
  File f = SD.open("/log.txt", FILE_APPEND);
  if (!f) {
    Serial.println("SD write failed");
    return;
  }
  f.println(String(millis() / 1000) + " " + event);
  f.close();
}

void handleCommands() {
}

void onPowerLost() {
  outageStart = millis();
  sendTelegram("Світло зникло");
  logToSD("POWER_OFF");
}

void onPowerRestored() {
  unsigned long minutes = (millis() - outageStart) / 60000;
  sendTelegram("Світло з'явилося. Відключення тривало " + String(minutes) + " хв");
  logToSD("POWER_ON " + String(minutes));
}

void setup() {
  Serial.begin(115200);
  pinMode(POWER_SENSE_PIN, INPUT);
  connectWiFi();
    if (!SD.begin(SD_CS_PIN)) {
    Serial.println("SD card init failed");
  }
  powerOn = readPowerState();
  sendTelegram("SvitloBot запущено");
}

void loop() {
  if (millis() - lastCheck >= CHECK_INTERVAL) {
    lastCheck = millis();
    bool state = readPowerState();
    if (state != powerOn) {
      powerOn = state;
      if (powerOn) {
        onPowerRestored();
      } else {
        onPowerLost();
      }
    }
  }
  handleCommands();
}
