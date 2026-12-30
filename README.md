# DMX-Gateway: ursprüngliche Version für XIAO SAMD21 (Arduino IDE)

Archivierter Stand, die aktuelle Firmware für den XIAO ESP32-S3 liegt im Branch `main`.
Dort befinden sich auch die KiCad-Daten. Der völlig unveränderte Ursprung trägt den Tag `initial-version`.

## Bauen

1. Der Ordner muss `SAMD21-DMX-Master` heißen (Vorgabe der Arduino IDE).
2. Sketchbook-Pfad der Arduino IDE auf diesen Ordner setzen, damit `libraries/` gefunden wird.
3. Board-Paket Seeed SAMD 1.8.3, Board „Seeeduino XIAO“, Option „SERCOM4: None“.

`libraries/LXSAMD21DMX` enthält die nötige Anpassung auf SERCOM4 (D6/D7), siehe Kopf des Sketches.

## Lizenz

Der eigene Code (`SAMD21-DMX-Master.ino`) steht unter der [GPL-3.0](LICENSE).
Für die mitgelieferten Bibliotheken gelten deren eigene Lizenzen:

| Bibliothek | Lizenz |
|---|---|
| `ArduinoUniqueID` | MIT, siehe Dateikopf |
| `Ethernet` | LGPL-2.1 oder neuer, siehe `README.adoc`; `w5100.*` wahlweise GPL-2.0 oder LGPL-2.1 |
| `LXDMXEthernet_library`, `LXSAMD21DMX`, `TaskScheduler`, `U8g2` | BSD, siehe Lizenzdatei im jeweiligen Ordner |
| `PCF8574_library` | MIT, siehe `LICENSE` im Ordner |

Die KiCad-Daten im Branch `main` stehen unter der CERN-OHL-S-2.0.
