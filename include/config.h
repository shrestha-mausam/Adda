#pragma once

#include <cstdint>
#include <Arduino.h>


namespace Config {
    constexpr auto PROJECT_NAME = "Adda";
    constexpr auto PROJECT_VERSION = "0.0.0";
    constexpr auto MQTT_BROKER_ADDRESS = "192.168.4.53";
    constexpr auto MQTT_BROKER_PORT = 1883;

    inline const char* getEsp32Id() {
        static char cached_id[13] = {0};  // Static array, not pointer
        
        if (cached_id[0] == '\0') {  // Check if empty
            uint8_t mac[6];
            esp_read_mac(mac, ESP_MAC_WIFI_STA);
            
            snprintf(cached_id, sizeof(cached_id), 
                    "%02X%02X%02X%02X%02X%02X",
                    mac[0], mac[1], mac[2], 
                    mac[3], mac[4], mac[5]);
        }
    
        return cached_id;
    }
}

// Module name
 