#pragma once

#include <Arduino.h>
#include <Preferences.h>

class Storage {
public:
    // delete copy constructors
        // prevent copying
    Storage(const Storage&) = delete;
    Storage& operator=(const Storage&) = delete;

    static Storage& getInstance();
    const char* getStoredSSID();
    const char* getStoredPassword();

    void saveWifiCredentials(const char* ssid, const char* password);
    boolean hasWifiCredentials();
    boolean isDeviceRegistered();
    void setDeviceRegistered();
private:
    Preferences _prefs;

    Storage() = default;
    ~Storage() = default;
};