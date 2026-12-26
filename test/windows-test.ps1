# Installs Veyon, adds a room with 32 computers which are powered off and uses Lock and Chat
$ErrorActionPreference = 'Continue'
New-Item -ItemType Directory -Force results | Out-Null
Add-Type -AssemblyName System.Windows.Forms, System.Drawing, UIAutomationClient, UIAutomationTypes
Add-Type @'
using System; using System.Runtime.InteropServices;
public class W {
 [DllImport("user32.dll")] public static extern bool SetCursorPos(int x,int y);
 [DllImport("user32.dll")] public static extern void mouse_event(uint f,uint x,uint y,uint d,UIntPtr e);
 [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
 [DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr h,int c);
 [DllImport("user32.dll")] public static extern IntPtr SendMessageTimeout(IntPtr h,uint m,UIntPtr w,IntPtr l,uint f,uint t,out UIntPtr r);
 public static bool Alive(IntPtr h){ UIntPtr r; return SendMessageTimeout(h,0,UIntPtr.Zero,IntPtr.Zero,2,500,out r)!=IntPtr.Zero; }
 public static void Click(int x,int y){ SetCursorPos(x,y); System.Threading.Thread.Sleep(150); mouse_event(2,0,0,0,UIntPtr.Zero); mouse_event(4,0,0,0,UIntPtr.Zero); }
}
'@
function Say($t) { Write-Host "[TEST] $t" }
function Shot($name) {
  try {
    $b = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds
    $bmp = New-Object System.Drawing.Bitmap $b.Width, $b.Height
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.CopyFromScreen(0, 0, 0, 0, $bmp.Size)
    $bmp.Save("$pwd\results\$name.png")
    $small = New-Object System.Drawing.Bitmap $bmp, ([int]($b.Width * 0.75)), ([int]($b.Height * 0.75))
    $ms = New-Object System.IO.MemoryStream
    $small.Save($ms, [System.Drawing.Imaging.ImageFormat]::Jpeg)
    Write-Host "[SHOT:$name]$([Convert]::ToBase64String($ms.ToArray()))"
  } catch { Say "screenshot failed: $_" }
}
function Crashes($since) {
  Get-WinEvent -FilterHashtable @{LogName = 'Application'; StartTime = $since; Id = 1000, 1002 } -ErrorAction SilentlyContinue | ForEach-Object {
    Say ("CRASH EVENT: " + (($_.Message -split "`n" | Select-Object -First 9) -join ' ; '))
  }
}

$start = Get-Date
$setup = Get-ChildItem installer\*.exe | Select-Object -First 1
Say "installing $($setup.Name)"
Start-Process $setup.FullName -ArgumentList '/S' -Wait
$dir = "$env:ProgramFiles\Veyon"
$cli = "$dir\veyon-cli.exe"
Say "session $((Get-Process -Id $pid).SessionId), user $env:USERNAME, computer $env:COMPUTERNAME"
query user

& $cli authkeys create teacher | Out-Host
& $cli config set Authentication/Method 1 | Out-Null
& $cli config set Master/AutoSelectCurrentLocation true | Out-Null
& $cli networkobjects add location "Room 237" | Out-Null
& $cli networkobjects add computer $env:COMPUTERNAME $env:COMPUTERNAME "" "Room 237" | Out-Null
foreach ($i in 1..32) { $n = '237-{0:d2}' -f $i; & $cli networkobjects add computer $n $n "" "Room 237" | Out-Null }

# how long does Windows need for looking up a computer which is powered off?
$t = Measure-Command { try { [System.Net.Dns]::GetHostAddresses('237-01') } catch {} }
Say "name lookup of a missing computer takes $([int]$t.TotalMilliseconds) ms"

# --- student side: run the lock worker with a minimal replacement for the server
& $cli service stop | Out-Null
Start-Sleep 3
Stop-Process -Name veyon-server -Force -ErrorAction SilentlyContinue
$lock = '{ccb535a2-1d24-4cc1-a709-8b47d2b2ac79}'
try {
  $session = (Get-Process -Id $pid).SessionId
  $listeners = foreach ($p in 11300, (11300 + $session) | Select-Object -Unique) { $l = [System.Net.Sockets.TcpListener]::new([System.Net.IPAddress]::Loopback, $p); $l.Start(); $l }
  $psi = New-Object System.Diagnostics.ProcessStartInfo "$dir\veyon-worker.exe", $lock
  $psi.RedirectStandardInput = $true; $psi.UseShellExecute = $false
  $w = [System.Diagnostics.Process]::Start($psi)
  $w.StandardInput.Write("token`n"); $w.StandardInput.Flush()
  $c = $null
  for ($i = 0; $i -lt 100 -and !$c; $i++) { foreach ($l in $listeners) { if ($l.Pending()) { $c = $l.AcceptTcpClient() } }; Start-Sleep -Milliseconds 100 }
  Say "worker connected: $([bool]$c)"
  if ($c) {
    Start-Sleep 1
    $s = $c.GetStream()
    $b = [Convert]::FromBase64String('AAAAJwAAAB4AzLU1oh0kTMGnCYtH0rKseQAAAAIAAAAAAAAAAAgAAAAAAA=='); $s.Write($b, 0, $b.Length); $s.Flush()
    Start-Sleep 8
    Say "lock worker running after lock: $(!$w.HasExited)"
    Shot 'locked'
    $b = [Convert]::FromBase64String('AAAAJwAAAB4AzLU1oh0kTMGnCYtH0rKseQAAAAIAAAAAAQAAAAgAAAAAAA=='); $s.Write($b, 0, $b.Length); $s.Flush()
    if (!$w.WaitForExit(20000)) { Say 'worker does not exit after unlock'; $w.Kill() } else { Say "worker exit code after unlock: $($w.ExitCode)" }
  }
  $listeners | ForEach-Object { $_.Stop() }
} catch { Say "worker test failed: $_" }
Crashes $start

# --- teacher side
& $cli service start | Out-Null
Start-Sleep 5
$m = Start-Process "$dir\veyon-master.exe" -PassThru
for ($i = 0; $i -lt 60; $i++) { Start-Sleep 1; $m.Refresh(); if ($m.HasExited -or $m.MainWindowHandle -ne 0) { break } }
Say "master running: $(!$m.HasExited), window: $($m.MainWindowHandle) '$($m.MainWindowTitle)'"
Start-Sleep 8
$h = $m.MainWindowHandle
[W]::ShowWindow($h, 3) | Out-Null
[W]::SetForegroundWindow($h) | Out-Null
Start-Sleep 3
Shot 'master'

function Find($name) {
  $cond = New-Object System.Windows.Automation.AndCondition (New-Object System.Windows.Automation.PropertyCondition ([System.Windows.Automation.AutomationElement]::ProcessIdProperty), $m.Id), (New-Object System.Windows.Automation.PropertyCondition ([System.Windows.Automation.AutomationElement]::NameProperty), $name)
  [System.Windows.Automation.AutomationElement]::RootElement.FindFirst([System.Windows.Automation.TreeScope]::Descendants, $cond)
}
function ClickOn($name) {
  $e = Find $name
  if (!$e) { Say "'$name' not found"; return $false }
  $r = $e.Current.BoundingRectangle
  [W]::Click([int]($r.X + $r.Width / 2), [int]($r.Y + $r.Height / 3))
  return $true
}
function Watch($what) {
  $sw = [System.Diagnostics.Stopwatch]::StartNew(); $frozen = 0.0
  while ($sw.Elapsed.TotalSeconds -lt 12 -or ($frozenNow -and $sw.Elapsed.TotalSeconds -lt 150)) {
    if ($m.HasExited) { Say "$what : MASTER CRASHED, exit code 0x$('{0:X}' -f $m.ExitCode) after $([int]$sw.Elapsed.TotalSeconds) s"; return $false }
    $a = $sw.Elapsed.TotalSeconds
    $frozenNow = ![W]::Alive($h)
    if ($frozenNow) { $frozen += $sw.Elapsed.TotalSeconds - $a }
    Start-Sleep -Milliseconds 100
  }
  Say "$what : master alive, frozen for $([math]::Round($frozen, 1)) s"
  return $true
}

if (!$m.HasExited) {
  if (ClickOn 'Lock') { $ok = Watch 'Lock'; Shot 'after-lock' }
  if (!$m.HasExited) { if (ClickOn 'Unlock') { $ok = Watch 'Unlock' } }
  if (!$m.HasExited) {
    if (ClickOn 'Messages') { Start-Sleep 2; Shot 'messages-menu'; if (ClickOn 'Chat') { $ok = Watch 'Chat'; Shot 'after-chat' } }
  }
}
Crashes $start
Say 'done'
