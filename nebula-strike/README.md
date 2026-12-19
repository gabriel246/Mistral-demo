# NEBULA STRIKE

Ein vertikales Shoot-'em-up für den **Game Boy Advance**, komplett von Grund auf in C
geschrieben: eigene Engine (kein libgba/tonc), selbst generierte Pixelart, selbst
synthetisierte Musik. Die fertige ROM liegt als **`nebula-strike.gba`** bei und läuft
in jedem GBA-Emulator (getestet mit mGBA 0.10.5, auch mit BIOS-Boot).

![Titel](docs/title.png) ![Gameplay](docs/gameplay.png)
![Boss Phase 1](docs/boss_phase1.png) ![Boss Phase 3](docs/boss_phase3.png)

## Spielen

`nebula-strike.gba` in mGBA, VisualBoyAdvance-M, NanoBoyAdvance o. ä. laden.

| Taste | Funktion |
|-------|----------|
| Steuerkreuz | Schiff bewegen |
| **A** (halten) | Feuern |
| **B** | Bombe (löscht alle Gegnerkugeln, beschädigt alle Gegner, kurz unverwundbar) |
| **L** (halten) | Fokus: halbe Geschwindigkeit + sichtbarer Trefferpunkt für präzises Ausweichen |
| **START** | Spiel starten / Pause |

## Gameplay

- **Waffensystem mit 4 Stufen**: Einzel- über Doppel- und Streuschuss bis zur 5-Wege-Salve.
  Powerups (`P`) steigern die Stufe, ein Treffer kostet eine Stufe.
- **Graze-System**: Knapp an Gegnerkugeln vorbeifliegen gibt Punkte und lädt Bomben nach
  (40 Grazes = +1 Bombe, max. 5). Risiko gegen Belohnung.
- **Combo-Multiplikator** bis x8 für schnelle Kill-Serien (Anzeige im HUD).
- **4 Gegnertypen** mit eigenem Verhalten: Sinus-Drohnen, zielgerichtete Diver,
  stationäre Türme mit Zielstreuung und Träger mit Radialfeuer + Drohnen-Nachschub.
- **Endboss „Nebula Core“ mit 3 Phasen**: erst zwei zerstörbare Pods unter einem
  semi-transparenten Schild (Hardware-Blending), dann Spiral- und Zielmuster,
  ab 35 % HP Enrage mit dreifacher Spirale, Radialbursts und Drohnen-Beschwörung.
- **Arcade-Loop**: Nach dem Boss startet die nächste Stage mit mehr HP, schnelleren
  Kugeln und kürzeren Feuerintervallen. Punktzahl und Highscore bleiben erhalten.
- Lernkurve: Die ersten Sekunden sind bewusst ruhig, dann werden nacheinander Diver,
  Türme und Träger eingeführt.

## Gezeigte GBA-Hardware

- **Video-Modus 0 mit allen 4 Hintergründen**: Nebel (BG0), ferner Sternenhimmel (BG1),
  schneller Staub (BG2) als drei Parallax-Ebenen mit Hardware-Scrolling, HUD/Text (BG3).
- **Hardware-Sprites**: bis zu 128 OBJs pro Frame (Spieler, Gegner, Kugeln, Explosionen,
  Powerups, Boss-Teile), OAM-Update per **DMA 3** aus einem Shadow-OAM.
- **Affine Sprites**: rotierender Boss-Außenring, pulsierender Kern, rotierendes Schild,
  münzartig rotierende Powerups (Matrix-Encoding in 8.8-Fixkomma).
- **Hardware-Blending**: semi-transparentes Boss-Schild (BLDCNT/BLDALPHA) und
  Bomb-Blitz/Übergänge über BLDY.
- **Direct Sound A**: zwei komponierte Musikschleifen (Stage 13,9 s, Boss 6,3 s,
  16384 Hz 8-bit PCM) laufen **vollständig ohne CPU-Last** als DMA-1-Repeat-Loop in die
  FIFO, getaktet von Timer 0. Stage- und Boss-Theme wechseln je nach Spielsituation.
- **PSG-Sound-Effekte** über Kanal 1/2/4 mit Hardware-Envelopes, Length-Timern und
  Frequency-Sweep (Schuss, Treffer, Explosionen, Pickup, Bombe, Tod, Warnung, Graze).
- **Interrupts**: VBlank-IRQ über den BIOS-Dispatcher, Frame-Zähler in `crt0.s`.
- **CPU-Last-Anzeige** im HUD (Timer 2 misst die Logik-Zyklen pro Frame; typ. 5–11 %
  der Frame-Budgets, auch im Bullet-Hell des Bosses).

## Bauen

Voraussetzung: `arm-none-eabi-gcc` (z. B. Debian-Paket `gcc-arm-none-eabi` + `binutils-arm-none-eabi`).

```sh
make            # baut nebula-strike.gba (nutzt die eingecheckten generierten Assets)
make clean
```

Die generierten Dateien in `src/gen/` (Grafik, Font, Logo, Sinus-Tabelle, Musik) sind
eingecheckt, damit der Build nur den ARM-Compiler braucht. Neu generieren mit
Python 3 + numpy + Pillow:

```sh
make assets     # tools/gen_assets.py  -> Sprites, Hintergründe, Font, Logo + Preview-PNGs
make music      # tools/gen_music.py   -> die beiden Musikschleifen
```

## Tests (headless im Emulator)

`tools/harness.c` steuert mGBA über libmgba: Frames laufen ohne Fenster, Tastendrücke
werden skriptgesteuert, Screenshots und Speicher-Dumps landen als PNG/Text.

```sh
python3 tools/run_test.py tools/tests/full.txt       # Titel -> Wellen -> Boss-Phasen -> Clear -> Loop
python3 tools/run_test.py tools/tests/mechanics.txt  # Bombe, Fokus, Pause, Game Over, Titel
python3 tools/run_test.py tools/tests/bot.txt        # „Dumm-Bot“-Playtest zur Balance
python3 tools/run_test.py tools/tests/hudfit.txt     # prüft, dass kein HUD im unsichtbaren Bereich liegt
```

`tools/run_test.py` baut die ROM, löst Symboladressen aus der ELF auf (Token wie
`@G_DBG@`, `@B_HP@` in den Skripten) und wertet die Dumps aus. `tools/audiotest.c`
misst die tatsächlich emulierten Audio-Samples (RMS) für Musik und Soundeffekte.

Testabdeckung beim Stand dieser README: kompletter Stage-/Boss-/Loop-Durchlauf,
alle Boss-Phasen, Bombe/Fokus/Pause/Graze/Game Over, Musik- und SFX-Signal messbar,
0 ungültige Speicherzugriffe, 0 illegale Opcodes, CPU-Last max. ~11 %.

## Projektstruktur

```
src/crt0.s, linker.ld     Boot, Header-Reserve, Stacks, VBlank-IRQ
src/gba.h                 Register-Definitionen
src/main.c                Hauptschleife (VBlank-synchron)
src/video.c/h             BG-Setup, OAM-Sprite-Engine, Affine, Text/HUD, Fades/Blending
src/game.c/h              kompletter Spielablauf, Gegner, Boss, Kollisionen, HUD
src/audio.c/h             Direct-Sound-DMA-Musik + PSG-SFX
src/runtime.c             memcpy/memset (Division kommt aus libgcc)
src/gen/                  generierte Assets und Musik (eingecheckt)
tools/                    Asset-/Musik-Generatoren, gbafix, Emulator-Harness, Tests
docs/                     Screenshots aus dem Emulator
nebula-strike.gba         fertige ROM
```

## Credits

- 8x8-Font: `font8x8_basic` von Daniel Hepper (Public Domain), liegt in `tools/`.
- Nintendo-Logo-Bytes im Cartridge-Header: notwendig für den BIOS-Boot auf echter
  Hardware, Standard bei jedem GBA-Homebrew.
- Alle Grafik, Musik, Leveldesign und Engine-Code wurden für dieses Projekt erzeugt.
