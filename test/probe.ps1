# two teachers use all functions one after another; how often the window in front changes shows if windows fight
$ast = [System.Management.Automation.Language.Parser]::ParseFile("$PSScriptRoot/windows-test.ps1", [ref]$null, [ref]$null)
foreach ($f in $ast.FindAll({ $args[0] -is [System.Management.Automation.Language.FunctionDefinitionAst] }, $false)) { . ([scriptblock]::Create($f.Extent.Text)) }
Add-Type @"
using System; using System.Text; using System.Collections.Generic; using System.Runtime.InteropServices; using System.Threading;
public class B {
  [StructLayout(LayoutKind.Sequential)] public struct P { public int X, Y; }
  [DllImport("user32.dll")] static extern IntPtr WindowFromPoint(P p);
  [DllImport("user32.dll")] static extern IntPtr GetAncestor(IntPtr h, uint f);
  [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetWindowTextW(IntPtr h, StringBuilder s, int n);
  [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr h, out uint p);
  [DllImport("user32.dll")] static extern int GetWindowLongW(IntPtr h, int i);
  static string At(int x, int y) { var h = GetAncestor(WindowFromPoint(new P { X = x, Y = y }), 2); var t = new StringBuilder(200); GetWindowTextW(h, t, 200); uint id; GetWindowThreadProcessId(h, out id); string n = "?"; try { n = System.Diagnostics.Process.GetProcessById((int)id).ProcessName; } catch { } return n == "veyon-worker" ? (t.Length == 0 ? "LOCK" : t.ToString().Replace("Veyon ", "")) + ((GetWindowLongW(h, -20) & 8) != 0 ? "^" : "") : n; }
  public static List<string> Log = new List<string>(); static volatile bool stop;
  public static void Start() { new Thread(() => { string last = ""; while (!stop) { string s = At(512, 400) + "/" + At(400, 10); if (s != last) { last = s; lock (Log) Log.Add(DateTimeOffset.UtcNow.ToUnixTimeMilliseconds() + " " + s); } Thread.Sleep(60); } }) { IsBackground = true }.Start(); }
  public static void Stop() { stop = true; }
}
"@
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
[B]::Start()
$p = Start-Process java -ArgumentList '-cp', 'classes', 'io.github.yadiellorenzo.veyonteacher.P', 'profe', $password, $port, 2000 -PassThru -NoNewWindow -RedirectStandardOutput results\app.log -RedirectStandardError results\err.log
$p.WaitForExit(1100000) | Out-Null
[B]::Stop(); Start-Sleep 1
$log = [B]::Log.ToArray(); $log | Set-Content results\front.log
$steps = @(Get-Content results\app.log | Where-Object { $_ -match '^STEP' } | ForEach-Object { $x = $_ -split ' ', 3; @{ t = [int64]$x[1]; n = $x[2] } })
$front = for ($i = 0; $i -lt $steps.Count; $i++) {
  $end = if ($i + 1 -lt $steps.Count) { $steps[$i + 1].t } else { [int64]::MaxValue }
  $seen = @($log | Where-Object { $t = [int64]($_ -split ' ')[0]; $t -ge $steps[$i].t -and $t -lt $end } | ForEach-Object { ($_ -split ' ', 2)[1] })
  "$($steps[$i].n): $($seen.Count)x $(($seen | Select-Object -Last 3) -join ' > ')"
}
Get-Content results\app.log | Where-Object { $_ -notmatch '^STEP' } | ForEach-Object { Say ($_ -replace '^RESULT ', '') }
Publish 'What both teachers see'
$n = [math]::Ceiling($front.Count / 3)
for ($k = 0; $k -lt 3; $k++) { $front | Select-Object -Skip ($k * $n) -First $n | ForEach-Object { Say $_ }; Publish "Window in front $($k + 1)" }
Get-Content results\err.log | Select-Object -First 5 | ForEach-Object { Say $_ }; Publish 'Errors'
# how the browser of an exam can go back to the first page without losing the login
Add-Type @"
using System; using System.Text; using System.Collections.Generic; using System.Runtime.InteropServices;
public class E {
  delegate bool Cb(IntPtr h, IntPtr l); [StructLayout(LayoutKind.Sequential)] struct R { public int L, T, Ri, B; }
  [DllImport("user32.dll")] static extern bool EnumWindows(Cb c, IntPtr l); [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr h);
  [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetClassNameW(IntPtr h, StringBuilder s, int n);
  [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetWindowTextW(IntPtr h, StringBuilder s, int n);
  [DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr h, out R r); [DllImport("user32.dll")] public static extern bool PostMessageW(IntPtr h, uint m, IntPtr w, IntPtr l);
  public static List<IntPtr> All = new List<IntPtr>();
  public static string Show() { All.Clear(); string o = ""; EnumWindows((h, l) => { var c = new StringBuilder(99); GetClassNameW(h, c, 99); if (c.ToString() == "Chrome_WidgetWin_1" && IsWindowVisible(h)) { All.Add(h); var t = new StringBuilder(200); GetWindowTextW(h, t, 200); R r; GetWindowRect(h, out r); o += h.ToInt64() + " " + t + " " + r.L + "," + r.T + "," + r.Ri + "," + r.B + " | "; } return true; }, IntPtr.Zero); return o; }
}
"@
Get-Process msedge -ErrorAction SilentlyContinue | Stop-Process -Force; Start-Sleep 2
$edge = "${env:ProgramFiles(x86)}\Microsoft\Edge\Application\msedge.exe"; $profile2 = "$env:TEMP\examprofile"
$run = { param($url) Start-Process $edge -ArgumentList '--kiosk', $url, '--edge-kiosk-type=fullscreen', '--no-first-run', '--disable-features=Translate', "--user-data-dir=$profile2" -PassThru }
$first = & $run 'https://www.wikipedia.org'; Start-Sleep 12; Say "first: $([E]::Show())"; $old = @([E]::All)
$second = & $run 'https://example.com'; Start-Sleep 8; Say "second: $([E]::Show())"; Say "first process ended $($first.HasExited), second ended $($second.HasExited)"
$old | ForEach-Object { [E]::PostMessageW($_, 0x10, [IntPtr]::Zero, [IntPtr]::Zero) | Out-Null }; Start-Sleep 4; Say "old window closed: $([E]::Show()) first process ended $($first.HasExited)"
Publish 'Exam page again'
