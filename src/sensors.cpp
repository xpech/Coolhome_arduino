#include "sensors.h"
#include "state.h"
#include <DHT.h>
#include <OneWire.h>
#include <DallasTemperature.h>

DHT dht(DHTPIN, DHTTYPE);
bool dht_ok = false;
float dht_temp = 0.0;
float dht_hum = 0.0;

OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire); // TODO: renommer (collision avec le nom du module)

bool dallas_ok = false;
float dallas_temp = 0.0;

float temperature = 0.0;
float humidity = 0.0;

float temperatures[DATA_HISTORY]; // DATA_HISTORY h de temperatures
float humidities[DATA_HISTORY]; // DATA_HISTORY h
float dht_hums[DATA_HISTORY]; // DATA_HISTORY h

int sw_data_pos = -1;
int sw_data_pos_full = 0;

sw_data sw_history[SW_H_LENGTH];

int currenthour = -1; // heure actuelle : attention 0 au demarrage de la bête

int sw_data_h = -1;

void addhistory(long sensor, long kind, float val)
{
  if (sw_data_pos == -1) sw_data_pos = 0;
  sw_history[sw_data_pos].ts = timezone.now();
  sw_history[sw_data_pos].kind = kind;
  sw_history[sw_data_pos].value = val;
  sw_history[sw_data_pos].sensor = sensor;
  sw_data_pos ++;
  if (sw_data_pos == SW_H_LENGTH) {
    sw_data_pos_full = 1;
    sw_data_pos = 0;
  }
}

void sensors_setup()
{
  Serial.print("start DHT on pin ");
  Serial.println(DHTPIN);
  pinMode(DHTPIN, INPUT);           // set pin to input
  dht.begin();

  //demarre le Dallas
  Serial.print("start DALLAS on pin ");
  Serial.println(ONE_WIRE_BUS);
  sensors.begin();
}

/*
   recupere les données des capteurs et met a jours les 2 variables globales
   temperature & humidite
*/
int updateDatas()
{
  bool store = false;
  if (sw_data_h == timezone.hour()) {
    store = false;
  } else {
    sw_data_h = timezone.hour();
    store = true;
  }
  if (dht.read())  {
    Serial.println("DHT read ");
    dht_hum = dht.readHumidity();
    humidity = dht_hum;
    temperature = dht.readTemperature();
    dht_temp = temperature;
    dht_ok = true;
    if (store)
    {
      addhistory(SID_DHT, DK_TEMP, temperature);
      addhistory(SID_DHT, DK_HUM, humidity);
    }

  }
  else {
    dht_ok = false;
    Serial.println("DHT error");
  }

  // si on a les 2 la DALLAS est plus precise, on prend celle la.
  sensors.requestTemperatures(); // Send the command to get temperatures
  float tempC = sensors.getTempCByIndex(0);
  if (tempC != DEVICE_DISCONNECTED_C) {
    dallas_ok = true;
    dallas_temp = tempC;
    temperature = tempC;
    Serial.print("Dallas : ");
    Serial.println(temperature);
    if (store)
    {
      addhistory(SID_DALLAS, DK_TEMP, temperature);
    }
  }
  else {
    dallas_ok = false;
    Serial.println("Error: Could not read temperature data from DALLAS");
  }


  // si les données sont erronnées on met des valeurs stupides
  if (isnan(temperature)) temperature = -100.0;
  if (isnan(humidity)) humidity = -100.0;

  // debug
  Serial.print("Temp: ");
  Serial.println(temperature);
  Serial.print("Hum: ");
  Serial.println(humidity);
  return 0;
}
