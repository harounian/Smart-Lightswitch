#include <Arduino.h>
#if defined(ESP8266)
#include <ESP8266WiFi.h>
#elif defined(ESP32) || defined(ARDUINO_ARCH_RP2040)
#include <WiFi.h>
#endif

#include "SinricPro.h"
#include "SinricProSwitch.h"
#include <Servo.h>

#define WIFI_SSID     "ssid"
#define WIFI_PASS     "pass"
#define APP_KEY       "KEY"
#define APP_SECRET    "SECRET"
#define SWITCH_ID     "ID"

#define SERVO_PIN     D4   // GPIO2
#define BUTTON_PIN    D5   // GPIO0 with internal pullup
#define BAUD_RATE     115200

int posOn  = 0;
int posOff = 180;

Servo servo;
bool powerState = false; 

bool onPowerState(const String &deviceId, bool &state) {
  Serial.printf("Device %s turned %s\r\n", deviceId.c_str(), state ? "ON" : "OFF");
  powerState = state;
  servo.write(powerState ? posOn : posOff);
  return true;
}

void setupWiFi() {
  Serial.printf("\r\n[WiFi]: Connecting");
#if defined(ESP8266)
  WiFi.setSleepMode(WIFI_NONE_SLEEP);
  WiFi.setAutoReconnect(true);
#elif defined(ESP32)
  WiFi.setSleep(false);
  WiFi.setAutoReconnect(true);
#endif
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(250);
  }
  Serial.printf("\r\n[WiFi]: Connected! IP=%s\r\n", WiFi.localIP().toString().c_str());
}

void setupSinricPro() {
  SinricProSwitch& mySwitch = SinricPro[SWITCH_ID];
  mySwitch.onPowerState(onPowerState);
  SinricPro.onConnected([]() {
    Serial.printf("Connected to SinricPro\r\n");
  });
  SinricPro.onDisconnected([]() {
    Serial.printf("Disconnected from SinricPro\r\n");
  });
  SinricPro.begin(APP_KEY, APP_SECRET);
  SinricPro.restoreDeviceStates(true);
}

void setup() {
  Serial.begin(BAUD_RATE);
  servo.attach(SERVO_PIN);
  servo.write(posOff);  // start in OFF position
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  setupWiFi();
  setupSinricPro();
}

// ====== LOOP ======
void loop() {
  SinricPro.handle();

  // check button (active LOW)
  static bool lastButtonState = HIGH;
  bool buttonState = digitalRead(BUTTON_PIN);
  if (buttonState == LOW && lastButtonState == HIGH) {
    // button pressed → toggle state
    powerState = !powerState;
    servo.write(powerState ? posOn : posOff);

    // report change back to Sinric so Google Home stays in sync
    SinricProSwitch& mySwitch = SinricPro[SWITCH_ID];
    mySwitch.sendPowerStateEvent(powerState);

    Serial.printf("Button pressed → toggled %s\r\n", powerState ? "ON" : "OFF");
    delay(300); // debounce
  }
  lastButtonState = buttonState;
}
