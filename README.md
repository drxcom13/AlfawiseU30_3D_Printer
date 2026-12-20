# Alfawise U30 (TronHoo T300) — Marlin 2.1.3 z oryginalnym ekranem dotykowym

Płyta **THC601_V1.1** (ATmega2560, 16 MHz, bez bootloadera). Na płycie działa Marlin 2.1.3 z własnym
modułem ekranu `TRONHOO_DGUS_LCD`, który obsługuje oryginalny ekran DWIN DGUS II na USART2 przy 115200 bodów.
Protokół ekranu odtworzono z disasemblacji oryginalnego firmware i z podsłuchu UART.

Stan na 2026-12-18 (sekcja „Stan i zadania na później” na końcu).

## Zawartość repozytorium

| Ścieżka | Zawartość |
|---|---|
| `marlin_zmiany\` | wszystkie pliki Marlina 2.1.3 zmienione lub dodane dla tej drukarki, w układzie katalogów Marlina |
| `marlin_zmiany\marlin_2.1.3_THC601.patch` | te same zmiany jako jedna łatka (`git apply`) |
| `marlin_zmiany\Marlin\Configuration.h`, `Configuration_adv.h` | wszystkie ustawienia i kalibracje drukarki |
| `marlin_zmiany\Marlin\src\pins\mega\pins_THC601.h` | piny płyty |
| `marlin_zmiany\Marlin\src\lcd\extui\tronhoo\tronhoo_lcd.cpp` | moduł ekranu |
| `marlin_zmiany\Marlin\src\core\boards.h`, `src\pins\pins.h`, `src\inc\Conditionals-2-LCD.h`, `ini\features.ini`, `platformio.ini` | rejestracja płyty `BOARD_THC601` i modułu `TRONHOO_DGUS_LCD` |
| `marlin_wsad\marlin_THC601_ekran.hex` | ostatni zbudowany wsad |
| `marlin_wsad\marlin_THC601_ekran_ipe.hex` | ten sam wsad przygotowany dla MPLAB IPE (do wgrywania) |
| `marlin_wsad\marlin_THC601.hex`, `marlin_THC601_bez_ekranu.hex` | starsze wsady (pierwsze uruchomienie, bez obsługi ekranu) |
| `marlin_wsad\hex_ipe.py` | robi wersję `_ipe.hex` |
| `marlin_wsad\flash_firmware.ps1` | pierwsza wersja skryptu wgrywania (avrdude; ostatecznie używany jest MPLAB IPE, patrz niżej) |
| `marlin_wsad\PROTOKOL_EKRANU.md` | mapa protokołu ekranu: strony, VP, przyciski |
| `marlin_wsad\pid_autotune.ps1` | kalibracja PID przez USB |
| `marlin_wsad\kostka_gcode.py`, `kostka_20mm.gcode` | generator i G-code kostki kalibracyjnej 20 mm (PLA) |
| `marlin_wsad\drukuj_usb.ps1` | druk pliku G-code przez USB |
| `marlin_wsad\podsluch.ps1`, `podsluch\` | podsłuch transmisji płyta ↔ ekran i nagrania z oryginalnego firmware |
| `marlin_wsad\INSTRUKCJA.md` | starsza instrukcja z pierwszego wgrania (część ustawień nieaktualna) |
| `orca\` | profile OrcaSlicer: drukarka, filamenty ROSA3D (PLA, PETG, ABS, TPU), procesy 0,20 mm (standard, ABS, TPU), przykładowy G-code kostki |
| `pins_THC601.h`, `piny_THC601_V1.1.txt` | przypisanie pinów odczytane z oryginalnego firmware |

Kopia oryginalnego firmware producenta (flash, EEPROM, fuse'y) nie jest publikowana.
Warto zrobić własną przed pierwszym wgraniem Marlina (`ipecmd ... -GF<plik.hex>`).

## Odtworzenie źródeł

```powershell
git clone --branch 2.1.3 --depth 1 https://github.com/MarlinFirmware/Marlin.git marlin
Copy-Item -Recurse -Force marlin_zmiany\* marlin\     # albo: cd marlin; git apply ..\marlin_zmiany\marlin_2.1.3_THC601.patch
Remove-Item marlin\marlin_2.1.3_THC601.patch
```

Lokalnie w katalogu `marlin\` zmiany nie są zatwierdzone w gicie Marlina, więc **nie wolno tam robić `git checkout`** na plikach konfiguracji.
Po zmianach w `marlin\` skopiuj zmienione pliki z powrotem do `marlin_zmiany\`.

## Ustawienia i kalibracje (Configuration.h)

| Co | Wartość |
|---|---|
| Kroki/mm X / Y / Z / E | 80 / 80 / 400 / **137.14** (E zmierzone na 100 mm; X, Y, Z sprawdzone, dokładnie 100 mm) |
| Kierunki | `INVERT_X_DIR false`, `INVERT_Y_DIR true`, `INVERT_Z_DIR true`, `INVERT_E0_DIR true` |
| PID dyszy | P 19.01, I 1.40, D 64.61 (`M303 E0 S240 C8`; przy 210 °C: 23.19 / 1.75 / 76.94) |
| PID stołu | P 79.13, I 15.58, D 267.94 (`M303 E-1 S80 C8`; przy 60 °C: 68.13 / 13.00 / 238.13) |
| Pole robocze | 220 × 220 × 250 mm |
| Czujnik filamentu | **wyłączony** (`FILAMENT_RUNOUT_SENSOR`): wejście jest na stałe zwarte, czujnik nieużywany |
| Licznik druku | `PRINTCOUNTER` włączony; `PRINTJOB_TIMER_AUTOSTART` wyłączony celowo (samo grzanie nie uruchamia druku) |
| Postęp z hosta | `SET_PROGRESS_MANUALLY` + `SHOW_REMAINING_TIME`: `M73 P<procent> R<minuty>` |
| Wymiana filamentu | `ADVANCED_PAUSE_FEATURE` (M600) dostępna ręcznie |

## Ekran (moduł TRONHOO_DGUS_LCD)

Obsługiwane strony: menu główne, ruch osi, lista plików z karty SD, filament, temperatury,
ustawienia, poziomowanie (5 punktów), druk, regulacja w trakcie druku, About (statystyki), potwierdzenia
druku i zatrzymania.

- **Strona 11 „No filament”** pojawia się przy braku filamentu w trakcie druku. **Tak** otwiera stronę filamentu, **Nie** wraca do druku (odwrotnie niż w oryginale, ale zgodnie z napisami).
- **Strona 13 „Finish job printing”** pojawia się po zakończeniu druku z karty, a OK przechodzi do listy plików.
- **Strona 5 (wznowienie po zaniku zasilania):** w Marlinie ta funkcja jest wyłączona, więc oba przyciski wracają do menu.
- **Strona druku:** prędkość wentylatora, Z, procent, pasek postępu, czas druku i pozostały czas. Pozostały czas pochodzi z `M73 R`, a gdy go brak, jest szacowany z procentu.
- **About:** model, wymiary, wersja Marlina i łączny czas druku.
- **Narzędzie do badania ekranu:** `M117 VPxxxx tekst` wpisuje tekst do VP, `M117 PGn` przełącza stronę.

Szczegóły protokołu są w `marlin_wsad\PROTOKOL_EKRANU.md`.

## Budowanie

```powershell
cd C:\Users\User\OneDrive\3D_Printer\marlin
& "$env:USERPROFILE\.platformio\penv\Scripts\pio.exe" run -e mega2560
copy .pio\build\mega2560\firmware.hex ..\marlin_wsad\marlin_THC601_ekran.hex
python -I ..\marlin_wsad\hex_ipe.py ..\marlin_wsad\marlin_THC601_ekran.hex ..\marlin_wsad\marlin_THC601_ekran_ipe.hex
```

## Wgrywanie (PICkit 5 + MPLAB IPE, złącze ICSP)

Płyta musi być zasilana z zasilacza drukarki, a karta SD wyjęta, bo współdzieli magistralę SPI z ICSP.
Fuse'y nie są zmieniane.

```powershell
& "C:\Program Files\Microchip\MPLABX\v6.25\mplab_platform\mplab_ipe\ipecmd.exe" -PATmega2560 -TPPK5 -ORIISP -ORS2 "-FC:\Users\User\OneDrive\3D_Printer\marlin_wsad\marlin_THC601_ekran_ipe.hex" -MP
```

- Zawsze wgrywaj `_ipe.hex`. IPE czyta pamięć powyżej 128 KB jako jej początek, więc weryfikacja zwykłego hexa pada na 0x20000.
- `-ORS2` przyspiesza wgrywanie do około 90 s.
- „Failed to get Device ID” oznacza źle osadzoną wtyczkę ICSP albo kartę SD w gnieździe.
- **Po każdym wgraniu** wyślij `M502`, potem `M500`, a na koniec sprawdź `M503`. Dopiero wtedy EEPROM zgadza się z Configuration.h.

## Porty i podłączenie

- Drukarka (CH340): **COM24**, 115200. Otwarcie portu z DTR restartuje płytę, otwarcie bez DTR nie restartuje.
- PICkit 5 (port wirtualny): COM22.
- Adapter do podsłuchu (CH343): COM17, podłączony do RX2 (PH0/D17, ekran → płyta) lub TX2 (PH1/D16).
- Ekran jest zasilany z 5 V płyty, które podaje też USB. Zawieszony ekran resetuje się tylko po wyłączeniu zasilacza **i** odłączeniu USB.

## Drukowanie

- **Z karty SD:** z ekranu (lista plików). Procent postępu działa sam.
- **Przez USB z komputera:**

  ```powershell
  cd C:\Users\User\OneDrive\3D_Printer\marlin_wsad
  .\drukuj_usb.ps1 -Plik kostka_20mm.gcode
  ```

  Procent i pozostały czas na ekranie pokażą się tylko wtedy, gdy plik zawiera `M73`. Generator kostki je dodaje. W Cura i OrcaSlicer można je włączyć w ustawieniach G-code drukarki.
- **Kostka kalibracyjna:** `python -I kostka_gcode.py kostka_20mm.gcode 205 60` (dysza i stół w °C), druk około 23 minut.
- **Zdalnie (Raspberry Pi):** OctoPi z prędkością 115200. W *GCODE Scripts* dodaj `M75` przed drukiem i `M77` po druku lub anulowaniu, a do postępu na ekranie wtyczkę wysyłającą `M73`. Dostęp spoza domu najlepiej przez Tailscale lub OctoEverywhere, bez otwierania portów.

## OrcaSlicer (folder `orca\`)

Profile: drukarka `Alfawise U30 Marlin 0.4 nozzle`; filamenty `Alfawise U30 PLA` (ogolny) i `ROSA3D PLA/PETG/ABS/TPU @Alfawise U30`; procesy `0.20mm Standard`, `0.20mm ABS`, `0.20mm TPU` (wszystkie `@Alfawise U30`).
Procesy nie sa powiazane z filamentem automatycznie: do ABS wybierz proces ABS, do TPU proces TPU, do PLA i PETG standardowy.

Import na innym komputerze (Orka 2.5.x): *File -> Import -> Import Configs* i zaznacz wszystkie `.json` z `orca\` (bez `kostka20_orca.gcode`), albo zamknij Orke i skopiuj pliki do `%APPDATA%\OrcaSlicer\user\default\`:
`machine\` (drukarka), `filament\` (`*PLA*.json`, `ROSA3D*.json`), `process\` (`0.20mm*.json`).

- Limity ruchu (1000/1000/50/5000 mm/s², 200/200/10/50 mm/s, JD 0,013) i pole 220x220x250 pochodza z `Configuration.h`. Orka i tak wpisuje je na poczatku G-code (`M201/M203/M205`), wartosci sa zgodne z firmware.
- Start i koniec G-code oraz predkosci (sciana zewnetrzna 20, wewnetrzna i wypelnienie 40, przemieszczenia 60 mm/s) dopasowane do wbudowanego profilu Cury `alfawise_u30`. Retrakcja 5 mm / 45 mm/s.
- G-code zawiera `M73` (procent i czas na ekranie) i luki `G2/G3` (`ARC_SUPPORT`).
- OctoPrint: `print_host = octopi.local`, typ OctoPrint. **Klucza API nie ma w repozytorium**, wpisz go w Orce w ustawieniach hosta drukarki.
- Kostka 20 mm (205/60 C): X 20,25, Y 20,25, Z 20,00 mm. Z tego `xy_contour_compensation = -0,125` w procesie. Do sprawdzenia druga kostka.
- Filamenty ROSA3D (`ROSA3D PLA/PETG/ABS/TPU @Alfawise U30`) i procesy `0.20mm ABS` (brim 8 mm) oraz `0.20mm TPU` (15-20 mm/s). Temperatury: PLA 210/60, PETG 232/70 (kalibracja temperatury: najlepiej 230-235), ABS 240/100 (wymaga nowego PID stolu: `M303 E-1 S100 C8`), TPU 225/55. Wartosci startowe, do potwierdzenia z karta produktu.
- Ekran przechodzi na strone druku dopiero po starcie licznika (`PRINTJOB_TIMER_AUTOSTART` wylaczone), wiec przy druku z OctoPrint potrzebne sa skrypty `M75` (przed) i `M77` (po / anulowanie). `M73 P50 R10` odpowiada `ok`.

## Stan i zadania na później

- **Kostka 20 mm (PLA):** po wydruku z OctoPrint zmierzona: X 20,25, Y 20,25, Z 20,00 mm. W procesie jest teraz `xy_contour_compensation = -0,125`; do zrobienia druga kostka i pomiar w połowie wysokości (bez stopy słonia).
- **Do zrobienia przed ABS:** nowy PID stołu dla 100 °C (`M303 E-1 S100 C8`, potem `M500`). TPU przez Bowdena drukuj wolno (15-20 mm/s).
- **Ekran przy druku z OctoPrint:** potrzebne `M75` przed i `M77` po druku (skrypty OctoPrint), inaczej ekran nie przechodzi na stronę druku.
- **Wsad z `M73` jest wgrany i działa** (potwierdzone 2026-12-18): procent i pozostały czas są widoczne na ekranie przy druku przez USB.
  Przy wcześniejszych próbach IPE zgłaszał błąd weryfikacji `[ Pgm ] at 0x2f000, expected 0x000000ff, got 0x000000f0`.
  Jeśli się powtórzy, sprawdź kable i hub USB i wgraj ponownie.
- **Czujnik BLTouch (planowany):**
  - czarny i biały przewód w miejsce krańcówki Z (sygnał PK6/D68);
  - brązowy (GND), czerwony (5 V) i pomarańczowy (serwo) do wolnego złącza z 5 V. Kandydat na pin serwa to PH4/D7, ale trzeba to sprawdzić na płycie.
  - Potem w Marlinie: `BLTOUCH`, Z_SAFE_HOMING, siatka 4×4 (`G29`) i przesunięcie czujnika względem dyszy.
- Nie sprawdzono jeszcze, czy po poprawce paska postępu nie ma już zawieszeń ekranu w trakcie długiego druku.

## Licencja

Pliki w `marlin_zmiany\` i zbudowane wsady `.hex` pochodzą z [Marlin Firmware](https://github.com/MarlinFirmware/Marlin)
i podlegają licencji **GNU GPL v3**, tak jak Marlin.
