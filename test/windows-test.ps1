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
 [DllImport("user32.dll")] public static extern bool PostMessage(IntPtr h,uint m,IntPtr w,IntPtr l);
 [DllImport("user32.dll")] static extern bool EnumWindows(P p,IntPtr l);
 [DllImport("user32.dll",CharSet=CharSet.Unicode)] static extern int GetClassName(IntPtr h,System.Text.StringBuilder s,int n);
 [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr h,out uint p);
 delegate bool P(IntPtr h,IntPtr l);
 // windows which receive the clicks on the icons next to the clock
 public static System.Collections.Generic.List<IntPtr> TrayWindows(){ var r=new System.Collections.Generic.List<IntPtr>(); EnumWindows((h,l)=>{ var s=new System.Text.StringBuilder(256); GetClassName(h,s,256); uint p; GetWindowThreadProcessId(h,out p); string n=""; try{n=System.Diagnostics.Process.GetProcessById((int)p).ProcessName;}catch{} if(s.ToString().Contains("TrayIcon")&&n.StartsWith("veyon-worker")) r.Add(h); return true;},IntPtr.Zero); return r; }
 [DllImport("user32.dll")] public static extern void keybd_event(byte k,byte s,uint f,UIntPtr e);
 [DllImport("user32.dll",CharSet=CharSet.Unicode)] static extern int GetWindowText(IntPtr h,System.Text.StringBuilder s,int n);
 [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr h);
 // titles of the visible windows of a program from the front to the back
 public static System.Collections.Generic.List<string> Order(int id){ var r=new System.Collections.Generic.List<string>(); EnumWindows((h,l)=>{ uint p; GetWindowThreadProcessId(h,out p); var s=new System.Text.StringBuilder(256); GetWindowText(h,s,256); if(p==id&&IsWindowVisible(h)&&s.Length>0) r.Add(s.ToString()); return true;},IntPtr.Zero); return r; }
 public static bool Alive(IntPtr h){ UIntPtr r; return SendMessageTimeout(h,0,UIntPtr.Zero,IntPtr.Zero,2,500,out r)!=IntPtr.Zero; }
 public static void Click(int x,int y){ SetCursorPos(x-9,y-3); System.Threading.Thread.Sleep(120); SetCursorPos(x,y); System.Threading.Thread.Sleep(150); mouse_event(2,0,0,0,UIntPtr.Zero); mouse_event(4,0,0,0,UIntPtr.Zero); }
}
'@
# results are also shown on the page of the run
$script:lines = @()
function Say($t) { Write-Host "[TEST] $t"; $script:lines += "$t" }
function Check($name, $ok, $details = '') { Say "$(if ($ok) { 'OK  ' } else { 'FAIL' }) $name $details" }
function Publish($title) { if ($script:lines) { Write-Host "::notice title=$title::$((($script:lines -join "`n").Replace('%', '%25').Replace("`r", '').Replace("`n", '%0A')))"; $script:lines = @() } }
function Shot($name) {
  try {
    $b = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds
    $bmp = New-Object System.Drawing.Bitmap $b.Width, $b.Height
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.CopyFromScreen(0, 0, 0, 0, $bmp.Size)
    $bmp.Save("$pwd\results\$name.png")
    $small = New-Object System.Drawing.Bitmap $bmp, ([int]($b.Width * 0.4)), ([int]($b.Height * 0.4))
    $ms = New-Object System.IO.MemoryStream
    $small.Save($ms, [System.Drawing.Imaging.ImageFormat]::Jpeg)
    Write-Host "[SHOT:$name]$([Convert]::ToBase64String($ms.ToArray()))"
  } catch { Say "screenshot failed: $_" }
}
$start = Get-Date
try { Set-DisplayResolution -Width 1920 -Height 1080 -Force -ErrorAction Stop | Out-Null } catch { Say "resolution: $_" }
Start-Sleep 2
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
# visible element with the given name in any Veyon process
function Find($name) {
  $all = $AE::RootElement.FindAll([System.Windows.Automation.TreeScope]::Children, [System.Windows.Automation.Condition]::TrueCondition)
  $ids = if ($script:onlyMaster) { @($m.Id) } else { @(Get-Process veyon-* | ForEach-Object Id) }
  foreach ($w in $all) {
    if ($ids -notcontains $w.Current.ProcessId) { continue }
    if ($w.Current.Name -eq $name) { return $w }
    foreach ($n in $name, "$([char]0x2713) $name") {
      foreach ($e in $w.FindAll([System.Windows.Automation.TreeScope]::Descendants, (New-Object System.Windows.Automation.PropertyCondition ($AE::NameProperty), $n))) {
        $r = $e.Current.BoundingRectangle
        if (!$e.Current.IsOffscreen -and !$r.IsEmpty -and $r.Width -gt 4 -and $e.Current.ControlType -ne [System.Windows.Automation.ControlType]::Tab) { return $e }
      }
    }
  }
}
function Names {
  $ids = @(Get-Process veyon-* | ForEach-Object Id)
  $names = foreach ($w in $AE::RootElement.FindAll([System.Windows.Automation.TreeScope]::Children, [System.Windows.Automation.Condition]::TrueCondition)) {
    if ($ids -contains $w.Current.ProcessId) { "[$($w.Current.Name)]"; foreach ($e in $w.FindAll([System.Windows.Automation.TreeScope]::Descendants, [System.Windows.Automation.Condition]::TrueCondition)) { if (!$e.Current.IsOffscreen -and $e.Current.Name -and $e.Current.Name -notmatch '^237-') { $e.Current.Name } } }
  }
  ($names | Select-Object -Unique -First 45) -join ' | '
}
function ClickOn($name) {
  $e = Find $name
  if (!$e) { Start-Sleep 2; $e = Find $name }
  if (!$e) { Say "FAIL '$name' not found; there are: $(Names)"; return $false }
  $r = $e.Current.BoundingRectangle
  [W]::Click([int]($r.X + $r.Width / 2), [int]($r.Y + $r.Height / 2))
  return $true
}
function Front { [W]::SetForegroundWindow($h) | Out-Null; Start-Sleep -Milliseconds 500 }
function Keys($k) { [System.Windows.Forms.SendKeys]::SendWait($k) }
function CloseWindow($name) { $w = Find $name; if ($w) { try { $w.GetCurrentPattern([System.Windows.Automation.WindowPattern]::Pattern).Close() } catch { Say "close ${name}: $_" }; Start-Sleep 2 } }
function Frozen($seconds) {
  $sw = [System.Diagnostics.Stopwatch]::StartNew(); $frozen = 0.0
  while ($sw.Elapsed.TotalSeconds -lt $seconds) {
    if ($m.HasExited) { return "MASTER CRASHED 0x$('{0:X}' -f $m.ExitCode)" }
    $a = $sw.Elapsed.TotalSeconds
    if (![W]::Alive($h)) { $frozen += $sw.Elapsed.TotalSeconds - $a }
    Start-Sleep -Milliseconds 100
  }
  "(frozen $([math]::Round($frozen, 1)) s)"
}
function Ribbon($tab, $button, $wait = 6) {
  Front
  $script:onlyMaster = $true
  if (ClickOn $tab) {
    Start-Sleep 1
    if (ClickOn $button) { Say "     $tab > $button $(Frozen $wait)" }
  }
  $script:onlyMaster = $false
}
function Rule { netsh advfirewall firewall show rule name="Veyon Internet Access Control" | Out-Null; $LASTEXITCODE -eq 0 }
function WaitFor($seconds, $condition) { $sw = [System.Diagnostics.Stopwatch]::StartNew(); while ($sw.Elapsed.TotalSeconds -lt $seconds) { if (& $condition) { return $true }; Start-Sleep 1 }; $false }
# right click on the icon of the student next to the clock
function Tray($item) {
  $windows = [W]::TrayWindows()
  if ($windows.Count -eq 0) { Say 'FAIL no icon next to the clock'; return $false }
  [W]::SetCursorPos(900, 700) | Out-Null; Start-Sleep -Milliseconds 300
  [W]::PostMessage($windows[0], 0x8000 + 101, [IntPtr](400 + 400 * 65536), [IntPtr]0x7B) | Out-Null
  Start-Sleep 2
  Shot "tray-$($item -replace ' ', '-')"
  $ok = ClickOn $item
  if (!$ok) { Keys '{ESC}' }
  Start-Sleep 3
  $ok
}

# window and ribbon
Check 'Veyon Master is open' ($h -ne 0 -and [W]::Alive($h)) $m.MainWindowTitle
foreach ($t in 'Manage', 'Send', 'Restrict', 'Class', 'Administer', 'Home') { Front; Check "tab $t" (ClickOn $t); Start-Sleep 1; Shot "tab-$t" }
Check 'service is running' ((Get-Service VeyonService).Status -eq 'Running')
Check 'Explorer: Share with Veyon' (Test-Path -LiteralPath 'HKLM:\Software\Classes\*\shell\VeyonShare\command')
Publish '1 Window'

# help
Check 'icon next to the clock' ([W]::TrayWindows().Count -gt 0)
$icons = @(Get-ChildItem 'HKCU:\Control Panel\NotifyIconSettings' -ErrorAction SilentlyContinue | Get-ItemProperty | Where-Object ExecutablePath -like '*veyon-worker.exe')
Check 'icon is always visible' ($icons.Count -gt 0 -and @($icons | Where-Object IsPromoted -ne 1).Count -eq 0) "$($icons.Count) icons, promoted: $($icons.IsPromoted -join ',')"

# menus on Home
foreach ($menu in @('Register', 'Save attendance'), @('Restrict', 'Block printing'), @('Files', 'Collect files'), @('Present', 'Whiteboard')) {
  Front; $script:onlyMaster = $true; ClickOn 'Home' | Out-Null; Start-Sleep 1
  # the tab of the same name comes first
  $all = @($AE::RootElement.FindFirst([System.Windows.Automation.TreeScope]::Children, (New-Object System.Windows.Automation.PropertyCondition ($AE::ProcessIdProperty), $m.Id)).FindAll([System.Windows.Automation.TreeScope]::Descendants, (New-Object System.Windows.Automation.PropertyCondition ($AE::NameProperty), $menu[0])) | Where-Object { !$_.Current.IsOffscreen -and $_.Current.BoundingRectangle.Height -gt 40 })
  if ($all) { $r = $all[0].Current.BoundingRectangle; [W]::Click([int]($r.X + $r.Width / 2), [int]($r.Y + $r.Height / 2)); Start-Sleep 1 }
  Shot "home-$($menu[0])"
  Check "Home > $($menu[0]) > $($menu[1])" ([bool](Find $menu[1]))
  Keys '{ESC}'; $script:onlyMaster = $false
}
if (Tray 'Ask for help') { Check 'teacher sees the request' (WaitFor 6 { Find 'Help needed' }); Shot 'help' }
Check 'student can cancel' (Tray 'Cancel help request')
Start-Sleep 3
Check 'student can ask again' (Tray 'Ask for help')
Ribbon 'Class' 'Clear all requests' 4
Shot 'help-cleared'
Publish '2 Help'

# chat
if (Tray 'Chat with teacher') { Check 'chat window of the teacher opens' ([bool](Find 'My name in the chat:')); Shot 'chat' }
CloseWindow 'Chat with your teacher'
CloseWindow 'Class chat'
Check 'chat closed' (!(Find 'Class chat'))
Publish '3 Chat'

# hand in
New-Item -ItemType Directory -Force 'C:\HandIn', 'C:\Student' | Out-Null
'my essay' | Set-Content 'C:\Student\essay.txt'
Ribbon 'Class' 'Hand in' 4
Check 'hand in is not started automatically' ([bool](Find 'Start hand in'))
ClickOn 'Choose folder...' | Out-Null; Start-Sleep 3
Shot 'handin-folder'
Keys 'C:\HandIn'; Start-Sleep 1; Keys '{ENTER}'; Start-Sleep 2
if (Find 'Select Folder') { ClickOn 'Select Folder' | Out-Null }
Start-Sleep 2
ClickOn 'Start hand in' | Out-Null
Start-Sleep 4
Check 'button changes to stop' ([bool](Find 'Stop hand in'))
Shot 'handin-open'
if (Tray 'Hand in files') {
  Shot 'handin-name'
  Check 'name can be skipped' (ClickOn 'Continue without name'); Start-Sleep 4
  if (ClickOn 'Choose files...') {
    Start-Sleep 3; Keys 'C:\Student\essay.txt{ENTER}'; Start-Sleep 3
    Shot 'handin-chosen'
    $w = Find 'Hand in files'
    $b = if ($w) { $w.FindFirst([System.Windows.Automation.TreeScope]::Descendants, (New-Object System.Windows.Automation.PropertyCondition ($AE::NameProperty), 'Hand in')) }
    if ($b) { $r = $b.Current.BoundingRectangle; [W]::Click([int]($r.X + $r.Width / 2), [int]($r.Y + $r.Height / 2)) }
    Start-Sleep 8
    Shot 'handin-sent'
  }
}
$files = @(Get-ChildItem C:\HandIn -File)
Check 'file handed in' ($files.Count -eq 1 -and (Get-Content $files[0].FullName) -eq 'my essay') ($files.Name -join ', ')
CloseWindow 'Hand in files'
CloseWindow 'Hand in'
Publish '4 Hand in'

# restrictions
Ribbon 'Restrict' 'Block Internet' 8
Check 'Internet blocked' (Rule); Shot 'blocked'
Ribbon 'Restrict' 'Block Internet' 8
Check 'Internet allowed' (!(Rule))
Ribbon 'Restrict' 'Mute computers' 5
Ribbon 'Restrict' 'Block printing' 8
Check 'printing blocked' ((Get-Service Spooler).Status -eq 'Stopped')
Ribbon 'Restrict' 'Turn off camera' 5
Shot 'restricted'
Ribbon 'Restrict' 'Allow everything' 8
Check 'printing allowed' ((Get-Service Spooler).Status -eq 'Running')
Publish '5 Restrictions'

# blocking the Internet must not open a browser, but a browser opened later shows the page with the lock
$edge = "${env:ProgramFiles(x86)}\Microsoft\Edge\Application\msedge.exe"
function Windows { @(Get-Process | Where-Object { $_.MainWindowHandle -ne 0 -and $_.ProcessName -notmatch '^(veyon|explorer|TextInputHost|ShellExperienceHost|StartMenuExperienceHost|SearchHost|SystemSettings|ApplicationFrameHost)' }) }
# the window of the test itself must stay open
Windows | ForEach-Object { Say "hiding $($_.ProcessName)"; [W]::ShowWindow($_.MainWindowHandle, 0) | Out-Null }
Front
ClickOn 'Class' | Out-Null
Start-Sleep 1
$script:onlyMaster = $true
Check 'title bar: Block Internet' (ClickOn 'Block Internet')
Check 'title bar: Internet blocked' (WaitFor 8 { Rule })
Start-Sleep 8
Shot 'title-bar'
Check 'no browser opened by itself' (@(Get-Process msedge -ErrorAction SilentlyContinue | Where-Object MainWindowTitle).Count -eq 0)
Start-Process $edge -ArgumentList '--no-first-run', 'about:blank'
Check 'page with the lock in the opened browser' (WaitFor 25 { @(Get-Process msedge -ErrorAction SilentlyContinue | Where-Object MainWindowTitle -match 'Internet').Count -gt 0 }) ((Get-Process msedge -ErrorAction SilentlyContinue | Where-Object MainWindowTitle).MainWindowTitle -join ' | ')
Shot 'blocked-browser'
Front
ClickOn 'Block Internet' | Out-Null
Check 'title bar: Internet allowed' (WaitFor 8 { !(Rule) })
Check 'title bar: Mute' (ClickOn 'Mute computers'); Start-Sleep 4; ClickOn 'Mute computers' | Out-Null
$script:onlyMaster = $false

# close programs
Start-Process notepad; Start-Process mspaint -ErrorAction SilentlyContinue; Start-Process explorer 'C:\Student'
Start-Sleep 6
$n = Get-Process notepad -ErrorAction SilentlyContinue | Where-Object MainWindowHandle | Select-Object -First 1
if ($n) { [W]::SetForegroundWindow($n.MainWindowHandle) | Out-Null; Start-Sleep 1; Keys 'unsaved work' }
Say "open: $((Windows).ProcessName -join ', ')"
$services = @(Get-Service | Where-Object Status -eq 'Running').Count
Ribbon 'Manage' 'Close programs' 2
Shot 'close-question'
ClickOn 'Let students save' | Out-Null
Start-Sleep 6
Shot 'close-save'
Say "after let students save: $((Windows).ProcessName -join ', ')"
Ribbon 'Manage' 'Close programs' 2
ClickOn 'Close now' | Out-Null
Start-Sleep 8
Shot 'close-now'
Check 'all programs closed' ((Windows).Count -eq 0) ((Windows).ProcessName -join ', ')
Check 'Windows and Veyon keep running' ((Get-Process explorer -ErrorAction SilentlyContinue) -and !$m.HasExited -and (Get-Service VeyonService).Status -eq 'Running') "services: $services, now $(@(Get-Service | Where-Object Status -eq 'Running').Count)"

# choose a program with the file dialog
Ribbon 'Send' 'Start app' 2
ClickOn 'Browse...' | Out-Null; Start-Sleep 3
Shot 'browse'
Keys 'C:\Windows\System32\notepad.exe{ENTER}'; Start-Sleep 2
Shot 'browse-notepad'
ClickOn 'OK' | Out-Null
Check 'chosen program starts' (WaitFor 15 { Get-Process notepad -ErrorAction SilentlyContinue })
Shot 'browse-started'
Stop-Process -Name notepad -Force -ErrorAction SilentlyContinue
Publish '5b New functions'

# exam: all data has to be deleted
$package = "$env:LOCALAPPDATA\Packages\Microsoft.Windows.SecureAssessmentBrowser_cw5n1h2txyewy"
$existed = Test-Path $package
function OldData { New-Item -ItemType Directory -Force "$package\AC\INetCookies", "$package\LocalState\EBWebView\Default" | Out-Null; 'old' | Set-Content "$package\AC\INetCookies\cookie.txt"; 'old' | Set-Content "$package\LocalState\EBWebView\Default\Cookies" }
OldData
$profiles = @(Get-ChildItem $env:TEMP -Directory | ForEach-Object FullName)
& $cli feature start student-pc StartExam '{"url":"https://example.com","browser":1}' | Out-Host
Start-Sleep 12
Shot 'exam'
$new = @(Get-ChildItem $env:TEMP -Directory | Where-Object { $profiles -notcontains $_.FullName -and (Test-Path "$($_.FullName)\Default") } | ForEach-Object FullName)
Check 'exam opens in Edge' ($new.Count -gt 0) ($new -join ', ')
Check 'old data of the exam app deleted before the exam' (@(Get-ChildItem $package -Recurse -File).Count -eq 0)
& $cli feature start student-pc EndExam | Out-Host
Start-Sleep 8
Check 'exam closed' (@(Get-Process msedge -ErrorAction SilentlyContinue | Where-Object MainWindowTitle).Count -eq 0)
Check 'history and logins of the exam deleted' (@($new | Where-Object { Test-Path $_ }).Count -eq 0) "$(@($new | Where-Object { Test-Path $_ } | ForEach-Object { Get-ChildItem $_ -Recurse -File }).Count) files left"
OldData
& $cli feature start student-pc StartExam '{"url":"https://example.com","browser":0}' | Out-Host
Start-Sleep 6; Shot 'exam-app'; OldData
& $cli feature start student-pc EndExam | Out-Host
Start-Sleep 8
Check 'data of Take a Test deleted after the exam' (@(Get-ChildItem $package -Recurse -File).Count -eq 0) "app installed: $existed"
if (!$existed) { Remove-Item $package -Recurse -Force }
Keys '{ESC}'
Publish '5c Exam'

# chat while controlling a computer
Front; $script:onlyMaster = $true
ClickOn 'Manage' | Out-Null; Start-Sleep 1
$e = Find "$env:USERNAME - A-student"
if ($e) {
  $r = $e.Current.BoundingRectangle; $x = [int]($r.X + $r.Width / 2); $y = [int]($r.Y + $r.Height / 3)
  [W]::Click($x, $y); Start-Sleep -Milliseconds 120; [W]::mouse_event(2, 0, 0, 0, [UIntPtr]::Zero); [W]::mouse_event(4, 0, 0, 0, [UIntPtr]::Zero)
  Start-Sleep 6; Shot 'remote'
  $remote = [W]::Order($m.Id) | Where-Object { $_ -match 'Remote Access' } | Select-Object -First 1
  Check 'remote control opens' ([bool]$remote) $remote
  [W]::SetCursorPos(900, 300) | Out-Null; Start-Sleep 1; foreach ($d in 200, 120, 60, 40, 33) { [W]::SetCursorPos(900, $d) | Out-Null; Start-Sleep -Milliseconds 200 }
  Start-Sleep 1
  ClickOn 'Chat' | Out-Null; Start-Sleep 3
  Shot 'remote-chat'
  $order = @([W]::Order($m.Id)); $c = $order.IndexOf('Class chat'); $rr = $order.IndexOf($remote); $mm = $order.IndexOf('Veyon Master')
  Check 'chat in front, remote computer still visible' ($c -ge 0 -and $c -lt $rr -and $rr -lt $mm) ($order -join ' > ')
  CloseWindow 'Class chat'; CloseWindow $remote
}
$script:onlyMaster = $false
Publish '5d Chat and remote control'

# lock
Ribbon 'Manage' 'Lock' 8
Shot 'locked'
& $cli feature stop student-pc ScreenLock | Out-Null
Start-Sleep 5
Shot 'unlocked'
Check 'Veyon Master after the lock' (!$m.HasExited -and [W]::Alive($h))

# share from Explorer on the computer of the teacher
Start-Process "$dir\veyon-wcli.exe" -ArgumentList 'share', 'send', '"C:\Student\essay.txt"'
Start-Sleep 6
Shot 'share'
Check 'Share with Veyon opens a window' ([bool](Find 'Send files to students') -or [bool](Find 'Send'))
CloseWindow 'Send files to students'
Shot 'share-closed'
Publish '6 Lock and share'

# closing Veyon Master lifts the restrictions
Ribbon 'Manage' 'Monitoring' 4
Ribbon 'Restrict' 'Block Internet' 8
$before = Rule
if (!$m.HasExited) { $m.CloseMainWindow() | Out-Null }
Start-Sleep 3
if (!$m.HasExited) { Say "windows: $(Names)" }
Shot 'closed'
Check 'closing Veyon allows the Internet again' ($before -and (WaitFor 40 { !(Rule) })) "blocked before: $before, closed: $($m.HasExited)"

# update like it's done by Update PCs
if (!$m.HasExited) { $m.Kill() }
$p = Start-Process $setup.FullName -ArgumentList '/S' -PassThru
Check 'silent update' ($p.WaitForExit(180000))
Check 'service after the update' (WaitFor 40 { (Get-Service VeyonService -ErrorAction SilentlyContinue).Status -eq 'Running' })
Check 'settings kept after the update' ((& $cli config get Authentication/Method | Out-String).Trim() -eq '1')

Publish '7 Closing and update'

# six connected computers: every server listens on its own port and works like a separate computer
Get-Process veyon-master -ErrorAction SilentlyContinue | Stop-Process -Force
& $cli config set Service/MultiSession true | Out-Null
& $cli networkobjects clear | Out-Null
& $cli networkobjects add location 'Room 237' | Out-Null
& $cli service restart | Out-Null
Start-Sleep 6
$numbers = 21..26
foreach ($n in $numbers) { $env:VEYON_SESSION_ID = "$n"; Start-Process "$dir\veyon-server.exe"; Start-Sleep 1 }
Remove-Item Env:VEYON_SESSION_ID
$i = 0
foreach ($n in $numbers) { $i++; & $cli networkobjects add computer "PC-$i" "student-pc:$(11100 + $n)" '' 'Room 237' | Out-Null }
$m = Start-Process "$dir\veyon-master.exe" -PassThru
Start-Sleep 20
$m.Refresh(); $h = $m.MainWindowHandle
[W]::ShowWindow($h, 3) | Out-Null
Front
Shot 'six'
function Servers { Get-NetTCPConnection -State Listen -ErrorAction SilentlyContinue | Where-Object { $_.LocalPort -gt 11100 -and $_.LocalPort -lt 11200 } | Select-Object LocalPort, OwningProcess -Unique }
$ports = @($numbers | ForEach-Object { 11100 + $_ })
$connected = @(Get-NetTCPConnection -State Established -ErrorAction SilentlyContinue | Where-Object { $ports -contains $_.LocalPort } | Select-Object -ExpandProperty LocalPort -Unique)
Check 'six computers connected' ($connected.Count -eq 6) "$($connected -join ',') servers: $((Servers).LocalPort -join ',')"
[W]::keybd_event(0x11, 0, 0, [UIntPtr]::Zero)
foreach ($k in 2..4) { ClickOn "$env:USERNAME - PC-$k" | Out-Null; Start-Sleep 1 }
[W]::keybd_event(0x11, 0, 2, [UIntPtr]::Zero)
Shot 'six-selected'
if (ClickOn 'Everyone') { Start-Sleep 1; ClickOn 'New group from selected computers...' | Out-Null; Start-Sleep 2; Keys '^a'; Keys 'Exam A{ENTER}'; Start-Sleep 2; Shot 'six-dialog'; Keys '{ENTER}'; Start-Sleep 2 }
Front
if (Find 'Exam A (3)') { Shot 'six-group' }
elseif (ClickOn 'Everyone') { Start-Sleep 1; Shot 'six-groups'; ClickOn 'Exam A (3)' | Out-Null; Start-Sleep 2; Shot 'six-group' }
Ribbon 'Manage' 'Lock' 10
$servers = @{}; Servers | ForEach-Object { $servers[[int]$_.OwningProcess] = $_.LocalPort }
$locked = @(Get-CimInstance Win32_Process -Filter "Name='veyon-worker.exe'" | Where-Object CommandLine -match 'ccb535a2' | ForEach-Object { $servers[[int]$_.ParentProcessId] } | Sort-Object)
$expected = @($ports[1..3] | Sort-Object)
Check 'only the group is locked' (($locked -join ',') -eq ($expected -join ',')) "locked: $($locked -join ','), group: $($expected -join ',')"
foreach ($p in $ports) { & $cli feature stop "student-pc:$p" ScreenLock | Out-Null }
Start-Sleep 5
Shot 'six-unlocked'
$left = @(Get-CimInstance Win32_Process -Filter "Name='veyon-worker.exe'" | Where-Object CommandLine -match 'ccb535a2').Count
Check 'all unlocked' ($left -eq 0) "$left"
netsh advfirewall firewall delete rule name="Veyon Internet Access Control" | Out-Null

Get-WinEvent -FilterHashtable @{LogName = 'Application'; StartTime = $start; Id = 1000, 1002; ProviderName = 'Application Error', 'Application Hang' } -ErrorAction SilentlyContinue | ForEach-Object { Say ("CRASH: " + (($_.Message -split "`n" | Select-Object -First 9) -join ' ; ')) }
Get-ChildItem "$env:TEMP\Veyon*.log", "$env:SystemRoot\Temp\Veyon*.log", "$env:SystemRoot\SystemTemp\Veyon*.log" -ErrorAction SilentlyContinue | ForEach-Object { Copy-Item $_ results; $n = $_.Name; Get-Content $_ | Where-Object { $_ -match 'WARN|CRIT|ERR' } | Select-Object -Last 25 | ForEach-Object { Write-Host "[LOG:$n] $_" } }
Say 'done'
Publish '8 Six computers'
exit 0
