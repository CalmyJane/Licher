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
| Motion OUT L | Licher C | A/B steuern das Filter, in Preset 2 per Groove, nominal 0–5 V |
| Motion OUT R | Licher D | C/D senken die VCA-Hüllkurve ab, in Preset 2 per LFO, nominal 0–5 V |

Am ersten Lich bleiben East Beast MAIN OUT auf IN L, das Notengate auf GATE IN 1 und die Rückwege zu FILTER MOD und VCA MOD bestehen. IN R wird ignoriert. Für diese Belegung brauchst du die [Bassbank mit Groove und Duck](DE.md#vom-bass-zum-drop). In älteren Versionen ändert C nur die Ausklingzeit.

**Erster Test mit beiden Lichs** – Wähle an Lich 2 die **2**. Stelle an Lich 1 die großen Regler C und D ganz nach links, A niedrig und Drop aus. Schließe zunächst beide kleinen Abschwächer. Halte einen Ton, wähle am East Beast einen tiefen Cutoff und öffne FILTER MOD etwas. Drehe zuerst den kleinen C-Regler auf und mische danach D dazu. Bei 5 V ist die maximale Modulation erreicht. Hohe Grundwerte von A oder C lassen dem Filter weniger Platz für Akzente.

Wenn beide CV OUTs LFOs liefern, prüfe bei mehreren installierten OWL-Patches den geladenen Patch. Auch der [Ping-Pong-Delay des Lich](https://befaco.org/docs/Lich/Lich_v1_User_Manual.pdf#page=6) hat zwei LFO-Ausgänge. Wähle in diesem Fall den Speicherplatz von Motion und drücke PATCH einmal zum Laden.

Die beiden Hand-Ausgänge liefern nominell 0 bis etwa +10 V. Sie arbeiten unabhängig von Groove und LFO. Bei 0 V am Pitch-Eingang liegen ungefähr 3,6 V an CV OUT 1 an, auch ohne eingestecktes Theremin. Ein invertierter Volume-Kanal gibt bei 0 V Eingang den Maximalwert aus. Den Abschwächer am Ziel bei unbenutzten Kanälen schließen. Die Skalierung ist für Gesten gedacht. Sie verändert die 1-V/Oktave-Kennlinie.

## Schnellstart

Motion startet mit **2**, 16 Schritten und zwei live gespielten Händen. Stelle A auf ein Drittel, B ganz nach links, C und D in die Mitte. Mit der Clock an GATE IN 1 bekommst du vier Akzente pro 16 Schritte auf OUT L. Auf OUT R dauert eine LFO-Periode zwei Sekunden.

**PATCH drehen** wechselt direkt zwischen 0 und 9, auch von 9 auf 0 und zurück. Du brauchst die Wahl nicht zu bestätigen. Invertierung, Patternlänge und Schrittposition bleiben erhalten. Die beiden CV OUTs gehören in allen Presets dem Theremin. Für die anderen beiden Ausgänge gilt immer **A/B links, C/D rechts**.

**PATCH kurz drücken und loslassen** schaltet die gemeinsame Schrittlänge weiter. Die Reihenfolge ab dem Start ist **16 → 32 → 64 → 4 → 8 → 16**. Bei zweistelligen Längen zeigt das Display erst die Zehner, dann die Einer für je eine halbe Sekunde. Danach erscheint wieder das Preset. Drehen und Klicken lassen laufende Gesten und ihre eigenen Looplängen unberührt.

**Bei mehreren OWL-Patches** merkt sich die [Werkssoftware](https://github.com/RebelTechnology/OpenWare/blob/v22.5.0/Lich/Src/Lich.cpp#L171-L205) beim Drehen zusätzlich etwa vier Sekunden lang einen Speicherplatz. Während dieser Vorschau kann ein Klick einen anderen Patch laden und die Gesten löschen. Warte dann vor dem Klicken fünf Sekunden. Wenn ausschließlich Motion auf Platz 1 installiert ist, entfällt diese Auswahl. Motion wertet nur Klicks unter einer Sekunde aus. Durch langes Drücken kann die Firmware Einstellungen speichern.

| Preset | OUT L · A/B | OUT R · C/D |
| --- | --- | --- |
| 0 | Konstante Spannung | Konstante Spannung |
| 1 | Pattern · Foundation → Half Time | Pattern · Dub → Shakers |
| **2** | **Pattern · Foundation → Half Time** | **LFO · runde Welle → Phasenmodulation** |
| 3 | LFO · Dreieck → Doppelwelle | LFO · runde Welle → Phasenmodulation |
| 4 | Pattern · Broken Beat → Skip | Zufall im Takt |
| 5 | Freier Zufall | Pattern · Crossings → Tides |
| 6 | LFO · Anstieg → dreifache Welle | Zufall im Takt |
| 7 | Freier Zufall | LFO · Abfall → Treppe |
| 8 | Freier Zufall | Zufall im Takt |
| 9 | LFO · Puls → bewegte Einbrüche | Pattern · Acid → Turnaround |

### Zwei Regler pro Ausgang

| Funktion | A links oder C rechts | B links oder D rechts |
| --- | --- | --- |
| Konstante Spannung | Grob von 0 bis 5 V | Fein um die Mitte, ±0,25 V. Insgesamt auf 0–5 V begrenzt |
| Pattern links | A variiert die Akzente | B mischt acht Muster |
| Pattern rechts | C mischt acht Muster | D variiert die Akzente |
| LFO | Tempo von 1/32 Hz bis 8 Hz | Form ändern, im letzten Drittel in die zweite Wellenform überblenden |
| Freier Zufall | 1/32 bis 8 neue Werte pro Sekunde | Von harten Sprüngen zu weichen Übergängen |
| Zufall im Takt | Von links nach rechts alle 16, 12, 8, 6, 4, 3, 2 oder 1 Clock-Schritte | Von harten Sprüngen zu weichen Übergängen |

**Patterns spielen.** B bzw. C wählt stufenlos zwischen acht Ankerpunkten, einschließlich beider Anschläge. A bzw. D reduziert ganz links die leisen Akzente. Bei einem Drittel hörst du das Grundmuster, bei zwei Dritteln vorgezogene Akzente, bei fünf Sechsteln Nachschläge. Das letzte Sechstel blendet in das zweite Muster der jeweiligen Tabellenzeile über. So erreichst du alle 80 [Figuren](../patch/Grooves.hpp) der bisherigen Version. Es gibt eigene Phrasen für 4, 8 und 16 Schritte, Antworten für 32 und einen Schluss für 64 Schritte.

**Clock.** Jeder steigende Impuls an GATE IN 1 zählt einen Schritt. Beide Patterns teilen sich die Eins und die Länge. Beim getakteten Zufall gibt es auf der Eins immer einen neuen Wert. Ohne Clock klingen Patterns aus und der getaktete Zufall bleibt auf seinem Zielwert. LFO, freier Zufall und die Handspuren laufen weiter.

## Gesten aufnehmen

Die linke Taste gehört zu **Pitch / CV OUT 1**, die rechte zu **Volume / CV OUT 2**. Du kannst beide gleichzeitig halten und getrennt loslassen. Die Loops können unterschiedlich lang sein.

| Aktion | Ergebnis |
| --- | --- |
| Taste halten | Ab 220 ms gilt der Druck als Aufnahme. Motion erfasst die Bewegung ab dem Tastendruck. Die LED leuchtet durchgehend. |
| Loslassen | Die Hand spielt nach Erreichen der Looplänge automatisch im Kreis. Die LED blinkt am Loopanfang. |
| Einmal tippen bei laufendem Loop oder während der Verlängerung | Diese Hand kehrt zum Live-Signal zurück. Erneutes Halten nimmt eine neue Geste auf. |
| Zweimal kurz tippen, Pause bis 240 ms | Diese Hand invertieren, auch im Loop. Das Display blinkt zweimal mit **1** für invertiert oder **0** für normal. |
| Links kurz tippen bei Live-Pitch | Die nächste Clock-Flanke nach Erkennung des Einzelklicks wird die Eins. |
| Rechts kurz tippen bei Live-Volume | Bleibt frei. Die Patternlänge liegt auf PATCH. |

Einzeltipps auf die beiden Handtasten wirken nach dem Doppelklickfenster von 240 ms. Für die Eins also etwas vorher loslassen. PATCH reagiert sofort beim Loslassen. Bei Live-Steuerung zeigt LED 1 die angeforderte oder erreichte Eins und LED 2 den Clock-Impuls. Beim Invertieren wird beispielsweise aus 2 V ungefähr 8 V. Die Invertierung lässt sich wieder ausschalten, ohne die Aufnahme zu verändern.

**Looplänge.** Der Start bleibt dort, wo du gedrückt hast. Motion quantisiert die Dauer unabhängig von der Patternlänge auf 1, 2, 4, 8, 16, 32 oder 64 Clock-Schritte. Bis zu einem Drittelschritt nach einer Grenze schneidet es die Verspätung ab und setzt phasenrichtig im Loop ein. Sonst nimmt es nach dem Loslassen weiter bis zur nächsten Grenze auf. Nach 7,5 Schritten also noch einen halben Schritt weiterspielen. Bei 8,2 Schritten bekommst du acht Schritte, bei 8,5 werden es 16. Bei 64 Schritten beginnt die Wiedergabe automatisch.

Ohne externe Clock starten die Gesten mit 125 ms pro Schritt. Fällt die Clock später aus, laufen sie im zuletzt gemessenen Tempo weiter. **Aufnahmen und Invertierungen sind flüchtig.** Ein Presetwechsel im Patch erhält sie, ein Neuladen oder Ausschalten löscht sie.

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

Nach der Flash-Prüfung das Rack ausschalten, USB abziehen, 30 Sekunden warten und das Rack ohne USB einschalten. Auf Startpreset 2 achten. Der erste kurze Klick zeigt 3 und 2 für 32 Schritte. Drehen von 9 auf 0, beide Hände, Aufnahme, Groove und LFO testen. Danach ohne Neustart USB wieder anschließen und den Prüfbefehl wiederholen.

[Moog Etherwave Plus](https://www.soundland.de/media/pdf/b2/9f/73/a_292089_Ewave-2520Plus-2520Manual.pdf) · [Befaco Lich](https://befaco.org/docs/Lich/Lich_v1_User_Manual.pdf#page=4) · [DC-gekoppelte Anschlüsse](https://www.openwarelab.org/Faust/)
