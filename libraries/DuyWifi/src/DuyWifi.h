#pragma once
#include <Arduino.h>

// Connection state, as the sketch sees it
enum WifiState { WIFI_CONNECTING,
                 WIFI_ONLINE,
                 WIFI_OFFLINE };

// Start joining a network. Call once in setup().
void wifiStart(const char* ssid, const char* pass);

// Keep the connection alive: 15 s timeout, retry every 10 s. Call every loop(), never blocks.
void wifiUpdate();

// Current state (CONNECTING / ONLINE / OFFLINE)
WifiState wifiGetState();

// true only when ONLINE
bool wifiIsOnline();

// Seconds spent in the current state (e.g. time online)
float wifiSecondsInState();
