#ifndef COOLHOME_WIFI_MANAGER_H
#define COOLHOME_WIFI_MANAGER_H

#include <Arduino.h>
#include <DNSServer.h>

#define RESET_PIN D8
const byte DNS_PORT = 53;

extern String hostname;
extern DNSServer dnsServer;

void resetWifi();
const char* wifisatus(int s);
void connectWifi();
void wifimanager();

#endif
