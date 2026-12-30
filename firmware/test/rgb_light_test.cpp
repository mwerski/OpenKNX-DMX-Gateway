// Test der Leuchtenlogik am PC:
//   c++ -std=c++17 -I firmware/src firmware/test/rgb_light_test.cpp firmware/src/rgb_light.cpp -o /tmp/t && /tmp/t
#include "rgb_light.h"

#include <cstdio>
#include <cstring>

static int failures = 0;
#define CHECK(cond) \
  do { if (!(cond)) { printf("FEHLER Zeile %d: %s\n", __LINE__, #cond); failures++; } } while (0)

static bool slotsAre(const RgbLight &l, int start, int a, int b, int c) {
  uint8_t s[512];
  memset(s, 7, sizeof(s));
  l.write(s);
  for (int i = 0; i < 512; i++)
    if ((i < start - 1 || i > start + 1) && s[i] != 7) return false;  // fremde Slots unberuehrt
  return s[start - 1] == a && s[start] == b && s[start + 1] == c;
}

int main() {
  RgbLight::Config c;
  {  // Schalten, Helligkeit merken
    RgbLight l; l.configure(c);
    CHECK(slotsAre(l, 1, 0, 0, 0));
    l.switchTo(true); CHECK(slotsAre(l, 1, 255, 255, 255));
    l.setBrightness(128); CHECK(l.brightness() == 128);
    l.switchTo(false); CHECK(l.brightness() == 0); CHECK(slotsAre(l, 1, 0, 0, 0));
    l.switchTo(true); CHECK(l.brightness() == 128);
    l.setBrightness(0); CHECK(!l.on());
    l.switchTo(true); CHECK(l.brightness() == 128);
  }
  {  // Einschalten mit 100 %, erneutes Ein aendert nichts
    c.onFull = true; RgbLight l; l.configure(c); c.onFull = false;
    l.setBrightness(50); l.switchTo(true); CHECK(l.brightness() == 50);
    l.switchTo(false); l.switchTo(true); CHECK(l.brightness() == 255);
  }
  {  // Farbe und Status exakt zurueck, Schwarz = aus, Farbe bleibt gemerkt
    RgbLight l; l.configure(c); uint8_t rgb[3];
    for (int r = 0; r < 256; r += 5) for (int g = 0; g < 256; g += 15) for (int b = 1; b < 256; b += 2) {
      l.setColor(r, g, b); l.color(rgb);
      if (rgb[0] != r || rgb[1] != g || rgb[2] != b) { CHECK(!"Farbstatus weicht ab"); r = g = 999; break; }
    }
    l.setColor(200, 100, 0); l.setColor(0, 0, 0); CHECK(!l.on());
    l.switchTo(true); l.color(rgb); CHECK(rgb[0] == 200 && rgb[1] == 100 && rgb[2] == 0);
    l.setBrightness(100); l.color(rgb); CHECK(rgb[0] == 100 && rgb[1] == 50 && rgb[2] == 0);
  }
  {  // Farbreihenfolge und Randadressen
    const int want[6][3] = {{30,20,10},{30,10,20},{20,30,10},{20,10,30},{10,30,20},{10,20,30}};
    for (int o = 0; o < 6; o++) {
      c.order = o; c.start = 510; RgbLight l; l.configure(c); l.setColor(30, 20, 10);
      CHECK(slotsAre(l, 510, want[o][0], want[o][1], want[o][2]));
    }
    c.order = 0; c.start = 511; RgbLight l; l.configure(c); l.switchTo(true);
    uint8_t s[512] = {0}; l.write(s); for (int i = 0; i < 512; i++) CHECK(s[i] == 0);
    c.start = 0; l.configure(c); l.write(s); for (int i = 0; i < 512; i++) CHECK(s[i] == 0);
    c.start = 1;
  }
  {  // Ueberblenden, auch mit Richtungswechsel
    c.fadeMs = 1000; RgbLight l; l.configure(c); l.switchTo(true);
    CHECK(slotsAre(l, 1, 0, 0, 0)); l.tick(500); CHECK(slotsAre(l, 1, 128, 128, 128));
    l.switchTo(false); l.tick(500); CHECK(slotsAre(l, 1, 64, 64, 64));
    l.tick(600); CHECK(slotsAre(l, 1, 0, 0, 0));
    l.switchTo(true); l.offNow(); CHECK(slotsAre(l, 1, 0, 0, 0)); l.tick(5000); CHECK(slotsAre(l, 1, 0, 0, 0));
    c.fadeMs = 0;
  }
  {  // Relatives Dimmen: 4 s fuer 0 bis 100 %
    RgbLight l; l.configure(c); l.dim(false, 1); CHECK(!l.on());
    l.dim(true, 1); CHECK(l.on() && l.dimming());
    for (int i = 0; i < 100; i++) l.tick(20);
    CHECK(l.brightness() > 125 && l.brightness() < 131);
    l.dim(true, 0); CHECK(!l.dimming()); const int b = l.brightness(); l.tick(1000); CHECK(l.brightness() == b);
    l.dim(false, 1); for (int i = 0; i < 300; i++) l.tick(20);
    CHECK(l.on() && l.brightness() == 1 && !l.dimming());  // Abdimmen schaltet nicht aus
    l.setBrightness(100); l.dim(true, 3); for (int i = 0; i < 300; i++) l.tick(20);
    CHECK(l.brightness() == 164);  // 25 %
  }
  printf(failures ? "%d Fehler\n" : "Alle Tests bestanden\n", failures);
  return failures != 0;
}
