# Kalibracja PID przez USB i zapis do EEPROM.
# Dysza: .\pid_autotune.ps1 -Port COM24 [-Temp 210] [-Cykle 8]
# Stol:  .\pid_autotune.ps1 -Port COM24 -Grzalka -1 -Temp 60
# Port otwierany bez DTR, zeby nie restartowac plyty.
param([string]$Port = "COM24", [int]$Grzalka = 0, [int]$Temp = 210, [int]$Cykle = 8, [int]$MaxSekund = 1800)

$off = if ($Grzalka -lt 0) { "M140 S0" } else { "M104 S0" }
$wzor = if ($Grzalka -lt 0) { 'M304' } else { 'M301' }
$p = New-Object System.IO.Ports.SerialPort $Port, 115200, None, 8, One
$p.NewLine = "`n"; $p.DtrEnable = $false; $p.RtsEnable = $false; $p.ReadTimeout = 1000
$p.Open()
try {
  Start-Sleep -Seconds 1; $null = $p.ReadExisting()
  $p.WriteLine("M303 E$Grzalka S$Temp C$Cykle U1")
  $sw = [Diagnostics.Stopwatch]::StartNew(); $ok = $false
  while ($sw.Elapsed.TotalSeconds -lt $MaxSekund) {
    try { $l = $p.ReadLine().Trim() } catch [TimeoutException] { continue }
    if ($l -match 'bias|Kp|Ki|Kd|finished|failed|Error|halted|Cycles|B:') {
      [Console]::Out.WriteLine(("{0,5:N0}s  {1}" -f $sw.Elapsed.TotalSeconds, $l)); [Console]::Out.Flush()
    }
    if ($l -match 'Autotune finished') { $ok = $true }
    if ($ok -and $l -match '^ok') { break }
    if ($l -match 'failed|Error|halted') { break }
  }
  $p.WriteLine($off); Start-Sleep -Seconds 1
  if ($ok) {
    $p.WriteLine("M500"); Start-Sleep -Seconds 2; $p.ReadExisting()
    $p.WriteLine("M503"); Start-Sleep -Seconds 2
    ($p.ReadExisting() -split "`n" | Select-String $wzor) -join "`n"
    "ZAPISANO"
  } else { "KALIBRACJA NIEUDANA - nic nie zapisano" }
} finally { try { $p.WriteLine($off) } catch {}; $p.Close() }
