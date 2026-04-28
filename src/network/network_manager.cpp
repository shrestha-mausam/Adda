// ========================
// network_manager.cpp   (or put this in your main .ino if you prefer single-file)
// This implements a simple SoftAP WiFi configuration portal
// ========================

#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include "storage_manager.h"
#include "network_manager.h"
#include "controls_manager.h"
#include "softap_portal.h"
#include "mqtt.h"
#include "dto.h"

// ── Singleton Instance ───────────────────────────────────────
NetworkManager& NetworkManager::getInstance() {
    static NetworkManager instance{SOFTAP};
    return instance;
}

NetworkManager::NetworkManager(NetworkMode mode)
    : currentMode_(mode) 
{
    // Constructor logic if needed
}

/**
 * @brief Connect to a WiFi network with given SSID and password.
 * 
 * @param ssid The SSID of the WiFi network.
 * @param password The password of the WiFi network.
 * @return true if connected successfully, false otherwise.
 * 
 */
bool NetworkManager::connectToWifi(const char* ssid, const char* password) {
    Serial.println("Connecting to WiFi SSID: " + String(ssid));
    Serial.printf("Password: %s\n", strlen(password) > 0 ? "********" : "<empty>");

    delay(500);
    WiFi.begin(ssid, strlen(password) ? password : nullptr);

    unsigned long timeoutInMilli = 5000; // 10 seconds timeout
    unsigned long startTimer = millis();
    while (millis() - startTimer < timeoutInMilli) 
    {
        if (WiFi.status() == WL_CONNECTED) {
            Serial.println("Connected! IP address: " + WiFi.localIP().toString());
            Storage::getInstance().saveWifiCredentials(ssid, password);
            return true;
        }
        delay(500);
    }

    Serial.println("Failed to connect within timeout.");
    return false;
}


/**
 * @brief Start a SoftAP for WiFi configuration.
 * @param ap_ssid The SSID for the SoftAP.
 * @param ap_password The password for the SoftAP.
 * @return true if SoftAP started successfully, false otherwise.
 */
bool NetworkManager::startSoftAP(const char* ap_ssid, const char* ap_password) {
    SoftApPortal::getInstance().begin();
    return true;
}

bool NetworkManager::stopSoftAP() {
    SoftApPortal::getInstance().stop();
    return true;
}

bool NetworkManager::handleSoftAPClients() {
    SoftApPortal::getInstance().handleClients();
    return true;
}

bool NetworkManager::listenMqttMessages() {
    Mqtt::getInstance().loop();
    return true;
}

bool NetworkManager::startMqttClient() {
    // Start MQTT client logic here
    Storage& storage = Storage::getInstance();
    bool isRegistered = storage.isDeviceRegistered();
    Mqtt& mqtt = Mqtt::getInstance();

    mqtt.setHeartbeatInterval(isRegistered ? Mqtt::DEVICE_REGISTERED_HEARTBEAT_MS : Mqtt::DEVICE_UNREGISTERED_HEARTBEAT_MS);
    mqtt.setRegistered(isRegistered);
    mqtt.begin();

    // send a status message upon starting to immediately inform broker
    if (isRegistered) {
        Dto::Status statusDto{Config::getEsp32Id(), NetworkManager::queryControlsManagerIsLightsOn() ? "ON" : "OFF", "ONLINE"};
        char statusPayloadBuffer[128];
        statusDto.toJson(statusPayloadBuffer, sizeof(statusPayloadBuffer));
        mqtt.publish(Topics::getStatusTopic(Config::getEsp32Id()), statusPayloadBuffer);
        Serial.println("Device is registered with MQTT broker.");
    } else {
        Serial.println("Device is NOT registered with MQTT broker.");
    }
    return true;
}

bool NetworkManager::stopMqttClient() {
    // Stop MQTT client logic here
    Mqtt::getInstance().stop();
    return true;
}

bool NetworkManager::loop() {
    // General loop tasks if needed
    if (currentMode_ == MQTT) {
        listenMqttMessages();
    } else if (currentMode_ == SOFTAP) {
        handleSoftAPClients();
    }
    return true;
}

bool NetworkManager::setMqttDeviceRegistered( ) {
    Storage& storage = Storage::getInstance();
    storage.setDeviceRegistered();
    return true;
}

bool NetworkManager::passCommandsToControlsManager(const Dto::Command& commandDto) {
    ControlsManager::handleCommand(commandDto);
    Mqtt& mqtt = Mqtt::getInstance();
    Dto::Status statusDto{Config::getEsp32Id(), ControlsManager::isLightsOn() ? "ON" : "OFF", "ONLINE"};
    char statusPayloadBuffer[128];
    statusDto.toJson(statusPayloadBuffer, sizeof(statusPayloadBuffer));
    mqtt.publish(Topics::getStatusTopic(Config::getEsp32Id()), statusPayloadBuffer);
    return true;
}

bool NetworkManager::queryControlsManagerIsLightsOn() {
    return ControlsManager::isLightsOn();
}
void NetworkManager::setCurrentMode(NetworkMode mode) {
    currentMode_ = mode;
    Serial.printf("Network mode set to: %s\n", mode == SOFTAP ? "SOFTAP" : "MQTT");
}

void NetworkManager::handleModeSwitching() {
    if (!isModeSwitched_) {
        return; // Already handled
    }

    if (currentMode_ == MQTT) {
        stopSoftAP();
        // Switch to MQTT mode
        WiFi.mode(WIFI_STA); // Set WiFi to station mode
        startMqttClient();

    } else if (currentMode_ == SOFTAP) {
        // Switch to SoftAP mode
        stopMqttClient();
        WiFi.mode(WIFI_AP_STA); // Set WiFi to AP+STA mode
        startSoftAP("ESP32-Setup", "esp32setup");
        Serial.println("Switched to SoftAP mode.");
    }
    isModeSwitched_ = false; // Prevent further switching until reset
}







