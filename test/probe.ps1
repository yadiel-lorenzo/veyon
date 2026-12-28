# clicks during an exam, and the taskbar and the student toolbar after it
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
  [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr h); [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern IntPtr FindWindowW(string c, string t);
  struct R { public int l, t, r, b; } delegate bool W(IntPtr h, IntPtr p);
  [DllImport("user32.dll")] static extern bool EnumWindows(W w, IntPtr p); [DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr h, out R r);
  [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetClassNameW(IntPtr h, StringBuilder s, int n); [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetWindowTextW(IntPtr h, StringBuilder s, int n);
  [DllImport("user32.dll")] static extern IntPtr GetForegroundWindow(); [DllImport("user32.dll")] static extern void mouse_event(uint f, int x, int y, uint d, IntPtr e); [DllImport("user32.dll")] static extern bool SetCursorPos(int x, int y);
  static string Name(IntPtr h) { var c = new StringBuilder(99); var t = new StringBuilder(99); GetClassNameW(h, c, 99); GetWindowTextW(h, t, 99); return h == IntPtr.Zero ? "none" : c + ":" + t.ToString().Substring(0, Math.Min(18, t.Length)); }
  public static string Clicks() { IntPtr edge = IntPtr.Zero; EnumWindows((h, p) => { R r; if (IsWindowVisible(h) && Name(h).StartsWith("Chrome_WidgetWin_1") && GetWindowRect(h, out r) && r.r - r.l > 500) { edge = h; return false; } return true; }, IntPtr.Zero);
    var o = new StringBuilder("edge " + Name(edge)); var w = System.Diagnostics.Stopwatch.StartNew(); string old = ""; int n = 0; int[] ys = { 500, 500, 520, 10, 500, 540 };
    while (w.ElapsedMilliseconds < 11000) { if (n < 6 && w.ElapsedMilliseconds > 1500 * (n + 1)) { SetCursorPos(n == 3 ? 300 : 960, ys[n]); mouse_event(2, 0, 0, 0, IntPtr.Zero); mouse_event(4, 0, 0, 0, IntPtr.Zero); o.Append("\n" + w.ElapsedMilliseconds + " CLICK y " + ys[n]); n++; }
      R r; GetWindowRect(edge, out r); var now = r.l + "," + r.t + "-" + r.r + "," + r.b + " active " + Name(GetForegroundWindow()); if (now != old) { o.Append("\n" + w.ElapsedMilliseconds + " " + now); old = now; } System.Threading.Thread.Sleep(2); } return o.ToString(); }
  [DllImport("user32.dll")] static extern IntPtr SendMessageTimeoutW(IntPtr h, uint m, IntPtr w, IntPtr l, uint f, uint t, out IntPtr r); [DllImport("user32.dll")] static extern bool SystemParametersInfoW(uint a, uint b, out R r, uint c);
  static string State(string c, string t) { var h = FindWindowW(c, t); if (h == IntPtr.Zero) return "MISSING"; IntPtr x; R r; GetWindowRect(h, out r); return (IsWindowVisible(h) ? "there" : "hidden") + (SendMessageTimeoutW(h, 0, IntPtr.Zero, IntPtr.Zero, 2, 300, out x) == IntPtr.Zero ? " STUCK" : "") + " " + r.t + "-" + r.b; }
  public static string All() { R a; SystemParametersInfoW(0x30, 0, out a, 0); return "taskbar " + State("Shell_TrayWnd", null) + ", bar " + State(null, "Veyon Student Toolbar") + ", work area " + a.t + "-" + a.b; }
}
"@
function WaitStep($name) { for ($i = 0; $i -lt 1200 -and -not (Select-String -Path results\app.log -Pattern "STEP \d+ $name" -Quiet -ErrorAction SilentlyContinue); $i++) { Start-Sleep -Milliseconds 50 } }
function Watch($name) { $w = [Diagnostics.Stopwatch]::StartNew(); $old = ''; while ($w.ElapsedMilliseconds -lt 24000) { $n = [E]::All(); if ($n -ne $old) { Say "$name $($w.ElapsedMilliseconds) $n"; $old = $n }; Start-Sleep -Milliseconds 100 }; Say "$name explorer $(@(Get-Process explorer -ErrorAction SilentlyContinue).Count), Edge $(@(Get-Process msedge -ErrorAction SilentlyContinue).Count)"; Publish $name }
$p = Start-Process java -ArgumentList '-cp', 'classes', 'io.github.yadiellorenzo.veyonteacher.P', 'profe', $password, $port, 'restart' -PassThru -NoNewWindow -RedirectStandardOutput results\app.log -RedirectStandardError results\err.log
WaitStep 'START'; Say "before $([E]::All())"
WaitStep 'CLICK'; Say "exam $([E]::All())"; [E]::Clicks() -split "`n" | Select-Object -First 70 | ForEach-Object { Say $_ }; Say "exam $([E]::All())"; Publish 'Clicks'; New-Item results\clicked | Out-Null
WaitStep 'END1'; Watch 'exam'
WaitStep 'END2'; Watch 'short'
WaitStep 'END3'; Watch 'third'
$ids = { "service $(@(Get-Process veyon-service).Id) server $(@(Get-Process veyon-server).Id)" }; Say "before $(& $ids)"
WaitStep 'RESTART'; Start-Sleep 20; Say "after $(& $ids), $((Get-Service VeyonService).Status), port $(@(Get-NetTCPConnection -State Listen -LocalPort $port -ErrorAction SilentlyContinue).Count)"
$p.WaitForExit(60000) | Out-Null
Get-Content results\app.log | Where-Object { $_ -match 'RESULT|CLOSED' } | ForEach-Object { Say $_ }
Publish 'Restart'
Get-Content results\err.log | Select-Object -First 5 | ForEach-Object { Say $_ }; Publish 'Errors'
