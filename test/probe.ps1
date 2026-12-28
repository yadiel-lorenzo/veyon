# which way of moving the browser of an exam works
$ast = [System.Management.Automation.Language.Parser]::ParseFile("$PSScriptRoot/windows-test.ps1", [ref]$null, [ref]$null)
foreach ($f in $ast.FindAll({ $args[0] -is [System.Management.Automation.Language.FunctionDefinitionAst] }, $false)) { . ([scriptblock]::Create($f.Extent.Text)) }
Add-Type @"
using System; using System.Text; using System.Runtime.InteropServices;
public class B {
  [StructLayout(LayoutKind.Sequential)] public struct R { public int L, T, Rt, Bt; }
  delegate bool E(IntPtr h, IntPtr p);
  [DllImport("user32.dll")] static extern bool EnumWindows(E e, IntPtr p);
  [DllImport("user32.dll")] static extern bool EnumChildWindows(IntPtr h, E e, IntPtr p);
  [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetClassNameW(IntPtr h, StringBuilder s, int n);
  [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetWindowTextW(IntPtr h, StringBuilder s, int n);
  [DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr h, out R r);
  [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr h);
  [DllImport("user32.dll")] static extern int GetWindowLongW(IntPtr h, int i);
  [DllImport("user32.dll", SetLastError = true)] static extern bool SetWindowPos(IntPtr h, IntPtr a, int x, int y, int w, int t, uint f);
  static string S(R r) { return r.L + "," + r.T + " - " + r.Rt + "," + r.Bt; }
  static string C(IntPtr h) { var s = new StringBuilder(200); GetClassNameW(h, s, 200); return s.ToString(); }
  public static string List() { string o = ""; EnumWindows((h, p) => { if (C(h) == "Chrome_WidgetWin_1" && IsWindowVisible(h)) o += " {" + State(h) + "}"; return true; }, IntPtr.Zero); return o; }
  public static string State(IntPtr h) { R r; GetWindowRect(h, out r); var s = new StringBuilder(200); GetWindowTextW(h, s, 200); string o = s + " " + S(r) + " style " + GetWindowLongW(h, -16).ToString("x") + "/" + GetWindowLongW(h, -20).ToString("x"); EnumChildWindows(h, (c, p) => { if (C(c).StartsWith("Chrome_RenderWidget")) { R q; GetWindowRect(c, out q); o += " page " + S(q); } return true; }, IntPtr.Zero); return o; }
  public static IntPtr First() { IntPtr f = IntPtr.Zero; EnumWindows((h, p) => { if (f == IntPtr.Zero && C(h) == "Chrome_WidgetWin_1" && IsWindowVisible(h)) f = h; return true; }, IntPtr.Zero); return f; }
  public static string Move(IntPtr h, uint f, int w, int t) { bool ok = SetWindowPos(h, IntPtr.Zero, 0, 36, w, t - 36, f); return ok + " " + (ok ? 0 : Marshal.GetLastWin32Error()); }
}
"@
$edge = "${env:ProgramFiles(x86)}\Microsoft\Edge\Application\msedge.exe"
$area = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds
if (!$area) { Add-Type -AssemblyName System.Windows.Forms; $area = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds }
function Try($title, $arguments) {
  Get-Process msedge -ErrorAction SilentlyContinue | Stop-Process -Force; Start-Sleep 2
  Start-Process $edge -ArgumentList (@($arguments) + '--no-first-run', "--user-data-dir=$pwd\p$([Guid]::NewGuid().ToString('N'))")
  Start-Sleep 9
  Say "## ${title}: $([B]::List())"
  $h = [B]::First()
  foreach ($f in 0x4014, 0x14, 0x414, 0x434) {
    $r = [B]::Move($h, $f, $area.Width, $area.Height); Start-Sleep -Milliseconds 200; $a = [B]::State($h); Start-Sleep 2
    Say "$('{0:x}' -f $f) $r -> $a -> $([B]::State($h))"
  }
}
Try 'kiosk' @('--kiosk', 'https://example.com', '--edge-kiosk-type=fullscreen')
Try 'app' @('--app=https://example.com', '--inprivate')
# the exam of Veyon, moved from outside
$setup = Get-ChildItem installer\*.exe | Select-Object -First 1
Get-Process msedge -ErrorAction SilentlyContinue | Stop-Process -Force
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
& javac -nowarn -encoding UTF-8 -d classes (@('Client', 'Features', 'Gate', 'Key', 'Login', 'Screen', 'Timers', 'Wire' | ForEach-Object { "$java\$_.java" }) + "$PSScriptRoot\T.java") 2>&1 | Out-Host
& $cli service restart | Out-Null
Start-Sleep 12
$port = @(Get-NetTCPConnection -State Listen | Where-Object { $_.LocalPort -ge 11100 -and $_.LocalPort -lt 11200 -and (Get-Process -Id $_.OwningProcess).Name -eq 'veyon-server' } | Select-Object -ExpandProperty LocalPort -Unique | Sort-Object)[0]
Start-Process java -ArgumentList '-cp', 'classes', 'io.github.yadiellorenzo.veyonteacher.T', 'profe', $password, $port -NoNewWindow -RedirectStandardOutput app.log -RedirectStandardError app.err
Start-Sleep 10
New-Item exam -ItemType File | Out-Null
1..14 | ForEach-Object { Start-Sleep 1; $s = [B]::List(); if ($s -ne $last) { Say "exam ${_} s: $s"; $last = $s } }
$h = [B]::First()
Say "outside: $([B]::Move($h, 0x14, $area.Width, $area.Height)) $([B]::State($h))"; Start-Sleep 2; Say "later: $([B]::State($h))"
New-Item end, quit -ItemType File | Out-Null; Start-Sleep 5
Publish 'Exam browser'
