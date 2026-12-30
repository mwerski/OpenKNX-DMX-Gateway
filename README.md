# DMX-Gateway: ursprüngliche Version für XIAO SAMD21 (Arduino IDE)

Archivierter Stand, die aktuelle Firmware für den XIAO ESP32-S3 liegt im Branch `main`.
Dort befinden sich auch die KiCad-Daten. Der völlig unveränderte Ursprung trägt den Tag `initial-version`.

## Bauen

1. Der Ordner muss `SAMD21-DMX-Master` heißen (Vorgabe der Arduino IDE).
2. Sketchbook-Pfad der Arduino IDE auf diesen Ordner setzen, damit `libraries/` gefunden wird.
3. Board-Paket Seeed SAMD 1.8.3, Board „Seeeduino XIAO“, Option „SERCOM4: None“.

`libraries/LXSAMD21DMX` enthält die nötige Anpassung auf SERCOM4 (D6/D7), siehe Kopf des Sketches.
