#include "controls_manager.h"
#include <Arduino.h>
#include "dto.h"

ControlsManager& ControlsManager::getInstance() {
    static ControlsManager instance{};
    return instance;
}

void ControlsManager::handleCommand(const Dto::Command& commandDto) {
    if (strcmp(commandDto.action, "ON") == 0) {
        lightsOn();
    } else if (strcmp(commandDto.action, "OFF") == 0) {
        lightsOff();
    } else if (strcmp(commandDto.action, "TOGGLE") == 0) {
        if (isLightsOn()) {
            lightsOff();
        } else {
            lightsOn();
        }
    } else if (strcmp(commandDto.action, "BLINK") == 0) {
        blinkLights();
    } else {
        Serial.println("Unknown command received: " + String(commandDto.action));
    }
}

void ControlsManager::lightsOn() {
    Serial.println("Turning LED ON");
    digitalWrite(13, HIGH); // Assuming LED is connected to pin 13
}

void ControlsManager::lightsOff() {
    Serial.println("Turning LED OFF");
    digitalWrite(13, LOW); // Assuming LED is connected to pin 13
}

bool ControlsManager::isLightsOn() {
    int state = digitalRead(13); // Assuming LED is connected to pin 13
    if (state == HIGH) {
        return true;
    } else {
        return false;
    }
}

void ControlsManager::blinkLights() {
    lightsOn();
    delay(500);
    lightsOff();
    delay(500);
    lightsOn();
    delay(500);
    lightsOff();
}   