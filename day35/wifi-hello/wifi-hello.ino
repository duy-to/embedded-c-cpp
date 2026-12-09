// wifi-hello: scan nearby WiFi networks, then join one (ESP32, station mode)
// - On power-up: list every network the ESP32 can see (name + RSSI in dBm)
// - Join the network from secrets.h, wait at most 15 s, printing a dot each second
// - Connected: print time taken, IP, RSSI and MAC. Failed: print the status code
// Setup: copy secrets.example.h to secrets.h and fill in your own network.
//        secrets.h is never uploaded.

#include "WifiConnect.h"
#include "secrets.h"

void setup() {
  Serial.begin(115200);
  scanWiFiNetworks();
  connectWifi(WIFI_SSID, WIFI_PASSWORD);
}

void loop() {
  //printRssi();
}
