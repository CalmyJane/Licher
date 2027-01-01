# Licher auf Deutsch

[English](../README.md) · [Alle Presets und CV-Ziele](PLAYING.md#preset-and-cv-map) · [Selbst bauen](BUILD.md)

Licher verbindet zehn Bass- und Effektpresets mit einer Hüllkurve und Filtermodulation. Ein Dreh am oberen PATCH-Rad wechselt den Sound. Zum Spielen brauchst du weder Rechner noch Theremin.

Für einen zweiten Lich gibt es [Licher Motion](MOTION.md) mit zwei Theremin-Loopern und zehn Kombinationen aus Grooves, LFOs, Zufall und festen Spannungen. Startpreset 2 liefert Groove links und LFO rechts. Bei Motion geben beide Audioausgänge Steuerspannungen aus.

## Auf die Lich laden

Der Installer unterstützt OpenWare v22.5.0 und v23.0.0. Die Bassbank mit Groove und Duck wurde auf einem Befaco Lich mit Cortex-M7, v23.0.0 und 48 kHz im Arbeitsspeicher und im Flash geprüft. Auf der älteren M4-Platine ist die Bassbank ungetestet. **Für den Standalone-Betrieb speicherst du alle zehn Sounds zusammen auf Flash-Platz 1.** Die Werksfirmware bleibt erhalten.

1. Für die Belegung mit Groove und Duck klone das Projekt, öffne PowerShell im Ordner mit `requirements.txt` und baue die Bank mit `python tools/build.py compact`. Das [Release-Archiv](https://github.com/CalmyJane/Licher/releases/latest/download/Licher.zip) enthält die Bank und Anleitung der jeweiligen Veröffentlichung. Ältere Versionen belegen C und D anders.
2. Installiere Python 3.12 in der 64-Bit-Version. Richte die MIDI-Bibliothek einmalig ein.

```powershell
python -m venv .venv
.\.venv\Scripts\python.exe -m pip install -r requirements.txt
```

3. Drehe die Abhöre leise. Versorge das Modul über das Rack und schließe die quadratische USB-B-Buchse per Datenkabel an den Rechner an. Schließe Programme, die den MIDI-Port der Lich verwenden. Prüfe die Verbindung.

```powershell
.\.venv\Scripts\python.exe tools/lich.py
```

4. Prüfe, dass `Firmware: Lich v22.5.0` oder `Firmware: Lich v23.0.0` erscheint. Der nächste Befehl unterbricht den Ton und **schreibt auf Flash-Platz 1**. Das funktioniert bei nachweislich leerem 8-MiB-Speicher oder wenn dort bereits Licher liegt. Fremde Patches werden nicht überschrieben. Lass Rack und USB während des Vorgangs eingeschaltet und verbunden.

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

**VCA MOD** steuert die Lautstärke mit der Licher-Hüllkurve. ENV IN am East Beast löst dessen interne Hüllkurve aus. Die Bassbank ignoriert IN R.

## Vom Bass zum Drop

1. Starte mit A und B auf 9 Uhr, C und D ganz links. Spiele kurze Noten und drehe die Abhöre langsam auf.
2. Drehe **PATCH** eine Rastung nach rechts zu **2 Sub**. Drücke das Rad dabei nicht. Die Druckfunktion gehört zur Werkssoftware und kann einen anderen Patch laden.
3. Öffne mit **A** das Filter und verlängere die Hüllkurve. A verändert auch die Klangfarbe je nach Preset. Drehe **B** auf, bis der Effekt einsetzt.
4. **C** öffnet das Filter zusätzlich. **D** senkt die Hüllkurve am VCA ab. Die großen Regler und die über die kleinen Regler abgeschwächten CVs werden im Modul addiert. Ab der Mittelstellung von C oder D ist die jeweilige Wirkung bereits voll erreicht.
5. Tippe auf **Taste 2**. Drop nimmt die Effekte heraus und die Hüllkurve fällt auf die Grundlänge zurück. **C und D laufen weiter.** Filterakzente und VCA-Absenkung folgen auch bei leuchtender zweiter LED den Reglern und den eingehenden CVs. Noch einmal tippen holt den Aufbau zurück.

**Taste 1 halten** legt die Grundlänge auf C und das [Klangdetail des Presets](PLAYING.md#preset-and-cv-map) auf D. Drehe zum Einstellen die kleinen Abschwächer C und D zu, damit die externe Modulation die Werte nicht mitverstellt. Die großen Regler greifen, sobald du den bisherigen Wert überquerst. C startet bei 35 % (etwa 100 ms), D bei 50 %. Ganz links sind es 35 ms, mittig 225 ms und ganz rechts 1,56 Sekunden Grundlänge. Lass Taste 1 los, drehe die großen Regler wieder auf die bisherigen Positionen und öffne die Abschwächer. Die Einstellungen bleiben beim Presetwechsel erhalten und beginnen nach einem Neustart wieder bei den Startwerten.

**Mit [Licher Motion](MOTION.md)** gehen die aufbereiteten Handspannungen an A und B. Verbinde OUT L mit C und OUT R mit D. Mit den kleinen Reglern stellst du die Tiefe ein. 5 V an D reduzieren die VCA-Steuerspannung auf 15 %. Die Hüllkurve bleibt in Spielpausen geschlossen.

## Lizenz

Der eigene Licher-Code und die Anleitung stehen unter der [MIT-Lizenz](../LICENSE). Du kannst den Code auch kommerziell verwenden. Gib bei Kopien oder wesentlichen Teilen den Urheberrechts- und Lizenzhinweis mit. Die fertige Bank enthält zusätzlich Code aus OwlProgram und steht als Gesamtpaket unter GPLv3. Die ZIP-Datei enthält die zugehörigen Quellen und [Lizenzhinweise](LICENSING.md).
