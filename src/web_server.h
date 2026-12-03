#ifndef COOLHOME_WEB_SERVER_H
#define COOLHOME_WEB_SERVER_H

#include <Arduino.h>
#include <ESP8266WebServer.h>
#include <ESP8266HTTPUpdateServer.h>

extern ESP8266WebServer server;
extern ESP8266HTTPUpdateServer httpUpdater;

extern String lastHttpResponse;
extern String lastHttpRequest;

// Initialise LittleFS + enregistre les routes (appelé depuis setup())
void web_server_setup();

// handlers
void handleJSON();
void handleOn();
void handleSync();
void handleOff();

// API JSON
void handleApiConfig();   // GET/POST /api/config
void handleApiProgram();  // GET/POST /api/program
void handleApiScan();     // GET /api/scan (liste des SSID)

#endif
