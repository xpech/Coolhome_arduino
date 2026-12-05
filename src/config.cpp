#include "config.h"
#include <EEPROM.h>
#include <string.h>

Config myconf;  // global conf object

void conf_load()
{
  Serial.print("conf_load ");
  Serial.println(sizeof(myconf));
  EEPROM.begin(sizeof(myconf));
  EEPROM.get(0, myconf);
  if (myconf.magic != CONFIG_MAGIC)
  {
    // Layout EEPROM inconnu (premier démarrage ou changement de structure) :
    // on repart de valeurs par défaut (setup_ok = 0 -> mode point d'accès).
    Serial.println("Config invalide -> valeurs par defaut");
    memset(&myconf, 0, sizeof(myconf));
    myconf.magic = CONFIG_MAGIC;
    myconf.setup_ok = 0;
    myconf.plan_version = -1;
    for (int i = 0; i < PROG_MAX; i++)
    {
      myconf.programs[i].weekday = DOW_ALL;
      myconf.programs[i].hour = -1;
      myconf.programs[i].minute = 0;
      myconf.programs[i].temp = 18.0;
    }
    conf_save();
  }
}

void conf_save()
{
  Serial.print("conf_save()");
  EEPROM.put(0, myconf);
  EEPROM.commit();
}

bool bittest(long i, int index)
{
  return (i & (1 << index)) != 0;
}

void set_mode(int mode, bool state)
{
  if (state) myconf.mode =  myconf.mode | (1 << mode);
  else myconf.mode = myconf.mode & ~(1 << mode);
}

bool is_mode(int mode)
{
  return bittest(myconf.mode, mode);
}

bool is_sensor(int sensor_id)
{
  return bittest(myconf.sensors, sensor_id);
}

void set_sensor(int sensor_id, bool state)
{
  if (state) myconf.sensors =  myconf.sensors | (1 << sensor_id);
  else myconf.sensors = myconf.sensors & ~(1 << sensor_id);
}
