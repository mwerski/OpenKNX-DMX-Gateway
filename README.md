# p3 DMX Gateway

Art-Net/sACN und KNX/IP nach DMX512 für das 2TE-Hutschienengehäuse (Hauptplatine v0.2, `hardware/`).

| Ordner | Inhalt |
|---|---|
| `src/`, `include/` | Firmware (XIAO ESP32-S3, OpenKNX) und ETS-Applikation |
| `lib/` | Angepasste Bibliotheken; OpenKNX-Module holt `restore/restore.py` |
| `test/` | Test der Leuchtenlogik am PC |
| `scripts/` | Erstellen der `.knxprod` unter Windows |
| `hardware/` | KiCad-Daten der Haupt- und Frontplatinen |

Der ursprüngliche Arduino-Sketch für den XIAO SAMD21 liegt im Branch `samd21-arduino`,
sein unveränderter Ursprung unter dem Tag `initial-version`.

## Bauen

1. `python3 restore/restore.py` holt die OpenKNX-Bibliotheken in den Versionen aus `dependencies.txt`.
2. `pio run -e release` (oder `develop` mit Debug-Ausgaben), Upload mit `-t upload`.

## ETS

- Quellen: `src/DmxGateway*.xml`. Nach Änderungen die Version in `DmxGateway.conf.xml` erhöhen und
  den Header neu erzeugen:
  `OpenKNXproducer create --Debug -h include/knxprod.h -o "$PWD/src/DmxGateway.knxprod" src/DmxGateway`
- Die `.knxprod` entsteht nur unter Windows mit installierter ETS: `scripts/knxprod-erstellen.ps1`.
- Programmiermodus: RESTART auf der Frontplatine 2 s halten oder BOOT auf dem XIAO drücken.

## Verhalten

- Solange Art-Net/sACN eintrifft, bestimmt es das gesamte Universum. Nach der eingestellten Zeit ohne Daten
  gelten in den Slots der KNX-Leuchten die KNX-Werte, alle anderen Slots halten den letzten Netzwerkwert.
- „DMX-Ausgabe aus“ friert das aktuelle Bild ein. „Alles aus“ setzt alle Slots auf 0.
- Je Leuchte ist der Typ in der ETS wählbar: Dimmer, RGB oder RGBW (Vorgabe). RGBW nutzt wahlweise ein Objekt
  (DPT 251.600) oder RGB und Weiß getrennt. Zwei RGBW-Leuchten hintereinander belegen zum Beispiel die
  Startadressen 1 und 5.
- Je Leuchte laufen Effekte direkt im Gateway: 1 Farbspiel (Moving Colors), 2 Farbkreis, 3 Farbsequenz mit bis zu
  sechs Farben, 4 Kerze, 5 Atmen. „Effekt Start/Stopp“ startet den in der ETS gewählten Effekt, „Effekt wählen“
  (DPT 5.010) einen beliebigen, 0 stoppt. Helligkeit und Dimmen wirken weiter; Ausschalten oder eine neue Farbe
  beenden den Effekt. Art-Net/sACN hat auch vor Effekten Vorrang.
- Die Statusobjekte der Leuchten melden den KNX-Sollwert, nicht den Art-Net-Wert.

## Lizenz

Der eigene Code (Firmware, ETS-Applikation, Skripte) steht unter der [GPL-3.0](LICENSE).
Für Bibliotheken gelten deren eigene Lizenzen:

| Bibliothek | Lizenz |
|---|---|
| `knx`, `OGM-Common`, `OGM-HardwareConfig`, `OFM-Network` | GPL-3.0 |
| `OFM-ConfigTransfer` | AGPL-3.0 |
| `LXDMXEthernet_library`, `U8g2` | BSD, siehe `LICENSE` im jeweiligen Ordner |

Wer die fertige Firmware weitergibt, muss wegen `OFM-ConfigTransfer` auch die Bedingungen der AGPL-3.0 beachten.
