# Wgrywa firmware (Marlin) na ATmega2560 (plyta THC601_V1.1) przez PICkit 5 (ISP).
# Najpierw robi kopie zapasowa flash/EEPROM/fuse'ow oryginalu.
#
# Uzycie (z katalogu marlin_wsad\):
#   .\flash_firmware.ps1 -Test                       # tylko sprawdz polaczenie i odczytaj fuse'y
#   .\flash_firmware.ps1 -Hex .\marlin_THC601.hex      # kopia zapasowa + wgranie
#
# Polaczenie: PICkit 5 -> zlacze ICSP 2x3 na plycie (MISO, SCK, RESET, VCC, MOSI, GND).
# Plyta zasilana z wlasnego zasilacza drukarki (PICkit nie zasila calej plyty).

param(
    [string]$Hex,
    [switch]$Test,
    [string]$Avrdude = "avrdude",
    [string]$Programmer = "pickit5_isp",
    [string]$BitClock = "4"           # us; zwolnij (np. 10) przy bledach odczytu
)

$ErrorActionPreference = "Stop"
$common = @("-c", $Programmer, "-p", "m2560", "-B", $BitClock)

function Invoke-Avr([string[]]$Args2) {
    & $Avrdude @common @Args2
    if ($LASTEXITCODE -ne 0) { throw "avrdude zakonczyl sie bledem ($LASTEXITCODE)" }
}

Write-Host "== Sygnatura i fuse'y ==" -ForegroundColor Cyan
Invoke-Avr @("-U", "lfuse:r:-:h", "-U", "hfuse:r:-:h", "-U", "efuse:r:-:h", "-U", "lock:r:-:h")
Write-Host "Zwykle: lfuse 0xFF (kwarc 16 MHz), hfuse 0xD9 lub 0xD8, efuse 0xFD. Fuse'ow NIE zmieniamy." -ForegroundColor DarkGray
if ($Test) { return }

if (-not $Hex) { throw "Podaj -Hex sciezka\do\marlin_THC601.hex" }
$Hex = (Resolve-Path $Hex).Path

$stamp = Get-Date -Format "yyyyMMdd_HHmmss"
$bk = Join-Path $PSScriptRoot "backup_$stamp"
New-Item -ItemType Directory -Path $bk | Out-Null
Write-Host "== Kopia zapasowa do $bk ==" -ForegroundColor Cyan
Invoke-Avr @("-U", "flash:r:$bk\flash_oryginal.hex:i",
             "-U", "eeprom:r:$bk\eeprom_oryginal.hex:i",
             "-U", "lfuse:r:$bk\lfuse.txt:h", "-U", "hfuse:r:$bk\hfuse.txt:h",
             "-U", "efuse:r:$bk\efuse.txt:h")
if ((Get-Item "$bk\flash_oryginal.hex").Length -lt 1000) { throw "Kopia flash wyglada na pusta - przerywam." }

$ans = Read-Host "Kopia gotowa. Wgrac $Hex (kasuje oryginalny firmware)? [tak/nie]"
if ($ans -ne "tak") { Write-Host "Przerwano."; return }

Write-Host "== Wgrywanie firmware ==" -ForegroundColor Cyan
Invoke-Avr @("-e", "-U", "flash:w:${Hex}:i")
Write-Host "Gotowe. Odlacz PICkit, podlacz drukarke USB i wyslij M502 a potem M500." -ForegroundColor Green
Write-Host "Powrot do oryginalu: avrdude -c $Programmer -p m2560 -e -U flash:w:$bk\flash_oryginal.hex:i -U eeprom:w:$bk\eeprom_oryginal.hex:i"
