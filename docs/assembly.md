# IKEA Frame Assembly

Anleitung zum Einbau des Weather Displays in den IKEA RÖDALM Rahmen.

## Benötigte Teile

### Rahmen

**IKEA RÖDALM 13×18 cm**
- [IKEA Link](https://www.ikea.com/at/de/p/roedalm-bilderrahmen-schwarz-10548867/)
- Farbe: Schwarz (passt am besten)
- Format: 13×18 cm (perfekt für 7.5" Display)

### Befestigungsmaterial

- **M3 Gewindeeinsätze:** min. 4 Stück (z.B. Ruthex)
- **M3 Schrauben:** 4x 8-10 mm
- Doppelseitiges Klebeband ca 19 mm für die Batterie Halter
- **M2 Schrauben:** im Set vom Display enthalten

## Montage-Schritte

### 1. 3D-Druck vorbereiten

1. Gehäuse drucken
   - MakerWorld: [Link](https://makerworld.com/models/2033861)
   - Fusion 360 Datei: `model/E-Paper Ikea Bilder Rahmen.f3d`

**Druckeinstellungen:**
- Material: PLA
- Supports: Nein

### 2. Gewindeeinsätze installieren: [Video](https://www.youtube.com/watch?v=yMZ8Aw257Ag&t=210s)

1. Lötkolben auf 300°C erhitzen
2. Gewindeeinsatz auf Lötkolbenspitze setzen
3. Langsam in Loch einführen
4. Gerade ausrichten
5. Abkühlen lassen
6. Filament, welches nach oben gedrückt wurde und übersteht, vorsichtig entfernen um wieder eine gerade Fläche zu erhalten

### 3. Display montieren

<p align="center">
  <img src="images/assembly-display.jpeg" width="600" alt="Display Mounting">
</p>

- Schutzfolie wenn noch vorhanden vom Display entfernen
- Flachbandkabel vorsichtig biegen. **Nicht zu stark knicken (Bruchgefahr!)**
- Display in Aussparung des ersten Bauteils legen
- Vorsichtig in den Rahmen legen

### 4. ESP32 und Batterie platzieren

<p align="center">
  <img src="images/assembly-backplate.jpeg" width="600" alt="Electronics Assembly">
</p>

<p align="center">
  <img src="images/schematic.png" width="600" alt="Electronics Assembly">
</p>


1. **ESP32 Position:**
   - In dafür vorgesehene Aussparung
   - USB-Port zugänglich lassen
   - Mit M2 Schrauben befestigen (sind im Set vom Display enthalten)
   - Stecker/Kabeln vom E-Paper Driver Hat anlöten

2. **Battery Holder:**
   - 2x 18650 Holder neben ESP32 
   - JST-Kabel anlöten. Die 18650 müssen parallel geschaltet werden.
   - Mit doppelt seitigem Klebeband an die Rückwand in der Aussparung befestigen


### 5. In Rahmen einsetzen

<p align="center">
  <img src="images/e-paper-ikea_4.jpeg" width="600" alt="Electronics Assembly">
</p>

1. **Metallklammern hochbiegen:**
   - IKEA Rahmen öffnen
   - Rückwand und Metallklammern herausnehmen
   - Glas behalten oder entfernen (optional)

2. **3D-gedrucktes Gehäuse in Rahmen legen**

3. **Metallklammern biegen:**
   - Haltet Gehäuse im Rahmen fest
   - Kein zusätzlicher Klebstoff oder Schrauben nötig

4. **E-Paper-Driver-Hat (vorsichtig !)**
   - Denn Driver-Hat mit dem Display verbinden
   - Mittels M3 Schrauben befestigen (2-mal diagonal oder 4-mal) 
   - Stecker zum Lolin anschließen

### 6. Akkus einsetzen 

Das Weather Display kann mit **ein** bis **zwei** 18650-Li-Ion-Akkus betrieben werden.

> Die Akkuhalter und Schaltung haben **keine Verpolung** schutze, achte daher auf die **Polarität** beim Einsetzen vom Akku. 

> Werden **zwei** Akkus verwendet, sollten nur identische Zellen mit gleicher Spannung eingesetzt werden.
> Da die Akkus parallel geschaltet werden, kann es bei unterschiedlichen Spannungen sonst zu einem Kurzschluss kommen.
> [Ließ das, um ganz sicher zu sein](https://minghongpower.com/de/blog/wiring-batteries-in-parallel/)

> **Achtung vor Fakes:** Viele billige 18650 auf Amazon/eBay sind Fakes mit falschen mAh-Angaben. Von seriösen Händlern kaufen!


## Troubleshooting

### Display passt nicht

- Übermaße vom 3D-Druck entfernen
- Mit Feile/Schleifpapier nacharbeiten
- Bei zu großem Display: 3D-Modell anpassen

### Gehäuse zu locker im Rahmen

- Dünne Streifen Schaumstoff an Seiten kleben
- Oder: 3D-Modell vergrößern (in Fusion 360)

### Metallklammern halten nicht

- IKEA Klammern manchmal schwach
- Alternative: Klebeband, Heißkleber oder den mit kleinen Schrauben befestigen

## Weiterführend

- [3D-Druck-Guide](https://www.prusa3d.com/category/3d-printing-handbook/)
- [Fusion 360 Tutorial](https://www.autodesk.com/products/fusion-360/learn-support)
