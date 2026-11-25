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

float getTarget()
{
  bool found = false;
  int h = timezone.hour();
  int m = timezone.minute();
  Serial.printf("get target for %d:%d\n", h, m);
  // strdebug = "<div>getTarget h=" + String(h) +":"+ String(m) + "</div>";

  float last = 0.0;
  float target = 0.0;
  for (int i = 0; i < 10; i++)
  {
    // strdebug += "<div>" + String(i) + "</div>";

    if (myconf.programs[i].hour >= 0)
    {
      //Serial.printf("programs[%d].hour = %d\n", i, myconf.programs[i].hour);
      last = myconf.programs[i].temp;
      // strdebug += "<div>last:" + String(last) + "</div>";

      if (
        myconf.programs[i].hour < h ||
        (myconf.programs[i].hour == h &&
         myconf.programs[i].minute <= m))
      {
        // strdebug += "<div>match ! " + String(i) + " hour : " + String(myconf.programs[i].hour) + "</div>";
        last = myconf.programs[i].temp;
        target = last;
        found = true;
        //Serial.printf("last = %f  // target = %f \n", last, target);
      } // else strdebug += "<div>NOT MATCH ! " + String(i) + " hour : " + String(myconf.programs[i].hour) + ":" +String(myconf.programs[i].minute) + "</div>";
    }
  }
  //strdebug += "<div> out target = "+ String(target)+ "</div>";
  //strdebug += "<div> out last = "+ String(last)+ "</div>";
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
