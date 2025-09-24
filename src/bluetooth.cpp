#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include "BluetoothSerial.h"

// Bluetooth Serial
BluetoothSerial SerialBT;

// LCD 16x2 I2C
LiquidCrystal_I2C lcd(0x27, 16, 2);

// LED pins (ESP32 DevKit V1/V4)
const int led1 = 25;
const int led2 = 26;
const int led3 = 27;

// States
bool autoMode = true;
unsigned long lastAutoUpdate = 0;
int currentLED = 1;
bool bluetoothConnected = false;

// Function declarations
void updateLCD(const String &line1, const String &line2);
void controlLED(int ledNum);
void autoSequence();
void processCommand(const String &cmd);
void sendStatus();
void displayHelp();
void btCallback(esp_spp_cb_event_t event, esp_spp_cb_param_t *param);

void setup() {
  Serial.begin(115200);
  delay(500);

  Serial.println("\n=== ESP32 LED Controller ===");

  // LCD init
  Wire.begin(21, 22);
  lcd.init();
  lcd.backlight();
  updateLCD("ESP32 DevKit V1", "Starting...");

  // LED init
  pinMode(led1, OUTPUT);
  pinMode(led2, OUTPUT);
  pinMode(led3, OUTPUT);
  controlLED(0); // all off

  // Bluetooth init
  SerialBT.register_callback(btCallback);
  if (!SerialBT.begin("ESP32_LEDs")) {
    updateLCD("BT FAILED!", "Restart ESP32");
    while (true) delay(1000);
  }
  updateLCD("BT Ready", "ESP32_LEDs");

  Serial.println("Bluetooth ready. Pair with ESP32_LEDs");
}

void loop() {
  // Bluetooth command
  if (SerialBT.available()) {
    String command = SerialBT.readStringUntil('\n');
    command.trim();
    if (command.length()) {
      Serial.println("BT CMD: " + command);
      processCommand(command);
    }
  }

  // Auto mode
  if (autoMode && bluetoothConnected) {
    if (millis() - lastAutoUpdate >= 3000) {
      autoSequence();
      lastAutoUpdate = millis();
    }
  }
}

// --- Bluetooth callback ---
void btCallback(esp_spp_cb_event_t event, esp_spp_cb_param_t *param) {
  switch (event) {
    case ESP_SPP_SRV_OPEN_EVT:
      bluetoothConnected = true;
      updateLCD("BT Connected", "Send command");
      Serial.println("✓ BT connected");
      SerialBT.println("ESP32 ready! Type 'help'");
      break;

    case ESP_SPP_CLOSE_EVT:
      bluetoothConnected = false;
      autoMode = true;
      currentLED = 1;
      controlLED(0);
      updateLCD("BT Disconnected", "Waiting...");
      Serial.println("✗ BT disconnected");
      break;
  }
}

// --- Helpers ---
void updateLCD(const String &line1, const String &line2) {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(line1.substring(0, 16));
  lcd.setCursor(0, 1);
  lcd.print(line2.substring(0, 16));
}

void controlLED(int ledNum) {
  digitalWrite(led1, LOW);
  digitalWrite(led2, LOW);
  digitalWrite(led3, LOW);

  String msg;
  switch (ledNum) {
    case 1: digitalWrite(led1, HIGH); msg = "LED1 ON"; break;
    case 2: digitalWrite(led2, HIGH); msg = "LED2 ON"; break;
    case 3: digitalWrite(led3, HIGH); msg = "LED3 ON"; break;
    case 4: digitalWrite(led1, HIGH); digitalWrite(led2, HIGH); digitalWrite(led3, HIGH); msg = "ALL ON"; break;
    default: msg = "ALL OFF"; break;
  }
  Serial.println(msg);
  if (bluetoothConnected) updateLCD(autoMode ? "Auto Mode" : "Manual", msg);
}

void autoSequence() {
  controlLED(currentLED);
  currentLED++;
  if (currentLED > 4) currentLED = 1;
}

void processCommand(const String &cmd) {
  String c = cmd; c.toLowerCase();

  if (c == "1" || c == "led1") { autoMode = false; controlLED(1); SerialBT.println("✓ LED1 ON"); }
  else if (c == "2" || c == "led2") { autoMode = false; controlLED(2); SerialBT.println("✓ LED2 ON"); }
  else if (c == "3" || c == "led3") { autoMode = false; controlLED(3); SerialBT.println("✓ LED3 ON"); }
  else if (c == "0" || c == "off") { autoMode = false; controlLED(0); SerialBT.println("✓ LEDs OFF"); }
  else if (c == "all") { autoMode = false; controlLED(4); SerialBT.println("✓ All LEDs ON"); }
  else if (c == "auto") { autoMode = true; currentLED = 1; SerialBT.println("✓ Auto Mode"); }
  else if (c == "stop") { autoMode = false; controlLED(0); SerialBT.println("✓ Stopped"); }
  else if (c == "status") { sendStatus(); }
  else if (c == "help") { displayHelp(); }
  else {
    SerialBT.println("❌ Unknown command: " + cmd);
    SerialBT.println("Type 'help' for list");
  }
}

void sendStatus() {
  SerialBT.println("=== STATUS ===");
  SerialBT.println("Mode: " + String(autoMode ? "AUTO" : "MANUAL"));
  SerialBT.println("LED1: " + String(digitalRead(led1) ? "ON" : "OFF"));
  SerialBT.println("LED2: " + String(digitalRead(led2) ? "ON" : "OFF"));
  SerialBT.println("LED3: " + String(digitalRead(led3) ? "ON" : "OFF"));
  SerialBT.println("Heap: " + String(ESP.getFreeHeap()));
}

void displayHelp() {
  SerialBT.println("=== COMMANDS ===");
  SerialBT.println("1 / led1  -> LED1 ON");
  SerialBT.println("2 / led2  -> LED2 ON");
  SerialBT.println("3 / led3  -> LED3 ON");
  SerialBT.println("0 / off   -> All OFF");
  SerialBT.println("all       -> All ON");
  SerialBT.println("auto      -> Auto cycle");
  SerialBT.println("stop      -> Stop & off");
  SerialBT.println("status    -> Show status");
  SerialBT.println("help      -> Show help");
  SerialBT.println("================");
}
