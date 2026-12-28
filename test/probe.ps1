# the new functions of an exam and of the chat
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
using System; using System.Text; using System.Collections.Generic; using System.Runtime.InteropServices;
public class E {
  delegate bool Cb(IntPtr h, IntPtr l); [StructLayout(LayoutKind.Sequential)] struct R { public int L, T, Ri, B; }
  [DllImport("user32.dll")] static extern bool EnumWindows(Cb c, IntPtr l); [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr h);
  [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetClassNameW(IntPtr h, StringBuilder s, int n);
  [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetWindowTextW(IntPtr h, StringBuilder s, int n);
  [DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr h, out R r);
  [DllImport("user32.dll")] public static extern bool SetCursorPos(int x, int y); [DllImport("user32.dll")] public static extern void mouse_event(uint f, int x, int y, int d, IntPtr e);
  public static void Click(int x, int y, bool right) { SetCursorPos(x, y); System.Threading.Thread.Sleep(300); mouse_event(right ? 8u : 2u, 0, 0, 0, IntPtr.Zero); System.Threading.Thread.Sleep(80); mouse_event(right ? 16u : 4u, 0, 0, 0, IntPtr.Zero); }
  public static bool Visible(string title) { bool f = false; EnumWindows((h, l) => { var t = new StringBuilder(200); GetWindowTextW(h, t, 200); if (IsWindowVisible(h) && t.ToString().Contains(title)) f = true; return true; }, IntPtr.Zero); return f; }
  public static string Rect(string title) { string o = ""; EnumWindows((h, l) => { var t = new StringBuilder(200); GetWindowTextW(h, t, 200); if (IsWindowVisible(h) && t.ToString() == title) { R r; GetWindowRect(h, out r); o = r.L + "," + r.T + "," + r.Ri + "," + r.B; } return true; }, IntPtr.Zero); return o; }
  public static string Show() { string o = ""; EnumWindows((h, l) => { var c = new StringBuilder(99); GetClassNameW(h, c, 99); if (c.ToString().StartsWith("Chrome_WidgetWin") && IsWindowVisible(h)) { var t = new StringBuilder(200); GetWindowTextW(h, t, 200); R r; GetWindowRect(h, out r); o += h.ToInt64() + " " + t + " " + r.L + "," + r.T + "," + r.Ri + "," + r.B + " | "; } return true; }, IntPtr.Zero); return o; }
}
"@
Add-Type -AssemblyName System.Drawing
function Picture($name) { $b = [System.Drawing.Bitmap]::new(1024, 768); $g = [System.Drawing.Graphics]::FromImage($b); $g.CopyFromScreen(0, 0, 0, 0, $b.Size); $b.Save("$pwd\results\$name.png"); $b }
function WaitStep($name) { for ($i = 0; $i -lt 240 -and -not (Select-String -Path results\app.log -Pattern "STEP \d+ $name" -Quiet -ErrorAction SilentlyContinue); $i++) { Start-Sleep -Milliseconds 500 } }
$p = Start-Process java -ArgumentList '-cp', 'classes', 'io.github.yadiellorenzo.veyonteacher.P', 'profe', $password, $port, 2000 -PassThru -NoNewWindow -RedirectStandardOutput results\app.log -RedirectStandardError results\err.log
WaitStep 'READY'
Say "exam: $([E]::Show())"
$line = (Get-CimInstance Win32_Process -Filter "Name='msedge.exe'" | Where-Object { $_.CommandLine -match '--kiosk' } | Select-Object -First 1).CommandLine
$dir = if ($line -match '--user-data-dir="?([^"]+?)"?( --|$)') { $Matches[1] }
Start-Process "${env:ProgramFiles(x86)}\Microsoft\Edge\Application\msedge.exe" -ArgumentList '--kiosk', 'https://www.wikipedia.org', '--edge-kiosk-type=fullscreen', "--user-data-dir=`"$dir`""; Start-Sleep 6
Say "another page: $([E]::Show())"
[E]::Click(500, 400, $true); Start-Sleep 2; Say "after a right click: $([E]::Show())"
$b = Picture 'bar'; $xs = @(); for ($x = 512; $x -lt 1010; $x++) { $blue = 0; for ($y = 6; $y -lt 30; $y++) { $c = $b.GetPixel($x, $y); if ($c.B -gt 200 -and $c.R -lt 110 -and $c.G -gt 90 -and $c.G -lt 190) { $blue++ } }; if ($blue -ge 6) { $xs += $x } }
Say "bar $([E]::Rect('Veyon Student Toolbar')), blue button at $($xs | Select-Object -First 1) to $($xs | Select-Object -Last 1)"
if ($xs.Count) { [E]::Click([int](($xs[0] + [math]::Min($xs[0] + 18, $xs[-1])) / 2), 17, $false); Start-Sleep 3; Picture 'question' | Out-Null; Say "question $([E]::Rect('Exam'))"
  Add-Type -AssemblyName System.Windows.Forms; [System.Windows.Forms.SendKeys]::SendWait('{TAB}'); Start-Sleep 1; Picture 'question2' | Out-Null; [System.Windows.Forms.SendKeys]::SendWait(' '); Start-Sleep 6; Say "after the question: $([E]::Show()) question $([E]::Rect('Exam'))" }
Picture 'end' | Out-Null
New-Item results\next | Out-Null
WaitStep 'CHAT'; Say "chat shown: $([E]::Visible('Chat with'))"
WaitStep 'LEFT'; Say "chat after the teacher has left: $([E]::Visible('Chat with'))"
$p.WaitForExit(60000) | Out-Null
Publish 'New functions'
Get-Content results\app.log | ForEach-Object { Say $_ }; Get-Content results\err.log | Select-Object -First 5 | ForEach-Object { Say $_ }; Publish 'Log'
