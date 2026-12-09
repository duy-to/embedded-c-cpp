#pragma once
#include <Arduino.h>

// Join a network in station mode; waits at most 15 s, then prints the result
void connectWifi(const char* ssid, const char* pass);

// Print the signal strength (dBm) every 2 s; call it from loop()
void printRssi();

// List every 2.4 GHz network the ESP32 can see, with its RSSI
void scanWiFiNetworks();
