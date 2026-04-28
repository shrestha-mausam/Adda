#pragma once

#include "config.h"
#include <PubSubClient.h>
#include <WiFi.h>
#include <ArduinoJson.h>

class Mqtt {
public:
    static const int DEVICE_REGISTERED_HEARTBEAT_MS = 120000;
    static const int DEVICE_UNREGISTERED_HEARTBEAT_MS = 5000;
    static Mqtt& getInstance();
    Mqtt(const Mqtt&) = delete;
    Mqtt& operator=(const Mqtt&) = delete;

    void begin();
    void loop();
    void stop();
    bool publish(const char* topic, const char* message);
    bool subscribe(const char* topic);
    bool isConnected() const { return isConnected_; }
    bool setRegistered(bool registered);
    bool setHeartbeatInterval(unsigned long interval_ms);

private:
    const char* mqtt_broker_addr_;
    const int port_;
    WiFiClient wifi_client_;
    PubSubClient pub_sub_client_;
    bool isConnected_;
    bool isRegistered_;
    unsigned long lastStatusHeartbeat_;
    unsigned long statusHeartbeatInterval_ = 5000; 
    
    
    ~Mqtt() = default;

    Mqtt (const char* broker_addr, const int port);

    void callback(char* topic, uint8_t* payload, unsigned int length);

};

namespace Topics {
    inline const char* getStatusTopic(const char* deviceId) {
        static char cache_status_topic[64]; // we expect there won't be more than 64 chars in the topic
        if(cache_status_topic[0] == '\0') {
            snprintf(cache_status_topic, sizeof(cache_status_topic), "ADDA/LIGHTS/STATUS/%s", deviceId);
        }
        return cache_status_topic;
    }

    inline const char* getRegisterTopic(const char* deviceId) {
        static char cache_register_topic[64]; // we expect there won't be more than 64 chars in the topic
        if(cache_register_topic[0] == '\0') {
            snprintf(cache_register_topic, sizeof(cache_register_topic), "ADDA/LIGHTS/REGISTER/%s", deviceId);
        }
        return cache_register_topic;
    }

    inline const char* getCommandTopic() {
        static char cache_command_topic[64];
        if(cache_command_topic[0] == '\0') {
            snprintf(cache_command_topic, sizeof(cache_command_topic), "ADDA/LIGHTS/COMMAND");
        }
        return cache_command_topic;
    }

    inline const char* getDiscoveryTopic() {
        static char cache_discovery_topic[64];
        if(cache_discovery_topic[0] == '\0') {
            snprintf(cache_discovery_topic, sizeof(cache_discovery_topic), "ADDA/LIGHTS/DISCOVERY");
        }
        return cache_discovery_topic;
    }
}
