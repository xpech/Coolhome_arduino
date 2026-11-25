#ifndef COOLHOME_WEB_SERVER_H
#define COOLHOME_WEB_SERVER_H

#include <Arduino.h>
#include <ESP8266WebServer.h>
#include <ESP8266HTTPUpdateServer.h>

extern ESP8266WebServer server;
extern ESP8266HTTPUpdateServer httpUpdater;

extern String lastHttpResponse;
extern String lastHttpRequest;
extern String httpSecure;

// handlers
void handleJSON();
void handleSetup();
void handleHome();
void handleProgram();
void handleOn();
void handleSync();
void handleOff();
void handleTest();

// html helpers
String htmlCheck(String title, String name, bool state);
String htmlNav();
String cardBegin(String title);
String htmlHead(String title, int refresh);
String htmlFoot();

#endif
