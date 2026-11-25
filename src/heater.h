#ifndef COOLHOME_HEATER_H
#define COOLHOME_HEATER_H

#include <Arduino.h>
#include "config.h"

#define TOASTER_PIN D1

extern bool toaster;
extern int httpConsigne;

extern unsigned long watering_duration;
extern unsigned long start_watering_at;
extern boolean on_watering;

void startToaster();
void stopToaster();
void setToaster(bool activ);
float getTarget();
void watering();
void watering(unsigned long duration);

#endif
