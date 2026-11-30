/*
   COOLHOME Project

   Gestion des satellites
    capteur
    actionneur

   Auteurs :
   Pierre Le Noan
   Xavier Pechoultres

*/

#include <Arduino.h>

#if defined(ESP8266)
#include <ESP8266WiFi.h>
#include <ESP8266mDNS.h>
#elif defined(ESP32)
#include <WiFi.h>
#endif

#include <ezTime.h> // gestion du temps
#define EZTIME_LANGUAGE FR

#include "main.h"
#include "config.h"
#include "state.h"
#include "sensors.h"
#include "heater.h"
#include "wifi_manager.h"
#include "web_server.h"
#include "cloud.h"



/*
  Timezone
*/
Timezone timezone;


// #define POTAR_TEMP
#ifdef POTAR_TEMP
#define POTAR_PIN D3
#endif

/***********************************
   CONFIG UTILS
*/


String strdebug = "";


/*
   setup - wtf
*/
void setup()
{
  // demare la sortie standard
  Serial.begin(9600);
  pinMode(TOASTER_PIN, OUTPUT);   // set pin to output

  // Serial.setDebugOutput(true);
  hostname = "coolhome_";
  hostname.concat(ESP.getChipId());

  pinMode( RESET_PIN, INPUT);
  attachInterrupt(digitalPinToInterrupt(RESET_PIN), resetWifi_isr, CHANGE);

  /* Chargement Config */
  // Config myconf;
  conf_load();
  stopToaster();
  Serial.print("SSID : ");
  Serial.println(myconf.wifi_ssid);
  
  /* Manage Wifi */
  WiFi.setAutoReconnect(true);
  WiFi.begin();

  int connect_attempts = 0;
  while (WiFi.status() != WL_CONNECTED)
      {
        delay(700);
        Serial.printf("Connection status: %s\n", wifisatus(WiFi.status()));
        Serial.print(".");
        connect_attempts++;
        if (connect_attempts > 20) break;
      }
       Serial.println(" connected");
       Serial.println(wifisatus(WiFi.status()));
      if (WiFi.status() == WL_CONNECTED)
       {
          Serial.print("Connected, IP address: ");
          Serial.println(WiFi.localIP());
         // NTP
        waitForSync(); // NTP
        timezone.setLocation("Europe/Paris");
       } else {
       Serial.print("WTF with WIFI");
     
       }

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Starting Accesspoint mode ...");
    WiFi.mode(WIFI_AP);
    WiFi.softAP(hostname);
    dnsServer.setErrorReplyCode(DNSReplyCode::NoError);
    dnsServer.start(DNS_PORT, "*", WiFi.softAPIP());
    Serial.println(WiFi.softAPIP());
  }
  
  // Demarre le mDNS
  Serial.print("hostname:");
  Serial.println(hostname + ".local");
  // WiFi.hostname(nsname);
  Serial.print("Start mDNS: ");
  delay(700);
  if (MDNS.begin(hostname)) {
    Serial.println("MDNS responder started");
  }
  delay(700);
  MDNS.addService("coolhome", "tcp", 80); // declare un service
  MDNS.addService("http", "tcp", 80);


  sensors_setup();

  Serial.print("Start Http Server: ");
  // definition des callback pour le server web
  server.on("/json", handleJSON);
  server.on("/on", handleOn);
  server.on("/off", handleOff);
  server.on("/", handleHome);
  server.on("/setup", handleSetup);
  server.on("/program", handleProgram);

  server.on("/sync", handleSync);

  // mise a jour OTA
  httpUpdater.setup(&server);
  // demarrage du server web
  server.begin();
  Serial.println("started");


  // setEvent(http_update, uint8_t hr, uint8_t min, uint8_t sec,
  //        uint8_t day, uint8_t mnth, uint16_t yr)

  events();

#ifdef POTAR_TEMP
  pinMode(POTAR_PIN, INPUT);   // set pin to output
#endif

}

void loop() {

  // strdebug = "";


  MDNS.update(); // mise à jour MDNS / necessaire !
  server.handleClient(); // on verifie si on a une connexion http et on la gère
  dnsServer.processNextRequest();
  wifi_loop(); // reset bouton + re-synchro NTP au retour WiFi

  // unsigned long current_h = timezone.hour();

#ifdef POTAR_TEMP
  float v =  (float)analogRead(POTAR_PIN);
  float target = 20. + 40. * v / 1023.;
#endif
  http_update();
  if (is_mode(MODE_WATERING) && is_mode(MODE_AUTO)) watering();
  events();
  delay(100); // pause de 100ms : gain d'energie
}