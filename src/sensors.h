#ifndef COOLHOME_SENSORS_H
#define COOLHOME_SENSORS_H

#include <Arduino.h>
#include <time.h>
#include <DHT.h>
#include "config.h"

#define USE_DHT    // utilise un capteur dht11 - commenter pour desactiver
#define USE_DALLAS // utilise une sonde onwire dallas - commenter pour desactiver

#define DHTPIN D2
#define DHTTYPE DHT11
#define ONE_WIRE_BUS D4

#define DATA_HISTORY 48  // nombre d'heures pour l'historique
#define SW_H_LENGTH 1024

#define DK_TEMP 1
#define DK_HUM 2

struct sw_data {
  time_t ts;
  long sensor;
  long kind;
  float value;
};

// DHT
extern bool dht_ok;
extern float dht_temp;
extern float dht_hum;

// Dallas
extern bool dallas_ok;
extern float dallas_temp;

// lectures courantes
extern float temperature;
extern float humidity;

// historique
extern float temperatures[DATA_HISTORY];
extern float humidities[DATA_HISTORY];
extern float dht_hums[DATA_HISTORY];
extern sw_data sw_history[SW_H_LENGTH];
extern int sw_data_pos;
extern int sw_data_pos_full;
extern int currenthour;

void sensors_setup();
int updateDatas();
void addhistory(long sensor, long kind, float val);

#endif
