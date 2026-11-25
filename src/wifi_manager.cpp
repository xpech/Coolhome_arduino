#include "wifi_manager.h"
#include "config.h"
#include "state.h"
#include <EEPROM.h>

#if defined(ESP8266)
#include <ESP8266WiFi.h>
#elif defined(ESP32)
#include <WiFi.h>
#endif

String hostname;
DNSServer dnsServer;

/*
   RESET DU WIFI

*/
void IRAM_ATTR resetWifi()
{
  Serial.println("Ask reset");
  noInterrupts();
  unsigned long start = millis();

  while(true)
  {
    if (digitalRead(RESET_PIN) == LOW)
    {
      Serial.println("abort reset");
      return;
    }
    if ((millis() - start) > 2000)
      break;
  }
  Serial.println("Reseting");
  WiFi.disconnect();
  WiFi.setAutoReconnect(false);

  Serial.println("Reset Setup");
  myconf.setup_ok = 0;
  Config newconf;
  EEPROM.get(0, newconf);
  newconf.setup_ok = 0;
  EEPROM.put(0, newconf);
  EEPROM.commit();
  Serial.println("will reset by button");
  ESP.reset();
  interrupts();
}

const char* wifisatus(int s)
{
  switch (s) {
    case WL_CONNECTED : return "assigned when connected to a WiFi network";
    case WL_NO_SHIELD: return "assigned when no WiFi shield is present";
    case WL_IDLE_STATUS: return "it is a temporary status assigned when WiFi.begin() is called and remains active until the number of attempts expires (resulting in WL_CONNECT_FAILED) or a connection is established (resulting in WL_CONNECTED)";
    case WL_NO_SSID_AVAIL: return "assigned when no SSID are available";
    case WL_SCAN_COMPLETED: return "assigned when the scan networks is completed";
    case WL_CONNECT_FAILED: return "assigned when the connection fails for all the attempts";
    case WL_CONNECTION_LOST: return "assigned when the connection is lost";
    case WL_DISCONNECTED: return "disconnected";
  }
  return "unknown wifi status !";
}

void connectWifi()
{
  
  /* gestion WIFI */
   if (myconf.setup_ok)
   {
      WiFi.mode(WIFI_STA);
      //WiFi.begin("lamouetterieuse2", "MARINE/XAV");

  
      // WiFi.begin(myconf.wifi_ssid, myconf.wifi_pass);
      WiFi.begin();

      Serial.println(myconf.wifi_ssid);
      while (WiFi.status() != WL_CONNECTED)
      {
        delay(700);
        Serial.printf("Connection status: %s\n", wifisatus(WiFi.status()));
        Serial.print(".");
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
  } else {
    Serial.print("Not connected, try to reconnected later ...");
    Serial.println("Starting Accesspoint mode ...");
    WiFi.mode(WIFI_AP);
    WiFi.softAP(hostname);
    dnsServer.setErrorReplyCode(DNSReplyCode::NoError);
    dnsServer.start(DNS_PORT, "*", WiFi.softAPIP());
  }
}

void wifimanager()
{

}
