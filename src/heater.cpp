#include "heater.h"
#include "state.h"
#include <climits>

bool toaster = false;
int httpConsigne = -1;

unsigned long watering_duration = 0;
unsigned long start_watering_at = 0;
boolean on_watering = false;

unsigned long last_watering = 0;
unsigned long last_watering_date = 0;

// Masque du jour courant, même convention que le serveur :
// N = 1 (lundi) .. 7 (dimanche) -> bit (2 << N).
static int todayWeekdayMask()
{
  // ezTime : weekday() -> 1 = dimanche .. 7 = samedi
  int w = timezone.weekday();
  int n = (w == 1) ? 7 : (w - 1); // 1 = lundi .. 7 = dimanche
  return 2 << n;
}

float getTarget()
{
  int h = timezone.hour();
  int m = timezone.minute();
  int mask = todayWeekdayMask();
  Serial.printf("get target for %d:%d\n", h, m);

  float last = 0.0;
  float target = 0.0;
  bool found = false;
  for (int i = 0; i < PROG_MAX; i++)
  {
    if (myconf.programs[i].hour >= 0)
    {
      // weekday == 0 -> tous les jours (compat legacy/local)
      int wd = myconf.programs[i].weekday;
      if (wd != 0 && (wd & mask) == 0) continue;

      last = myconf.programs[i].temp;
      if (
        myconf.programs[i].hour < h ||
        (myconf.programs[i].hour == h &&
         myconf.programs[i].minute <= m))
      {
        target = last;
        found = true;
      }
    }
  }
  if (!found) target = last;
  return target;
}

void startToaster() {
  setToaster(true);
}
void stopToaster() {
  setToaster(false);
}

unsigned long elapsed(unsigned long from)
{
  unsigned long n = millis();
  if (n >= from) return n - from;
  return n + (ULONG_MAX - from);
}

void setToaster(bool activ) {
  toaster = activ;
  if (is_mode(MODE_PILOT)) activ = !activ;
  digitalWrite(TOASTER_PIN, (activ ? LOW : HIGH));
}

void watering(unsigned long duration)
{

  strdebug = "watering(";
  strdebug += duration;
  strdebug  += ") => ";
  if (duration > 0)
  {
    last_watering = duration;
    if (duration > 3600) duration = 3600; // 1h max
    duration *= 1000;
    
    if (start_watering_at == 0) {
      start_watering_at = millis();
      watering_duration = duration / 1000;
    }
    if (elapsed(start_watering_at) > duration)
    {
        if (on_watering)
          Serial.println("Stop Watering (end)");
        strdebug += "Stop Watering : time off / start: ";
        strdebug += start_watering_at;
        strdebug += "  elapsed : " ;
        strdebug += elapsed(start_watering_at);
        on_watering = false;
        start_watering_at = 0;
        stopToaster();
    } else
    {
        if (!on_watering)
          Serial.println("Start Watering");
        startToaster();
        on_watering = true;
        strdebug += "On watering";
     }
  } else if(on_watering) {
    Serial.println("Not Watering");
    strdebug += "Stop Watering : duration is null";
    stopToaster();
    on_watering = false;
    start_watering_at += 0;
  }
}
void watering()
{
  watering((unsigned long)getTarget());
}
