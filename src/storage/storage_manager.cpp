#include <Arduino.h>
#include "storage_manager.h"

Storage& Storage::getInstance() {
    static Storage instance{};
    return instance;
}

const char* Storage::getStoredSSID() {
    static char ssid[32] = ""; // Adjust size as needed
    if (ssid[0] != '\0') {
        return ssid; // Return cached value if already retrieved
    }
    _prefs.begin("wifi-creds", true); // Read-only
    strcpy(ssid, _prefs.getString("ssid", "").c_str());
    _prefs.end();
    return ssid;
}

const char* Storage::getStoredPassword() {
    static char password[64] = ""; // Adjust size as needed
    if (password[0] != '\0') {
        return password; // Return cached value if already retrieved
    }   
    _prefs.begin("wifi-creds", true); // Read-only
    strcpy(password, _prefs.getString("password", "").c_str());
    _prefs.end();
    return password;
}

void Storage::saveWifiCredentials(const char* ssid, const char* password) {
    _prefs.begin("wifi-creds", false); // Read-write
    _prefs.putString("ssid", ssid);
    _prefs.putString("password", password);
    _prefs.end();
}

boolean Storage::hasWifiCredentials() {
    _prefs.begin("wifi-creds", true); // Read-only
    bool hasCreds = _prefs.isKey("ssid") && _prefs.isKey("password");
    _prefs.end();
    return hasCreds;
}

boolean Storage::isDeviceRegistered() {
    _prefs.begin("device-info", true); // Read-only
    bool registered = _prefs.getBool("registered", false);
    _prefs.end();
    return registered;
}

void Storage::setDeviceRegistered() {
    _prefs.begin("device-info", false); // Read-write
    _prefs.putBool("registered", true);
    _prefs.end();
}