# Protokół ekranu dotykowego THC601 (Alfawise U30 / TronHoo T300)

Źródło: disasemblacja oryginalnego firmware „Marlin T300 V1.2” (kopia
`backup_oryginal_20261213_144910`) + podsłuch linii USART2 (`podsluch\`).
Adresy w nawiasach `[0x....]` to miejsca w kodzie oryginału.

## Warstwa fizyczna

- **DWIN DGUS II** (seria T5L), USART2 płyty: TX2 = PH1/D16, RX2 = PH0/D17
- **115200 8N1** (UBRR2 = 16, U2X = 1)
- Ramka: `5A A5 <len> <cmd> <dane…>`, `len` liczy bajty od `cmd` do końca, bez CRC
- `cmd 0x82` = zapis zmiennych VP (płyta → ekran), ekran potwierdza `5A A5 03 82 4F 4B` („OK”)
- `cmd 0x83` = zgłoszenie przycisku (ekran → płyta): `5A A5 06 83 <VP hi> <VP lo> 01 00 <klawisz>`
- Funkcje w oryginale: wysłanie bajtu `[0x10A2C]`, odbiór w przerwaniu `[0x1100C]` do bufora RAM 0x05C4,
  rozdział przycisków `[0x5698]`

## Płyta → ekran (zapis VP, `0x82`)

Liczby to `int16` big-endian.

| VP | Zawartość | Funkcja |
|---|---|---|
| 0x0084 | `5A 01 00 <nr>` — **przełącz stronę** (rejestr systemowy DGUS PIC_Set) | `[0x63AC]`, wywołanie `[0x10A16]` |
| 0x1150 | X×10, Y×10, Z×10, krok ruchu (100/10/1 = 10/1/0,1 mm) | `[0x10C46]` |
| 0x1190 | dysza akt., dysza zad., stół akt., stół zad., krok temp. (1/10) | `[0x10E60]` |
| 0x1250 | dysza akt., dysza zad., krok temp. — strona filamentu | `[0x10F66]` (podsłuch: `FFF1 00C8 000A` = −15 °C / 200 °C / 10) |
| 0x1310 | numer strony listy plików, liczba stron (potwierdzone: `0001 0000` przy pustej liście) | `[0xF81E]` |
| 0x1320, 0x1350, 0x1380, 0x13B0 | **nazwy plików z karty SD** (tekst, 25 znaków, dopełnione spacjami) | `[0x10BB6]` |
| 0x8003 + n·0x100 | kolor tekstu pozycji n listy plików (SP): `F800` wybrana, `FFFF` pozostałe (potwierdzone) | `[0x10D2A]` |
| 0x1290 | strona About: model drukarki (tekst, pole 32 znaki) — znalezione próbnym zapisem, oryginał nie wysyła | — |
| 0x12A0 | strona About: wymiary druku (tekst) | — |
| 0x12B0 | strona About: wersja firmware ekranu (tekst; ustawia sam ekran, płyta nie nadpisuje) | — |
| 0x12C0 | strona About: wersja firmware płyty (tekst) | — |
| 0x12D0 | strona About: „Total printing Time” (tekst `Xh Ym`) | `[0x11162]` |
| 0x1510 | dysza akt./zad., stół akt./zad. — ekran druku | `[0x6E36]` |
| 0x1514 | wentylator 0–255, Z×10, postęp % (potwierdzone: `00FF 0028 0016`) | `[0x6F44]` |
| 0x1517 | pozostały czas: godziny, minuty (potwierdzone: `0000 0007` → `0005`) | `[0x71DA]` |
| 0x1540 | czas druku, tekst dokładnie 5 znaków `hh:mm` (potwierdzone: `"00:10"`) | `[0x10AF6]` |
| 0x1580 | status tekstem: `"Printing...  "`, `"Pause print..."` | `[0x10BB6]` |
| 0x15C0 | nazwa drukowanego pliku (tekst) | `[0x10BB6]` |
| 0x1620 | dysza akt./zad., stół akt./zad., wentylator, prędkość % (feedrate), krok — strona regulacji w trakcie druku | `[0x10A40]` |
| 0x1700 | pasek postępu: `0004 0001 0015 00E5 <x1> 00FB 6DFF FF00` — prostokąt (21,229)-(x1,251), x1 ≈ 21 + 2,4·%, kolor 0x6DFF | `[0xF880]` |
| 0x2000 | ikona pauzy/wznowienia (0 = pauza, 1 = druk) | `[0xF92A]` |
| 0x2100 | czas (tekst `hh:mm`) | `[0x654A]` |

## Ekran → płyta (przyciski, `0x83`)

| VP | Strona | Klawisze |
|---|---|---|
| **0x1100** | menu główne | 1 → str. 1 (ruch), 2 → str. 2 (druk z SD), 3 → str. 3, 4 → str. 4 (temperatury), 5 → str. 5 (tylko w trakcie druku), 6 → str. 6 |
| **0x1140** | ruch osi | 1 Wstecz, 2 `G28 X`, 3 `G28 Y`, **4 `G28`**, 5 `G28 Z`, **6 X−**, **7 X+**, **8 Y+**, **9 Y−**, 10 Z+, 11 Z−, 12 `M84`, 13 zmiana kroku 10/1/0,1 mm. Ruch: `G91` + `G0 F2000 <oś><krok>` + `G90` |
| **0x1180** | temperatury | 1 dysza −krok, 2 dysza +krok (max 260), 3 krok 1↔10, 4 stół −krok, 5 stół +krok (max 115), **6 preset 200/60**, **7 preset 230/80**, **8 preset 210/50**, 9 Wstecz → str. 0 |
| 0x11B0 | ustawienia | 1 → str. 7, 2 → str. 9, 3 → str. 0 |
| 0x1200 | ręczne poziomowanie | 5 punktów: `G28` (raz), `G1 F500 Z10`, `G1 F2000 X20 Y200` / `X200 Y200` / `X200 Y20` / `X20 Y20` / `X110 Y110`, `G1 F500 Z0`; ostatni: `M84 XY` → str. 6 |
| 0x1240 | filament (ładowanie/wyładowanie) | sprawdza temperaturę 170–180 °C; 2 → str. 8 lub 0 |
| 0x1280 | informacje | → str. 6 |
| 0x1300 | lista plików SD | 1–4 wybór pliku, 5/6 poprzednia/następna strona, 7/8 Wstecz → str. 0, wybór → str. 12 (potwierdzenie) |
| 0x1400 | potwierdzenie druku | 1 → str. 8; 2 → `M23 /<plik>` + `M24` → str. 2 |
| 0x1440 | zatrzymanie druku | 1 → str. 8; 2 → stop, zapis pliku zaniku zasilania, `G28 XY` → str. 2 |
| 0x1480 | pauza/wznowienie | 1 → str. 3, 2 → str. 8 |
| 0x14B0 | — | → str. 2 |
| 0x1500 | ekran druku | 1 pauza/wznów, 2 → str. 10, 3 → str. 14 |
| 0x1600 | regulacja w druku | 10 klawiszy: prędkość (do 100–101 %?), wentylator (0–255), temperatury; 10 → str. 8 |
| 0x1700 | wznowienie po zaniku zasilania | 1 → str. 8 (rezygnacja); 2 → `G28 XY` + `M24` → str. 0 |

Potwierdzone podsłuchem: 0x1100 klawisze 1 i 4; 0x1140 klawisze 4, 6, 7, 8, 9;
0x1180 klawisze 2, 5, 9; przełączanie stron 0, 1, 3 przez VP 0x0084.

## Podsłuch przycisków na oryginale (2026-12-13, `podsluch_20261213_213107`)

Naciśnięte i zapisane klawisze (ekran → płyta, `83 VP 01 00 klawisz`):

| VP | Klawisze odebrane |
|---|---|
| 0x1100 | 1, 2, 3, 4, 5, 6 |
| 0x1140 | 1, 2, 3, 4, 7, 8, 10, 11, 12 |
| 0x1180 | 1, 2, 4, 5, 6, 7, 8, 9 |
| 0x11B0 | 1 (→ poziomowanie), 2 (→ informacje 0x1280), 3 (→ menu) |
| 0x1200 | 1–7 (punkty 1–5 w kolejności 1, 2, 5, 4, 3; 6 `M84`; 7 wstecz) |
| 0x1240 | 1, 4, 5, 6, 7 |
| 0x1280 | 1 (wstecz do ustawień) — strona nie ma innych przycisków |
| 0x1300 | 1, 2, 5, 6, 7, 8 |
| 0x1400 | 2 (start druku) |
| 0x1440 | 2 (potwierdzenie stopu) |
| 0x1500 | 1, 2, 3 |
| 0x1600 | 1–10 (wszystkie) |
| 0x1700 | 2 (wznowienie po zaniku zasilania) |

Nowe ustalenia:
- **Klawisz 5 menu głównego** otwiera stronę wznowienia po zaniku zasilania (przyciski VP 0x1700):
  klawisz 2 wznawia druk (strona druku 0x1500 pojawia się zaraz potem).
- Strona informacji (0x1280) ma tylko przycisk powrotu.
- Strony pauzy 0x1480 i 0x14B0 nie wysłały przycisków — nie zostały otwarte w tym nagraniu.
- Płyta → ekran (oryginał, ekran ruchu): pozycje w 0x1150 mogą być **ujemne** (`FF6A` = −15,0 mm) —
  oryginał nie ogranicza ruchu przed bazowaniem; po `G28` wysyła `0 0 0 100`.
- Przy restarcie płyty i włożeniu karty SD ekran nie wysłał nic (0 bajtów, Marlin; do potwierdzenia,
  bo brak też potwierdzeń „OK” na zapis strony po starcie płyty).

## Strony otwierane próbnie (`M117 PGn`, 2026-12-13)

| Strona | Wygląd | Przyciski |
|---|---|---|
| 5 | wznowienie druku po zaniku zasilania | VP 0x1700: 1 = Cancel, 2 = wznów |
| 11 | „No filament” — czy zmienić filament | VP 0x1480: 1 = Nie, 2 = Tak (oryginał: 1 → str. 3 filament, 2 → str. 8 druk; w Marlinie odwrotnie, wg napisów: Tak → filament, Nie → druk) |
| 13 | „Finish job printing” — koniec druku | VP 0x14B0: 1 = OK (oryginał: → str. 2 lista plików) |
| 15–40 | puste (ekran ma tylko strony 0–14) | — |

## Podobne ekrany (porównanie, 2026-12-13)

Nie znaleziono publicznie ekranu z tą samą mapą VP: TronHoo nie publikuje firmware ani plików
`DWIN_SET` dla T300 / Alfawise U30. Najbliższy krewny to Longer LK4 Pro / Alfawise U30 Pro
(kod `LGT_SCR.cpp`, `LGT_MACRO.h` w repo LONGER3D/LKxPro-Marlin1.1.9). Ten sam ekran DWIN DGUS II,
ale **inny układ**: jeden VP przycisku `0x1002` + numer klawisza z enum, temperatury od `0x1010`,
lista 25 plików od `0x1070`, „About” `0x1480`–`0x1500`, powód awarii `0x2000`.

Co się zgadza i potwierdza naszą interpretację:
- zmiana strony przez `0x0084` = `5A 01 00 <nr>`,
- podświetlenie pozycji listy przez kolor w deskryptorze SP: adres SP + 3 (u Longera `0x6003`,
  u nas `0x8003`), kolory czerwony / `FFFF` białe,
- nazwy plików jako tekst VP dopełniony do stałej długości.

Czego nadal brakuje w naszej mapie (dane wyświetlane przez ekran, nie przez płytę):
- strona 5 (menu główne, klawisz 5 tylko w druku), strony 11 i 13 (nieużywane w kodzie płyty?),
- 0x1280 „informacje” — czy ekran ma pola tekstowe (model, wersja), które oryginał zostawia puste,
- 0x14B0 — znaczenie przycisku,
- 0x2100 — tekst `hh:mm`, nie wiadomo, na której stronie.

Pełną listę przycisków i pól każdej strony zawierają pliki konfiguracji ekranu `13*.BIN` (dotyk)
i `14*.BIN` (zmienne) z folderu `DWIN_SET`. Dla tego ekranu nie są dostępne w sieci;
pozostaje podsłuch linii ekran → płyta przy naciskaniu brakujących przycisków.

## Uwagi

- Numery i znaczenie stron wynikają z kodu; ich wygląd zależy od plików DGUS w ekranie (bez zmian).
- Pozycje „do potwierdzenia” warto sprawdzić podsłuchem linii płyta → ekran w trakcie druku.
- Ekran ma też wznawianie po zaniku zasilania (VP 0x1700) — w oryginale z plikiem na karcie SD.
- Do Marlina: własny moduł `DGUS_LCD_UI` z powyższą mapą VP, port `SERIAL_PORT_2 2` / `LCD_SERIAL_PORT 2`, 115200.
