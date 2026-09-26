#include "wifi.h"

#include <WiFi.h>

void initWiFi() {

    WiFi.mode(WIFI_STA);
    WiFi.disconnect(true);
}

void stopWiFi() {

    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);

    Serial.println("WiFi stopped");
}