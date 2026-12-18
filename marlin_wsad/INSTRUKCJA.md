# Marlin 2.1.3 na Alfawise U30 (płyta THC601_V1.1, ATmega2560)

## Co jest gdzie

| Ścieżka | Zawartość |
|---|---|
| `marlin_wsad\marlin_THC601.hex` | gotowy, skompilowany wsad |
| `marlin_wsad\flash_firmware.ps1` | kopia zapasowa oryginału + wgranie przez PICkit 5 |
| `marlin\` | źródła Marlina 2.1.3 (git) z dodaną płytą `BOARD_THC601` |
| `marlin\Marlin\src\pins\mega\pins_THC601.h` | piny z disasemblacji oryginału |
| `marlin\Marlin\Configuration.h`, `Configuration_adv.h` | ustawienia drukarki |

Zmiany względem czystego Marlina: `cd marlin` → `git diff` (plik pinów: `git status`).

## Ustawienia wsadu

- Płyta `BOARD_THC601`, USB na `SERIAL_PORT 0`, **115200 bodów**
- Kroki/mm **80 / 80 / 400 / 96** (z EEPROM oryginału)
- Pole robocze 220 × 220 × 250 mm, bazowanie do MIN na wszystkich osiach
- Krańcówki: zadziałanie = stan **niski** (jak w oryginale)
- Termistory typ 1 (100k), max dysza 265 °C (druk do ~250), stół 110 °C
- PID dyszy 22.2 / 1.08 / 114 (do ponownej kalibracji)
- Czujnik filamentu na PK1 z M600 (`ADVANCED_PAUSE_FEATURE`, `NOZZLE_PARK_FEATURE`)
- EEPROM (M500), karta SD, `EMERGENCY_PARSER`, `HOST_ACTION_COMMANDS` (OctoPrint)
- Przyspieszenia 1000 mm/s², prędkość max 200 mm/s
- Wszystkie `INVERT_*_DIR = false` — **kierunki trzeba sprawdzić**

## Przebudowa po zmianie ustawień

```powershell
cd C:\Users\User\OneDrive\3D_Printer\marlin
& "$env:USERPROFILE\.platformio\penv\Scripts\pio.exe" run -e mega2560
copy .pio\build\mega2560\firmware.hex ..\marlin_wsad\marlin_THC601.hex
```

(albo VS Code + rozszerzenie PlatformIO / Auto Build Marlin, otwierając folder `marlin`).

## Wgranie przez PICkit 5 — sposób sprawdzony (MPLAB IPE z wiersza poleceń)

Działa z obecnym sterownikiem Microchipa, bez Zadiga. Tylko pamięć programu, fuse'y bez zmian:

```powershell
& "C:\Program Files\Microchip\MPLABX\v6.25\mplab_platform\mplab_ipe\ipecmd.exe" -PATmega2560 -TPPK5 -ORIISP "-FC:\Users\User\OneDrive\3D_Printer\marlin_wsad\marlin_THC601.hex" -MP
```

Uwaga: weryfikacja `-YP` kończy się błędem na adresie 0x20000, bo odczyt przez IPE powyżej
128 KB zawija się do adresu 0. Wsad (85 KB) się mieści — sprawdzaj odczytem `-GF` i porównaniem
dolnych 128 KB. Z tego samego powodu kopia `backup_oryginal_*\oryginal_full.hex` jest ważna
tylko w dolnych 128 KB (oryginał zajmuje ~93 KB, więc się mieści).

Powrót do oryginału (flash + EEPROM, bez fuse'ów):

```powershell
& "C:\Program Files\Microchip\MPLABX\v6.25\mplab_platform\mplab_ipe\ipecmd.exe" -PATmega2560 -TPPK5 -ORIISP "-FC:\Users\User\OneDrive\3D_Printer\marlin_wsad\backup_oryginal_20261213_144910\oryginal_full.hex" -MPE
```

## Wgranie przez PICkit 5 — avrdude (wymaga zmiany sterownika)

1. **Sterownik (jednorazowo):** avrdude nie widzi PICkita z obecnym sterownikiem Microchipa.
   Zadig (https://zadig.akeo.ie) → *Options → List All Devices* → **PICkit 5 (Interface 0)** →
   **libusb-win32** (gdy nie zadziała — libusbK). Powrót dla MPLAB: Menedżer urządzeń →
   Aktualizuj sterownik → *Microchip WinUSB Device*.
   *Alternatywa bez zmiany sterownika:* MPLAB IPE, ATmega2560, PICkit 5/ISP — najpierw
   *Read* + eksport kopii, potem *Program* plikiem `marlin_THC601.hex`.
2. PICkit 5 → złącze **ICSP 2×3** na płycie (pin 1 = MISO), zasilanie drukarki włączone.
3. W katalogu `marlin_wsad\`:

```powershell
.\flash_firmware.ps1 -Test
```

```powershell
.\flash_firmware.ps1 -Hex .\marlin_THC601.hex
```

Skrypt zapisuje `backup_<data>\` (flash, EEPROM, fuse'y oryginału), pyta o zgodę i dopiero
wtedy kasuje chip. Na końcu wypisuje komendę powrotu do oryginału. Przy błędach odczytu
dodaj `-BitClock 10`.

## Pierwsze uruchomienie (Pronterface / OctoPrint / Repetier, 115200)

Ręka przy wyłączniku. Silniki w połowie zakresu przed pierwszym ruchem.

| Krok | G-code | Oczekiwane |
|---|---|---|
| Ustawienia domyślne | `M502`, `M500` | zapis do EEPROM (stary układ EEPROM oryginału jest nieważny) |
| Krańcówki | `M119` | luźne `open`, wciśnięte ręką `TRIGGERED`; inaczej zmień `*_MIN_ENDSTOP_HIT_STATE` |
| Czujnik filamentu | `M119` (linia `filament`) | inaczej zmień `FIL_RUNOUT_STATE` |
| Kierunki | `G91`, `G1 X10 F600` (Y, Z) | X w prawo, Y stół do przodu, Z w górę; inaczej `INVERT_*_DIR` |
| Termistory | `M105` | temperatura pokojowa na obu |
| Bazowanie | `G28 X`, `G28 Y`, `G28 Z` | |
| PID dyszy | `M303 E0 S210 C8 U1`, `M500` | |
| Ekstruder | `M302 P1` lub rozgrzanie, `M83`, `G1 E100 F60` | kroki = 96 × 100 / wyciągnięte → `M92 E…`, `M500` |

## Oryginalny ekran dotykowy (moduł TRONHOO_DGUS_LCD)

Wsad `marlin_THC601_ekran.hex` zawiera własny moduł obsługi ekranu DWIN DGUS TronHoo
(`marlin\Marlin\src\lcd\extui\tronhoo\tronhoo_lcd.cpp`, opcja `TRONHOO_DGUS_LCD`,
`LCD_SERIAL_PORT 2`, 115200). Protokół: `PROTOKOL_EKRANU.md`. Firmware samego ekranu bez zmian.

Wgranie przez IPE — plik `_ipe` ma górne 128 KB jako lustro dolnych, dzięki czemu
weryfikacja IPE przechodzi mimo zawijania adresów:

```powershell
& "C:\Program Files\Microchip\MPLABX\v6.25\mplab_platform\mplab_ipe\ipecmd.exe" -PATmega2560 -TPPK5 -ORIISP "-FC:\Users\User\OneDrive\3D_Printer\marlin_wsad\marlin_THC601_ekran_ipe.hex" -MP
```

Po wgraniu: `M502`, `M500` (inny układ EEPROM niż oryginał).

Obsługiwane: menu główne, ruch osi i bazowanie, temperatury z presetami, ręczne poziomowanie
(5 punktów), ładowanie/wyładowanie filamentu, lista plików SD i start druku, ekran druku
(temperatury, czas, status, pasek postępu, pauza/wznowienie, stop), regulacja w trakcie druku
(temperatury, wentylator, prędkość). Przycisk pauzy na ekranie druku potwierdza też komunikaty
Marlina (np. M600). Niezaimplementowane: wznawianie po zaniku zasilania, statystyki (pokazują
czas od włączenia).

Wymaga sprawdzenia na drukarce: kolor podświetlenia wybranego pliku, pasek postępu,
pola 0x1517/0x2000 — wynikają z analizy kodu, nie z testu.

Bez ekranu: `marlin_THC601_bez_ekranu.hex` (pierwsza wersja).

## Ograniczenia

- Ekran dotykowy działa tylko z wsadem `marlin_THC601_ekran.hex` (sekcja wyżej).
- Detekcja zaniku zasilania (PH4) i PS_ON (PF1) wyłączone — piny niepewne.
