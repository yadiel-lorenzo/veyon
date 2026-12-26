# Installs Veyon and uses all added features with one connected computer and 32 computers which are powered off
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
$start = Get-Date
$setup = Get-ChildItem installer\*.exe | Select-Object -First 1
Say "installing $($setup.Name)"
Start-Process $setup.FullName -ArgumentList '/S' -Wait
$dir = "$env:ProgramFiles\Veyon"
$cli = "$dir\veyon-cli.exe"

# another name for this computer, which Veyon Master treats like a computer of a student
Add-Content "$env:SystemRoot\System32\drivers\etc\hosts" "`r`n127.0.0.1 student-pc"

& $cli authkeys create teacher | Out-Null
& $cli config set Authentication/Method 1 | Out-Null
& $cli config set Logging/LogLevel 5 | Out-Null
& $cli config set Master/AutoSelectCurrentLocation true | Out-Null
& $cli networkobjects add location "Room 237" | Out-Null
& $cli networkobjects add computer 'A-student' 'student-pc' "" "Room 237" | Out-Null
& $cli networkobjects add computer $env:COMPUTERNAME $env:COMPUTERNAME "" "Room 237" | Out-Null
foreach ($i in 1..32) { $n = '237-{0:d2}' -f $i; & $cli networkobjects add computer $n $n "" "Room 237" | Out-Null }
& $cli service restart | Out-Null
Start-Sleep 6
Say "processes: $((Get-Process veyon-* | ForEach-Object { "$($_.Name)/$($_.SessionId)" }) -join ' ')"

$m = Start-Process "$dir\veyon-master.exe" -PassThru
Start-Sleep 15
$m.Refresh(); $h = $m.MainWindowHandle
Say "master window '$($m.MainWindowTitle)'"
[W]::ShowWindow($h, 3) | Out-Null
[W]::SetForegroundWindow($h) | Out-Null
Start-Sleep 3
Shot 'master'

$AE = [System.Windows.Automation.AutomationElement]
function Find($name, $id = $m.Id) {
  $cond = New-Object System.Windows.Automation.AndCondition (New-Object System.Windows.Automation.PropertyCondition ($AE::ProcessIdProperty), $id), (New-Object System.Windows.Automation.PropertyCondition ($AE::NameProperty), $name)
  $AE::RootElement.FindFirst([System.Windows.Automation.TreeScope]::Descendants, $cond)
}
function ClickOn($name, $id = $m.Id) {
  $e = Find $name $id
  if (!$e) { Say "  '$name' not found"; return $false }
  $r = $e.Current.BoundingRectangle
  [W]::Click([int]($r.X + $r.Width / 2), [int]($r.Y + $r.Height / 3))
  return $true
}
function Frozen($seconds) {
  $sw = [System.Diagnostics.Stopwatch]::StartNew(); $frozen = 0.0
  while ($sw.Elapsed.TotalSeconds -lt $seconds) {
    if ($m.HasExited) { return "MASTER CRASHED 0x$('{0:X}' -f $m.ExitCode)" }
    $a = $sw.Elapsed.TotalSeconds
    if (![W]::Alive($h)) { $frozen += $sw.Elapsed.TotalSeconds - $a }
    Start-Sleep -Milliseconds 100
  }
  "frozen $([math]::Round($frozen, 1)) s"
}
function Menu($button, $item, $wait = 7) {
  [W]::SetForegroundWindow($h) | Out-Null
  if (!(ClickOn $button)) { return }
  Start-Sleep 1
  if (!(ClickOn $item)) { [System.Windows.Forms.SendKeys]::SendWait('{ESC}'); return }
  Say "$button > $item : $(Frozen $wait)"
}
function Policy { $k = 'HKLM:\SOFTWARE\Policies\Microsoft\Edge'; foreach ($p in 'URLBlocklist', 'URLAllowlist') { $v = Get-ItemProperty "$k\$p" -ErrorAction SilentlyContinue; if ($v) { "$p=" + (($v.PSObject.Properties | Where-Object Name -match '^\d+$' | ForEach-Object Value) -join ',') } } }
function Rule { netsh advfirewall firewall show rule name="Veyon Internet Access Control" | Out-Null; $LASTEXITCODE -eq 0 }
function Workers { (Get-Process veyon-worker -ErrorAction SilentlyContinue | ForEach-Object { "$($_.Id):'$($_.MainWindowTitle)'" }) -join ' ' }

# printing
Say "spooler before: $((Get-Service Spooler).Status)"
Menu 'Restrict' 'Block printing'
Say "spooler after block: $((Get-Service Spooler).Status)"
Shot 'print-blocked'
Menu 'Restrict' 'Allow printing'
Say "spooler after allow: $((Get-Service Spooler).Status)"

# camera
Menu 'Restrict' 'Turn off camera'
Say "camera state: $((Get-ItemProperty 'HKLM:\SOFTWARE\Veyon Solutions\VeyonRestrictions' -ErrorAction SilentlyContinue).CameraBlockedSince)"
Menu 'Restrict' 'Turn on camera'

# Internet
Menu 'Restrict' 'Block Internet' 5
Say "firewall rule after block: $(Rule); connection possible: $((New-Object System.Net.Sockets.TcpClient).ConnectAsync('1.1.1.1', 443).Wait(2500))"
Menu 'Restrict' 'Allow Internet' 5
Say "firewall rule after allow: $(Rule)"
Start-Sleep 3

# websites
$edge = "${env:ProgramFiles(x86)}\Microsoft\Edge\Application\msedge.exe"
Start-Process $edge -ArgumentList '--no-first-run', 'https://example.com'
Start-Sleep 8
Menu 'Restrict' 'Approved websites only'
Say "policy approved: $(Policy)"
Start-Process $edge -ArgumentList 'https://example.org'
Start-Sleep 6
Shot 'web-blocked'
Menu 'Restrict' 'All websites (unrestricted)'
Say "policy unrestricted: $(Policy)"
Start-Process $edge -ArgumentList 'https://example.net'
Start-Sleep 5
Shot 'web-allowed'
Stop-Process -Name msedge -Force -ErrorAction SilentlyContinue

# register
Menu 'Register' 'Ask students for their names' 8
Say "workers: $(Workers)"
Shot 'register-dialog'
$w = Get-Process veyon-worker -ErrorAction SilentlyContinue | Where-Object MainWindowTitle -eq 'Student register' | Select-Object -First 1
if ($w) {
  [W]::SetForegroundWindow($w.MainWindowHandle) | Out-Null
  Start-Sleep 1
  [System.Windows.Forms.SendKeys]::SendWait('Maria Rivera{ENTER}')
  Start-Sleep 5
  Shot 'register-done'
  Say "stored name: $((Get-ItemProperty 'HKLM:\SOFTWARE\Veyon Solutions\VeyonStudentRegister' -ErrorAction SilentlyContinue).Name)"
}
Menu 'Register' 'Sign out students' 5

# chat
Menu 'Messages' 'Chat' 5
[System.Windows.Forms.SendKeys]::SendWait('Hello class{ENTER}')
Say "chat message: $(Frozen 8)"
Say "workers: $(Workers)"
Shot 'chat'

# lock
[W]::SetForegroundWindow($h) | Out-Null
if (ClickOn 'Lock') { Say "Lock: $(Frozen 10)"; Say "workers: $((Get-Process veyon-worker -ErrorAction SilentlyContinue).Count)"; Shot 'locked' }
& $cli feature stop student-pc ScreenLock | Out-Host
Start-Sleep 6
Shot 'unlocked'

# exam
& $cli feature start student-pc StartExam '{"url":"https://example.com","browser":1}' | Out-Host
Start-Sleep 10
Say "exam browser running: $([bool](Get-CimInstance Win32_Process -Filter "Name='msedge.exe'" | Where-Object CommandLine -match 'kiosk'))"
Shot 'exam'
& $cli feature start student-pc EndExam | Out-Host
Start-Sleep 4
Say "exam browser running after end: $([bool](Get-CimInstance Win32_Process -Filter "Name='msedge.exe'" | Where-Object CommandLine -match 'kiosk'))"

# refresh
if (ClickOn 'Refresh') { Say "Refresh: $(Frozen 12)"; Shot 'refresh' }

Get-WinEvent -FilterHashtable @{LogName = 'Application'; StartTime = $start; Id = 1000, 1002; ProviderName = 'Application Error', 'Application Hang' } -ErrorAction SilentlyContinue | ForEach-Object { Say ("CRASH: " + (($_.Message -split "`n" | Select-Object -First 9) -join ' ; ')) }
Get-ChildItem "$env:TEMP\Veyon*.log", "$env:SystemRoot\Temp\Veyon*.log", "$env:SystemRoot\SystemTemp\Veyon*.log" -ErrorAction SilentlyContinue | ForEach-Object { Copy-Item $_ results; $n = $_.Name; Get-Content $_ | Where-Object { $_ -match 'WARN|CRIT|ERR' } | Select-Object -Last 25 | ForEach-Object { Write-Host "[LOG:$n] $_" } }
Say 'done'
