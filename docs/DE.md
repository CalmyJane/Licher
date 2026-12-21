# Licher auf Deutsch

[English](../README.md) · [Alle Presets und CV-Ziele](PLAYING.md#preset-and-cv-map) · [Selbst bauen](BUILD.md)

Licher verbindet zehn Bass- und Effektpresets mit einer Hüllkurve und Filtermodulation. Ein Dreh am oberen PATCH-Rad wechselt den Sound. Zum Spielen brauchst du weder Rechner noch Theremin.

## Auf die Lich laden

Getestet mit der Cortex-M7-Version der Befaco Lich, OpenWare v22.5.0 und 48 kHz. Die ältere M4-Platine ist ungetestet. Die Bank läuft im RAM. Die Werksfirmware und die gespeicherten Plätze bleiben erhalten.

1. Lade [Licher.zip](https://github.com/CalmyJane/Licher/releases/latest/download/Licher.zip) herunter. Entpacke die Datei und öffne PowerShell im Ordner mit `requirements.txt`. Bei einem Git-Klon oder dem automatischen GitHub-Quellarchiv musst du die Bank zuerst mit `python tools/build.py compact` bauen.
2. Installiere Python 3.12 in der 64-Bit-Version. Richte die MIDI-Bibliothek einmalig ein.

```powershell
python -m venv .venv
.\.venv\Scripts\python.exe -m pip install -r requirements.txt
```

3. Drehe die Abhöre leise. Versorge das Modul über das Rack und schließe die quadratische USB-B-Buchse per Datenkabel an den Rechner an. Schließe Programme, die den MIDI-Port der Lich verwenden. Prüfe die Verbindung.

```powershell
.\.venv\Scripts\python.exe tools/lich.py
```

4. Wenn die Ausgabe mit `Firmware: Lich` beginnt und den aktuellen Patch nennt, kannst du die Bank laden. Das unterbricht den Ton und ersetzt den bisherigen ungespeicherten RAM-Patch.

```powershell
.\.venv\Scripts\python.exe tools/lich.py --load-ram
```

Bei Erfolg erscheint `Active patch: Licher` und auf dem Modul die **1**. Du kannst USB jetzt abziehen. Nach dem Ausschalten oder einem Wechsel zu einem anderen OWL-Patch musst du die Bank erneut laden. Dafür reicht Schritt 4 mit angeschlossenem USB. Bei wiederholten Prüfsummenfehlern prüfe die [Hinweise zum Laden](TROUBLESHOOTING.md#loading).

## Verkabelung am Beispiel des East Beast

| Von | Nach |
| --- | --- |
| East Beast MAIN OUT | Lich IN L |
| East Beast MIDI GATE OUT | Lich GATE IN 1 |
| Lich CV OUT 1 | East Beast FILTER MOD |
| Lich CV OUT 2 | East Beast **VCA MOD** |
| Lich OUT L und R | TR-8S EXT IN L und R oder Mischpult |

**VCA MOD** steuert die Lautstärke mit der Licher-Hüllkurve. ENV IN am East Beast löst dessen interne Hüllkurve aus. Lass IN R für den Anfang frei. Dieser Eingang ist für Tonhöhen-CV reserviert.

## Vom Bass zum Drop

1. Starte mit A und B auf 9 Uhr, C auf 10 Uhr und D mittig. Spiele kurze Noten und drehe die Abhöre langsam auf.
2. Drehe **PATCH** eine Rastung nach rechts zu **2 Sub**. Drücke das Rad dabei nicht. Die Druckfunktion gehört zur Werkssoftware und kann einen anderen Patch laden.
3. Stelle mit **C** die Ausklingzeit zwischen den Noten ein. Ganz links sind es etwa 35 ms, mittig 225 ms und ganz rechts 1,56 Sekunden.
4. Öffne mit **A** das Filter und verlängere die Hüllkurve. Drehe **B** auf, bis der Effekt einsetzt. Mit **D** stellst du den Charakter des jeweiligen Presets ein. Für einen wilden Aufbau probiere 6 Acid, 7 Slice oder 9 Orbit mit A und B weit rechts.
5. Tippe auf **Taste 2**. Die Effekte klingen schnell ab und die Hüllkurve fällt auf die Grundlänge von C zurück. Die zweite LED leuchtet. Noch einmal tippen holt den Aufbau zurück.

**Ohne Theremin** hältst du Taste 1 und drehst B über etwa 80 Prozent für die virtuelle Lautstärke und D über die Mitte für die Tonhöhe. Nach dem Loslassen holst du die bisherigen Werte ab, indem du B und D über die alten Positionen drehst. C bleibt durchgehend aktiv.

**Mit dem Etherwave Plus** geht Pitch an IN R und Volume nach Wahl an einen der Eingänge A bis D. Drehe zuerst den kleinen Abschwächer zu und stelle den großen Regler niedrig ein. Öffne den Abschwächer dann langsam. Die kleinen Regler beeinflussen nur die eingehende Spannung. Für musikalische Beispiele siehe die [Spielanleitung](PLAYING.md#etherwave-plus).

## Lizenz

Der eigene Licher-Code und die Anleitung stehen unter der [MIT-Lizenz](../LICENSE). Du kannst den Code auch kommerziell verwenden. Gib bei Kopien oder wesentlichen Teilen den Urheberrechts- und Lizenzhinweis mit. Die fertige Bank enthält zusätzlich Code aus OwlProgram und steht als Gesamtpaket unter GPLv3. Die ZIP-Datei enthält die zugehörigen Quellen und [Lizenzhinweise](LICENSING.md).
