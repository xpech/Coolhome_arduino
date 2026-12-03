#ifndef COOLHOME_VERSION_H
#define COOLHOME_VERSION_H

#define SW_VERSION 26
#define SW_BUILD   __DATE__

#if defined(ESP8266)
#define SW_PLATFORM "ESP8266"
#elif defined(ESP32)
#define SW_PLATFORM "ESP32"
#endif

#endif
