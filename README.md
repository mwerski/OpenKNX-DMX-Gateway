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

## Firmware erstellen

Alle Befehle laufen im Projektverzeichnis (Ordner mit `platformio.ini`), sofern nichts anderes angegeben ist.

| Schritt | Wann | Wo |
|---|---|---|
| 1. Voraussetzungen installieren | einmalig | macOS, Linux, Windows |
| 2. `restore/restore.py` | nach dem Klonen und nach Änderungen an `dependencies.txt` oder `restore/patches/` | macOS, Linux, Windows |
| 3. `include/knxprod.h` erzeugen | nur nach Änderungen an `src/DmxGateway*.xml` | macOS, Linux, Windows |
| 4. Test der Leuchtenlogik | nach Änderungen an `src/light.*` oder `src/effect.*` | Rechner mit C++17-Compiler |
| 5. `pio run` | nach jeder Änderung an der Firmware | macOS, Linux, Windows |
| 6. Firmware übertragen | nach dem Bauen | Rechner mit USB-Verbindung zum XIAO |
| 7. `scripts/knxprod-erstellen.ps1` | wenn die ETS eine neue Applikation braucht | nur Windows mit ETS |

Wer die ETS-Applikation nicht ändert, braucht für die Firmware nur die Schritte 1, 2, 5 und 6:
`include/knxprod.h` liegt bereits im Repository.

### 1. Voraussetzungen

- Git und Python 3
- PlatformIO: in VS Code die empfohlene Erweiterung `pioarduino.pioarduino-ide` oder PlatformIO Core (`pio`)
- Nur für die Schritte 3 und 7: [OpenKNXproducer](https://github.com/OpenKNX/OpenKNXproducer/releases)
- Nur für Schritt 7: Windows mit ETS 5 oder 6

```bash
git clone https://github.com/mwerski/OpenKNX-DMX-Gateway.git
cd OpenKNX-DMX-Gateway
```

### 2. Bibliotheken holen

```bash
python3 restore/restore.py
```

Unter Windows: `python restore\restore.py`

Das Skript klont die OpenKNX-Bibliotheken in den Versionen aus `dependencies.txt` nach `lib/` und wendet die
Patches aus `restore/patches/` an. Es lässt sich beliebig oft ausführen. Es muss **vor** dem ersten Build laufen,
weil `platformio.ini` Einstellungen aus `lib/OGM-Common` einbindet.

### 3. Header der ETS-Applikation erzeugen

Nur nach Änderungen an `src/DmxGateway*.xml`:

1. In `src/DmxGateway.conf.xml` `%DMX_ApplicationVersion%` erhöhen und die bisherige Version in
   `%DMX_ReplacesVersions%` ergänzen.
2. Header erzeugen (macOS, Linux):

   ```bash
   OpenKNXproducer create --Debug -h include/knxprod.h -o "$PWD/src/DmxGateway.knxprod" src/DmxGateway
   ```

   Ohne installierte ETS endet die Ausgabe mit `No ETS found, skipped knxprod creation!`. Das ist in Ordnung,
   der Header wird trotzdem aktualisiert. Unter Windows erledigt Schritt 7 dies mit; ihn dann vor Schritt 5 ausführen.
3. Den geänderten Header `include/knxprod.h` mit einchecken.

### 4. Leuchtenlogik testen

```bash
c++ -std=c++17 -I src test/light_test.cpp src/light.cpp src/effect.cpp -o /tmp/light_test && /tmp/light_test
```

Erwartete Ausgabe: `Alle Tests bestanden`

### 5. Bauen

```bash
pio run -e release    # für den Betrieb
pio run -e develop    # mit Debug-Ausgaben
```

Der erste Build lädt zusätzlich die ESP32-Plattform herunter und dauert entsprechend länger. Ergebnis in
`.pio/build/release/` beziehungsweise `.pio/build/develop/`:

- `firmware.bin`: nur die Anwendung (Adresse `0x10000`)
- `firmware.factory.bin`: vollständiges Abbild mit Bootloader und Partitionstabelle (Adresse `0x0`)

### 6. Übertragen

XIAO per USB-C anschließen, dann:

```bash
pio run -e release -t upload
pio device monitor    # optional: serielle Ausgaben, 115200 Baud
```

Findet der Upload den XIAO nicht: BOOT gedrückt halten, USB neu verbinden, BOOT loslassen und den Upload wiederholen.

### 7. ETS-Applikation (`.knxprod`) erstellen

Unter Windows mit installierter ETS, nach Schritt 2:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\knxprod-erstellen.ps1
```

- Das Skript erwartet `OpenKNXproducer.exe` in `%USERPROFILE%\bin`. Einen anderen Pfad nimmt die Umgebungsvariable
  `OPENKNXPRODUCER` auf.
- Ergebnis: `release\DmxGateway-<Version>.knxprod`. Diese Datei in den Katalog der ETS importieren.
- Das Skript schreibt auch `include\knxprod.h`. Firmware und `.knxprod` müssen aus demselben Stand stammen; nach
  Änderungen an den XML-Dateien deshalb die Firmware neu bauen und übertragen.

### Inbetriebnahme

Programmiermodus zum Vergeben der physikalischen Adresse: RESTART auf der Frontplatine 2 s halten, bei der
Frontplatine v0.3 PROG kurz drücken, oder BOOT auf dem XIAO drücken.

## Verhalten

- Solange Art-Net/sACN eintrifft, bestimmt es das gesamte Universum. Nach der eingestellten Zeit ohne Daten
  gelten in den Slots der KNX-Leuchten die KNX-Werte, alle anderen Slots halten den letzten Netzwerkwert.
- „DMX-Ausgabe aus“ friert das aktuelle Bild ein. „Alles aus“ setzt alle Slots auf 0.
- Je Leuchte ist der Typ in der ETS wählbar: Dimmer, RGB oder RGBW (Vorgabe). RGBW nutzt wahlweise ein Objekt
  (DPT 251.600) oder RGB und Weiß getrennt. Zwei RGBW-Leuchten hintereinander belegen zum Beispiel die
  Startadressen 1 und 5.
- Je Leuchte laufen Effekte direkt im Gateway: 1 Farbspiel (Moving Colors), 2 Farbkreis, 3 Farbsequenz mit bis zu
  sechs Farben, 4 Kerze, 5 Atmen, 6 Atmen mit Zufallsfarben (neue Farbe je Atemzug), 7 Atmen mit Farbfolge (Farben
  der Farbsequenz), 8 Zufallsfarben, 9 Kaminfeuer, 10 Gewitter, 11 Sonnenaufgang (läuft einmal und bleibt dann
  hell). Dimmer unterstützen 1, 4, 5, 9, 10 und 11. „Effekt Start/Stopp“ startet den in der ETS gewählten Effekt, „Effekt wählen“
  (DPT 5.010) einen beliebigen, 0 stoppt. Helligkeit und Dimmen wirken weiter; Ausschalten oder eine neue Farbe
  beenden den Effekt. Art-Net/sACN hat auch vor Effekten Vorrang.
- Zwei WS2812 auf der Frontplatine v0.3 (Datenleitung an J3 Pin 5) zeigen die Farbe der Leuchten 1 und 2, so wie
  sie auf dem DMX-Bus ausgegeben wird, also auch bei Effekten und Art-Net/sACN. Weißanteil und Dimmer erscheinen
  warmweiß. Die maximale Helligkeit ist in der ETS einstellbar (Vorgabe 60 %, 0 % schaltet die LEDs ab).
- Die Statusobjekte der Leuchten melden den KNX-Sollwert, nicht den Art-Net-Wert.

### Frontplatine v0.3

In `platformio.ini` das Build-Flag `FRONT_PANEL_V03` aktivieren (Semikolon entfernen). **Nicht** bei den bisherigen
Frontplatinen: Sie sind anders belegt, und der INT-Ausgang des PCF8574 liegt dort auf der Datenleitung der WS2812.

| PCF8574 | Bauteil | Funktion |
|---|---|---|
| P0 | LED NET | leuchtet bei Netzwerkverbindung, wird bei Art-Net/sACN-Empfang kurz dunkel |
| P1 | LED DMX | leuchtet, solange die DMX-Ausgabe aktiv ist; aus, wenn das Bild eingefroren ist |
| P2 | LED PROG | KNX-Programmiermodus |
| P4 | Taster LICHT | Licht aus und wieder an. „Aus“ gilt auch gegenüber Art-Net/sACN, bis LICHT erneut gedrückt wird oder, ohne Netzwerkdaten, KNX eine Leuchte einschaltet |
| P5 | Taster ANZEIGE | blättert: IP-Adresse, Protokoll und Universum, Ausgabe und Quelle, KNX-Adresse |
| P6 | Taster PROG | kurz: Programmiermodus ein/aus, 5 s halten: Neustart |

Bei dunklem Display weckt der erste Tastendruck nur das Display.

## Lizenz

Der eigene Code (Firmware, ETS-Applikation, Skripte) steht unter der [GPL-3.0](LICENSE).
Die Hardware-Daten in `hardware/` stehen unter der [CERN-OHL-S-2.0](hardware/LICENSE).
Für Bibliotheken gelten deren eigene Lizenzen:

| Bibliothek | Lizenz |
|---|---|
| `knx`, `OGM-Common`, `OGM-HardwareConfig`, `OFM-Network` | GPL-3.0 |
| `OFM-ConfigTransfer` | AGPL-3.0 |
| `LXDMXEthernet_library`, `U8g2` | BSD, siehe `LICENSE` im jeweiligen Ordner |

Wer die fertige Firmware weitergibt, muss wegen `OFM-ConfigTransfer` auch die Bedingungen der AGPL-3.0 beachten.
