# lock on the desktop and on the sign-in screen, the pictures are compared
$ast = [System.Management.Automation.Language.Parser]::ParseFile("$PSScriptRoot/windows-test.ps1", [ref]$null, [ref]$null)
foreach ($f in $ast.FindAll({ $args[0] -is [System.Management.Automation.Language.FunctionDefinitionAst] }, $false)) { . ([scriptblock]::Create($f.Extent.Text)) }
$script:failed = @()
function Check($name, $ok, $details = '') { Say "$(if ($ok) { 'OK  ' } else { 'FAIL' }) $name $details"; if (!$ok) { $script:failed += $name } }
Add-Type 'using System; using System.Runtime.InteropServices; public class Y { [DllImport("user32.dll", CharSet = CharSet.Unicode)] public static extern IntPtr FindWindow(string c, IntPtr n); [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr w); [DllImport("user32.dll")] public static extern bool LockWorkStation(); }'
$setup = Get-ChildItem installer\*.exe | Select-Object -First 1
Say "installing $($setup.Name)"
Start-Process $setup.FullName -ArgumentList '/S' -Wait
$dir = "$env:ProgramFiles\Veyon"; $cli = "$dir\veyon-cli.exe"
Add-Content "$env:SystemRoot\System32\drivers\etc\hosts" "`r`n127.0.0.1 student-pc"
& $cli authkeys create teacher | Out-Null
& $cli config set Authentication/Method 1 | Out-Null
& $cli config set Logging/LogLevel 5 | Out-Null
& $cli service restart | Out-Null
Start-Sleep 8
$filters = (Get-ItemProperty 'HKLM:\SYSTEM\CurrentControlSet\Control\Class\{4d36e96b-e325-11ce-bfc1-08002be10318}').UpperFilters -join ' '
Check 'keyboard driver stays installed after the service has been restarted' ($filters -match '\bkeyboard\b') $filters
$key = Get-ChildItem "$env:ProgramData\Veyon\keys\private\teacher" -Recurse -File | Select-Object -First 1
# the connection of the Android app is used to get the picture
git -c core.autocrlf=false clone -q --depth 1 -b android-app https://github.com/yadiel-lorenzo/veyon app
Expand-Archive app\android-app.zip appsrc
$patch = "$env:ProgramFiles\Git\usr\bin\patch.exe"
Get-ChildItem app\teacher-app\*.patch | Sort-Object Name | ForEach-Object { & $patch -s --binary -d appsrc -p1 -i $_.FullName | Out-Host }
$java = "$pwd\appsrc\src\io\github\yadiellorenzo\veyonteacher"
New-Item -ItemType Directory -Force classes | Out-Null
& javac -nowarn -encoding UTF-8 -d classes (@('Client', 'Features', 'Gate', 'Key', 'Login', 'Screen', 'Timers', 'Wire' | ForEach-Object { "$java\$_.java" }) + "$PSScriptRoot\S.java") 2>&1 | Out-Host
$port = @(Get-NetTCPConnection -State Listen | Where-Object { $_.LocalPort -ge 11100 -and $_.LocalPort -lt 11200 -and (Get-Process -Id $_.OwningProcess).Name -eq 'veyon-server' } | Select-Object -ExpandProperty LocalPort -Unique | Sort-Object)[0]
# what the teacher sees, as a small picture
function Picture($name) {
  $file = "$pwd\results\$name.png"
  foreach ($try in 1..3) {
    $out = & java -cp classes io.github.yadiellorenzo.veyonteacher.S $key.FullName $port $file 2>&1 | Out-String
    if (Test-Path $file) { break }
    Start-Sleep 3
  }
  if (!(Test-Path $file)) { Say "no picture ${name}: $out"; return $null }
  $big = [System.Drawing.Image]::FromFile($file)
  $small = New-Object System.Drawing.Bitmap $big, 32, 18
  $log = New-Object System.Drawing.Bitmap $big, 480, 270
  $ms = New-Object System.IO.MemoryStream; $log.Save($ms, [System.Drawing.Imaging.ImageFormat]::Jpeg)
  Write-Host "[SHOT:$name]$([Convert]::ToBase64String($ms.ToArray()))"
  $big.Dispose()
  return $small
}
function Difference($a, $b) {
  if (!$a -or !$b) { return 999 }
  $sum = 0
  foreach ($x in 0..31) { foreach ($y in 0..17) { $p = $a.GetPixel($x, $y); $q = $b.GetPixel($x, $y); $sum += [Math]::Abs($p.R - $q.R) + [Math]::Abs($p.G - $q.G) + [Math]::Abs($p.B - $q.B) } }
  [int]($sum / (32 * 18 * 3))
}
function TaskbarHidden($seconds) { $n = 0; $sw = [System.Diagnostics.Stopwatch]::StartNew(); while ($sw.Elapsed.TotalSeconds -lt $seconds) { if (![Y]::IsWindowVisible([Y]::FindWindow('Shell_TrayWnd', [IntPtr]::Zero)) -or ![Y]::IsWindowVisible([Y]::FindWindow('Progman', [IntPtr]::Zero))) { $n++ }; Start-Sleep -Milliseconds 50 }; $n }
function Lock($command) { Start-Process $cli -ArgumentList 'feature', $command, 'student-pc', 'ScreenLock' -WindowStyle Hidden }
function Cover { @(Get-CimInstance Win32_Process -Filter "Name='veyon-worker.exe'" | Where-Object CommandLine -match 'd1f6b0a3').Count }
function Scheme { ((powercfg /getactivescheme) -join '') -replace '.*GUID: ([0-9a-f-]+).*', '$1' }
$hid = (Get-Service hidserv -ErrorAction SilentlyContinue).Status
$scheme = Scheme

$desktop = Picture 'desktop'
Lock 'start'; $hidden = TaskbarHidden 8
$locked = Picture 'locked'
Check 'lock covers the desktop' ((Difference $desktop $locked) -gt 15) (Difference $desktop $locked)
Check 'power buttons are turned off' ((Scheme) -like '2699bf3e*') (Scheme)
Check 'prepared for Ctrl+Alt+Del' ((Cover) -eq 1) (Cover)
Lock 'stop'; $hidden += TaskbarHidden 8
$unlocked = Picture 'unlocked'
Check 'desktop is back' ((Difference $desktop $unlocked) -lt 12) (Difference $desktop $unlocked)
Check 'taskbar and desktop are never hidden' ($hidden -eq 0) $hidden
Check 'service for special keys is back' ((Get-Service hidserv -ErrorAction SilentlyContinue).Status -eq $hid) $hid
Check 'power scheme is back' ((Scheme) -eq $scheme) "$(Scheme) $((powercfg /list) -match '2699bf3e')"
Check 'all programs of the lock are closed' ((Cover) -eq 0) (Cover)

# unlocked before the lock is complete
Lock 'start'; Start-Sleep -Milliseconds 700; Lock 'stop'; Start-Sleep 10
Check 'unlocked while being locked' ((Difference $desktop (Picture 'fast')) -lt 12)

# sign-in screen appears while the computer is locked, like after Ctrl+Alt+Del
Lock 'start'; Start-Sleep 7
[Y]::LockWorkStation() | Out-Null; Start-Sleep 4
$cover = Picture 'locked-then-sign-in'
Check 'lock stays visible when the sign-in screen appears' ((Difference $locked $cover) -lt 12) (Difference $locked $cover)
Lock 'stop'; Start-Sleep 6
$signIn = Picture 'sign-in'
Check 'sign-in screen appears' ((Difference $desktop $signIn) -gt 10 -and (Difference $locked $signIn) -gt 10) (Difference $desktop $signIn)
Lock 'start'; Start-Sleep 7
$cover = Picture 'sign-in-locked'
Check 'lock is shown on the sign-in screen' ((Difference $locked $cover) -lt 12) "$(Difference $locked $cover), programs: $(Cover)"
Lock 'stop'; Start-Sleep 6
$open = Picture 'sign-in-unlocked'
Check 'sign-in screen is back' ((Difference $signIn $open) -lt 14 -and (Cover) -eq 0) "$(Difference $signIn $open), programs: $(Cover)"
Say "FAILED: $($script:failed -join ', ')"
Publish 'Lock'
if ($script:failed.Count) { [Environment]::Exit(1) }
