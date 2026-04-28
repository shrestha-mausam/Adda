#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include "network_manager.h"
#include "storage_manager.h"

void processCommand(const char* cmd);
void showHelp();

// LED pin (change if using different pin)
const int LED_PIN = 13;  // D13 on your board
bool ledState = false;
NetworkManager& networkManager = NetworkManager::getInstance();
Storage& storage = Storage::getInstance();

void setup() {
  // Initialize Serial
  Serial.begin(9600);
  delay(2500);  // Wait for Serial Monitor
  
  // Initialize LED
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);  // Start OFF

  if (storage.hasWifiCredentials()) {
    const char* ssid = storage.getStoredSSID();
    const char* password = storage.getStoredPassword();
    Serial.println("Found stored WiFi credentials. Attempting to connect...");
    bool connected = networkManager.connectToWifi(ssid, password);
    if (connected) {
      Serial.println("Connected to WiFi successfully!");
      networkManager.startMqttClient();
      networkManager.setCurrentMode(MQTT);
    } else {
      Serial.println("Failed to connect with stored credentials.");
      Serial.println("Starting SoftAP configuration portal...");
      networkManager.startSoftAP("ESP32-Setup", "esp32setup");
      networkManager.setCurrentMode(SOFTAP);
    }
  } else {
    Serial.println("No stored WiFi credentials found.");
    Serial.println("Starting SoftAP configuration portal...");
    networkManager.startSoftAP("ESP32-Setup", "esp32setup");
    networkManager.setCurrentMode(SOFTAP);
  }
  
  // Clear screen and show instructions
  Serial.println("\n\n\n\n\n\n");  // Clear any garbage
  
  Serial.println("╔══════════════════════════════════╗");
  Serial.println("║     ESP32 SERIAL LED CONTROL     ║");
  Serial.println("╚══════════════════════════════════╝");
  Serial.println();
  Serial.println("📟 Commands (type & press Enter):");
  Serial.println("  ON    - Turn LED ON");
  Serial.println("  OFF   - Turn LED OFF");
  Serial.println("  TOGGLE - Switch LED state");
  Serial.println("  BLINK  - Blink 5 times");
  Serial.println("  STATUS - Show current state");
  Serial.println("  HELP   - Show this menu");
  Serial.println();
  Serial.println("💡 Current: LED is OFF");
  Serial.println("────────────────────────────────────");
  Serial.print(">>> ");
}

void loop() {
  // Check if user typed something
  if (Serial.available() > 0) {
    String input = Serial.readStringUntil('\n');
    input.trim();  // Remove spaces/newlines
    input.toUpperCase();  // Make commands case-insensitive
    
    // Process command
    processCommand(input.c_str());
    
    // Show prompt for next command
    Serial.print(">>> ");
  }
  if(networkManager.isModeSwitched()) {
      networkManager.handleModeSwitching();
  } else {
      networkManager.loop();
  }
  
  // You can add other tasks here that run while waiting for input
  // (Unlike delay(), this doesn't block!)
}

void processCommand(const char* cmd) {
  if (strcmp(cmd, "ON") == 0) {
    digitalWrite(LED_PIN, HIGH);
    ledState = true;
    Serial.println("✅ LED turned ON");
  }
  else if (strcmp(cmd, "OFF") == 0) {
    digitalWrite(LED_PIN, LOW);
    ledState = false;
    Serial.println("✅ LED turned OFF");
  }
  else if (strcmp(cmd, "TOGGLE") == 0) {
    ledState = !ledState;
    digitalWrite(LED_PIN, ledState ? HIGH : LOW);
    Serial.printf("✅ LED toggled %s\n", ledState ? "ON" : "OFF");
  }
  else if (strcmp(cmd, "BLINK") == 0) {
    Serial.println("✨ Blinking 5 times...");
    for (int i = 0; i < 5; i++) {
      digitalWrite(LED_PIN, HIGH);
      delay(200);
      digitalWrite(LED_PIN, LOW);
      delay(200);
    }
    // Restore previous state
    digitalWrite(LED_PIN, ledState ? HIGH : LOW);
    Serial.println("✅ Done blinking!");
  }
  else if (strcmp(cmd, "STATUS") == 0) {
    Serial.printf("📊 LED is currently: %s\n", 
                  digitalRead(LED_PIN) ? "ON" : "OFF");
    Serial.printf("   Pin: D%d (GPIO %d)\n", LED_PIN, LED_PIN);
    Serial.printf("   Free Memory: %d bytes\n", ESP.getFreeHeap());
  }
  else if (strcmp(cmd, "HELP") == 0) {
    showHelp();
  }
  else if (strlen(cmd) > 0) {
    Serial.printf("❌ Unknown command: '%s'\n", String(cmd));
    Serial.println("   Type HELP for available commands");
  }
}

void showHelp() {
  Serial.println("\n📖 Available Commands:");
  Serial.println("  ON, OFF, TOGGLE - Basic LED control");
  Serial.println("  BLINK - Blink 5 times");
  Serial.println("  STATUS - Show LED state and system info");
  Serial.println("  HELP - Show this help");
  Serial.println();
}