#include "softap_portal.h"
#include <WiFi.h>
#include <WebServer.h>
#include "network_manager.h"
// ── Constructor ───────────────────────────────────────────────
SoftApPortal& SoftApPortal::getInstance()
{
    static SoftApPortal instance{};
    return instance;
}

SoftApPortal::SoftApPortal(const char* ap_ssid, const char* ap_password) 
    : ssid_(ap_ssid),
      password_(ap_password),
      server_{80},
      isRunning_(false) 
{
    // Additional setup logic if needed
}

// ── Initialize everything ─────────────────────────────────────
void SoftApPortal::begin()
{
    Serial.println("Starting SoftAP configuration portal...");

    // Register event handler **once** (static makes it safe)
    WiFi.onEvent(&SoftApPortal::wifiEventHandler);

    setupAccessPoint();
    setupWebServer();
    isRunning_ = true;

    Serial.printf("AP ready → Connect to '%s'  (pw: %s)\n",ssid_, password_);
    Serial.print("Portal IP: "); Serial.println(WiFi.softAPIP());
    
}

// ── Call in loop() ────────────────────────────────────────────
void SoftApPortal::handleClients()
{
    if(!isRunning_) return;
    server_.handleClient();
}

// ── Private: Setup AP ─────────────────────────────────────────
void SoftApPortal::setupAccessPoint()
{
    WiFi.mode(WIFI_AP_STA);   // Clean state - only AP mode
    bool ok = WiFi.softAP(ssid_,
                         password_);

    if (!ok) {
        Serial.println("Failed to start SoftAP!");
    }
}

// ── Private: Setup minimal web server ─────────────────────────
void SoftApPortal::setupWebServer()
{

    // Main page with simple WiFi credentials form
    server_.on("/", HTTP_GET, [this]() {
        String html = R"rawliteral(
            <!DOCTYPE html>
            <html lang="en">
            <head>
            <meta charset="UTF-8">
            <meta name="viewport" content="width=device-width, initial-scale=1.0">
            <title>WiFi Setup</title>
            <style>
                body {
                font-family: -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, sans-serif;
                margin: 0;
                padding: 20px;
                background: #f5f5f5;
                color: #333;
                }
                .container {
                max-width: 400px;
                margin: 60px auto;
                background: white;
                padding: 30px;
                border-radius: 12px;
                box-shadow: 0 4px 15px rgba(0,0,0,0.1);
                }
                h1 {
                text-align: center;
                font-size: 24px;
                margin-bottom: 30px;
                color: #1a73e8;
                }
                label {
                display: block;
                margin: 20px 0 8px;
                font-weight: 600;
                }
                input {
                width: 100%;
                padding: 12px;
                border: 1px solid #ddd;
                border-radius: 6px;
                box-sizing: border-box;
                font-size: 16px;
                }
                button {
                width: 100%;
                padding: 14px;
                margin-top: 25px;
                background: #1a73e8;
                color: white;
                border: none;
                border-radius: 6px;
                font-size: 16px;
                cursor: pointer;
                }
                button:hover {
                background: #0d65d6;
                }
                .info {
                text-align: center;
                margin-top: 30px;
                font-size: 14px;
                color: #666;
                }
            </style>
            </head>
            <body>
            <div class="container">
                <h1>Connect to WiFi</h1>
                
                <form action="/save" method="POST">
                <label for="ssid">WiFi Network (SSID)</label>
                <input type="text" id="ssid" name="ssid" placeholder="Enter WiFi name" required autofocus>
                
                <label for="password">Password</label>
                <input type="password" id="password" name="password" placeholder="Enter password">
                
                <button type="submit">Connect</button>
                </form>
                
                <div class="info">
                Enter your home/office WiFi details<br>
                The ESP32 will try to connect after saving
                </div>
            </div>
            </body>
            </html>
        )rawliteral";

        server_.send(200, "text/html", html);
    });

    // Handle form submission
    server_.on("/save", HTTP_POST, [this]() {
        // Stack buffers - NO HEAP ALLOCATION
        char ssid[33] = {0};      // 32 chars + null
        char password[65] = {0};  // 64 chars + null
        
        // Get arguments into stack buffers safely
        String tempSsid = server_.arg("ssid");
        String tempPass = server_.arg("password");

        // Copy with bounds checking
        strncpy(ssid, tempSsid.c_str(), sizeof(ssid) - 1);
        strncpy(password, tempPass.c_str(), sizeof(password) - 1);

        if (strlen(ssid) == 0) {
            server_.send(200, "text/html", "<h2 style='color:red'>Error: SSID is required!</h2><a href='/'>Back</a>");
            return;
        }

        Serial.println("New WiFi credentials received:");
        Serial.println("SSID: " + String(ssid));
        Serial.println("Password: " + String(password ? "********" : "<empty>"));

        // Here you would normally save to Preferences/NVS
        // For now we just show success and pretend to connect
        String succesResponse = "<h2>Successfully Connected to Wifi!</h2>"
                          "<p>SSID: " + String(ssid) + "</p>"
                          "<p>Connected</p>"
                          "<script>setTimeout(() => { location.href = '/'; }, 1000);</script>";

        String failureResponse = "<h2 style='color:red'>Failed to connect to WiFi. Please try again.</h2>"
                                 "<script>setTimeout(() => { location.href = '/'; }, 12000);</script>";

        
        
        // Try to attempt a connection (non-blocking) to the new WiFi on ap+sta mode
        boolean connected = NetworkManager::connectToWifi(ssid, password);
        if (connected) {
            server_.send(200, "text/html", succesResponse);
            NetworkManager::getInstance().setCurrentMode(MQTT); // Switch to MQTT mode to connect to broker
            NetworkManager::getInstance().setModeSwitched(true);
        } else {
            Serial.println("Failed to connect with provided credentials.");
            server_.send(200, "text/html", failureResponse);
        }
    });

    // Optional: silence favicon errors
    server_.on("/favicon.ico", HTTP_GET, [this]() {
        server_.send(204);
    });

    server_.begin();
    Serial.println("Web server started → go to http://192.168.4.1:80");
}

// ── Static event handler ──────────────────────────────────────
void SoftApPortal::wifiEventHandler(WiFiEvent_t event)
{
    switch(event) {
        case ARDUINO_EVENT_WIFI_AP_START:
            Serial.println("→ Access Point started");
            break;

        case ARDUINO_EVENT_WIFI_AP_STACONNECTED:
            Serial.println("→ Client connected to AP");
            break;

        case ARDUINO_EVENT_WIFI_AP_STADISCONNECTED:
            Serial.println("→ Client disconnected");
            break;

        default:
            break;
    }
}

void SoftApPortal::stop() {
    if (isRunning_) {
        server_.stop();
        WiFi.softAPdisconnect(true);
        isRunning_ = false;
        Serial.println("SoftAP Portal stopped.");
    }
}