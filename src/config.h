#ifndef COOLHOME_CONFIG_H
#define COOLHOME_CONFIG_H

#include <Arduino.h>

/* Modes */
#define MODE_AUTO 1
#define MODE_PILOT 2
#define MODE_WATERING 3

/* Sensor IDs */
#define SID_DHT 1
#define SID_DALLAS 2

struct program
{
  int hour;
  int minute;
  float temp;
};

struct SatPort {
  int on;
  int pin;
  int options;
  char driver[10];
};

struct Config {
  int setup_ok;
  char wifi_ssid[50];
  char wifi_pass[50];
  int dallas_on;
  int dht11_on;
  int dht22_on;
  long sensors; //
  char timezone[50];
  long mode; // 1 : automatique
  program programs[10];
  char hostname[50];
  char cloudlogin[100];
  SatPort ports[10];
};

extern Config myconf;  // global conf object

void conf_load();
void conf_save();

bool bittest(long i, int index);
void set_mode(int mode, bool state);
bool is_mode(int mode);
bool is_sensor(int sensor_id);
void set_sensor(int sensor_id, bool state);

#endif
