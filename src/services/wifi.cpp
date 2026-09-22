#include "wifi.h"

#include <WiFi.h>

void initWiFi() {
    WiFi.mode(WIFI_STA);
    WiFi.disconnect(true);
}