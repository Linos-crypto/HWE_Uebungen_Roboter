# HWE Roboter – Prüfdokumentation

**Projektgruppe:** Felix Mähr und Linus Kimpfler · HTL Rankweil · Hardwareentwicklung  
**Prüfdatum:** 10. Dezember 2026  
**Prüfobjekt:** Aufgebauter Prototyp der Robotersteuerplatine (ursprünglicher BMI323-SPI-Anschluss)  
**Prüfstatus:** Funktionsprüfung erfolgreich, mit Ausnahme des BMI323  
**Dokumentationsgrundlage:** Ausgefüllte Projekt-Checkliste; Bestätigung von Felix Mähr, dass alle Prüfpunkte außer dem BMI323 erfolgreich waren. Einzelne Messwerte wurden nicht übermittelt.

## 1. Zusammenfassung

Die Steuerplatine wurde in Betrieb genommen und die Prüfpunkte der Checkliste wurden abgearbeitet. Die Versorgung, Mikrocontrollerprogrammierung, das OLED-Display, die Taster, Motoransteuerung, UART-Schnittstelle, Mechanik und das Fahrverhalten wurden laut Rückmeldung erfolgreich überprüft.

Der BMI323 ist derzeit nicht funktionsfähig, da seine SPI-Leitungen am aufgebauten Prototyp getrennt wurden. Der Sensor hatte zuvor die ISP-Programmierung gestört. Geplant ist, ihn entweder durch zusätzliche Leitungen nachträglich an den vorhandenen I²C-Bus anzuschließen oder eine neue Platine mit dem bereits überarbeiteten I²C-Entwurf zu bestellen.

| Prüfbereich | Ergebnis |
| --- | --- |
| Sichtprüfung und Bestückung | Bestanden |
| Spannungsversorgung | Bestanden |
| Mikrocontroller, ISP und Debug-LED | Bestanden |
| I²C-Bus mit OLED | Bestanden |
| OLED-Display | Bestanden |
| BMI323-Bewegungssensor | **Offen – derzeit nicht funktionsfähig** |
| Taster | Bestanden |
| Motortreiber und Motoren | Bestanden |
| UART | Bestanden |
| Mechanik | Bestanden |
| Fahrverhalten | Bestanden |
| KiCad und Dokumentation | Geprüft; Veröffentlichung des neuen Prüfberichts auf GitHub noch offen |

> Die Bewertung „Bestanden“ beruht auf der Rückmeldung der Projektgruppe zur ausgefüllten Checkliste. Sie ersetzt keine zahlenmäßigen Messprotokolle, keine erneute Prüfung und keine Freigabe der geänderten Platinenrevision. Die gemeinsame I²C-Funktion mit dem BMI323 ist noch nicht nachgewiesen.

## 2. Detaillierte Prüfergebnisse

### 2.1 Sichtprüfung und Bestückung

- [x] Bauteile vollständig bestückt; Bauteilwerte und Positionen kontrolliert.
- [x] Einbaurichtung der ICs und LED geprüft.
- [x] Lötstellen, mögliche Lötbrücken und Leiterbahnen geprüft.
- [x] Steckverbinder, Thermalpads und Befestigung kontrolliert.

**Ergebnis:** Bestanden.

### 2.2 Spannungsversorgung

- [x] Versorgung auf Kurzschlüsse geprüft.
- [x] Batterieanschluss und Polarität kontrolliert.
- [x] LM317 und Versorgung der ICs überprüft.
- [x] Stabilität im Leerlauf sowie beim Motoranlauf geprüft.
- [x] Erwärmung der Versorgung überprüft.

| Messstelle | Sollwert laut Schaltplan | Istwert |
| --- | --- | --- |
| TP1 (GND) | 0 V (Bezugspotenzial) | – |
| TP2 gegen TP1 (+3V3) | ca. 3,3 V | Nicht übermittelt |
| TP3 gegen TP1 (+BATT) | ca. 5 V bei vorgesehener Versorgung | Nicht übermittelt |

**Ergebnis:** Funktionsprüfung bestanden. Konkrete Spannungswerte sind nachzutragen. Die geringe Spannungsreserve des LM317 bei 5 V Eingang und 3,3 V Ausgang bleibt als Auslegungspunkt für die nächste Revision zu beachten.

### 2.3 Mikrocontroller, ISP und Debug-LED

- [x] Mikrocontroller erkannt und Signatur kontrolliert.
- [x] ISP-Anschlüsse (MOSI, MISO, SCK und RESET) geprüft.
- [x] Programm übertragen und Verifikation geprüft.
- [x] Fuse-/Takteinstellung und RESET-Pegel kontrolliert.
- [x] Debug-LED D1 an PB0 mit Blinkprogramm geprüft (500 ms ein / 500 ms aus als Sollverhalten).
- [x] Ursache der ISP-Störung durch den BMI323 eingegrenzt; SPI-Verbindungen des Sensors getrennt.

**Ergebnis:** Bestanden. Der genaue Controller-Typ, die Fuse-Werte und die gemessene Blinkperiode wurden nicht übermittelt.

Testprogramm: [Debug-LED-Test](Source/Testprogramm/Testprogramm/main.c).

### 2.4 I²C-Bus

- [x] SDA (PC4) und SCL (PC5) für den vorhandenen I²C-Bus geprüft.
- [x] Pull-ups, High-Pegel und Kommunikation mit dem OLED kontrolliert.
- [x] Adressen und mögliche Adresskonflikte der aktuell angeschlossenen Geräte geprüft.
- [ ] Gemeinsame Kommunikation von OLED und BMI323 erst nach dem BMI323-Umbau prüfen.

**Ergebnis:** OLED-Kommunikation bestanden; vollständiger I²C-Bus mit BMI323 noch offen.

### 2.5 OLED-Display

- [x] Initialisierung und Anzeige geprüft.
- [x] Text- und Zahlenanzeige kontrolliert.
- [x] Löschen und Aktualisieren der Anzeige geprüft.
- [x] OLED-Funktion im Motorbetrieb geprüft.

**Ergebnis:** Bestanden.

Testprogramm: [OLED-Test](Source/OLED_Display_Test/main.c).

Das vorhandene Testprogramm ist für ein SSD1306-OLED (128 × 64 Pixel) ausgelegt. Es zeigt zunächst alle Pixel, anschließend ein Schachbrettmuster und danach „OLED OK“. Die Debug-LED signalisiert quittierte I²C-Übertragungen bzw. einen Kommunikationsfehler.

### 2.6 BMI323 – Bewegungssensor

**Status: Offen / nicht funktionsfähig.**

Die SPI-Verbindungen des BMI323 wurden am Prototyp getrennt, weil der Sensor die ISP-Programmierung gestört hat. Ein funktionsfähiger BMI323-Anschluss wurde zum Prüfdatum noch nicht wiederhergestellt.

Nach dem Umbau bzw. der Inbetriebnahme einer neuen Platine:

- [ ] Versorgung des Sensors überprüfen.
- [ ] I²C-Beschaltung, SDA/SCL, Pull-ups, SDO und CSB (I²C-Modus) überprüfen.
- [ ] Sensoradresse und Chip-ID auslesen.
- [ ] Plausibilität der Beschleunigungswerte aller drei Achsen prüfen.
- [ ] Plausibilität der Gyroskopwerte aller drei Achsen prüfen.
- [ ] Sensorachsen zuordnen und Offset im Stillstand ermitteln.
- [ ] Gemeinsame Kommunikation mit dem OLED testen.
- [ ] Sicherstellen, dass die ISP-Programmierung weiterhin funktioniert.

### 2.7 Taster

- [x] Interne Pull-ups geprüft.
- [x] Linken, mittleren und rechten Taster einzeln ausgelesen.
- [x] Entprellung und gleichzeitiges Betätigen geprüft.

**Ergebnis:** Bestanden.

### 2.8 Motortreiber und Motoren

- [x] Beide TB67H450AFNG-Motorstufen einzeln angesteuert.
- [x] Drehrichtungen und Vorwärts-/Rückwärtsbetrieb geprüft.
- [x] PWM-Ansteuerung geprüft.
- [x] Bremsen und Freilauf kontrolliert.
- [x] Betriebs-/Anlaufstrom und Strombegrenzung (R3/R4 = 0,33 Ω) überprüft.
- [x] Motorstrompfade, 0,25-mm-Motorausgangsleiterbahnen und Treibertemperatur unter Last kontrolliert.
- [x] Definierter Stillstand beim Einschalten geprüft.

**Beobachteter Verlauf des Motor-Funktionstests:**

1. Beim ersten Test mit 30 %, 50 % und 60 % PWM reagierten die Motoren, drehten sich jedoch noch nicht. Die Motorspannung wurde als zu gering beschrieben; konkrete Messwerte liegen nicht vor.
2. Das Testprogramm wurde auf 60 %, 80 % und 100 % PWM geändert. Die einzelnen Stufen wurden auf jeweils 500 ms verkürzt.
3. Nach der Änderung wurde die Funktion der Motoren vom Projektteam bestätigt.

Das Testprogramm durchläuft jede Drehrichtung beider Motoren nacheinander, mit 2 s Freilaufpause zwischen den Richtungen. Der mittlere Taster dient zum Starten und Abbrechen des Tests. Die Zeiten setzen einen tatsächlichen Controller-Takt passend zu F_CPU voraus.

**Ergebnis:** Bestanden nach Anpassung des Testprogramms. Betriebs-/Anlaufstrom, Motorspannung und Temperatur sind nicht zahlenmäßig protokolliert; eine quantitative Freigabe der Strompfade kann daraus nicht abgeleitet werden.

Testprogramm: [Motor-Test](Source/Motor_Test/Motor_Test/main.c).

### 2.9 UART

- [x] TX/RX-Zuordnung und Baudrate geprüft.
- [x] 3,3-V-Signalpegel kontrolliert.
- [x] Debug-Ausgabe am PC geprüft.

**Ergebnis:** Bestanden.

### 2.10 Mechanik

- [x] Räder frei drehbar und Rundlauf geprüft.
- [x] Motoren fest montiert.
- [x] Gewichtsverteilung überprüft.
- [x] Leitungen von beweglichen Teilen ferngehalten.
- [x] Batterie sicher befestigt.
- [x] 6-mm-Platinenrand für die Rahmenauflage kontrolliert.

**Ergebnis:** Bestanden.

### 2.11 Fahrverhalten

- [x] Geradeaus- und Rückwärtsfahrt geprüft.
- [x] Links-/Rechtskurven und Drehen auf der Stelle geprüft.
- [x] Langsame und schnelle Fahrt kontrolliert.
- [x] Motorabweichungen beurteilt.
- [x] Anhalten und längeren Betrieb geprüft.

**Ergebnis:** Bestanden laut ausgefüllter Checkliste. Es liegen keine separaten Fahrmesswerte vor.

### 2.12 KiCad und Dokumentation

- [x] ERC/DRC überprüft (keine Aussage, dass alle früheren Meldungen behoben sind).
- [x] Schaltplan und PCB abgeglichen.
- [x] Stückliste und Pinbelegung laut Checkliste kontrolliert.
- [x] Prüfergebnisse dokumentiert.
- [ ] Zahlenmäßige Messwerte ergänzen, sofern verfügbar.
- [ ] Prüfbericht und aktuellen Firmwarestand auf GitHub ergänzen.

## 3. Offene Arbeiten und nächste Schritte

Für den BMI323 stehen zwei Varianten zur Auswahl; die Entscheidung ist noch offen.

| Variante | Geplante Maßnahme |
| --- | --- |
| Prototyp nachrüsten | Getrennten SPI-Anschluss beibehalten; BMI323 mit zusätzlichen Leitungen nachträglich an den I²C-Bus anschließen. Die vollständige Beschaltung und den I²C-Modus anhand des [BMI323-Datenblatts](Datasheets/bst_bmi323_ds000.pdf) und der konkreten Platine vor dem Einschalten prüfen. |
| Neue Platine | Überarbeiteten I²C-Schaltplan und PCB einschließlich Sensor-Pinbelegung, Footprint und Versorgung prüfen; neue Platine bestellen und bestücken. |

Bei beiden Varianten anschließend die Sensorprüfung aus Abschnitt 2.6 durchführen und deren Ergebnisse ergänzen. Bei einer neuen Platinenrevision außerdem die übrigen Hardwareprüfungen wiederholen.

Weitere Dokumentationspunkte:

- Istwerte der Versorgung, Motorströme und Temperaturen ergänzen.
- Tatsächlichen Controller-Typ und Fuse-/Takteinstellungen festhalten.
- Aktualisierte Firmware und Prüfbericht gemeinsam mit der verwendeten Platinenrevision auf GitHub sichern.

## 4. Messprotokoll zur Ergänzung

| Messgröße | Istwert | Messbedingung |
| --- | --- | --- |
| +BATT / TP3 | – | Leerlauf |
| +BATT / TP3 | – | Motoranlauf |
| +3V3 / TP2 | – | Leerlauf |
| +3V3 / TP2 | – | Motoranlauf |
| Linker Motor – Spannung | – | 100 % PWM |
| Rechter Motor – Spannung | – | 100 % PWM |
| Linker Motor – Betriebs-/Anlaufstrom | – | |
| Rechter Motor – Betriebs-/Anlaufstrom | – | |
| Motortreiber – Temperatur | – | Nach Betrieb |
| BMI323 – I²C-Adresse / Chip-ID | – | Nach Umbau |
| BMI323 – Beschleunigung / Gyroskop | – | Nach Umbau |

## 5. Zugehörige Projektunterlagen

- [README](README.md)
- [Schaltplan](HWE_Uebungen_Roboter/HWE_Uebungen_Roboter.kicad_sch)
- [Leiterplattenlayout](HWE_Uebungen_Roboter/HWE_Uebungen_Roboter.kicad_pcb)
- [LED-Testprojekt](Source/Testprogramm/Testprogramm.atsln)
- [OLED-Testprojekt](Source/OLED_Display_Test/OLED_Display_Test.atsln)
- [Motor-Testprojekt](Source/Motor_Test/Motor_Test.atsln)

**Referenz des KiCad-Arbeitsstands zum Prüfdatum:** lokaler Git-Commit e18ca9e.  
**Zuletzt bekannter Stand des GitHub-Hauptzweigs:** 1f10241 (README-Änderungen).  
Die getesteten Motor-/OLED-Testprojekte liegen lokal vor; die Veröffentlichung dieses Prüfberichts erfolgt separat.

**Gesamtbewertung:** Der Prototyp erfüllt nach Rückmeldung die übrigen Prüfpunkte. Die Inbetriebnahme des BMI323 und der Nachweis seiner Kommunikation über I²C sind noch ausstehend.
