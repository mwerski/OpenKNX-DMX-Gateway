// Art-Net/sACN -> DMX Gateway mit KNX/IP, XIAO ESP32-S3 auf Hauptplatine v0.2
// WLAN und Bluetooth werden nicht gestartet: Der 5-V-Regler liefert nur 500 mA.

#include <NetworkModule.h>
#include <OpenKNX.h>

#include "dmx_module.h"
#include "dmx_output.h"
#include "pins.h"

void setup() {
  // Zuerst, damit der Bus nach dem Einschalten schnell einen definierten Pegel hat
  if (!DmxOutput::begin(PIN_DMX_TX, PIN_DMX_DIR)) openknxDmxModule.setOutputFault();

  openknx.init(0);
  openknx.addModule(1, openknxDmxModule);
  openknx.addModule(7, openknxNetwork);
  openknx.setup();
}

void loop() { openknx.loop(); }
