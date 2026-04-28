#include <mqtt.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include "config.h"
#include <Arduino.h>
#include <ArduinoJson.h>
#include "dto.h"
#include "network_manager.h"
// ── Singleton Instance ───────────────────────────────────────
Mqtt& Mqtt::getInstance() {
    static Mqtt instance{Config::MQTT_BROKER_ADDRESS, Config::MQTT_BROKER_PORT};
    return instance;
}

/**
 * @brief Construct a new Mqtt:: Mqtt object
 * @param broker_addr The MQTT broker address
 * @param port The MQTT broker port
 */
Mqtt::Mqtt(const char* broker_addr, const int port)
    : mqtt_broker_addr_(broker_addr),
      port_(port),      
      pub_sub_client_(wifi_client_),
      isConnected_(false),
      isRegistered_(false),
      lastStatusHeartbeat_(0)
{
    wifi_client_.setTimeout(5000); // 5 seconds timeout
    wifi_client_.setNoDelay(true);
}

/**
 * @brief Initialize and connect the MQTT client to the broker. 
 */ 
void Mqtt::begin() {
    if (isConnected_) {
        Serial.println("MQTT client is already running.");
        return;
    }

    Serial.println("Starting MQTT client...");

    pub_sub_client_.setServer(mqtt_broker_addr_, port_);
    pub_sub_client_.setCallback([this](char* topic, uint8_t* payload, unsigned int length) {
        callback(topic, payload, length);
    });

    // Attempt to connect for 5 seconds
    unsigned long startAttemptTime = millis();
    while (!pub_sub_client_.connected() && millis() - startAttemptTime < 10000) {

        Serial.print("Attempting MQTT connection to ");
        Serial.println(mqtt_broker_addr_);

        char lastWillDtoMessage[128];
        Dto::Status lastWillDto{Config::getEsp32Id(), "OFF", "OFFLINE"};
        lastWillDto.toJson(lastWillDtoMessage, sizeof(lastWillDtoMessage));

        if (pub_sub_client_.connect(
            Config::getEsp32Id(),
            nullptr, // No username
            nullptr,  // No password
            Topics::getStatusTopic(Config::getEsp32Id()), // Last will topic
            1,      // QoS
            true,  // Retain
            lastWillDtoMessage)) { // Last will message))

            Serial.println("Connected to MQTT broker at " + String(mqtt_broker_addr_) + ":" + port_);

            isConnected_ = true;

            // Subscribe to necessary topics
            pub_sub_client_.subscribe(Topics::getCommandTopic());
            // set last will testament so that broker knows when we go offline unexpectedly
            const char* fullRegisterTopic = Topics::getRegisterTopic(Config::getEsp32Id());
            pub_sub_client_.subscribe(fullRegisterTopic);

        } else {
            Serial.println("Failed to connect to MQTT broker.");
            isConnected_ = false;
        }

        delay(2000); // Wait 2 seconds before retrying
    }
}

void Mqtt::stop() {
    if (!isConnected_) {
        Serial.println("MQTT client is not running.");
        return;
    }

    Serial.println("Stopping MQTT client...");

    pub_sub_client_.disconnect();
    isConnected_ = false;
}

bool Mqtt::publish(const char* topic, const char* message) {
    if (!isConnected_) {
        Serial.println("Cannot publish, MQTT client is not connected.");
        return false;
    }
    bool success = pub_sub_client_.publish(topic, message);
    if (!success) {
        Serial.println("Failed to publish message to topic: " + String(topic));
    }
    return success;
}

bool Mqtt::subscribe(const char* topic) {
    if (!isConnected_) {
        Serial.println("Cannot subscribe, MQTT client is not connected.");
        return false;
    }
    bool success = pub_sub_client_.subscribe(topic);
    if (!success) {
        Serial.println("Failed to subscribe to topic: " + String(topic));
    }
    return success;
}

void Mqtt::callback(char* topic, uint8_t* payload, unsigned int length) {
    Serial.print("Message arrived on topic: ");
    Serial.println(topic);
    Serial.print("Message: ");
    Serial.write(payload, length);
    Serial.println();

    char message[length + 1];
    for (unsigned int i = 0; i < length; i++) {
        message[i] = (char) payload[i];
    }
    message[length] = '\0'; // Null terminate the string

    if (strcmp(topic, Topics::getRegisterTopic(Config::getEsp32Id())) == 0) {
        Serial.println("Processing registration message.");
        isRegistered_ = true;
        setHeartbeatInterval(DEVICE_REGISTERED_HEARTBEAT_MS); // Set heartbeat interval to 2 minutes
        NetworkManager::getInstance().setMqttDeviceRegistered();
        return;
    } else if (strcmp(topic, Topics::getCommandTopic()) == 0) {
            // cast this message to Dto::CommandDto
        Dto::Command commandDto = Dto::Command::fromJson(message);
        if(strcmp(commandDto.device_id, Config::getEsp32Id()) != 0) {
            Serial.println("Command not for this device. Ignoring.");
            return;
        }

        Serial.println("Command Received: " + String(commandDto.action));
        NetworkManager::passCommandsToControlsManager(commandDto);
    }

    // Here you can add logic to handle different topics and messages
}

bool Mqtt::setRegistered(bool registered) {
    isRegistered_ = registered;
    return isRegistered_;
}

bool Mqtt::setHeartbeatInterval(unsigned long interval_ms) {
    statusHeartbeatInterval_ = interval_ms;
    return true;
}

void Mqtt::loop() {
    auto currentMillis = millis();
    if (isConnected_) {
        pub_sub_client_.loop();
        // Send periodic discovery heartbeat
        if (currentMillis - lastStatusHeartbeat_ >= statusHeartbeatInterval_) {

            // if(isRegistered_) {
            Dto::Status statusDto{Config::getEsp32Id(), NetworkManager::queryControlsManagerIsLightsOn() ? "ON" : "OFF", "ONLINE"};
            char payloadBuffer[128];
            statusDto.toJson(payloadBuffer, sizeof(payloadBuffer));
            publish(Topics::getStatusTopic(Config::getEsp32Id()), payloadBuffer);
            // } else {
            //     Dto::Discovery discoveryDto{Config::getEsp32Id()};
            //     char payloadBuffer[128];
            //     discoveryDto.toJson(payloadBuffer, sizeof(payloadBuffer));
            //     publish(Topics::getDiscoveryTopic(), payloadBuffer);
            // }

            lastStatusHeartbeat_ = currentMillis;
        }
    }
}