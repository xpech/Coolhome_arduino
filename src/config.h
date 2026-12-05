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

/* Nombre max de créneaux de programmation */
#define PROG_MAX 10

/* Magic en tête de Config : détecte un changement de layout EEPROM */
#define CONFIG_MAGIC 0x43484D31UL  // "CHM1"

/*
   Masque des jours, même convention que le serveur :
   bit (2 << N) avec N = 1 (lundi) .. 7 (dimanche).
   weekday == 0 -> s'applique tous les jours (compat local / legacy).
*/
#define DOW_MONDAY    (2 << 1)
#define DOW_TUESDAY   (2 << 2)
#define DOW_WEDNESDAY (2 << 3)
#define DOW_THURSDAY  (2 << 4)
#define DOW_FRIDAY    (2 << 5)
#define DOW_SATURDAY  (2 << 6)
#define DOW_SUNDAY    (2 << 7)
#define DOW_ALL       (DOW_MONDAY | DOW_TUESDAY | DOW_WEDNESDAY | DOW_THURSDAY | DOW_FRIDAY | DOW_SATURDAY | DOW_SUNDAY)

struct program
{
  int weekday; // bitmask des jours (cf. DOW_*)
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
  uint32_t magic; // CONFIG_MAGIC
  int setup_ok;
  char wifi_ssid[50];
  char wifi_pass[50];
  int dallas_on;
  int dht11_on;
  int dht22_on;
  long sensors; //
  char timezone[50];
  long mode; // 1 : automatique
  long plan_version; // version du plan synchronisée avec le serveur (-1 = jamais)
  program programs[PROG_MAX];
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
