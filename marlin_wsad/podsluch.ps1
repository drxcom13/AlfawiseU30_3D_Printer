# Podsluch linii ekranu (USART2) przez przejsciowke USB-UART - tylko odbior.
# Uzycie: .\podsluch.ps1 -Port COM17 -Sekundy 180
# Zapisuje surowe bajty (.bin) i czytelny log (hex + tekst, z czasem) do katalogu podsluch\.
param([string]$Port = "COM17", [int]$Baud = 115200, [int]$Sekundy = 180)

$dir = Join-Path $PSScriptRoot "podsluch"
New-Item -ItemType Directory -Force $dir | Out-Null
$stamp = Get-Date -Format "yyyyMMdd_HHmmss"
$bin = Join-Path $dir "podsluch_$stamp.bin"
$log = Join-Path $dir "podsluch_$stamp.txt"

$p = New-Object System.IO.Ports.SerialPort $Port, $Baud, None, 8, One
$p.DtrEnable = $false; $p.RtsEnable = $false
$p.Open()
$fs = [System.IO.File]::Create($bin)
$sw = [System.Diagnostics.Stopwatch]::StartNew()
"Podsluch $Port @ $Baud przez $Sekundy s -> $log"
try {
  while ($sw.Elapsed.TotalSeconds -lt $Sekundy) {
    $n = $p.BytesToRead
    if ($n -gt 0) {
      $buf = New-Object byte[] $n
      $n = $p.Read($buf, 0, $n)
      $fs.Write($buf, 0, $n); $fs.Flush()
      $hex = ($buf[0..($n-1)] | ForEach-Object { $_.ToString('X2') }) -join ' '
      $txt = -join ($buf[0..($n-1)] | ForEach-Object { if ($_ -ge 32 -and $_ -lt 127) { [char]$_ } elseif ($_ -eq 10) { '\n' } elseif ($_ -eq 13) { '\r' } else { '.' } })
      $line = "{0,9:F3}s  {1}  |  {2}" -f $sw.Elapsed.TotalSeconds, $hex, $txt
      Add-Content -Path $log -Value $line -Encoding utf8
      $line
    }
    Start-Sleep -Milliseconds 20
  }
} finally { $fs.Close(); $p.Close() }
"Koniec. Bajtow: $((Get-Item $bin).Length)"
