// Test der Leuchtenlogik am PC:
//   c++ -std=c++17 -I src test/light_test.cpp src/light.cpp src/effect.cpp -o /tmp/light_test && /tmp/light_test
#include "light.h"

#include <cstdio>
#include <cstring>
#include <initializer_list>

static int failures = 0;
#define CHECK(cond) \
  do { if (!(cond)) { printf("FEHLER Zeile %d: %s\n", __LINE__, #cond); failures++; } } while (0)

// Prueft die Slots ab start; alle uebrigen muessen unberuehrt bleiben.
static bool slotsAre(const Light &l, int start, std::initializer_list<int> want) {
  uint8_t s[512];
  memset(s, 7, sizeof(s));
  l.write(s);
  const int n = want.size();
  for (int i = 0; i < 512; i++)
    if ((i < start - 1 || i >= start - 1 + n) && s[i] != 7) return false;
  int i = start - 1;
  for (int w : want) if (s[i++] != w) return false;
  return true;
}
static void set(Light &l, uint8_t r, uint8_t g, uint8_t b, uint8_t w = 0) { const uint8_t c[4] = {r, g, b, w}; l.setColor(c); }
static bool colorIs(const Light &l, int r, int g, int b, int w) {
  uint8_t c[4]; l.color(c); return c[0] == r && c[1] == g && c[2] == b && c[3] == w;
}

static void run(Light &l, int ms) { for (int t = 0; t < ms; t += 20) l.tick(20); }
static void slots(const Light &l, uint8_t s[4]) { uint8_t all[512] = {0}; l.write(all); memcpy(s, all, 4); }

static void testEffects() {
  Light::Config c; Effect::Config e; uint8_t s[4];
  {  // Farbspiel: Grenzen, Bewegung in beide Haelften, sanfte Schritte, Weiss nur auf Wunsch
    for (bool white : {false, true}) {
      Light l; l.configure(c); e.useWhite = white; e.durationMs = 2000; l.configureEffect(e, 42);
      CHECK(l.startEffect(Effect::MOVING) && l.on()); run(l, 4000);
      int lo[4] = {255, 255, 255, 255}, hi[4] = {0}; uint8_t old[4]; slots(l, old); bool smooth = true, differ = false;
      for (int i = 0; i < 6000; i++) {
        l.tick(20); slots(l, s);
        for (int k = 0; k < 4; k++) {
          if (s[k] < lo[k]) lo[k] = s[k];
          if (s[k] > hi[k]) hi[k] = s[k];
          smooth &= s[k] - old[k] <= 4 && old[k] - s[k] <= 4;
        }
        differ |= s[0] > s[1] + 60;
        memcpy(old, s, 4);
      }
      CHECK(smooth && differ);
      for (int k = 0; k < (white ? 4 : 3); k++) CHECK(lo[k] >= 20 && lo[k] < 60 && hi[k] > 220);
      if (!white) CHECK(hi[3] == 0);
    }
    e = Effect::Config();
  }
  {  // Farbspiel mit festen Grenzen erreicht beide genau
    Light l; l.configure(c); e.randomBorders = false; e.min = 200; e.max = 50; e.durationMs = 1000; l.configureEffect(e, 1);
    l.startEffect(Effect::MOVING); int lo = 255, hi = 0;
    for (int i = 0; i < 200; i++) { l.tick(20); slots(l, s); if (s[0] < lo) lo = s[0]; if (s[0] > hi) hi = s[0]; }
    CHECK(lo == 50 && hi == 200); e = Effect::Config();  // vertauschte Grenzen werden getauscht
  }
  {  // Farbkreis, Versatz, Helligkeit wirkt weiter
    e.durationMs = 6000; Light a, b; a.configure(c); b.configure(c); a.configureEffect(e, 1); e.phase = 50; b.configureEffect(e, 1);
    a.startEffect(Effect::RAINBOW); b.startEffect(Effect::RAINBOW);
    CHECK(slotsAre(a, 1, {255, 0, 0, 0}) && slotsAre(b, 1, {0, 255, 255, 0}));
    run(a, 1000); CHECK(slotsAre(a, 1, {255, 255, 0, 0})); run(a, 1000); CHECK(slotsAre(a, 1, {0, 255, 0, 0}));
    a.setBrightness(100); CHECK(a.effect() == Effect::RAINBOW && slotsAre(a, 1, {0, 100, 0, 0}));
    run(a, 4000); CHECK(slotsAre(a, 1, {100, 0, 0, 0})); e = Effect::Config();
  }
  {  // Farbsequenz: Standzeit, Uebergang, Umlauf
    e.durationMs = 1000; e.holdMs = 2000; e.colorCount = 2;
    const uint8_t colors[2][4] = {{200, 0, 0, 0}, {0, 0, 100, 50}}; memcpy(e.colors, colors, sizeof(colors));
    Light l; l.configure(c); l.configureEffect(e, 1); l.startEffect(Effect::SEQUENCE);
    run(l, 2000); CHECK(slotsAre(l, 1, {200, 0, 0, 0})); run(l, 500); CHECK(slotsAre(l, 1, {100, 0, 50, 25}));
    run(l, 500); CHECK(slotsAre(l, 1, {0, 0, 100, 50})); run(l, 3000); CHECK(slotsAre(l, 1, {200, 0, 0, 0}));
    e = Effect::Config();
  }
  {  // Atmen nutzt die eingestellte Farbe; Kerze bleibt in den Grenzen
    e.min = 0; e.durationMs = 2000; Light l; l.configure(c); l.configureEffect(e, 1); set(l, 0, 200, 0);
    l.startEffect(Effect::BREATHE); CHECK(slotsAre(l, 1, {0, 0, 0, 0})); run(l, 1000); CHECK(slotsAre(l, 1, {0, 200, 0, 0}));
    e.min = 100; l.configureEffect(e, 1); l.setBrightness(255); l.startEffect(Effect::CANDLE); int lo = 255, hi = 0;
    for (int i = 0; i < 5000; i++) { l.tick(20); slots(l, s); if (s[0] < lo) lo = s[0]; if (s[0] > hi) hi = s[0]; }
    CHECK(lo >= 100 && lo < 140 && hi > 240 && s[1] < s[0] && s[3] == 0); e = Effect::Config();
  }
  {  // Ende: aus oder vorheriger Zustand; Aus und Farbe beenden den Effekt
    for (bool off : {true, false}) {
      c.offAfterEffect = off; Light l; l.configure(c); l.configureEffect(e, 1); set(l, 10, 20, 30, 40);
      l.startEffect(Effect::RAINBOW); run(l, 500); l.startEffect(Effect::CANDLE); l.stopEffect();
      CHECK(l.on() == !off && l.effect() == Effect::NONE);
      if (!off) CHECK(slotsAre(l, 1, {10, 20, 30, 40}));
      l.switchTo(false); l.startEffect(Effect::RAINBOW); CHECK(l.on()); l.stopEffect(); CHECK(!l.on() && slotsAre(l, 1, {0, 0, 0, 0}));
      l.startEffect(Effect::RAINBOW); l.switchTo(false); CHECK(l.effect() == Effect::NONE && slotsAre(l, 1, {0, 0, 0, 0}));
      l.startEffect(Effect::RAINBOW); set(l, 1, 2, 3, 4); CHECK(l.effect() == Effect::NONE && slotsAre(l, 1, {1, 2, 3, 4}));
      l.startEffect(Effect::RAINBOW); l.offNow(); run(l, 100); CHECK(l.effect() == Effect::NONE && slotsAre(l, 1, {0, 0, 0, 0}));
    }
    c = Light::Config();
  }
  {  // Start und Ende blenden ueber
    c.fadeMs = 1000; Light l; l.configure(c); l.configureEffect(e, 1); l.startEffect(Effect::RAINBOW);
    CHECK(slotsAre(l, 1, {0, 0, 0, 0})); run(l, 500); slots(l, s); CHECK(s[0] > 120 && s[0] < 135);
    run(l, 600); slots(l, s); CHECK(s[0] == 255); l.stopEffect(); run(l, 500); slots(l, s); CHECK(s[0] > 120 && s[0] < 135);
    run(l, 600); CHECK(slotsAre(l, 1, {0, 0, 0, 0})); c = Light::Config();
  }
  {  // Atmen mit Zufallsfarben: je Atemzug eine deutlich andere Farbe, ohne Sprung auch bei hohem Minimalwert
    e.min = 100; e.durationMs = 4000; Light l; l.configure(c); l.configureEffect(e, 7); l.startEffect(Effect::BREATHE_RANDOM);
    uint8_t old[4], peak[4] = {0}; slots(l, old); bool smooth = true, changed = true;
    for (int i = 1; i <= 200 * 50; i++) {
      l.tick(20); slots(l, s);
      for (int k = 0; k < 4; k++) smooth &= s[k] - old[k] <= 6 && old[k] - s[k] <= 6;
      memcpy(old, s, 4);
      if (i % 200 == 100) {
        int d = 0, top = 0;
        for (int k = 0; k < 3; k++) { d += s[k] > peak[k] ? s[k] - peak[k] : peak[k] - s[k]; if (s[k] > top) top = s[k]; }
        changed &= d >= 250 && top == 255 && s[3] == 0; memcpy(peak, s, 4);
      }
    }
    CHECK(smooth && changed); e = Effect::Config();
  }
  {  // Atmen mit Farbfolge
    e.min = 0; e.durationMs = 2000; Light l; l.configure(c); l.configureEffect(e, 1); l.startEffect(Effect::BREATHE_SEQUENCE);
    run(l, 1000); CHECK(slotsAre(l, 1, {255, 0, 0, 0})); run(l, 1000); CHECK(slotsAre(l, 1, {0, 0, 0, 0}));
    run(l, 1000); CHECK(slotsAre(l, 1, {0, 255, 0, 0})); run(l, 2000); CHECK(slotsAre(l, 1, {0, 0, 255, 0}));
    run(l, 2000); CHECK(slotsAre(l, 1, {255, 0, 0, 0})); e = Effect::Config();
  }
  {  // Zufallsfarben: Standzeit, danach weicher Uebergang zu einer anderen Farbe
    e.durationMs = 1000; e.holdMs = 1000; Light l; l.configure(c); l.configureEffect(e, 3); l.startEffect(Effect::RANDOM_COLORS);
    uint8_t a[4], b[4]; bool ok = true;
    for (int n = 0; n < 100; n++) {
      slots(l, a); run(l, 1000); slots(l, b); ok &= memcmp(a, b, 4) == 0;
      for (int i = 0; i < 50; i++) { slots(l, b); l.tick(20); slots(l, s); for (int k = 0; k < 4; k++) ok &= s[k] - b[k] <= 7 && b[k] - s[k] <= 7; }
      ok &= memcmp(a, s, 4) != 0;
    }
    CHECK(ok); e = Effect::Config();
  }
  {  // Kaminfeuer: in den Grenzen, rot ueberwiegt, kein Weiss
    e.min = 80; e.max = 200; Light l; l.configure(c); l.configureEffect(e, 5); l.startEffect(Effect::FIRE); int lo = 255, hi = 0; bool ok = true;
    for (int i = 0; i < 5000; i++) { l.tick(20); slots(l, s); if (s[0] < lo) lo = s[0]; if (s[0] > hi) hi = s[0]; ok &= s[0] > s[1] && s[1] > s[2] && s[3] == 0; }
    CHECK(ok && lo >= 80 && lo < 95 && hi <= 200 && hi > 185); e = Effect::Config();
  }
  {  // Gewitter: Grundpegel, Blitze, hoechstens drei je Sekunde auch bei kuerzester Dauer
    for (int duration : {1, 1000, 10000}) {
      e.durationMs = duration; Light l; l.configure(c); l.configureEffect(e, 9); l.startEffect(Effect::LIGHTNING);
      int lo = 255, hi = 0, count = 0, last = -1000; bool ok = true; uint8_t old = 255;
      for (int i = 0; i < 30000; i++) {
        l.tick(20); slots(l, s); if (s[2] < lo) lo = s[2]; if (s[2] > hi) hi = s[2];
        if (s[2] > old) { ok &= (i - last) * 20 >= 400; last = i; count++; }
        old = s[2];
      }
      CHECK(ok && lo >= 20 && lo < 40 && hi > 240 && count > 30);
    }
    e = Effect::Config();
  }
  {  // Sonnenaufgang: stetig heller, ohne Versatz, bleibt am Ende stehen; auch als Dimmer
    for (Light::Type type : {Light::RGBW, Light::DIMMER}) {
      c.type = type; e.durationMs = 60000; e.phase = 50; Light l; l.configure(c); l.configureEffect(e, 1); l.startEffect(Effect::SUNRISE);
      slots(l, s); CHECK(s[0] == 3); bool rising = true; uint8_t old[4]; memcpy(old, s, 4);
      for (int i = 0; i < 3000; i++) { l.tick(20); slots(l, s); for (int k = 0; k < 4; k++) rising &= s[k] >= old[k]; memcpy(old, s, 4); }
      CHECK(rising); run(l, 30000);
      if (type == Light::RGBW) CHECK(slotsAre(l, 1, {255, 170, 70, 255})); else CHECK(slotsAre(l, 1, {255}));
      CHECK(l.effect() == Effect::SUNRISE);
    }
    e = Effect::Config(); c = Light::Config();
  }
  {  // Dimmer: keine Farbeffekte; unbekannte Nummern aendern nichts
    c.type = Light::DIMMER; Light l; l.configure(c); l.configureEffect(e, 1);
    CHECK(!l.startEffect(Effect::RAINBOW) && !l.startEffect(Effect::SEQUENCE) && !l.startEffect(6) && !l.startEffect(7) && !l.startEffect(8) && !l.startEffect(12) && !l.startEffect(255) && !l.on());
    CHECK(l.startEffect(Effect::BREATHE)); run(l, 5000); CHECK(slotsAre(l, 1, {255}));
  }
}

int main() {
  testEffects();
  Light::Config c;
  {  // Zwei RGBW-Leuchten hintereinander; erstes Einschalten nur Weiss
    Light a, b; a.configure(c); c.start = 5; b.configure(c); c.start = 1;
    CHECK(slotsAre(a, 1, {0, 0, 0, 0}));
    a.switchTo(true); CHECK(slotsAre(a, 1, {0, 0, 0, 255}));
    set(b, 10, 20, 30, 40); CHECK(slotsAre(b, 5, {10, 20, 30, 40}));
  }
  {  // Schalten, Helligkeit merken
    Light l; l.configure(c); l.switchTo(true);
    l.setBrightness(128); CHECK(l.brightness() == 128 && slotsAre(l, 1, {0, 0, 0, 128}));
    l.switchTo(false); CHECK(l.brightness() == 0 && slotsAre(l, 1, {0, 0, 0, 0}));
    l.switchTo(true); CHECK(l.brightness() == 128);
    l.setBrightness(0); CHECK(!l.on()); l.switchTo(true); CHECK(l.brightness() == 128);
  }
  {  // Einschalten mit 100 %, erneutes Ein aendert nichts
    c.onFull = true; Light l; l.configure(c); c.onFull = false;
    l.setBrightness(50); l.switchTo(true); CHECK(l.brightness() == 50);
    l.switchTo(false); l.switchTo(true); CHECK(l.brightness() == 255);
  }
  {  // Farbstatus kommt exakt zurueck; Schwarz = aus, Farbe bleibt gemerkt
    Light l; l.configure(c); bool ok = true;
    for (int r = 0; r < 256; r += 15) for (int g = 0; g < 256; g += 17) for (int b = 0; b < 256; b += 5)
      for (int w = 1; w < 256; w += 2) { set(l, r, g, b, w); ok &= colorIs(l, r, g, b, w); }
    CHECK(ok);
    set(l, 200, 100, 0, 50); set(l, 0, 0, 0, 0); CHECK(!l.on() && colorIs(l, 0, 0, 0, 0));
    l.switchTo(true); CHECK(colorIs(l, 200, 100, 0, 50));
    l.setBrightness(100); CHECK(colorIs(l, 100, 50, 0, 25));
  }
  {  // RGB: drei Slots, W ignoriert, erstes Einschalten weiss gemischt
    c.type = Light::RGB; Light l; l.configure(c); l.switchTo(true); CHECK(slotsAre(l, 1, {255, 255, 255}));
    set(l, 1, 2, 3, 200); CHECK(slotsAre(l, 1, {1, 2, 3}) && l.brightness() == 3 && colorIs(l, 1, 2, 3, 0));
    set(l, 0, 0, 0, 200); CHECK(!l.on());
  }
  {  // Dimmer: ein Slot, Farbreihenfolge ohne Wirkung
    c.type = Light::DIMMER; c.order = 5; Light l; l.configure(c); c.order = 0;
    l.setBrightness(77); CHECK(slotsAre(l, 1, {77}));
  }
  {  // Farbreihenfolge, Weiss immer zuletzt
    c.type = Light::RGBW;
    const int want[6][3] = {{30,20,10},{30,10,20},{20,30,10},{20,10,30},{10,30,20},{10,20,30}};
    for (int o = 0; o < 6; o++) {
      c.order = o; Light l; l.configure(c); set(l, 30, 20, 10, 5);
      CHECK(slotsAre(l, 1, {want[o][0], want[o][1], want[o][2], 5}));
    }
    c.order = 0;
  }
  {  // Letzte gueltige Adresse je Typ, danach keine Ausgabe
    const Light::Type types[] = {Light::DIMMER, Light::RGB, Light::RGBW}; const int last[] = {512, 510, 509};
    for (int t = 0; t < 3; t++) for (int start : {0, last[t], last[t] + 1}) {
      c.type = types[t]; c.start = start; Light l; l.configure(c); l.switchTo(true);
      uint8_t s[512]; memset(s, 7, sizeof(s)); l.write(s); bool touched = false;
      for (uint8_t v : s) touched |= v != 7;
      CHECK(touched == (start == last[t]) && l.addressValid() == touched);
    }
    c.start = 1; c.type = Light::RGBW;
  }
  {  // Ueberblenden, auch mit Richtungswechsel
    c.fadeMs = 1000; Light l; l.configure(c); l.switchTo(true);
    CHECK(slotsAre(l, 1, {0, 0, 0, 0})); l.tick(500); CHECK(slotsAre(l, 1, {0, 0, 0, 128}));
    l.switchTo(false); l.tick(500); CHECK(slotsAre(l, 1, {0, 0, 0, 64}));
    l.tick(600); CHECK(slotsAre(l, 1, {0, 0, 0, 0}));
    l.switchTo(true); l.offNow(); l.tick(5000); CHECK(slotsAre(l, 1, {0, 0, 0, 0}));
    c.fadeMs = 0;
  }
  {  // Relatives Dimmen: 4 s fuer 0 bis 100 %
    Light l; l.configure(c); l.dim(false, 1); CHECK(!l.on());
    l.dim(true, 1); CHECK(l.on() && l.dimming());
    for (int i = 0; i < 100; i++) l.tick(20);
    CHECK(l.brightness() > 125 && l.brightness() < 131);
    l.dim(true, 0); CHECK(!l.dimming()); const int b = l.brightness(); l.tick(1000); CHECK(l.brightness() == b);
    l.dim(false, 1); for (int i = 0; i < 300; i++) l.tick(20);
    CHECK(l.on() && l.brightness() == 1 && !l.dimming());  // Abdimmen schaltet nicht aus
    l.setBrightness(100); l.dim(true, 3); for (int i = 0; i < 300; i++) l.tick(20);
    CHECK(l.brightness() == 164);  // 25 %
  }
  {  // Anzeigefarbe: jede Farbreihenfolge, Weissanteil, Dimmer, Netzwerkwerte, ungueltige Adresse
    uint8_t s[512] = {0}, p[3];
    auto is = [&](const Light &l, int r, int g, int b) { l.preview(s, p); return p[0] == r && p[1] == g && p[2] == b; };
    c = Light::Config(); c.start = 10;
    for (int o = 0; o < 6; o++) { c.order = o; Light l; l.configure(c); set(l, 30, 20, 10); l.write(s); CHECK(is(l, 30, 20, 10)); }
    c.order = 0; Light l; l.configure(c);
    set(l, 0, 0, 0, 255); l.write(s); CHECK(is(l, 255, 170, 90));
    set(l, 255, 0, 0, 255); l.write(s); l.preview(s, p); CHECK(p[0] == 255 && p[1] == 85 && p[2] == 45);
    s[9] = 1; s[10] = 2; s[11] = 3; s[12] = 0; CHECK(is(l, 1, 2, 3));  // zaehlt, was ausgegeben wird
    c.type = Light::RGB; Light r; r.configure(c); s[12] = 200; CHECK(is(r, 1, 2, 3));  // fremder Slot dahinter
    c.type = Light::DIMMER; Light d; d.configure(c); s[9] = 255; CHECK(is(d, 255, 170, 90)); s[9] = 0; CHECK(is(d, 0, 0, 0));
    c.type = Light::RGBW; c.start = 510; Light x; x.configure(c); s[509] = 255; CHECK(is(x, 0, 0, 0));
    c = Light::Config();
  }
  if (failures) printf("%d Fehler\n", failures); else printf("Alle Tests bestanden\n");
  return failures != 0;
}
