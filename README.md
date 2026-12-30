# DMX-Gateway

Art-Net/sACN und KNX/IP nach DMX512 für das 2TE-Hutschienengehäuse (Hauptplatine v0.2, `hardware/`).

| Ordner | Inhalt |
|---|---|
| `firmware/`, `include/`, `lib/`, `platformio.ini` | Aktuelle Firmware: XIAO ESP32-S3 mit OpenKNX |
| `SAMD21-DMX-Master.ino`, `libraries/` | Ursprünglicher Arduino-Sketch für XIAO SAMD21 (Tag `initial-version`) |

## Bauen

1. `python3 restore/restore.py` holt die OpenKNX-Bibliotheken in den Versionen aus `dependencies.txt`.
2. `pio run -e release` (oder `develop` mit Debug-Ausgaben), Upload mit `-t upload`.

## ETS

- Quellen: `firmware/src/DmxGateway*.xml`. Nach Änderungen die Version in `DmxGateway.conf.xml` erhöhen und
  den Header neu erzeugen:
  `OpenKNXproducer create --Debug -h include/knxprod.h -o "$PWD/firmware/src/DmxGateway.knxprod" firmware/src/DmxGateway`
- Die `.knxprod` entsteht nur unter Windows mit installierter ETS: `scripts/knxprod-erstellen.ps1`.
- Programmiermodus: RESTART auf der Frontplatine 2 s halten oder BOOT auf dem XIAO drücken.

## Verhalten

- Solange Art-Net/sACN eintrifft, bestimmt es das gesamte Universum. Nach der eingestellten Zeit ohne Daten
  gelten in den Slots der KNX-Leuchten die KNX-Werte, alle anderen Slots halten den letzten Netzwerkwert.
- „DMX-Ausgabe aus“ friert das aktuelle Bild ein. „Alles aus“ setzt alle Slots auf 0.
- Die Statusobjekte der Leuchten melden den KNX-Sollwert, nicht den Art-Net-Wert.

## Arduino-Sketch

Sketchbook-Pfad der Arduino IDE auf diesen Ordner setzen, Board Seeeduino XIAO (Seeed SAMD 1.8.3),
Option „SERCOM4: None“.
