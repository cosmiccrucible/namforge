# Runs the NamEngine test exes of a Visual Studio build and writes one log per exe and mode.
#   .\run_tests.ps1 -BuildDir <cmake build dir> -LogDir <folder> [-Exes ne_auto,ne_sse2,ne_scalar] [-Config Release]
# Prints one line per log: exit code and the PASS / FAIL line counts. Timing is run alone at the end (-NoTiming skips it).
param(
  [Parameter(Mandatory = $true)][string]$BuildDir,
  [Parameter(Mandatory = $true)][string]$LogDir,
  [string[]]$Exes = @('ne_auto', 'ne_sse2', 'ne_avx', 'ne_scalar'),
  [string]$Config = 'Release',
  [int]$Parallel = 4,
  [switch]$NoTiming
)
New-Item -ItemType Directory -Force $LogDir | Out-Null
$modes = @('info', 'front', 'parity', 'scale', 'policy', 'group', 'nan', 'clamp', 'xfade', 'alloc', 'stress', 'guard')
$jobs = @()
foreach ($exe in $Exes) {
  $path = Join-Path $BuildDir "$Config/$exe.exe"
  foreach ($m in $modes) {
    $log = Join-Path $LogDir "$exe-$m.log"
    $jobs += [pscustomobject]@{ Exe = $exe; Mode = $m; Path = $path; Log = $log }
  }
}
$running = @()
foreach ($j in $jobs) {
  while (@($running | Where-Object { -not $_.HasExited }).Count -ge $Parallel) { Start-Sleep -Milliseconds 300 }
  $p = Start-Process -FilePath $j.Path -ArgumentList @($j.Mode, 'all') -RedirectStandardOutput $j.Log -RedirectStandardError ($j.Log + '.err') -NoNewWindow -PassThru
  $running += $p
  $j | Add-Member -NotePropertyName Proc -NotePropertyValue $p
}
$running | ForEach-Object { $_.WaitForExit() }
foreach ($j in $jobs) {
  $txt = Get-Content $j.Log -ErrorAction SilentlyContinue
  $pass = @($txt | Where-Object { $_ -match ' PASS$' -and $_ -notmatch 'SUMMARY|ALL PASS' }).Count
  $fail = @($txt | Where-Object { $_ -match ' FAIL$' }).Count
  '{0,-11} {1,-7} exit={2} pass_lines={3} fail_lines={4}  {5}' -f $j.Exe, $j.Mode, $j.Proc.ExitCode, $pass, $fail, $j.Log
}
if (-not $NoTiming) { foreach ($exe in $Exes) {
  $path = Join-Path $BuildDir "$Config/$exe.exe"
  & $path timing all *> (Join-Path $LogDir "$exe-timing.log")
} }
