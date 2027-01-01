# Licher Motion

Motion ist ein eigenständiger OWL-Patch für einen zweiten Befaco Lich. Die Bassbank auf dem ersten Modul bleibt unabhängig. **OUT L und OUT R führen mit Motion Steuerspannungen.** Vor dem Laden die Abhöre leise stellen und beide Ausgänge von der Audiokette trennen. Die Steuerspannungen erst nach der Installation patchen. Andere OWL-Patches können dort wieder Audio ausgeben.

## Verkabelung

| Quelle | Ziel | Wirkung |
| --- | --- | --- |
| Etherwave Plus PITCH CV | Motion IN L | −2,5 bis +4,5 V werden auf den vollen positiven CV-Bereich abgebildet |
| Etherwave Plus VOL CV | Motion IN R | 0 bis +10 V werden geglättet und begrenzt |
| East Beast CLOCK OUT | Motion GATE IN 1 | Ein Impuls pro Schritt |
| Motion CV OUT 1 | Licher A | Pitch-Hand steuert Energy |
| Motion CV OUT 2 | Licher B | Volume-Hand steuert Effektanteil |
| Motion OUT L | Licher C | Groove öffnet das Filter auch bei gehaltenen Noten, nominal 0–5 V |
| Motion OUT R | Licher D | Freier LFO senkt die VCA-Hüllkurve rhythmisch ab, nominal 0–5 V |

Am ersten Lich bleiben East Beast MAIN OUT auf IN L, das Notengate auf GATE IN 1 und die Rückwege zu FILTER MOD und VCA MOD bestehen. IN R wird ignoriert. Für diese Belegung brauchst du die [Bassbank mit Groove und Duck](DE.md#vom-bass-zum-drop). In älteren Versionen ändert C nur die Ausklingzeit.

**Erster Test mit beiden Lichs** – Stelle an Lich 1 die großen Regler C und D ganz nach links, A niedrig und Drop aus. Schließe zunächst beide kleinen Abschwächer. Halte einen Ton, wähle am East Beast einen tiefen Cutoff und öffne FILTER MOD etwas. Drehe zuerst den kleinen C-Regler auf und mische danach D dazu. Bei 5 V ist die maximale Modulation erreicht. Hohe Grundwerte von A oder C lassen dem Filter weniger Platz für Akzente.

Wenn beide CV OUTs LFOs liefern, prüfe den geladenen OWL-Patch. Auch der [Ping-Pong-Delay des Lich](https://befaco.org/docs/Lich/Lich_v1_User_Manual.pdf#page=6) hat zwei LFO-Ausgänge. Wähle den Speicherplatz von Motion und drücke PATCH einmal zum Laden. Innerhalb von Motion genügt Drehen.

Die beiden Hand-Ausgänge liefern nominell 0 bis etwa +10 V. Sie arbeiten unabhängig von Groove und LFO. Bei 0 V am Pitch-Eingang liegen ungefähr 3,6 V an CV OUT 1 an, auch ohne eingestecktes Theremin. Ein invertierter Volume-Kanal gibt bei 0 V Eingang den Maximalwert aus. Den Abschwächer am Ziel bei unbenutzten Kanälen schließen. Die Skalierung ist für Gesten gedacht. Sie verändert die 1-V/Oktave-Kennlinie.

## Spielen

1. Starte mit Preset **0**, A bei etwa einem Drittel, B ganz links und C und D mittig. Das ergibt bei 16 Clock-Impulsen vier Hauptakzente. Ohne Clock bleibt der Groove nach dem Ausklingen still. Der LFO und beide Hände arbeiten weiter.
2. Drehe **B** langsam im Uhrzeigersinn. Die acht Muster liegen gleichmäßig auf dem Regelweg einschließlich der Anschläge. Zwischen den Positionen werden die Akzente beider Muster weich gemischt.
3. **A** verändert jedes Muster stufenlos. Links hörst du hauptsächlich die stärksten Akzente, bei einem Drittel das Grundmuster, bei zwei Dritteln vorgezogene Akzente und ganz rechts zusätzliche Nachschläge.
4. **C** regelt die LFO-Frequenz von einem Zyklus in 32 Sekunden bis 8 Hz. Mittig dauert ein Zyklus zwei Sekunden. **D** verändert die Form. Die kleinen Potis dämpfen externe CV an A–D. Ohne CV bedienst du die großen Regler.
5. Drehe **PATCH** ohne zu drücken. Das Display zeigt das Preset von 0 bis 9. Ein Klick kann über OpenWare einen anderen Patch laden. Die Position im Groove, die Länge und die Invertierungen bleiben beim Drehen erhalten.

| Taste | Kurz drücken und loslassen | Zwei Sekunden halten |
| --- | --- | --- |
| 1 / A | Die nächste steigende Clock-Flanke wird die Eins. Vor dem gewünschten Schlag loslassen. | CV OUT 1 spiegeln |
| 2 / B | Länge wechseln, zyklisch 4 → 8 → 16 → 32 → 64 → 4 | CV OUT 2 spiegeln |

Beim Einschalten gelten Preset 0, Länge 16 und beide Hände in Originalrichtung. Ein langer Druck löst die kurze Funktion beim Loslassen nicht aus. Drei kurze Lichtimpulse melden Invertierung an, ein langer meldet aus. Bei normalem Betrieb zeigt LED 1 die angeforderte oder erreichte Eins und LED 2 den Clock-Impuls. Die Länge erscheint eine Sekunde im Display, bei zweistelligen Werten nacheinander. Danach erscheint wieder das Preset.

Die Pitch-Hand liefert beim Annähern mehr Spannung, die Volume-Hand beim Entfernen. Halte Taste 2, wenn beide Hände beim Annähern mehr bewirken sollen. Durch die Spiegelung wird beispielsweise aus 2 V ungefähr 8 V.

## Presets

| Ziffer | Groove | LFO und Wirkung von D |
| --- | --- | --- |
| 0 | Foundation · Viertel, Offbeats, versetzte Kicks | Abgerundetes Dreieck mit zunehmend steilen Flanken |
| 1 | Dub · kurze Offbeats und leise Antworten | Dreieck mit verschiebbarem Scheitel |
| 2 | Broken Beat · Backbeats und Ghost Notes | Steigende Rampe mit variabler Krümmung |
| 3 | Crossings · 3+3+2 und verschobene Dreiergruppen | Fallende Rampe mit variabler Krümmung |
| 4 | Acid · Akzente in dichten Sechzehnteln | Puls mit variabler Breite |
| 5 | Half Time · viel Platz zwischen den Akzenten | Langsame Phasenmodulation mit variabler Tiefe |
| 6 | Shakers · wandernde Betonungen | Doppelwelle mit einblendbaren Nebengipfeln |
| 7 | Skip · ineinandergreifende Zweierfiguren | Bewegung zwischen Grundwelle und dreifachem Tempo |
| 8 | Tides · anschwellende und abfallende Reihen | Treppenwelle mit 2 bis 16 Intervallen |
| 9 | Turnaround · Pausen, Doppelschläge und Fills | Bewegte Einbrüche durch einen zweiten Oszillator |

Jedes der 80 Muster enthält eine eigenständige 4er- und 8er-Figur, eine 16er-Hauptphrase und eine Antwort für 32 Schritte. Bei 64 Schritten folgt eine abgewandelte dritte Phrase und eine vierte mit einem presetspezifischen Schluss. Die Folgen sind reproduzierbar. Die [Partitur](../patch/Grooves.hpp) verwendet Punkte für Pausen, Ziffern für die Stärke und X für den höchsten Akzent.

## East Beast

CLOCK OUT sendet laut [Handbuch, Abschnitte 10.5 bis 10.8](https://static1.squarespace.com/static/5a75277929f18771404d3112/t/6967c346c8d5ea1c43deba13/1768407878270/East%2BBeast%2BManual%2Bv1.5.pdf#page=14) nur bei aktivem Sequencer oder Arpeggiator. **Grün + F♯** wählt die Clock-Quelle, **Blau + F♯** den externen Teiler. Swing wirkt auch am Clock-Ausgang. Wenn jeder Impuls einer Sechzehntel entspricht, sind 16 Schritte ein 4/4-Takt.

**Grün + A♯** wechselt den MULTI TOOL OUT zwischen quantisierbarer MIDI-CC-Spannung, synchronem Dreieck, Zufall und Decay-Hüllkurve. **Blau + A♯** ändert je nach Funktion Auflösung, Geschwindigkeit oder Ausklingzeit. Der Bereich bleibt 0–5 V. Der separate analoge Dreieck-LFO liefert ±5 V, ENV OUT 0–10 V. OSC PITCH erwartet 1 V/Oktave und addiert die interne Tonhöhe. Der East Beast bietet keinen globalen Umschalter der Spannungsbereiche.

## Installation aus dem Quellcode

Nur den Ziel-Lich über USB-B anschließen. Für [Werkzeuge und Python-Umgebung](../README.md#load-licher) siehe die Hauptanleitung. Motion nutzt einen eigenen Dateinamen und läuft als OWL-Patch. Der Loader akzeptiert für Motion Lich v22.5.rc4, v22.5.0 und [v23.0.0](https://github.com/RebelTechnology/OpenWare/releases/tag/v23.0.0) mit 48 kHz, 24 Bit und bis zu 128 Frames pro Block. Er aktualisiert die Systemfirmware nicht.

Die Installation mit vollständigem Flash-Vergleich wurde auf einem Cortex-M4 unter v22.5.0 geprüft. Für v23.0.0 wurde das MIDI-Protokoll im Test simuliert. Die Freigabe dieser Versionskennung im Loader bestätigt keinen erfolgreichen Start dieser Firmware auf dem Modul.

```powershell
python tools/build.py motion
.\.venv\Scripts\python.exe tools/lich.py --motion
.\.venv\Scripts\python.exe tools/lich.py --motion --load-ram
```

Der RAM-Test unterbricht das bisherige Programm. Die Meldung „boot 01“ bezeichnet den gespeicherten Startplatz 1. Bei „boot 00“ ist der Startplatz unbekannt. Die folgenden Beispiele beziehen sich auf Platz 1. Bei einem anderen Startplatz die Nummer in allen Befehlen entsprechend anpassen.

```powershell
.\.venv\Scripts\python.exe tools/lich.py --motion --slot 1 --install
.\.venv\Scripts\python.exe tools/lich.py --motion --slot 1 --verify
```

Bei einem fremden Patch zuerst mit `--backup --slot 1` auslesen und die Slotnummer sowie den Namen prüfen. Nur zum bewussten Ersetzen dieses Patches beim Installieren `--replace` gefolgt vom ausgegebenen SHA-256-Wert anfügen. Der Loader prüft die vorherigen Bytes erneut, legt die Sicherung unter `build/backups/` ab und schreibt nur den gewählten Benutzerplatz. Er lässt Firmware, Startwahl und Kalibrierung unverändert. Gleiche Images überspringen den Schreibvorgang.

Nach der Flash-Prüfung das Rack ausschalten, USB abziehen, 30 Sekunden warten und das Rack ohne USB einschalten. Presetwahl, beide Hände, Groove und LFO testen. Danach ohne Neustart USB wieder anschließen und den Prüfbefehl wiederholen.

[Moog Etherwave Plus](https://www.soundland.de/media/pdf/b2/9f/73/a_292089_Ewave-2520Plus-2520Manual.pdf) · [Befaco Lich](https://befaco.org/docs/Lich/Lich_v1_User_Manual.pdf#page=4) · [DC-gekoppelte Anschlüsse](https://www.openwarelab.org/Faust/)
