#include "config.h"
#include <EEPROM.h>

Config myconf;  // global conf object

void conf_load()
{
  Serial.print("conf_load ");
  Serial.println(sizeof(myconf));
  EEPROM.begin(sizeof(myconf));
  EEPROM.get(0, myconf);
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
