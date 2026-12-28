# the first page of an exam, and the taskbar after it
$ast = [System.Management.Automation.Language.Parser]::ParseFile("$PSScriptRoot/windows-test.ps1", [ref]$null, [ref]$null)
foreach ($f in $ast.FindAll({ $args[0] -is [System.Management.Automation.Language.FunctionDefinitionAst] }, $false)) { . ([scriptblock]::Create($f.Extent.Text)) }
$setup = Get-ChildItem installer\*.exe | Select-Object -First 1
Say "installing $($setup.Name)"
Start-Process $setup.FullName -ArgumentList '/S' -Wait
$cli = "$env:ProgramFiles\Veyon\veyon-cli.exe"
& $cli config set Authentication/Method 0 | Out-Null
$password = 'Pw!' + [Guid]::NewGuid().ToString('N').Substring(0, 8)
net user profe $password /add 2>&1 | Out-Host
git -c core.autocrlf=false clone -q --depth 1 -b android-app https://github.com/yadiel-lorenzo/veyon app
Expand-Archive app\android-app.zip appsrc
$patch = "$env:ProgramFiles\Git\usr\bin\patch.exe"
Get-ChildItem app\teacher-app\*.patch | Sort-Object Name | ForEach-Object { & $patch -s --binary -d appsrc -p1 -i $_.FullName | Out-Host }
$java = "$pwd\appsrc\src\io\github\yadiellorenzo\veyonteacher"
New-Item -ItemType Directory -Force classes, results | Out-Null
& javac -nowarn -encoding UTF-8 -d classes (@('Client', 'Features', 'Gate', 'Key', 'Login', 'Screen', 'Timers', 'Wire' | ForEach-Object { "$java\$_.java" }) + "$PSScriptRoot\P.java") 2>&1 | Out-Host
& $cli service restart | Out-Null
Start-Sleep 12
$port = @(Get-NetTCPConnection -State Listen | Where-Object { $_.LocalPort -ge 11100 -and $_.LocalPort -lt 11200 -and (Get-Process -Id $_.OwningProcess).Name -eq 'veyon-server' } | Select-Object -ExpandProperty LocalPort -Unique | Sort-Object)[0]
Add-Type @"
using System; using System.Text; using System.Runtime.InteropServices;
public class E {
  delegate bool Cb(IntPtr h, IntPtr l); [StructLayout(LayoutKind.Sequential)] struct R { public int L, T, Ri, B; }
  [DllImport("user32.dll")] static extern bool EnumWindows(Cb c, IntPtr l); [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr h);
  [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern IntPtr FindWindowW(string c, IntPtr t);
  [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetClassNameW(IntPtr h, StringBuilder s, int n);
  [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetWindowTextW(IntPtr h, StringBuilder s, int n);
  [DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr h, out R r);
  [DllImport("user32.dll")] public static extern bool SetCursorPos(int x, int y); [DllImport("user32.dll")] public static extern void mouse_event(uint f, int x, int y, int d, IntPtr e);
  public static void Click(int x, int y) { SetCursorPos(x, y); System.Threading.Thread.Sleep(300); mouse_event(2u, 0, 0, 0, IntPtr.Zero); System.Threading.Thread.Sleep(80); mouse_event(4u, 0, 0, 0, IntPtr.Zero); }
  public static int[] Rect(string title) { int[] o = null; EnumWindows((h, l) => { var t = new StringBuilder(200); GetWindowTextW(h, t, 200); if (IsWindowVisible(h) && t.ToString() == title) { R r; GetWindowRect(h, out r); o = new[] { r.L, r.T, r.Ri, r.B }; } return true; }, IntPtr.Zero); return o; }
  public static string Show() { string o = ""; EnumWindows((h, l) => { var c = new StringBuilder(99); GetClassNameW(h, c, 99); if (c.ToString().StartsWith("Chrome_WidgetWin") && IsWindowVisible(h)) { var t = new StringBuilder(200); GetWindowTextW(h, t, 200); o += t + " | "; } return true; }, IntPtr.Zero); return o; }
  public static string Taskbar() { var h = FindWindowW("Shell_TrayWnd", IntPtr.Zero); return h == IntPtr.Zero ? "MISSING" : IsWindowVisible(h) ? "there" : "hidden"; }
}
"@
function WaitStep($name) { for ($i = 0; $i -lt 240 -and -not (Select-String -Path results\app.log -Pattern "STEP \d+ $name" -Quiet -ErrorAction SilentlyContinue); $i++) { Start-Sleep -Milliseconds 200 } }
Say "taskbar at first $([E]::Taskbar())"
$p = Start-Process java -ArgumentList '-cp', 'classes', 'io.github.yadiellorenzo.veyonteacher.P', 'profe', $password, $port, 2000 -PassThru -NoNewWindow -RedirectStandardOutput results\app.log -RedirectStandardError results\err.log
WaitStep 'READY'
$line = (Get-CimInstance Win32_Process -Filter "Name='msedge.exe'" | Where-Object { $_.CommandLine -match '--kiosk' } | Select-Object -First 1).CommandLine
$dir = if ($line -match '--user-data-dir="?([^"]+?)"?( --|$)') { $Matches[1] }
Start-Process "${env:ProgramFiles(x86)}\Microsoft\Edge\Application\msedge.exe" -ArgumentList '--kiosk', 'https://www.wikipedia.org', '--edge-kiosk-type=fullscreen', "--user-data-dir=`"$dir`""; Start-Sleep 6
Say "another page: $([E]::Show())"
[E]::Click(840, 17); Start-Sleep 3; $q = [E]::Rect('Exam'); Say "question: $q"
if ($q) { [E]::Click([int]($q[0] + ($q[2] - $q[0]) * 0.46), [int]($q[1] + ($q[3] - $q[1]) * 0.82)); Start-Sleep 6; Say "first page: $([E]::Show()) question: $([E]::Rect('Exam'))" }
New-Item results\next | Out-Null
foreach ($s in 'LONG', 'QUICK700', 'QUICK1500', 'QUICK3000', 'QUICK6000') { WaitStep $s; $r = foreach ($t in 1, 5, 12, 16) { Start-Sleep $(if ($t -eq 1) { 1 } elseif ($t -eq 5) { 4 } elseif ($t -eq 12) { 7 } else { 15 }); [E]::Taskbar() }; Say "$s taskbar after 1, 5, 12 and 27 s: $($r -join ', ')" }
Publish 'Exam page and taskbar'
Get-Content results\err.log | Select-Object -First 5 | ForEach-Object { Say $_ }; Publish 'Log'
