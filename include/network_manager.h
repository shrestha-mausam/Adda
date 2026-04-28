// ========================
// network_manager.h
// ========================
#pragma once

#include "dto.h"
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>

enum NetworkMode: uint8_t {
    SOFTAP,
    MQTT
};

class NetworkManager {
public:
    // delete copy constructors
    NetworkManager(const NetworkManager&) = delete;

    NetworkManager& operator=(const NetworkManager &) = delete;
    static NetworkManager& getInstance();
    static bool connectToWifi(const char* ssid, const char* password);
    static bool startSoftAP(const char* ap_ssid, const char* ap_password);

    static bool stopSoftAP();
    static bool handleSoftAPClients();

    static bool startMqttClient();
    static bool stopMqttClient();

    static bool listenMqttMessages();

    static bool setMqttDeviceRegistered();

    static bool passCommandsToControlsManager(const Dto::Command& commandDto);

    static bool queryControlsManagerIsLightsOn();

    bool loop();

    void handleModeSwitching();

    bool isModeSwitched() const { return isModeSwitched_; }

    NetworkMode getCurrentMode() const { return currentMode_; }
    void setCurrentMode(NetworkMode mode);
    void setModeSwitched(bool switched) { isModeSwitched_ = switched; }
private:
    NetworkMode currentMode_;
    bool isModeSwitched_;
    
    NetworkManager(NetworkMode mode);
    ~NetworkManager() = default; 
};