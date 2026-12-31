# Licher auf Deutsch

[English](../README.md) · [Alle Presets und CV-Ziele](PLAYING.md#preset-and-cv-map) · [Selbst bauen](BUILD.md)

Licher verbindet zehn Bass- und Effektpresets mit einer Hüllkurve und Filtermodulation. Ein Dreh am oberen PATCH-Rad wechselt den Sound. Zum Spielen brauchst du weder Rechner noch Theremin.

Für einen zweiten Lich gibt es [Licher Motion](MOTION.md) mit zwei Theremin-Kanälen, Groove-Sequencer und LFO. Bei Motion geben beide Audioausgänge Steuerspannungen aus.

## Auf die Lich laden

Getestet mit der Cortex-M7-Version der Befaco Lich, OpenWare v22.5.0 und 48 kHz. Die ältere M4-Platine ist ungetestet. **Für den Standalone-Betrieb speicherst du alle zehn Sounds zusammen auf Flash-Platz 1.** Die Werksfirmware bleibt erhalten.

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

4. Prüfe, dass `Firmware: Lich v22.5.0` erscheint. Der nächste Befehl unterbricht den Ton und **schreibt auf Flash-Platz 1**. Das funktioniert bei nachweislich leerem 8-MiB-Speicher oder wenn dort bereits Licher liegt. Fremde Patches werden nicht überschrieben. Lass Rack und USB während des Vorgangs eingeschaltet und verbunden.

```powershell
.\.venv\Scripts\python.exe tools/lich.py --install
```

5. Warte auf `Verified flash slot 1` und `Active slot 1`. Der Loader liest die Bank vollständig zurück und vergleicht sie mit der lokalen Datei. Vor einem Update sichert er die bisherige Licher-Bank in `build/backups/`. Bei identischen Daten überspringt er den Schreibvorgang.

## Vor dem Auftritt

Abhöre leise stellen, Rack aus, USB-B abziehen, 30 Sekunden warten. Nur das Rack einschalten. Die **1** für Dub sollte erscheinen. Drehe PATCH ohne zu drücken auf 2 und 3 und prüfe Audio, Filter und Hüllkurve. [Platz 1 ist der werkseitige Startplatz](https://befaco.org/docs/Lich/Lich_v1_User_Manual.pdf#page=5). Hast du einen anderen Startplatz eingestellt, bleibt diese Einstellung erhalten. Siehe [Fehlersuche](TROUBLESHOOTING.md#loading).

Für den zusätzlichen Datenvergleich USB ohne erneuten Neustart anschließen und folgenden Befehl ausführen. Er schreibt nichts.

```powershell
.\.venv\Scripts\python.exe tools/lich.py --verify
```

**Nur zum Ausprobieren** dient `tools/lich.py --load-ram`. Dieser Stand verschwindet beim Ausschalten. Die Meldung `Active patch: Licher` allein bestätigt keine dauerhafte Installation.

**Wenn nach einem Neustart ein E blinkt**, lies mit `tools/lich.py` die genaue Meldung aus. Bei `Error 0x70 Preventing reset program from starting` hat der [Neustartschutz von OpenWare](TROUBLESHOOTING.md#restart-protection) den Start des Patches einmal übersprungen. Die Bank kann dabei vollständig erhalten sein. Wiederhole den Start ohne USB wie oben beschrieben und prüfe danach mit `--verify`. Kehrt der Fehler zurück, kläre die Ursache vor dem nächsten Auftritt.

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
