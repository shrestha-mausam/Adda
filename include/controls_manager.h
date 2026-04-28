#pragma once

#include "dto.h"
#include <Arduino.h>

enum Controls {
    LED_ON,
    LED_OFF,
    TOGGLE,
    BLINK
};

class ControlsManager {
public:
    static ControlsManager& getInstance();

    static void handleCommand(const Dto::Command& commandDto);
    static bool isLightsOn();
    

private:
    ControlsManager() = default;
    ~ControlsManager() = default;
    ControlsManager(const ControlsManager&) = delete;
    ControlsManager& operator=(const ControlsManager &) = delete;

    static void lightsOn();
    static void lightsOff();
    static void blinkLights();
};