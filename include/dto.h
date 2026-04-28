#pragma once

#include <Arduino.h>
#include <ArduinoJson.h>

namespace Dto {

    struct Command {
        const char* action;
        const char* device_id;

        Command(const char* act, const char* id)
            : action(act), device_id(id) {}

        bool toJson(char* buffer, size_t size) {
            StaticJsonDocument<256> doc;
            doc["action"] = action;
            doc["device_id"] = device_id;
            return serializeJson(doc, buffer, size) > 0;
        }

        static Command fromJson(const char* jsonString) {
            StaticJsonDocument<256> doc;
            deserializeJson(doc, jsonString);
            return Command(
                doc["action"] | "",
                doc["device_id"] | ""
            );
        }
    };

    struct Status {
        const char* device_id;
        const char* light_status;
        const char* device_status;

        Status(const char* id, const char* light_stat, const char* device_stat)
            : device_id(id), light_status(light_stat), device_status(device_stat) {}

        bool toJson(char* buffer, size_t size) {
            StaticJsonDocument<256> doc;
            doc["device_id"] = device_id;
            doc["light_status"] = light_status;
            doc["device_status"] = device_status;
            return serializeJson(doc, buffer, size) > 0;
        }

        static Status fromJson(const char* jsonString) {
            StaticJsonDocument<256> doc;
            deserializeJson(doc, jsonString);
            return Status(
                doc["device_id"] | "",
                doc["light_status"] | "",
                doc["device_status"] | ""
            );
        }
    };

    struct Registration {
        const char* device_id;
        const char* timestamp;
    };
}