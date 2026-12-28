# clicks during an exam, and how fast the picture follows Ctrl+Alt+Del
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
  [DllImport("user32.dll", SetLastError = true)] static extern IntPtr OpenInputDesktop(uint f, bool i, uint a); [DllImport("user32.dll")] static extern bool CloseDesktop(IntPtr d);
  struct R { public int l, t, r, b; } delegate bool W(IntPtr h, IntPtr p);
  [DllImport("user32.dll")] static extern bool EnumWindows(W w, IntPtr p); [DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr h, out R r); [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr h);
  [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetClassNameW(IntPtr h, StringBuilder s, int n); [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetWindowTextW(IntPtr h, StringBuilder s, int n);
  [DllImport("user32.dll")] static extern IntPtr GetForegroundWindow(); [DllImport("user32.dll")] static extern void mouse_event(uint f, int x, int y, uint d, IntPtr e); [DllImport("user32.dll")] static extern bool SetCursorPos(int x, int y);
  static string Name(IntPtr h) { var c = new StringBuilder(99); var t = new StringBuilder(99); GetClassNameW(h, c, 99); GetWindowTextW(h, t, 99); return h == IntPtr.Zero ? "none" : c + ":" + t.ToString().Substring(0, Math.Min(18, t.Length)); }
  public static string Clicks() { IntPtr edge = IntPtr.Zero; EnumWindows((h, p) => { R r; if (IsWindowVisible(h) && Name(h).StartsWith("Chrome_WidgetWin_1") && GetWindowRect(h, out r) && r.r - r.l > 500) { edge = h; return false; } return true; }, IntPtr.Zero);
    var o = new StringBuilder("edge " + Name(edge)); var w = System.Diagnostics.Stopwatch.StartNew(); string old = ""; int n = 0; int[] ys = { 500, 500, 520, 10, 500, 540 };
    while (w.ElapsedMilliseconds < 11000) { if (n < 6 && w.ElapsedMilliseconds > 1500 * (n + 1)) { SetCursorPos(n == 3 ? 300 : 960, ys[n]); mouse_event(2, 0, 0, 0, IntPtr.Zero); mouse_event(4, 0, 0, 0, IntPtr.Zero); o.Append("\n" + w.ElapsedMilliseconds + " CLICK y " + ys[n]); n++; }
      R r; GetWindowRect(edge, out r); var now = r.l + "," + r.t + "-" + r.r + "," + r.b + " active " + Name(GetForegroundWindow()); if (now != old) { o.Append("\n" + w.ElapsedMilliseconds + " " + now); old = now; } System.Threading.Thread.Sleep(2); } return o.ToString(); }
  public static string Watch(int ms) { var o = new StringBuilder(); int old = -1; var end = DateTime.UtcNow.AddMilliseconds(ms); while (DateTime.UtcNow < end) { var d = OpenInputDesktop(0, false, 0x100); int now = d == IntPtr.Zero ? 0 : 1; if (now == 1) CloseDesktop(d); if (now != old) { o.Append(now == 1 ? "desktop " : "secure ").Append(DateTimeOffset.UtcNow.ToUnixTimeMilliseconds()).Append(", "); old = now; } System.Threading.Thread.Sleep(5); } return o.ToString(); }
}
"@
function WaitStep($name) { for ($i = 0; $i -lt 1600 -and -not (Select-String -Path results\app.log -Pattern "STEP \d+ $name" -Quiet -ErrorAction SilentlyContinue); $i++) { Start-Sleep -Milliseconds 50 } }
$p = Start-Process java -ArgumentList '-cp', 'classes', 'io.github.yadiellorenzo.veyonteacher.P', 'profe', $password, $port -PassThru -NoNewWindow -RedirectStandardOutput results\app.log -RedirectStandardError results\err.log
WaitStep 'CLICK'; [E]::Clicks() -split "`n" | Select-Object -First 70 | ForEach-Object { Say $_ }; Publish 'Clicks'; New-Item results\clicked | Out-Null
$form = Start-Process powershell -PassThru -ArgumentList '-NoProfile', '-Command', 'Add-Type -AssemblyName System.Windows.Forms, System.Drawing; $f = New-Object Windows.Forms.Form; $f.TopMost = $true; $t = New-Object Windows.Forms.Timer; $t.Interval = 40; $script:n = 0; $t.Add_Tick({ $script:n++; $f.BackColor = [Drawing.Color]::FromArgb(($script:n * 37) % 255, ($script:n * 71) % 255, 90) }); $t.Start(); $f.ShowDialog()'
WaitStep 'CAD'; $w = [E]::Watch(15000); Say "input desktop: $w"
$p.WaitForExit(60000) | Out-Null
Get-Content results\app.log | Where-Object { $_ -match 'RESULT|CLOSED' } | ForEach-Object { Say $_ }
Publish 'Picture'
Get-Content results\err.log | Select-Object -First 5 | ForEach-Object { Say $_ }; Publish 'Errors'
