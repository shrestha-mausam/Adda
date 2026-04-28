#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>

/*
 * A simple SoftAP WiFi configuration portal for ESP32.
 */
class SoftApPortal {
public:
    static SoftApPortal& getInstance();
    // delete copy constructors
    SoftApPortal(const SoftApPortal&) = delete;
    SoftApPortal& operator=(const SoftApPortal&) = delete;

    void begin();           // Initialize AP + server
    void handleClients();   // Call this every loop()

    void stop();
    // Optional: expose some info
    IPAddress getApIP() const { return WiFi.softAPIP(); }
    const char* getSsid() const { return ssid_; }
    bool isRunning() const { return isRunning_; }

private:
    // Configurable via constructor
    const char* ssid_;
    const char* password_;
    bool isRunning_ = false;

    // The server instance (constructed in .cpp)
    WebServer server_;

    // Constructor - allows customization (very useful!)
    explicit SoftApPortal(const char* ap_ssid = "ESP32-Setup", const char* ap_password = "");
    ~SoftApPortal() = default;

    // Event handler (static because WiFi.onEvent expects static or global)
    static void wifiEventHandler(WiFiEvent_t event);

    // Internal helpers
    void setupAccessPoint();
    void setupWebServer();

    boolean connectToWifi(const char* ssid, const char* password);

    // Handlers for web server routes
    void getRoot();
    void postCredentials();
    void handleFavicon();
    boolean connectToWifiHandler(const char* ssid, const char* password);

};