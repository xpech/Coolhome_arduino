#include "cloud.h"
#include "version.h"
#include "config.h"
#include "state.h"
#include "sensors.h"
#include "heater.h"
#include "web_server.h"
#include "wifi_manager.h"
#include <ArduinoJson.h>
#include <WiFiClientSecure.h>
#include <ESP8266HTTPClient.h>
#include <ESP8266httpUpdate.h>
#include <ESP8266WiFi.h>
#include <string.h>

int HttpUpdatePeriod = 60 * 5;

time_t lastHttpUpdate = 0;

String host = "https://coolhome.ovh/api";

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

bool connectService()
{
  Serial.println("connectService");
  updateDatas();

  // Client TLS sans validation de certificat : le tunnel est chiffré mais on
  // accepte n'importe quel certificat (pas de CA embarquée, pas de fingerprint).
  // Objectif : rester compatible avec un serveur qui ferme le HTTP classique.
  WiFiClientSecure client;
  client.setInsecure();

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
    
    if (!isnan(dht_temp) && dht_ok && is_sensor(SID_DHT))
    {
      JsonObject dhtemp = sensors.createNestedObject();
      dhtemp["kind"] = "temp";
      dhtemp["name"] = "Integrated DHT11";
      dhtemp["value"] = dht_temp;
      Serial.println("add dhtemp to sensors");
    }
    
    if (!isnan(dht_hum) && dht_ok && is_sensor(SID_DHT))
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
      
      // httpConsigne mémorise la consigne réellement reçue du serveur
      // (-1 = jamais contacté, 0 = off, 1 = on)
      httpConsigne = heat_cons ? 1 : 0;

      // Synchronisation de la programmation (plan) : on ne réécrit l'EEPROM
      // que si la version serveur diffère de la version stockée.
      if (resp.containsKey("plan_version"))
      {
        long pv = resp["plan_version"] | -1;
        if (pv != myconf.plan_version)
        {
          JsonArray plan = resp["plan"].as<JsonArray>();
          if (!plan.isNull())
          {
            int i = 0;
            for (JsonObject p : plan)
            {
              if (i >= PROG_MAX) break;
              myconf.programs[i].weekday = p["weekday"] | DOW_ALL;
              const char* start = p["start"] | "";
              int h = -1, m = 0;
              if (strlen(start) >= 5)
              {
                h = (start[0] - '0') * 10 + (start[1] - '0');
                m = (start[3] - '0') * 10 + (start[4] - '0');
              }
              myconf.programs[i].hour = h;
              myconf.programs[i].minute = m;
              myconf.programs[i].temp = p["temp"] | 18.0;
              i++;
            }
            myconf.plan_version = pv;
            conf_save();
            Serial.printf("Plan synchronise (version %ld, %d creneaux)\n", pv, i);
          }
        }
      }
     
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
