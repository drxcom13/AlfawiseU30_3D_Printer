# Wysyla plik G-code przez USB linia po linii (czeka na "ok" po kazdej).
# Uzycie: .\drukuj_usb.ps1 -Plik kostka_20mm.gcode [-Port COM24]
# Port otwierany bez DTR, zeby nie restartowac plyty. Przerwanie: Ctrl+C / zatrzymanie zadania,
# potem w razie potrzeby M524 / M104 S0 / M140 S0 z ekranu lub USB.
param([Parameter(Mandatory)][string]$Plik, [string]$Port = "COM24")

$lines = Get-Content $Plik | ForEach-Object { ($_ -replace ';.*$', '').Trim() } | Where-Object { $_ }
$p = New-Object System.IO.Ports.SerialPort $Port, 115200, None, 8, One
$p.NewLine = "`n"; $p.DtrEnable = $false; $p.RtsEnable = $false; $p.ReadTimeout = 1000
$p.Open()
function Log($m) { [Console]::Out.WriteLine(("{0} {1}" -f (Get-Date -Format HH:mm:ss), $m)); [Console]::Out.Flush() }
try {
  Start-Sleep -Seconds 1; $null = $p.ReadExisting()
  $n = $lines.Count; $i = 0; $lastPct = -1
  foreach ($l in $lines) {
    $i++
    $p.WriteLine($l)
    while ($true) {
      try { $r = $p.ReadLine().Trim() } catch [TimeoutException] { continue }
      if ($r -match '^ok') { break }
      if ($r -match 'Error|halted|kill') { Log "BLAD: $r (linia ${i}: $l)"; throw "przerwano" }
      if ($r -match 'T:' -and $l -match '^M1(09|90)') { Log "grzanie: $r" }
    }
    $pct = [int](100 * $i / $n)
    if ($pct -ne $lastPct -and $pct % 5 -eq 0) { Log "postep $pct% ($i/$n) $l"; $lastPct = $pct }
  }
  Log "KONIEC - wyslano $n linii"
} finally { $p.Close() }
