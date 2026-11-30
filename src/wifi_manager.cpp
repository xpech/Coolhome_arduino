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

// --- Reset par bouton (appui long) ---
// L'ISR se contente de poser un drapeau ; le travail lourd est fait dans
// wifi_loop() pour ne pas bloquer / faire du lourd dans une interruption.
volatile bool reset_pending = false;
volatile unsigned long reset_start = 0;

void IRAM_ATTR resetWifi_isr()
{
  reset_start = millis();
  reset_pending = true;
}

void resetWifi()
{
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
}

void wifi_loop()
{
  // Reset par appui long : si le bouton est relâché avant 2s, on annule ;
  // sinon on lance le reset.
  if (reset_pending)
  {
    if (digitalRead(RESET_PIN) == LOW)
    {
      Serial.println("abort reset");
      reset_pending = false;
    }
    else if (millis() - reset_start > 2000)
    {
      reset_pending = false;
      resetWifi();
    }
  }

  // Re-synchronisation NTP au retour du WiFi.
  static bool was_connected = false;
  bool connected = (WiFi.status() == WL_CONNECTED);
  if (connected && !was_connected)
  {
    Serial.println("WiFi (re)connected");
    waitForSync(); // NTP
    timezone.setLocation("Europe/Paris");
  }
  was_connected = connected;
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
  if (myconf.setup_ok)
  {
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin();
    Serial.println(myconf.wifi_ssid);
    // Pas d'attente bloquante : le SDK gère la reconnexion en arrière-plan.
  } else {
    Serial.print("Not connected, try to reconnected later ...");
    Serial.println("Starting Accesspoint mode ...");
    WiFi.mode(WIFI_AP);
    WiFi.softAP(hostname);
    dnsServer.setErrorReplyCode(DNSReplyCode::NoError);
    dnsServer.start(DNS_PORT, "*", WiFi.softAPIP());
  }
}