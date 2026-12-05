#include "web_server.h"
#include "version.h"
#include "config.h"
#include "state.h"
#include "sensors.h"
#include "heater.h"
#include "wifi_manager.h"
#include <ArduinoJson.h>
#include <ESP8266WiFi.h>
#include <LittleFS.h>

bool connectService(); // forward decl (module cloud)

const int led = 13;

ESP8266WebServer server(80);
ESP8266HTTPUpdateServer httpUpdater;

String lastHttpResponse = "";
String lastHttpRequest = "";

/*
   Initialisation : LittleFS + routes (fichiers statiques + API JSON).
   Appelé depuis setup() avant server.begin().
*/
void web_server_setup()
{
  // Montage du filesystem (pages statiques)
  if (!LittleFS.begin())
  {
    Serial.println("LittleFS mount failed");
  }

  server.on("/json", handleJSON);

  // Actions sur le radiateur
  server.on("/on", handleOn);
  server.on("/off", handleOff);
  server.on("/sync", handleSync);

  // API JSON (config & programmation)
  server.on("/api/config", handleApiConfig);
  server.on("/api/program", handleApiProgram);
  server.on("/api/scan", handleApiScan);

  // Mise à jour OTA : la route /update doit être montée AVANT serveStatic
  // pour ne pas être capturée par le serveur de fichiers.
  httpUpdater.setup(&server);

  // Pages statiques servies depuis LittleFS
  server.serveStatic("/", LittleFS, "/index.html");
  server.serveStatic("/setup", LittleFS, "/setup.html");
  server.serveStatic("/program", LittleFS, "/program.html");
  server.serveStatic("/historique", LittleFS, "/historique.html");
  server.serveStatic("/", LittleFS, "/"); // pour le reste (css/js/chart.js...)
}

/*
  handle http reponse /
  standard : renvoie les donnees au format JSON (facile a utiliser)
  { "temperature" : 12.0, "humidity" : 50.0, "toaster" : 0, datas : [...] }

  NB : construit en streaming (sendContent) pour ne jamais allouer un gros
  buffer contigu — la heap fragmentée de l'ESP8266 faisait échouer le malloc
  d'un DynamicJsonDocument de 8+ Ko, produisant "{}".
*/
void handleJSON() {

  digitalWrite(led, 1); // j'allume la diode pour info

  updateDatas(); // lit les capteurs (voir plus bas)

  float safeTemp = isnan(temperature) ? -100.0f : temperature;
  float safeHum  = isnan(humidity)  ? -100.0f : humidity;

  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, F("application/json"), "");

  server.sendContent(F("{\"version\":"));
  server.sendContent(String(SW_VERSION));
  server.sendContent(F(",\"build\":\""));
  server.sendContent(SW_BUILD);
  server.sendContent(F("\",\"platform\":\""));
  server.sendContent(SW_PLATFORM);
  server.sendContent(F("\""));

  server.sendContent(F(",\"temperature\":"));
  server.sendContent(String(safeTemp));
  server.sendContent(F(",\"humidity\":"));
  server.sendContent(String(safeHum));
  server.sendContent(F(",\"toaster\":"));
  server.sendContent(String(toaster));
  server.sendContent(F(",\"consigne\":"));
  server.sendContent(String(httpConsigne));

  server.sendContent(F(",\"mode_auto\":"));
  server.sendContent(String(is_mode(MODE_AUTO)));
  server.sendContent(F(",\"mode_pilot\":"));
  server.sendContent(String(is_mode(MODE_PILOT)));
  server.sendContent(F(",\"mode_watering\":"));
  server.sendContent(String(is_mode(MODE_WATERING)));
  server.sendContent(F(",\"sensor_dht\":"));
  server.sendContent(String(is_sensor(SID_DHT)));
  server.sendContent(F(",\"sensor_dallas\":"));
  server.sendContent(String(is_sensor(SID_DALLAS)));

  server.sendContent(F(",\"target\":"));
  server.sendContent(String(getTarget()));

  server.sendContent(F(",\"datas\":["));

  bool first = true;
  int hp = sw_data_pos;
  if (sw_data_pos_full)
  {
    while (hp < SW_H_LENGTH)
    {
      if (sw_history[hp].ts > 0)
      {
        if (!first) server.sendContent(F(","));
        first = false;
        server.sendContent(F("{\"time\":"));
        server.sendContent(String(sw_history[hp].ts));
        server.sendContent(F(",\"kind\":"));
        server.sendContent(String(sw_history[hp].kind));
        server.sendContent(F(",\"value\":"));
        server.sendContent(String(sw_history[hp].value));
        server.sendContent(F(",\"sensor\":"));
        server.sendContent(String(sw_history[hp].sensor));
        server.sendContent(F("}"));
      }
      hp++;
    }
  }
  hp = 0;
  while (hp < sw_data_pos && hp < SW_H_LENGTH)
  {
    if (sw_history[hp].ts > 0)
    {
      if (!first) server.sendContent(F(","));
      first = false;
      server.sendContent(F("{\"time\":"));
      server.sendContent(String(sw_history[hp].ts));
      server.sendContent(F(",\"kind\":"));
      server.sendContent(String(sw_history[hp].kind));
      server.sendContent(F(",\"value\":"));
      server.sendContent(String(sw_history[hp].value));
      server.sendContent(F(",\"sensor\":"));
      server.sendContent(String(sw_history[hp].sensor));
      server.sendContent(F("}"));
    }
    hp++;
  }

  server.sendContent(F("]}"));
  server.sendContent("");
  server.client().stop();

  // on eteint la led :)
  digitalWrite(led, 0);
}

/*
  GET  /api/config  -> lecture de la config
  POST /api/config  -> écriture (JSON body)
*/
void handleApiConfig()
{
  if (server.method() == HTTP_POST)
  {
    StaticJsonDocument<1024> doc;
    DeserializationError err = deserializeJson(doc, server.arg("plain"));
    if (err)
    {
      server.send(400, F("application/json"), F("{\"ok\":false,\"error\":\"invalid json\"}"));
      return;
    }

    if (doc.containsKey("cloudlogin"))
    {
      const char* c = doc["cloudlogin"] | "";
      strncpy(myconf.cloudlogin, c, sizeof(myconf.cloudlogin) - 1);
    }
    if (doc.containsKey("mode_pilot"))
      set_mode(MODE_PILOT, doc["mode_pilot"].as<bool>());
    if (doc.containsKey("mode_watering"))
      set_mode(MODE_WATERING, doc["mode_watering"].as<bool>());
    if (doc.containsKey("mode_auto"))
      set_mode(MODE_AUTO, doc["mode_auto"].as<bool>());
    if (doc.containsKey("sensor_dht"))
      set_sensor(SID_DHT, doc["sensor_dht"].as<bool>());
    if (doc.containsKey("sensor_dallas"))
      set_sensor(SID_DALLAS, doc["sensor_dallas"].as<bool>());

    conf_save();

    // Changement de WiFi éventuel
    if (doc.containsKey("ssid") && doc["ssid"].as<String>().length() > 0)
    {
      String newssid = doc["ssid"].as<String>();
      String newpass = doc["pass"] | "";
      WiFi.softAPdisconnect(true);
      WiFi.persistent(true);
      WiFi.setAutoConnect(true);
      WiFi.begin(newssid, newpass);
    }

    server.send(200, F("application/json"), F("{\"ok\":true}"));
    return;
  }

  // GET : lecture
  DynamicJsonDocument doc(1024);
  doc["cloudlogin"] = myconf.cloudlogin;
  doc["mode_auto"] = is_mode(MODE_AUTO);
  doc["mode_pilot"] = is_mode(MODE_PILOT);
  doc["mode_watering"] = is_mode(MODE_WATERING);
  doc["sensor_dht"] = is_sensor(SID_DHT);
  doc["sensor_dallas"] = is_sensor(SID_DALLAS);

  String response;
  serializeJson(doc, response);
  server.send(200, F("application/json"), response);
}

/*
  GET  /api/program  -> lecture de la programmation
  POST /api/program  -> écriture (JSON body)
*/
void handleApiProgram()
{
  if (server.method() == HTTP_POST)
  {
    DynamicJsonDocument doc(2048);
    DeserializationError err = deserializeJson(doc, server.arg("plain"));
    if (err)
    {
      server.send(400, F("application/json"), F("{\"ok\":false,\"error\":\"invalid json\"}"));
      return;
    }

    if (doc.containsKey("mode_auto"))
      set_mode(MODE_AUTO, doc["mode_auto"].as<bool>());

    if (doc.containsKey("programs"))
    {
      JsonArray arr = doc["programs"].as<JsonArray>();
      int i = 0;
      for (JsonObject p : arr)
      {
        if (i >= PROG_MAX) break;
        if (p.containsKey("hour"))
        {
          myconf.programs[i].weekday = p["weekday"] | DOW_ALL;
          int h = p["hour"] | -1;
          if (h >= 0 && h < 24)
          {
            myconf.programs[i].hour = h;
            myconf.programs[i].minute = p["minute"] | 0;
            float t = p["temp"] | 18.0;
            if (t < 0.0 || t > 50.0) t = 18.0;
            myconf.programs[i].temp = t;
          }
          else
          {
            myconf.programs[i].hour = -1;
            myconf.programs[i].minute = 0;
            myconf.programs[i].temp = 18.0;
          }
        }
        i++;
      }
    }

    conf_save();
    server.send(200, F("application/json"), F("{\"ok\":true}"));
    return;
  }

  // GET : lecture
  DynamicJsonDocument doc(2048);
  doc["mode_auto"] = is_mode(MODE_AUTO);
  JsonArray arr = doc.createNestedArray("programs");
  for (int i = 0; i < PROG_MAX; i++)
  {
    JsonObject o = arr.createNestedObject();
    o["weekday"] = myconf.programs[i].weekday;
    o["hour"] = myconf.programs[i].hour;
    o["minute"] = myconf.programs[i].minute;
    o["temp"] = myconf.programs[i].temp;
  }

  String response;
  serializeJson(doc, response);
  server.send(200, F("application/json"), response);
}

/*
  handle http reponse /on
  allume le radiateur et memorise (toaster = 1)
*/
void handleOn() {
  startToaster();
  server.send(200, F("application/json"), F("{\"ok\":true,\"toaster\":1}"));
}

/*
  handle http reponse /sync
  synchronisation manuelle avec le serveur
*/
void handleSync() {
  bool ok = connectService();
  DynamicJsonDocument doc(128);
  doc["ok"] = ok;
  String response;
  serializeJson(doc, response);
  server.send(200, F("application/json"), response);
}

/*
  handle http reponse /off
  eteint le radiateur et memorise (toaster = 0)
*/
void handleOff() {
  stopToaster();
  server.send(200, F("application/json"), F("{\"ok\":true,\"toaster\":0}"));
}

/*
  GET /api/scan -> lance un scan WiFi (à la demande) et renvoie la liste des SSID
*/
void handleApiScan()
{
  int n = WiFi.scanNetworks();
  DynamicJsonDocument doc(2048);
  JsonArray arr = doc.createNestedArray("ssids");
  for (int i = 0; i < n; i++)
  {
    JsonObject o = arr.createNestedObject();
    o["ssid"] = WiFi.SSID(i);
    o["rssi"] = WiFi.RSSI(i);
    o["secure"] = (WiFi.encryptionType(i) != ENC_TYPE_NONE);
  }
  String response;
  serializeJson(doc, response);
  server.send(200, F("application/json"), response);
}
