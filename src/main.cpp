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

#include "version.h"

#if defined(ESP8266)
#include <ESP8266WiFi.h>
#include <ESP8266WiFiMulti.h>
#include <ESP8266WebServer.h>
#include <ESP8266mDNS.h>
#include <ESP8266HTTPUpdateServer.h>
#include <ESP8266httpUpdate.h>
#include <ESP8266HTTPClient.h>
#elif defined(ESP32)
#include <WiFi.h>
#include <WiFiMulti.h>
#endif

#include <WiFiClient.h>
#include <ArduinoOTA.h>
// #include <ESPHttpUpdate.h>
#include <ArduinoJson.h>

#include <DNSServer.h> // utilise pour le setup

#include <ezTime.h> // gestion du temps
#define EZTIME_LANGUAGE FR
// #define EZTIME_LANGUAGE FR

#include <EEPROM.h>

#include "main.h"
#include "config.h"
#include "state.h"
#include "sensors.h"
#include "heater.h"
#include "wifi_manager.h"
#include "web_server.h"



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


unsigned long limited_duration = 10000;
unsigned long limited_start = 0;
unsigned long limited_session_id = 0;

int HttpUpdatePeriod = 60 * 5;

time_t lastHttpUpdate = 0;
/*
  Send data to coolhome server
  If wifi is not connected, try to connect
*/
void http_update()
{
  if ((timezone.now() - lastHttpUpdate) >= HttpUpdatePeriod)
  {
    if (!connectService())
      Serial.println("error update server");
    lastHttpUpdate =  timezone.now();
    if (WiFi.status() != WL_CONNECTED)
    {
      if (myconf.setup_ok) connectWifi();
    }
  } else {
    // Serial.println("not update server");
  }
}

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
  attachInterrupt(digitalPinToInterrupt(RESET_PIN), resetWifi, CHANGE);

  /* Chargement Config */
  // Config myconf;
  conf_load();
  stopToaster();
  Serial.print("SSID : ");
  Serial.println(myconf.wifi_ssid);
  
  /* Manage Wifi */
  //WiFi.setAutoConnect(true);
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
  server.on("/test", handleTest);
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

unsigned long auto_timer = 0;
unsigned long auto_timer_delay = 10000;

String host = "http://coolhome.ovh/api";
String updatehost = "coolhome.ovh";



bool connectService()
{
  Serial.println("connectService");
  updateDatas();
  WiFiClient client;
  HTTPClient http;
  if (http.begin(client, host))
  {
    http.addHeader("Content-Type", "application/json");
    http.addHeader("CoolHomeDeviceId", String(ESP.getChipId()));
    http.addHeader("CoolHomeAccount", myconf.cloudlogin);
    DynamicJsonDocument request(2048);
    String json;
    
    request["version"] = SW_VERSION;
    request["platform"] = SW_PLATFORM;

    myconf.mode = myconf.mode & ~(1 << MODE_AUTO);
    

    request["sensorid"] = ESP.getChipId();
    request["heater"] = toaster;
    JsonArray sensors = request.createNestedArray("sensors");
    
    if (!isnan(dallas_temp) && dallas_ok && is_sensor(SID_DALLAS))
    {
      JsonObject dallas = sensors.createNestedObject();
      dallas["kind"] = "temp";
      dallas["name"] = "Integrated dallas";
      dallas["value"] = dallas_temp;
    }
    
    if (!isnan(dht_temp) && dht_ok && is_sensor(DHT11))
    {
      JsonObject dhtemp = sensors.createNestedObject();
      dhtemp["kind"] = "temp";
      dhtemp["name"] = "Integrated DHT11";
      dhtemp["value"] = dht_temp;
      Serial.println("add dhtemp to sensors");
    }
    
    if (!isnan(dht_hum) && dht_ok && is_sensor(DHT11))
    {
      Serial.println("Add humidity");
      JsonObject dhthum = sensors.createNestedObject();
      dhthum["kind"] = "hr";
      dhthum["name"] = "Integrated DHT11";
      dhthum["value"] = dht_hum;

    }
    
    if (is_mode(MODE_WATERING))
    {
      JsonObject dhthum = sensors.createNestedObject();
      dhthum["kind"] = "water";
      dhthum["name"] = "Watering";
      dhthum["value"] = (int)on_watering;
    }
    
    serializeJson(request, json);
    lastHttpRequest = json;
    Serial.println(json);
    
    int httpCode = http.POST(json);
    
    if (httpCode == HTTP_CODE_OK)
    {
      
      DynamicJsonDocument resp(2048);
      lastHttpResponse = http.getString();
      Serial.println(lastHttpResponse);

      deserializeJson(resp, lastHttpResponse);
      
      http.end();
      JsonVariant con = resp["connected"];
      
      Serial.print("connected : ");
      Serial.println(con.as<bool>());
      
      JsonVariant jdt = resp["date_time"];
      Serial.print("datetime : ");
      Serial.println(jdt.as<String>());
      
      // XP !!! bool heat_cons = ;
      bool heat_cons = resp["heater"];
      
      Serial.print("heat_cons : ");
      Serial.println(heat_cons);

      if (is_mode(MODE_WATERING))
      {
        int duration = resp["duration"];
        watering(duration * 60);
      } else 
        setToaster(heat_cons);
      
      httpConsigne = 1;
     
      if (resp["version"])
      {
        if (resp["version"] > SW_VERSION)
        {
          Serial.println("Need update");
          if (resp["firmware_url"])
          {
            const char* firmware_url = resp["firmware_url"];
            ESPhttpUpdate.update(client, firmware_url);
          }
        }
      }
      
      return true;
    }
  }
  return false;
}

void loop() {

  // strdebug = "";


  MDNS.update(); // mise à jour MDNS / necessaire !
  server.handleClient(); // on verifie si on a une connexion http et on la gère
  dnsServer.processNextRequest();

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

String log_messages = "";
bool activelog = false;
void htmllog(String x)
{
  if (!activelog) return;
  log_messages += "<div class=\"alert\">";
  log_messages += x;
  log_messages += "</div>";
}
void stopLogging()
{
  activelog = false;
  activelog = "";
}